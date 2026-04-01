#ifndef __FACE_H__
#define __FACE_H__

// 初始化 Python 环境
void face_init(void);

// 释放 Python 环境
void face_final(void);

// 执行人脸识别
// 返回值: 识别到的人名或结果字符串（需调用者 free），失败返回 NULL
float face_recognize(void);

// 拍照指令
#define WGET_CMD "wget http://127.0.0.1:8080/?action=snapshot -O /tmp/face.jpg"

// 照片文件路径
//#define FACE_FILE "/tmp/face.jpg"
#define FACE_FILE "./face.jpg"

#endif