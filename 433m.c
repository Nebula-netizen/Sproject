#include "433m.h"
#include "beep.h" // 因为要调用 Beep_OpenLock 等，需要包含头文件

void m433_Init(void) {
    // 设置为输入模式
    pinMode(PIN_433_D0, INPUT);
    pinMode(PIN_433_D1, INPUT);
    printf("[433M] 模块初始化完成 (D0: wPi%d, D1: wPi%d)\n", PIN_433_D0, PIN_433_D1);
}

int m433_CheckState(void) {
    int d0_val = digitalRead(PIN_433_D0);
    int d1_val = digitalRead(PIN_433_D1);

    // 假设 433M 模块输出高电平表示触发 (如果是低电平有效请改为 == 0)
    if (d0_val == HIGH) {
        return 1; // 开锁
    } else if (d1_val == HIGH) {
        return 2; // 锁车
    }
    return 0; // 无动作
}