#ifndef DUAL_ADC_PHASE_FML_H
#define DUAL_ADC_PHASE_FML_H

#include <stdbool.h>
#include <stdint.h>

#define DUAL_ADC_PHASE_FML_FRAME_LENGTH (4096U)
#define DUAL_ADC_PHASE_FML_TIMER_CLOCK_HZ (40000000U)
#define DUAL_ADC_PHASE_FML_MIN_SAMPLE_RATE_HZ (500000U)
#define DUAL_ADC_PHASE_FML_MAX_SAMPLE_RATE_HZ (2000000U)

void DualADCPhase_FML_Init(void);
bool DualADCPhase_FML_StartFrame(uint32_t requestedSampleRateHz,
    uint32_t frameLength);
bool DualADCPhase_FML_IsFrameReady(void);
bool DualADCPhase_FML_IsSampling(void);
void DualADCPhase_FML_AbortFrame(void);
uint32_t DualADCPhase_FML_GetFrameLength(void);
uint32_t DualADCPhase_FML_GetActualSampleRateHz(void);
const uint16_t *DualADCPhase_FML_GetChannel1Buffer(void);
const uint16_t *DualADCPhase_FML_GetChannel2Buffer(void);

/* ADC0 shares its IRQ with ADC_FML.  Returns true when this module owns it. */
bool DualADCPhase_FML_OnAdc0Interrupt(void);

#endif
