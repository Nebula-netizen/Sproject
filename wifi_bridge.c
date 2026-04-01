#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>

// 1. 引入你的串口库 (注意：不需要 wiringSerial 了)
#include "uartTool.h" 
#include "wifi_bridge.h"

// --- 关键修改：引入 main.c 中的全局变量 ---
// 这样我们才能修改它，让 OLED 线程看到状态变化
extern volatile int g_wifi_connected;

// --- 全局变量 ---
int server_fd = -1;
int client_fd = -1;
int serial_fd = -1; 

// TCP 服务器初始化
void wifi_bridge_init() {
    printf("[初始化] 正在启动 WiFi 网桥...\n");

    // --- 1. 初始化串口 (连接 STM32) ---
    // 调用你 uartTool.c 里的函数
    serial_fd = myserialOpen(SERIAL_DEV, BAUD); 
    if (serial_fd < 0) {
        printf("[错误] 串口初始化失败！请检查设备路径: %s\n", SERIAL_DEV);
    } else {
        printf("[串口] 已连接 STM32 设备: %s, 波特率: %d\n", SERIAL_DEV, BAUD);
    }

    // --- 2. 初始化 TCP 服务器 (连接 手机 App) ---
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("[错误] Socket 创建失败");
        return;
    }

    // 设置端口复用
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY; 
    address.sin_port = htons(8888); // 手机 App 连接的端口

    // 绑定
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("[错误] Bind 失败");
        close(server_fd);
        return;
    }

    // 监听
    if (listen(server_fd, 1) < 0) { // 最多1个客户端（手机）
        perror("[错误] Listen 失败");
        close(server_fd);
        return;
    }

    // 设置非阻塞模式，防止 accept 阻塞主线程
    fcntl(server_fd, F_SETFL, O_NONBLOCK);

    printf("[WiFi] TCP 服务器已启动，等待手机连接... Port: 8888\n");
}

// 发送数据给手机
void wifi_send_to_phone(const char* msg) {
    if (client_fd >= 0 && msg != NULL) {
        send(client_fd, msg, strlen(msg), 0);
    }
}

// 检查手机是否有新数据（包括新连接和数据接收）
char* wifi_check_phone_data() {
    fd_set read_fds;
    struct timeval timeout;
    timeout.tv_sec = 0;   // 非阻塞
    timeout.tv_usec = 10000; 

    FD_ZERO(&read_fds);
    FD_SET(server_fd, &read_fds);

    // 如果已经有客户端连接，也监听客户端的 socket
    if (client_fd >= 0) {
        FD_SET(client_fd, &read_fds);
    }

    int activity = select(client_fd >= 0 ? client_fd + 1 : server_fd + 1, &read_fds, NULL, NULL, &timeout);

    if (activity < 0 && errno != EINTR) {
        perror("[Select 错误]");
        return NULL;
    }

    // --- 情况1：有新客户端连接 ---
    if (FD_ISSET(server_fd, &read_fds)) {
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);
        int new_socket = accept(server_fd, (struct sockaddr *)&client_addr, &addrlen);
        
        if (new_socket >= 0) {
            // 关闭旧连接（如果存在），只允许最新连接
            if (client_fd >= 0) {
                printf("[WiFi] 新手机连接，旧连接已断开。\n");
                close(client_fd);
            }
            client_fd = new_socket;
            
            // --- 关键修改：更新全局状态变量 ---
            g_wifi_connected = 1; 
            
            printf("[WiFi] 手机已连接: %s\n", inet_ntoa(client_addr.sin_addr));
        }
    }

    // --- 情况2：已连接的客户端发来了数据 ---
    if (client_fd >= 0 && FD_ISSET(client_fd, &read_fds)) {
        char buffer[1024] = {0};
        int valread = read(client_fd, buffer, 1023);
        
        if (valread <= 0) {
            // 客户端断开
            printf("[WiFi] 手机断开连接\n");
            close(client_fd);
            client_fd = -1;
            
            // --- 关键修改：更新全局状态变量 ---
            g_wifi_connected = 0;
            
            return NULL;
        }

        buffer[valread] = '\0';
        printf("[接收] 手机数据: %s\n", buffer);

        // 返回数据副本供主循环处理
        char* data = (char*)malloc(valread + 1);
        if (data) {
            strcpy(data, buffer);
            return data;
        }
    }

    return NULL; // 无数据
}

// 主循环处理函数（放在 main 的 while(1) 里）
void wifi_bridge_loop() {
    // 1. 处理手机发来的数据 -> 转发给 STM32 (串口)
    char* phone_data = wifi_check_phone_data();
    if (phone_data != NULL) {
        // 调用你的串口发送函数
        // 注意：serialSendstring 需要长度参数
        if (serial_fd >= 0) {
            serialSendstring(serial_fd, (unsigned char*)phone_data, strlen(phone_data));
            // 如果 STM32 需要换行符来判断结束，请取消下面的注释
            // serialSendstring(serial_fd, (unsigned char*)"\r\n", 2); 
        }
        free(phone_data); // 释放 malloc 的内存
    }

    // 2. 处理 STM32 发来的数据 -> 转发给 手机 (TCP)
    if (serial_fd >= 0) {
        unsigned char uart_buffer[128];
        // 调用你的串口接收函数
        int len = serialGetstring(serial_fd, uart_buffer);
        
        if (len > 0) {
            // 将 unsigned char 转为 char 并打印日志
            char temp[128];
            memcpy(temp, uart_buffer, len);
            temp[len] = '\0'; // 转为字符串
            
            printf("[转发] STM32 -> 手机: %s\n", temp);
            
            // 发送给手机
            wifi_send_to_phone(temp);
        }
    }
}