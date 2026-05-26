#include "FOC_Core.h"
#include "FOC_Math.h"
#include "SVPWM.h"
#include "BSP_PWM.h"
#include "BSP_ADC.h"
#include "PID.h"
#include "BSP_Encoder.h"

//  main.c 里的全局变量通过 extern 声明
extern FOC_Handle_TypeDef  FOC_Data;
extern SVPWM_Handle_TypeDef SVPWM_Data;
extern CurrentSense_t MotorCurrent;
extern Encoder_Handle motor_encoder; // 引入编码器对象



//控制命令实例化
Motor_Command_t MotorCmd;

// 初始化函数
void MotorCmd_Init(Motor_Command_t *cmd) {
    cmd->Motor_Enable = 0;       // 默认断开使能，最安全
    cmd->Target_Speed = 0.0f;    // 默认速度 0
    cmd->Target_Id = 0.0f;       // D轴恒为 0
		cmd->Target_Iq = 0.0f;
    
}

// 每 50 微秒的 ADC 中断里被极速调用一次
void FOC_Core_ISR(void) {

    // 将底层采集真实电流传递给 FOC
		FOC_Data.Ia = MotorCurrent.Ia;
		FOC_Data.Ib = MotorCurrent.Ib;
		FOC_Data.Ic = MotorCurrent.Ic;
	
	// 更新当前电角度 	
		BSP_Encoder_Update_Angle(&motor_encoder);
    FOC_Data.Theta = motor_encoder.elec_angle; 

    static uint16_t speed_loop_cnt = 0;
    // 【转速环（外环）降频执行】
    // 中断 20kHz
    if (++speed_loop_cnt >= 40) {
        speed_loop_cnt = 0;
				BSP_Encoder_Update_Speed(&motor_encoder,0.002);
				//MotorCmd.Target_Iq = PI_Run(&PI_Speed, MotorCmd.Target_Speed, motor_encoder.speed_rpm);
				MotorCmd.Target_Iq  = 2.0f ;

    }
		if (MotorCurrent.Vbus < 18.0f || MotorCmd.Motor_Enable == 0) {
        // 电源断了，立刻进入自我保护
        PWM_Set_Duty(0, 0, 0); // 瞬间关断所有功率管，防止反向击穿 
        // 清空 PI 积分器，防止积分爆炸
        PI_Id.Integral = 0.0f;
        PI_Iq.Integral = 0.0f;
				PI_Speed.Integral = 0.0f;
        
        return; // 直接退出中断，不执行后续算法
    }

    // 正向变换 (三相交流 -> 两相旋转直流)
    // =======================================================
		FOC_Clarke_Transform(&FOC_Data);
		FOC_Park_Transform(&FOC_Data);
		// PI 算法计算输出多少电压
    FOC_Data.Ud = PI_Run(&PI_Id, MotorCmd.Target_Id, FOC_Data.Id);
    FOC_Data.Uq = PI_Run(&PI_Iq, MotorCmd.Target_Iq, FOC_Data.Iq);
    // 2. 执行反帕克变换 
    FOC_Inv_Park_Transform(&FOC_Data);
    
    // 桥接数据给 SVPWM
    SVPWM_Data.Ualpha = FOC_Data.Ualpha;
    SVPWM_Data.Ubeta  = FOC_Data.Ubeta;
    
    // 执行 SVPWM 算法算出 3 个占空比
    SVPWM_Run(&SVPWM_Data);
    
    // ========================
    // 3. 驱动硬件 (瞬间更新占空比)
    // ========================
    PWM_Set_Duty(SVPWM_Data.CCR_A, SVPWM_Data.CCR_B, SVPWM_Data.CCR_C);
}
