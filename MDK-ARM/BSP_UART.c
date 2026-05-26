#include "BSP_UART.h"
#include "usart.h" // CubeMX 生成的，里面定义了 hlpuart1

// 1. 简单的初始化封装
void Debug_Init(void) {
    // 实际上 CubeMX 在 main 里已经调用了 MX_LPUART1_UART_Init
    // 这里可以做一些额外的检查，或者打印一条欢迎信息
    printf("Debug System Initialized.\n");
}

// 2. 重定向 fputc (让 printf 能用)
// 只有定义了这个函数，C 语言的标准库才知道 printf 的数据往哪里送
#ifdef __GNUC__
// 如果是 STM32CubeIDE (GCC 编译器)
int _write(int file, char *ptr, int len) {
    HAL_UART_Transmit(&hlpuart1, (uint8_t *)ptr, len, 0xFFFF);
    return len;
}
#else
// 如果是 Keil (ARMCC 编译器)
// 务必确保 Keil 工程选项 "Target" -> "Use MicroLIB" 已勾选！
int fputc(int ch, FILE *f) {
    // 注意：这里必须用 &hlpuart1，因为你的原理图决定了是这个串口
    HAL_UART_Transmit(&hlpuart1, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}
#endif
