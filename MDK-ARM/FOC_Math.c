#include "FOC_Math.h"

// 1. Clarke (3s -> 2s)
void FOC_Clarke_Transform(FOC_Handle_TypeDef *foc) {
    foc->Ialpha = foc->Ia;
    foc->Ibeta  = (foc->Ia + 2.0f * foc->Ib) / 1.7320508f;
}

// 2. Park (2s -> 2r)
void FOC_Park_Transform(FOC_Handle_TypeDef *foc) {
    float cos_val = cosf(foc->Theta);
    float sin_val = sinf(foc->Theta);
    
    foc->Id =  foc->Ialpha * cos_val + foc->Ibeta * sin_val;
    foc->Iq = -foc->Ialpha * sin_val + foc->Ibeta * cos_val;
}

// 3. InvPark (2r -> 2s)
void FOC_Inv_Park_Transform(FOC_Handle_TypeDef *foc) {
    float cos_val = cosf(foc->Theta);
    float sin_val = sinf(foc->Theta);
    
    foc->Ualpha = foc->Ud * cos_val - foc->Uq * sin_val;
    foc->Ubeta  = foc->Ud * sin_val + foc->Uq * cos_val;
}
