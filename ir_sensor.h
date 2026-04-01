#ifndef IR_SENSOR_H
#define IR_SENSOR_H

#include <stdio.h>

// 定义连接 IR 模块 OUT 引脚的 GPIO 编号 (WiringPi 编号)
#define IR_PIN 2

/**
 * @brief 初始化红外避障模块
 * @return 0 成功, -1 失败
 */
int ir_init(void);

/**
 * @brief 检测是否有障碍物（物体靠近）
 * @note  低电平有效：返回 1 表示检测到物体，返回 0 表示未检测到
 * @return int 
 */
int ir_check_object(void);

#endif // IR_SENSOR_H