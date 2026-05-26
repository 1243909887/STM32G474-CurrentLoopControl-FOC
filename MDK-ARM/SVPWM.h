#ifndef __SVPWM_H
#define __SVPWM_H

#include <stdint.h>

typedef struct {
    // 参数区 (需要初始化)
    float U_DC;         // 母线电压
    float PWM_Period;   // ARR 值
    
    // 输入区 (由 FOC 算出)
    float Ualpha;
    float Ubeta;
    
    // 输出区 (计算出的比较值)
    float CCR_A;
    float CCR_B;
    float CCR_C;
    
    // 状态
    uint8_t Sector;
} SVPWM_Handle_TypeDef;

void SVPWM_Init(SVPWM_Handle_TypeDef *sv, float u_dc, float pwm_period);
void SVPWM_Run(SVPWM_Handle_TypeDef *sv);

#endif
