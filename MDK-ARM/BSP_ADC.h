#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "main.h" // 包含 HAL 库

// --- 硬件参数配置  ---
#define SHUNT_RESISTOR  0.001f   // 采样电阻 0.001欧
#define OPAMP_GAIN      50.0f    // 运放增益 
#define ADC_REF_VOLT    3.11f     // 参考电压
// 换算系数：ADC值 -> 安培
// Current = (Volts / (Gain * R))
// Volts = ADC * 3.11 / 4095
#define ADC_TO_AMPS_COEFF  (ADC_REF_VOLT / 4095.0f / (OPAMP_GAIN * SHUNT_RESISTOR))

// 2. 母线电压换算系数：ADC值 -> 伏特 
// 硬件分压：R_high = 100k, R_low = 3.9k。分压比 = 3.9 / (100 + 3.9)
// 实际母线电压 Vbus = V_pin * (103.9 / 3.9)
#define VBUS_DIVIDER_RATIO (103.9f / 3.9f)
#define ADC_TO_VBUS_COEFF  ((ADC_REF_VOLT / 4095.0f) * VBUS_DIVIDER_RATIO)

typedef struct {
    // 1. 硬件句柄
    ADC_HandleTypeDef *hadc_master; // ADC1
    ADC_HandleTypeDef *hadc_slave;  // ADC2
    
    // 2. 零点校准值 (上电时的静态偏差)
    int32_t Offset_A;
    int32_t Offset_B;
    
    // 3. 最终物理量 (输出给 FOC 使用)
    float Ia;
    float Ib;
    float Ic; // 通过 Ia + Ib + Ic = 0 计算
	
	// 4. 电源状态感知
    float Vbus;   // 母线电压 (24V)
    
} CurrentSense_t;

// --- 接口函数 ---
void BSP_ADC_Init(CurrentSense_t *cs, ADC_HandleTypeDef *hadc1, ADC_HandleTypeDef *hadc2);
void BSP_ADC_Calibrate(CurrentSense_t *cs); // 上电校准零点
void BSP_ADC_Process_Callback(CurrentSense_t *cs); // 中断处理逻辑
float BSP_ADC_Get_Vbus(CurrentSense_t *cs); // 获取实时母线电压 (主循环低频调用)

#endif
