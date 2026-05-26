#include "BSP_Encoder.h"
#include <math.h> // 必须包含，用于 fmodf

/**
 * @brief  初始化编码器
 * @param  hEnc: 编码器对象指针
 * @param  htim: 定时器句柄 (如 &htim3)
 * @param  pole_pairs: 电机极对数
 */
void BSP_Encoder_Init(Encoder_Handle *hEnc, TIM_HandleTypeDef *htim, uint8_t pole_pairs) {
    hEnc->htim = htim;
    hEnc->pole_pairs = pole_pairs;
    
		hEnc->offset_elec_angle = 0.0f;
    hEnc->mech_angle = 0.0f;
    hEnc->elec_angle = 0.0f;
    hEnc->last_counter = 0;
    hEnc->speed_rpm = 0.0f;
    hEnc->speed_rad_s = 0.0f;
    hEnc->speed_rpm_filtered = 0.0f;
    
    // 启动硬件定时器的编码器模式
    HAL_TIM_Encoder_Start(hEnc->htim, TIM_CHANNEL_ALL);
    
    // 初始化时先读取一次当前值，避免第一次计算跳变
    hEnc->last_counter = __HAL_TIM_GET_COUNTER(hEnc->htim);
}

/**
 * @brief  【高频调用】角度计算函数 (放在 20kHz 的 FOC_Core_ISR 中)
 */
void BSP_Encoder_Update_Angle(Encoder_Handle *hEnc) {
    // 1. 获取硬件计数值 (由于配置了 ARR=9999，这个值永远在 0~9999 之间)
    uint32_t cnt = __HAL_TIM_GET_COUNTER(hEnc->htim);
    
    // 2. 算机械角度 (0 ~ 2π)
    // TOTAL_PPR 是 10000
    hEnc->mech_angle = ((float)cnt / (float)TOTAL_PPR) * 2.0f * PI_CONST;
    
    // 3. 算电角度并减去偏置
    float elec = (hEnc->mech_angle) * (float)hEnc->pole_pairs - hEnc->offset_elec_angle;
    
    // 4. 归一化到 0 ~ 2π (极其重要)
    elec = fmodf(elec, 2.0f * PI_CONST);
    if(elec < 0.0f) {
        elec += 2.0f * PI_CONST;
    }
    
    hEnc->elec_angle = elec;
}

/**
 * @brief  【低频调用】速度计算更新函数 (放在 1ms 的 while/定时器中)
 */
void BSP_Encoder_Update_Speed(Encoder_Handle *hEnc, float dt_seconds) {
    // 滤波系数 alpha (0~1.0)
    float alpha = 0.05f;
    
    // 1. 读取当前 CNT 值 (用 32位 接收，防止计算溢出)
    int32_t curr_counter = __HAL_TIM_GET_COUNTER(hEnc->htim);
    
    // 2. 计算增量
    int32_t delta = curr_counter - hEnc->last_counter;
    
    // ==========================================================
    // 【处理 ARR=9999 的硬件溢出跳变】
    // 正转溢出：9999 突变到 0，delta = -9999，实际是前进了 1 步
    // 反转溢出：0 突变到 9999，delta = 9999，实际是后退了 1 步
    // ==========================================================
    if (delta > 5000) {
        delta -= TOTAL_PPR;  // delta -= 10000
    } else if (delta < -5000) {
        delta += TOTAL_PPR;  // delta += 10000
    }
    
    // 3. 更新历史值
    hEnc->delta_count = (int16_t)delta;
    hEnc->last_counter = curr_counter;
    
    // 4. 计算转速 
    hEnc->speed_rpm = ((float)hEnc->delta_count / (float)TOTAL_PPR) / dt_seconds * 60.0f;
    
    // 5. 计算其他单位
    hEnc->speed_rad_s = hEnc->speed_rpm * 0.10471975f;
    hEnc->elec_rad_s  = hEnc->speed_rad_s * hEnc->pole_pairs;
    
    // 6. 一阶低通滤波
    hEnc->speed_rpm_filtered = hEnc->speed_rpm_filtered * (1.0f - alpha) + hEnc->speed_rpm * alpha;
}
