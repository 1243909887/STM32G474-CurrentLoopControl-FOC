#ifndef __BSP_PWM_H
#define __BSP_PWM_H

#include "main.h" // 包含 HAL 库

void PWM_Start_Output(void);
void PWM_Set_Duty(float ccr_a, float ccr_b, float ccr_c);
void PWM_Stop_Output(void);

#endif
