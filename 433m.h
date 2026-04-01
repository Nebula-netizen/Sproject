#ifndef _433M_H_
#define _433M_H_

#include <stdio.h>
#include <wiringPi.h>

// 引脚定义 (对应你的要求: wPi 5 和 wPi 7)
#define PIN_433_D0 5  // 对应物理引脚 7 (PC5), 功能: 开锁
#define PIN_433_D1 7  // 对应物理引脚 5 (PC6), 功能: 锁车

/**
 * @brief 初始化 433M 接收模块
 */
void m433_Init(void);

/**
 * @brief 检查 433M 状态
 * @return 0: 无操作, 1: 检测到 D0 (开锁), 2: 检测到 D1 (锁车)
 */
int m433_CheckState(void);

#endif