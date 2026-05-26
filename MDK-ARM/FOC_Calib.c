#include "FOC_Core.h"
#include "SVPWM.h"
#include "FOC_Math.h"
#include "BSP_PWM.h"
#include "BSP_Encoder.h"
#include <stdio.h>
#include <math.h>

// 引入全局已经初始化好的变量！
extern FOC_Handle_TypeDef  FOC_Data;
extern SVPWM_Handle_TypeDef SVPWM_Data;
extern Encoder_Handle motor_encoder;

float FOC_Calibrate_Encoder_Offset(float align_voltage, uint32_t delay_ms) {
    printf("start calibrate...\r\n");
    
    // 1. 初始化赋值
    FOC_Data.Ud = align_voltage; 
    FOC_Data.Uq = 0.0f;
    FOC_Data.Theta = 0.0f;
    
    // 2. 算发波
    FOC_Inv_Park_Transform(&FOC_Data);
    SVPWM_Data.Ualpha = FOC_Data.Ualpha;
    SVPWM_Data.Ubeta  = FOC_Data.Ubeta;
    SVPWM_Run(&SVPWM_Data);
    
    // 3. 强行输出
    PWM_Set_Duty(SVPWM_Data.CCR_A, SVPWM_Data.CCR_B, SVPWM_Data.CCR_C);
    
    printf("voltage input %.2fV ，wait...\r\n", align_voltage);
    
    // 4. 等待吸死
    HAL_Delay(delay_ms); 
    
    // 5. 提取密码
    uint32_t cnt = __HAL_TIM_GET_COUNTER(motor_encoder.htim);
    float mech_angle = ((float)cnt / 10000.0f) * 2.0f * PI_CONST;
    float pure_elec_angle = mech_angle * (float)motor_encoder.pole_pairs;
    pure_elec_angle = fmodf(pure_elec_angle, 2.0f * PI_CONST);
    if(pure_elec_angle < 0.0f) pure_elec_angle += 2.0f * PI_CONST;
    
    // 6. 标定完立刻恢复静默，防止发热，并清零干扰数据
    FOC_Data.Ud = 0.0f;
    FOC_Data.Uq = 0.0f;
    PWM_Set_Duty(2125, 2125, 2125); 
    
    printf("Finish Offset = %.2f Rad\r\n", pure_elec_angle);
    return pure_elec_angle;
}
