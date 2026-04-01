#ifndef __BEEP_H__
#define __BEEP_H__

// 初始化蜂鸣器引脚
void Beep_Init(void);

// 模拟开锁成功：快响两下 (滴-滴)
void Beep_OpenLock(void);

// 模拟报警：急促长鸣 (滴---滴---滴---)
void Beep_Alarm(void);

// 简单的短促音 (用于测试)
void Beep_Short(void);

void Beep_Off(void);

#endif