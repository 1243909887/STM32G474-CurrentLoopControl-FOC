#ifndef __FOC_MATH_H
#define __FOC_MATH_H

#include <math.h>

// FOC 核心数据结构
typedef struct {
    float Theta;        // 电角度 (弧度)
    
    // 电流/电压变量
    float Ia, Ib, Ic;
    float Ialpha, Ibeta;
    float Id, Iq;
    
    // 逆变换电压输入
    float Uq, Ud;
    float Ualpha, Ubeta;
} FOC_Handle_TypeDef;

// 函数声明
void FOC_Clarke_Transform(FOC_Handle_TypeDef *foc);
void FOC_Park_Transform(FOC_Handle_TypeDef *foc);
void FOC_Inv_Park_Transform(FOC_Handle_TypeDef *foc);

#endif
