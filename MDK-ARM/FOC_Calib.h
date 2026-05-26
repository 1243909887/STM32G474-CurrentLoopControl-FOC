#ifndef __FOC_CALIB_H
#define __FOC_CALIB_H

#include <stdint.h>

/* =========================================================================
 * FOC 零点独立标定模块 
 * 作用：在系统初始化阶段，通过纯物理直流注入法，强行提取真实的电角度偏置。
 * ========================================================================= */

/**
 * @brief  FOC 编码器零点独立标定函数
 * * @param  align_voltage : 注入的直流标定电压 (单位: V)。
 * @param  delay_ms : 等待转子震荡平息并彻底锁死的时间 (单位: ms)。
 * * @retval float : 提取到的纯净电角度 Offset (单位: 弧度 Rad，范围 0 ~ 2π)
 * * @warning 
 * 必须在硬件 PWM 和编码器外设初始化完成之后、开启 ADC 触发中断之前调用。
 */
float FOC_Calibrate_Encoder_Offset(float align_voltage, uint32_t delay_ms);

#endif /* __FOC_CALIB_H */

