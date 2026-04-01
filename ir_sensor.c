#include "ir_sensor.h"
#include <wiringPi.h>

int ir_init(void) {
    // 检查 wiringPi 初始化是否成功
    if (wiringPiSetup() == -1) {
        printf("红外模块初始化失败：无法初始化 wiringPi\n");
        return -1;
    }

    // 设置引脚为输入模式
    pinMode(IR_PIN, INPUT);
    printf("红外避障模块初始化完成...\n");
    return 0;
}

int ir_check_object(void) {
    // 读取引脚电平
    // 注意：大多数这种蓝色模块是低电平触发（检测到物体输出 0）
    int state = digitalRead(IR_PIN);
    
    // 如果你发现逻辑反了（比如没物体时是 0），请取消下面这行的注释
    // state = !state; 

    return state == LOW; 
}