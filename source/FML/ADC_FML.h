#ifndef ADC_FML_H
#define ADC_FML_H

#include <stdbool.h>
#include <stdint.h>

#define ADC_FML_MAX_FRAME_LENGTH  (4096U)
#define ADC_FML_FINE_FRAME_LENGTH (2048U)
#define ADC_FML_COARSE_FRAME_LENGTH (4096U)
#define ADC_FML_MAX_SAMPLE_RATE_HZ (4000000U)
#define ADC_FML_MIN_SAMPLE_RATE_HZ (16000U)
#define ADC_FML_TIMER_CLOCK_HZ    (40000000U)
#define ADC_FML_REFERENCE_VOLTAGE (3.3f)
#define ADC_FML_MAX_RAW_VALUE     (4095.0f)

void ADC_FML_Init(void);
uint32_t ADC_FML_GetAchievableSampleRateHz(uint32_t requestedSampleRateHz);
bool ADC_FML_StartFrame(uint32_t requestedSampleRateHz, uint32_t frameLength);
bool ADC_FML_IsFrameReady(void);
const uint16_t *ADC_FML_GetFrameBuffer(void);
uint32_t ADC_FML_GetFrameLength(void);
uint32_t ADC_FML_GetActualSampleRateHz(void);
bool ADC_FML_IsSampling(void);
void ADC_FML_AbortFrame(void);
float ADC_FML_RawToVoltage(uint16_t raw);

#endif
