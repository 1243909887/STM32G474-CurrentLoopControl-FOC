#ifndef __BSP_ENCODER_H
#define __BSP_ENCODER_H

#include "main.h" // 包含 HAL 库
#include "math.h"

// 定义电机参数（放在这里方便修改）
#define ENCODER_PPR  2500   // 物理线数
#define ENCODER_MULT 4      // 倍频数
#define TOTAL_PPR    (ENCODER_PPR * ENCODER_MULT) // 一圈的总脉冲数 = 10000
#define PI_CONST     3.14159265f

// 编码器对象结构体
typedef struct {
    TIM_HandleTypeDef *htim;      // 绑定的定时器句柄
		float    offset_elec_angle;   // 编码器零点电角度偏置 (Calibration用)
	// === 超高频更新变量 (20kHz 专供) ===
    float    mech_angle;          // 机械角度 (0 ~ 2π)
    float    elec_angle;          // 电角度 (0 ~ 2π)

    // === 低频更新变量 (1kHz 专供) ===
    int16_t  last_counter;        // 上一次计数值 (TIM4是16位的，必须用 int16_t)
    int16_t  delta_count;         // 速度环路周期内的增量
    float    speed_rpm;           // 机械转速 (RPM)
    float    speed_rad_s;         // 机械角速度 (rad/s)
    float    elec_rad_s;          // 电角速度 (用于FOC计算)
    uint8_t  pole_pairs;          // 电机极对数
		float speed_rpm_filtered;
} Encoder_Handle;

// 对外函数接口
void BSP_Encoder_Init(Encoder_Handle *hEnc, TIM_HandleTypeDef *htim, uint8_t pole_pairs);
void BSP_Encoder_Update_Speed(Encoder_Handle *hEnc, float dt_seconds);
void BSP_Encoder_Update_Angle(Encoder_Handle *hEnc); // 20kHz 极速调用

#endif

