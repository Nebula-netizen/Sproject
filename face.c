#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Python.h> // 必须包含 Python 头文件

// --- 初始化 Python 环境 ---
void face_init(void) {
    Py_Initialize();
    PyObject *sys = PyImport_ImportModule("sys");
    PyObject *path = PyObject_GetAttrString(sys, "path");
    PyList_Append(path, PyUnicode_FromString("."));
}

// --- 释放 Python 环境 ---
void face_final(void) {
    Py_Finalize();
}

// --- 执行人脸识别 ---
// 注意：现在直接返回 float，不再需要 malloc 字符串
float face_recognize(void) {
    PyObject *pModule = NULL;
    PyObject *pFunc = NULL;
    PyObject *pValue = NULL;
    float result = 0.0f; // 用于存储分数

    // 1. 导入模块
    pModule = PyImport_ImportModule("face"); 
    if (!pModule) {
        PyErr_Print();
        printf("Error: failed to load face.py\n");
        return 0.0f;
    }

    // 2. 获取函数
    pFunc = PyObject_GetAttrString(pModule, "recognize");
    if (!pFunc) {
        PyErr_Print();
        printf("Error: failed to load recognize function\n");
        goto CLEANUP;
    }

    // 3. 调用函数
    pValue = PyObject_CallObject(pFunc, NULL);
    if (!pValue) {
        PyErr_Print();
        printf("Error: function call failed\n");
        goto CLEANUP;
    }

    // --- 修改: 解析浮点数 (原来是 "s" 字符串，现在是 "f" 浮点数) ---
    if (!PyArg_Parse(pValue, "f", &result)) {
        PyErr_Print();
        printf("Error: parse failed (Expected float)\n");
        result = 0.0f; // 解析失败返回 0
    }

CLEANUP:
    // 释放 Python 对象引用
    if (pValue) Py_DECREF(pValue);
    if (pFunc) Py_DECREF(pFunc);
    if (pModule) Py_DECREF(pModule);

    return result;
}