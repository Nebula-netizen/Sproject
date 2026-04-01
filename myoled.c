#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>

#include <wiringPi.h>

#include "oled.h"
#include "font.h"
#include "myoled.h"

#define FILENAME "/dev/i2c-3"

// --- 复位引脚定义 ---
#define OLED_RST_PIN 22 

static struct display_info disp;

// --- 1. 硬件复位函数 ---
void oled_hard_reset() {
    if (wiringPiSetup() == -1) {
        printf("WiringPi setup failed!\n");
        return;
    }

    pinMode(OLED_RST_PIN, OUTPUT);

    digitalWrite(OLED_RST_PIN, LOW);
    usleep(100000); // 100ms
    digitalWrite(OLED_RST_PIN, HIGH);
    usleep(100000); // 100ms
}

// --- 2. 获取 CPU 使用率函数 ---
int get_cpu_usage() {
    static unsigned long long lastTotalUser, lastTotalUserLow, lastTotalSys, lastTotalIdle;
    unsigned long long totalUser, totalUserLow, totalSys, totalIdle, total;
    float percent;

    FILE *file = fopen("/proc/stat", "r");
    if (!file) return 0;

    fscanf(file, "cpu %llu %llu %llu %llu", &totalUser, &totalUserLow, &totalSys, &totalIdle);
    fclose(file);

    if (lastTotalUser == 0) {
        lastTotalUser = totalUser;
        lastTotalUserLow = totalUserLow;
        lastTotalSys = totalSys;
        lastTotalIdle = totalIdle;
        return 0;
    }

    totalUser = totalUser - lastTotalUser;
    totalUserLow = totalUserLow - lastTotalUserLow;
    totalSys = totalSys - lastTotalSys;
    totalIdle = totalIdle - lastTotalIdle;

    lastTotalUser = totalUser;
    lastTotalUserLow = totalUserLow;
    lastTotalSys = totalSys;
    lastTotalIdle = totalIdle;

    total = totalUser + totalUserLow + totalSys + totalIdle;
    if (total == 0) return 0;
    
    percent = (totalUser + totalUserLow + totalSys) * 100.0 / total;

    return (int)percent;
}

// --- 3. 获取 IP 地址函数 ---
const char* get_local_ip(const char* interface_name) {
    static char ip_address[INET_ADDRSTRLEN];
    struct ifaddrs *ifaddr, *ifa;
    int family, s;

    ip_address[0] = '\0';

    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return "IP Error";
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;

        family = ifa->ifa_addr->sa_family;

        if (family == AF_INET && strcmp(ifa->ifa_name, interface_name) == 0) {
            s = getnameinfo(ifa->ifa_addr, sizeof(struct sockaddr_in),
                            ip_address, INET_ADDRSTRLEN, NULL, 0, NI_NUMERICHOST);
            if (s != 0) {
                printf("getnameinfo() failed: %s\n", gai_strerror(s));
                freeifaddrs(ifaddr);
                return "IP Error";
            }
            freeifaddrs(ifaddr);
            return ip_address;
        }
    }

    freeifaddrs(ifaddr);
    return "No IP";
}

// --- 4. 显示函数 (三行列表式布局) ---
int oled_show(void *arg) {
    const char* ip_str = get_local_ip("wlan0"); 
    int cpu_usage = get_cpu_usage();
    
    // 使用大字体 (font1 8x16)
    disp.font = font1; 
    
    // 1. 清屏
    oled_clear(&disp); 

    // ================= 第 1 行：CPU (Y=0) =================
    oled_putstrto(&disp, 0, 0, "CPU:");
    
    char cpu_line[16];
    snprintf(cpu_line, sizeof(cpu_line), "%d %%", cpu_usage);
    // 数值显示在标题后面，或者为了对齐可以固定 X 坐标
    oled_putstrto(&disp, 40, 0, cpu_line); 

    // ================= 第 2 行：IP (Y=16) =================
    oled_putstrto(&disp, 0, 16, "IP:");
    
    if (ip_str != NULL && strcmp(ip_str, "No IP") != 0 && strcmp(ip_str, "IP Error") != 0) {
        oled_putstrto(&disp, 40, 16, (char *)ip_str);
    } else {
        oled_putstrto(&disp, 40, 16, "None");
    }

    // ================= 第 3 行：状态 (Y=32) =================
    oled_putstrto(&disp, 0, 32, "Connect:"); // 标题用 Connect 或 Status
    
    int is_connected = (arg != NULL) ? (intptr_t)arg : 0; 
    
    if (is_connected) {
        oled_putstrto(&disp, 40, 32, "OK");
    } else {
        oled_putstrto(&disp, 40, 32, "Wait..");
    }

    // 4. 刷新屏幕
    oled_send_buffer(&disp); 
    
    return 0;
}

// --- 5. 初始化函数 ---
int myoled_init(void) {
    int e;

    // 1. 硬件复位
    oled_hard_reset();

    // 2. 打开 I2C
    disp.address = OLED_I2C_ADDR;
    disp.font = font1; 
    e = oled_open(&disp, FILENAME);
    if (e < 0) {
        printf("OLED Open Error: %d\n", e);
        return e;
    }

    // 3. 软件初始化
    e = oled_init(&disp);
    if (e < 0) {
        printf("OLED Init Error: %d\n", e);
        return e;
    }

    // 4. 初始清屏
    oled_clear(&disp);
    oled_send_buffer(&disp);

    return 0;
}