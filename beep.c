#include <stdio.h>
#include <wiringPi.h>
#include <unistd.h>

#define BEEP_PIN 8  // 定义蜂鸣器连接的GPIO引脚为0

// 毫秒级延时辅助函数
void DelayMs(int ms) {
    usleep(ms * 1000);
}

// 1. 初始化
void Beep_Init(void) {
    wiringPiSetup();
    pinMode(BEEP_PIN, OUTPUT);
    digitalWrite (BEEP_PIN, HIGH) ;
}

void Beep_Off(void) {
    digitalWrite (BEEP_PIN, HIGH) ;
}

// 2. 基础发声单元
void Beep_Short(void) {
    digitalWrite(BEEP_PIN, HIGH); // 响
    DelayMs(100);                 // 持续100ms
    digitalWrite(BEEP_PIN, LOW);  // 停
    DelayMs(100);                 // 停顿100ms
}

// 3. 开锁成功：快响两下
void Beep_OpenLock(void) {
    // 滴
    digitalWrite(BEEP_PIN, LOW);
    DelayMs(100);
    digitalWrite(BEEP_PIN, HIGH);
    DelayMs(100); // 间隔
    
    // 滴
    digitalWrite(BEEP_PIN, LOW);
    DelayMs(100);
    digitalWrite(BEEP_PIN, HIGH);
    DelayMs(100);
}

// 4. 报警：连续三声长鸣
void Beep_Alarm(void) {
    int i;
    for (i = 0; i < 3; i++) {
        digitalWrite(BEEP_PIN, LOW);
        DelayMs(400); // 长响400ms
        digitalWrite(BEEP_PIN, HIGH);
        DelayMs(100); // 短停顿
    }
    DelayMs(500); // 报警结束后多停顿一会
}