#include "API/AD9833Demo_API.h"

#include "HDL/AD9833.h"

#define AD9833_DEMO_FREQ_HZ (1000.0f)

void AD9833Demo_Init(void)
{
    (void) AD9833_Init();
    AD9833_Reset();
    AD9833_SetFrequencyQuick(AD9833_DEMO_FREQ_HZ, AD9833_OUT_SINUS);
    AD9833_SetPhase(AD9833_REG_PHASE0, 0U);
    AD9833_ClearReset();
}
