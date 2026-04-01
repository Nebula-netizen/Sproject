#ifndef __MYOLED__H
#define __MYOLED__H

// 初始化 OLED 屏幕
// 返回值: 0 表示成功, 其他表示失败
int myoled_init(void);

// 刷新屏幕显示内容
// 参数 arg: 这里我们把它当作状态标志位传入
//          (int)arg == 1 表示 WiFi 已连接
//          (int)arg == 0 表示 WiFi 未连接
int oled_show(void *arg);

#endif