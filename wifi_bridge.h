#ifndef WIFI_BRIDGE_H
#define WIFI_BRIDGE_H

// 1. 引入你的串口工具头文件，直接复用 SERIAL_DEV 和 BAUD 宏
#include "uartTool.h" 

// 函数声明
void wifi_bridge_init();
void wifi_bridge_loop();
void wifi_send_to_phone(const char* msg);
char* wifi_check_phone_data();

#endif