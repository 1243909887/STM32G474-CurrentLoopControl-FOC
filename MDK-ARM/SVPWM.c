#include "SVPWM.h"
#include <math.h>

void SVPWM_Init(SVPWM_Handle_TypeDef *sv, float u_dc, float pwm_period) {
    sv->U_DC = u_dc;
    sv->PWM_Period = pwm_period;
    sv->Ualpha = 0;
    sv->Ubeta = 0;
}

void SVPWM_Run(SVPWM_Handle_TypeDef *sv) {
    // 1. 准备数据
    float K = 1.7320508f * sv->PWM_Period / sv->U_DC;
    float U1 = sv->Ubeta;
    float U2 = (1.7320508f * sv->Ualpha - sv->Ubeta) / 2.0f;
    float U3 = ( -1.7320508f * sv->Ualpha - sv->Ubeta) / 2.0f;
    
    // 2. 判断扇区 (对应书上的逻辑)
    uint8_t A = (U1 > 0) ? 1 : 0; // Ubeta
    uint8_t B = (U2 > 0) ? 1 : 0;
    uint8_t C = (U3 > 0) ? 1 : 0;
    uint8_t N = 4*C + 2*B + A;
    sv->Sector = N;
    
    // 3. 计算时间 T1, T2
    float X = K * sv->Ubeta;
    float Y = K * ( 1.7320508f * sv->Ualpha + sv->Ubeta) / 2.0f;
    float Z = K * (-1.7320508f * sv->Ualpha + sv->Ubeta) / 2.0f;
    
    float T1, T2;
    // 查表 (请根据你最后验证成功的 switch 表来填!)
    switch(N) {
        case 3: T1 = -Z; T2 = X;  break; // Sector 1
        case 1: T1 = Z;  T2 = Y;  break; // Sector 2
        case 5: T1 = X;  T2 = -Y; break; // Sector 3
        case 4: T1 = -X; T2 = Z;  break; // Sector 4
        case 6: T1 = -Y; T2 = -Z; break; // Sector 5
        case 2: T1 = Y;  T2 = -X; break; // Sector 6
        default: T1=0; T2=0; break;
    }
    
    // 4. 计算 CCR (采用 PWM Mode 1 的正向逻辑)
    float Ta = (sv->PWM_Period - T1 - T2) / 2.0f;
    float Tb = Ta + T1;
    float Tc = Tb + T2;
    
    switch(N) {
        case 3: sv->CCR_A = sv->PWM_Period - Ta; sv->CCR_B = sv->PWM_Period - Tb; sv->CCR_C = sv->PWM_Period - Tc; break;
        case 1: sv->CCR_A = sv->PWM_Period - Tb; sv->CCR_B = sv->PWM_Period - Ta; sv->CCR_C = sv->PWM_Period - Tc; break;
        case 5: sv->CCR_A = sv->PWM_Period - Tc; sv->CCR_B = sv->PWM_Period - Ta; sv->CCR_C = sv->PWM_Period - Tb; break;
        case 4: sv->CCR_A = sv->PWM_Period - Tc; sv->CCR_B = sv->PWM_Period - Tb; sv->CCR_C = sv->PWM_Period - Ta; break;
        case 6: sv->CCR_A = sv->PWM_Period - Tb; sv->CCR_B = sv->PWM_Period - Tc; sv->CCR_C = sv->PWM_Period - Ta; break;
        case 2: sv->CCR_A = sv->PWM_Period - Ta; sv->CCR_B = sv->PWM_Period - Tc; sv->CCR_C = sv->PWM_Period - Tb; break;
        default: sv->CCR_A=0; sv->CCR_B=0; sv->CCR_C=0; break;
    }
}
