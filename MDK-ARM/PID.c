#include "PID.h"

PI_Controller_t PI_Id;
PI_Controller_t PI_Iq;
PI_Controller_t PI_Speed;
// 1. 初始化控制器
void PI_Init(PI_Controller_t *pi, float kp, float ki, float limit) {
    pi->Kp = kp;
    pi->Ki = ki;
    pi->Integral = 0.0f;     // 初始积分为 0
    pi->Out_Max = limit;     // 最大限值
    pi->Out_Min = -limit;    // 最小限制
}

// 2. 核心运算逻辑 (放在 50 微秒中断里极速运行)
float PI_Run(PI_Controller_t *pi, float target, float measure) {
    // 第一步：计算当前误差
    float error = target - measure;
    
    // 第二步：计算比例输出 (P) -> 响应当下的爆发力
    float p_out = pi->Kp * error;
    
    // 第三步：积分累加 (I) -> 消除稳态的持久力
    // 注：严格来说应该是 Ki * error * dt，但在固定周期的中断里，dt 常数直接揉进了 Ki 里
    pi->Integral += pi->Ki * error;
    
    // 第四步：抗积分饱和保护 (Anti-Windup)
    // 如果电机堵转，误差一直存在，积分会无限爆炸。
    if (pi->Integral > pi->Out_Max) {
        pi->Integral = pi->Out_Max;
    } else if (pi->Integral < pi->Out_Min) {
        pi->Integral = pi->Out_Min;
    }
    
    // 第五步：计算总输出
    float out = p_out + pi->Integral;
    
    // 第六步：最终电压限幅保护
    if (out > pi->Out_Max) {
        out = pi->Out_Max;
    } else if (out < pi->Out_Min) {
        out = pi->Out_Min;
    }
    
    return out;
}
