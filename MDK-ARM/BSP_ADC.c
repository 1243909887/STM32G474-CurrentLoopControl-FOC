#include "BSP_ADC.h"

// 1. 初始化
void BSP_ADC_Init(CurrentSense_t *cs, ADC_HandleTypeDef *hadc1, ADC_HandleTypeDef *hadc2) {
    cs->hadc_master = hadc1;
    cs->hadc_slave  = hadc2;
    cs->Offset_A = 0;
    cs->Offset_B = 0;
    cs->Ia = 0.0f;
    cs->Ib = 0.0f;
    cs->Ic = 0.0f;
}

// 自动校准 (带上电保护)
void BSP_ADC_Calibrate(CurrentSense_t *cs) {
    int32_t sum_a = 0;
    int32_t sum_b = 0;
    const int cal_count = 1000; 

    // 1. 启动 ADC
    HAL_ADCEx_InjectedStart(cs->hadc_slave);
    HAL_ADCEx_InjectedStart(cs->hadc_master);

    // ==========================================
    // 2. 等运放上电！
    // ==========================================
    int32_t power_check = 0;
    do {
        // 等待硬件触发
        while(__HAL_ADC_GET_FLAG(cs->hadc_master, ADC_FLAG_JEOC) == RESET);
        // 读取一次A相数据
        power_check = HAL_ADCEx_InjectedGetValue(cs->hadc_master, ADC_INJECTED_RANK_1);
        __HAL_ADC_CLEAR_FLAG(cs->hadc_master, ADC_FLAG_JEOC);
        
        // 正常运放偏置是1900左右。如果读出来小于1000，说明没开24V电源！
        // 程序会一直卡在这里，直到把电源开关打开，它才会放行。
    } while(power_check < 1000); 

    // ==========================================
    // 3. 开始飞速采样 (连续抓取 1000 个 PWM 脉冲，耗时仅 50ms)
    // ==========================================
    for(int i = 0; i < cal_count; i++) {
        while(__HAL_ADC_GET_FLAG(cs->hadc_master, ADC_FLAG_JEOC) == RESET);
        
        sum_a += HAL_ADCEx_InjectedGetValue(cs->hadc_master, ADC_INJECTED_RANK_1);
        sum_b += HAL_ADCEx_InjectedGetValue(cs->hadc_slave,  ADC_INJECTED_RANK_1);
        
        __HAL_ADC_CLEAR_FLAG(cs->hadc_master, ADC_FLAG_JEOC);
    }
    
    // 4. 计算真实零点
    cs->Offset_A = sum_a / cal_count;
    cs->Offset_B = sum_b / cal_count;
    
    // 5. 清理现场
    HAL_ADCEx_InjectedStop(cs->hadc_master);
    HAL_ADCEx_InjectedStop(cs->hadc_slave);
}

// 3. 中断处理 (在 HAL_ADCEx_InjectedConvCpltCallback 里调用)
void BSP_ADC_Process_Callback(CurrentSense_t *cs) {
    // 读取原始值
    int32_t raw_a = HAL_ADCEx_InjectedGetValue(cs->hadc_master, ADC_INJECTED_RANK_1);
    int32_t raw_b = HAL_ADCEx_InjectedGetValue(cs->hadc_slave,  ADC_INJECTED_RANK_1);
    
    // 减去零点
    int32_t val_a = raw_a - cs->Offset_A;
    int32_t val_b = raw_b - cs->Offset_B;
    
    // 转换为安培 
    cs->Ia = (float)val_a * ADC_TO_AMPS_COEFF;
    cs->Ib = (float)val_b * ADC_TO_AMPS_COEFF;
    
    // 算出 Ic
    cs->Ic = -(cs->Ia + cs->Ib);
}

// =========================================================================
// 4. 获取母线电压 (低频规则组)
// 注意：此函数绝对不能放在高频中断里，只能在 main 的 while(1) 或定时器中调用
// =========================================================================
float BSP_ADC_Get_Vbus(CurrentSense_t *cs) {
    uint32_t adc_raw = 0;
    
    // 1. 软件手动触发主 ADC 的规则组 (不会干扰正在运行的注入组)
    HAL_ADC_Start(cs->hadc_master); 
    
    // 2. 等待转换完成 (超时 1ms，极速返回)
    if (HAL_ADC_PollForConversion(cs->hadc_master, 1) == HAL_OK) {
        // 读取原始数值，读取后硬件会自动清理 EOC 标志位
        adc_raw = HAL_ADC_GetValue(cs->hadc_master);
    }
     
    // 3. 物理公式换算
    cs->Vbus = (float)adc_raw * ADC_TO_VBUS_COEFF;
    
    return cs->Vbus;
}
