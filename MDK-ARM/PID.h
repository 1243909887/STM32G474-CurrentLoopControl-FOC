#ifndef __PID_H
#define __PID_H

//  PI 控制器结构体
typedef struct {
    float Kp;           // 比例系数 (对抗电感 L)
    float Ki;           // 积分系数 (对抗电阻 R)
    float Integral;     // 积分历史累加值
    float Out_Max;      // 输出上限 (防电压过大)
    float Out_Min;      // 输出下限
} PI_Controller_t;

extern PI_Controller_t PI_Id;
extern PI_Controller_t PI_Iq;
extern PI_Controller_t PI_Speed;
// 函数声明
void PI_Init(PI_Controller_t *pi, float kp, float ki, float limit);
float PI_Run(PI_Controller_t *pi, float target, float measure);

#endif
