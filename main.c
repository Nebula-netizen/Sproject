#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <stdint.h> // 用于 intptr_t 转换

// --- 原有模块头文件 ---
#include "face.h"
#include "beep.h"
#include "ir_sensor.h"
#include "433m.h"

// --- 新增模块头文件 ---
#include "wifi_bridge.h" // WiFi 网桥
#include "myoled.h"      // OLED 屏幕

// --- 全局标志位 ---
volatile sig_atomic_t keep_running = 1;

// --- 全局状态变量 (用于线程间通信) ---
volatile int g_wifi_connected = 0; // 0:未连接, 1:已连接

// --- 函数声明 ---
void *Thread_433M(void *arg);
void *Thread_WiFi(void *arg);
void *Thread_OLED(void *arg);

// --- 信号处理 ---
void signal_handler(int signum) {
    printf("\n\n[系统信号] 接收到退出信号 (Signal %d)，正在清理资源...\n", signum);
    keep_running = 0;
}

int main(int argc, char *argv[]) {
    float face_score = 0.0f;
    int fail_count = 0;
    int ir_status = 0;

    // --- 1. 注册信号处理 ---
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // --- 2. 初始化硬件 ---
    printf("[初始化] 正在初始化硬件模块...\n");
    
    if (ir_init() != 0) {
        printf("错误：红外模块初始化失败\n");
        return -1;
    }

    Beep_Init();
    face_init();
    m433_Init();
    
    // 初始化 OLED
    if (myoled_init() != 0) {
        printf("警告：OLED 初始化失败，屏幕将不显示\n");
    }

    // 初始化 WiFi 网桥 (只做 Socket 初始化)
    wifi_bridge_init();

    // --- 3. 创建线程 ---
    pthread_t tid_433, tid_wifi, tid_oled;

    // 创建 433M 线程
    if (pthread_create(&tid_433, NULL, Thread_433M, NULL) != 0) {
        printf("错误：无法创建 433M 线程\n");
        return -1;
    }

    // 创建 WiFi 线程
    if (pthread_create(&tid_wifi, NULL, Thread_WiFi, NULL) != 0) {
        printf("错误：无法创建 WiFi 线程\n");
        return -1;
    }

    // 创建 OLED 线程
    if (pthread_create(&tid_oled, NULL, Thread_OLED, NULL) != 0) {
        printf("错误：无法创建 OLED 线程\n");
        return -1;
    }

    printf("【系统启动】所有模块运行中... (按 Ctrl+C 退出)\n");

    // --- 4. 主循环：负责人脸识别和红外检测 ---
    while (keep_running) {
        ir_status = ir_check_object();

        if (ir_status == 1) {
            printf("\n[检测] 红外触发，开始拍照...\n");

            // 拍照
            system("fswebcam -d /dev/video1 -r 1280x720 -S 5 --no-banner ./face.jpg");

            // 识别
            face_score = face_recognize();

            if (face_score > 75.0f && face_score <= 100.0f) {
                printf("识别成功! 分数: %.2f\n", face_score);
                Beep_OpenLock();
                fail_count = 0;
            } else {
                printf("识别失败! 分数: %.2f\n", face_score);
                fail_count++;

                if (fail_count >= 3) {
                    printf("警告：连续 %d 次识别失败，触发警报!\n", fail_count);
                    Beep_Alarm();
                    fail_count = 0;
                }
            }

            // 防抖延时
            printf("系统休眠 3 秒...\n");
            for (int i = 0; i < 3 && keep_running; i++) {
                sleep(1);
            }
        } else {
            // 空闲时延时
            usleep(100000);
        }
    }

    // --- 5. 等待线程结束并清理 ---
    printf("[清理] 等待线程退出...\n");
    pthread_join(tid_433, NULL);
    pthread_join(tid_wifi, NULL);
    pthread_join(tid_oled, NULL);

    printf("[清理] 关闭蜂鸣器...\n");
    face_final();
    printf("[完成] 系统已退出。\n");

    return 0;
}

/**
 * @brief 433M 监控线程函数
 */
void *Thread_433M(void *arg) {
    int m433_state;
    while (keep_running) {
        m433_state = m433_CheckState();
        if (m433_state == 1) {
            printf("[433M] 遥控器开锁指令\n");
            Beep_OpenLock();
            usleep(300000);
        } else if (m433_state == 2) {
            printf("[433M] 遥控器锁车指令\n");
            Beep_Alarm(); 
            usleep(300000);
        }
        usleep(10000);
    }
    return NULL;
}

/**
 * @brief WiFi 网桥线程函数
 */
void *Thread_WiFi(void *arg) {
    printf("[线程] WiFi 网桥线程启动...\n");
    while (keep_running) {
        // 运行网桥循环
        wifi_bridge_loop();
        
        // 检查客户端连接状态，更新全局变量供 OLED 使用
        // 注意：这里假设 wifi_bridge.c 里的 client_fd 是 extern 或者可访问的
        // 如果不可访问，需要在 wifi_bridge.h 加一个获取状态的函数
        // 这里为了简单，暂时假设外部无法直接访问 client_fd，
        // 你可以在 wifi_bridge.c 里加一个 `int get_client_status()` 函数。
        
        // 临时方案：简单延时，实际状态更新依赖于 wifi_bridge_loop 内部逻辑
        usleep(10000); 
    }
    printf("[线程] WiFi 网桥线程结束\n");
    return NULL;
}

/**
 * @brief OLED 显示线程函数
 */
void *Thread_OLED(void *arg) {
    printf("[线程] OLED 刷新线程启动...\n");
    while (keep_running) {
        // 调用显示函数，传入当前的 WiFi 连接状态
        // 将 int 强转为 void* 传进去
        oled_show((void*)(intptr_t)g_wifi_connected);
        
        // 每 2000ms 刷新一次，防止闪烁
        usleep(2000000);
    }
    printf("[线程] OLED 刷新线程结束\n");
    return NULL;
}