#ifndef ADC_FML_H
#define ADC_FML_H

#include <stdbool.h>
#include <stdint.h>

#define ADC_FML_FRAME_LENGTH      (1024U)
#define ADC_FML_SAMPLE_RATE_HZ    (2000000U)
#define ADC_FML_REFERENCE_VOLTAGE (3.3f)
#define ADC_FML_MAX_RAW_VALUE     (4095.0f)

void ADC_FML_Init(void);
void ADC_FML_StartFrame(void);
bool ADC_FML_IsFrameReady(void);
const uint16_t *ADC_FML_GetFrameBuffer(void);
uint32_t ADC_FML_GetFrameLength(void);
float ADC_FML_RawToVoltage(uint16_t raw);

#endif
