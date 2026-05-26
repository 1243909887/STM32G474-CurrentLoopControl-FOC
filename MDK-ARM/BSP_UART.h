#ifndef __BSP_UART_H
#define __BSP_UART_H

#include "stdio.h"  // 必须包含，为了使用 printf
#include "main.h"   // 为了获取 HAL 库定义

// 初始化调试功能（其实就是启动 UART）
void Debug_Init(void);

// 如果你想做更高级的封装，可以加这个，否则直接用 printf 就行
// void Debug_Log(const char *format, ...); 

#endif
