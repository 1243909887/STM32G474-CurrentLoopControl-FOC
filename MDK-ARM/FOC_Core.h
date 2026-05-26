#ifndef __FOC_CORE_H
#define __FOC_CORE_H

#include "main.h"
// 定义电机指令控制块
typedef struct {
    float Target_Speed;  // 目标转速 (RPM)
    float Target_Id;     // 目标D轴电流 (通常恒为 0)
		float Target_Iq;			// 目标q轴电流
    uint8_t Motor_Enable; // 电机使能开关 (1: 运行, 0: 停止)
} Motor_Command_t;

// 声明外部变量
extern Motor_Command_t MotorCmd;

// 核心中断运算函数，底层 ADC 回调
void FOC_Core_ISR(void);
void MotorCmd_Init(Motor_Command_t *cmd);

#endif

