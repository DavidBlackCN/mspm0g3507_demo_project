#ifndef ADC_BLL_H
#define ADC_BLL_H

#include <stdint.h>

int ADC_BLL_SendRawFrameAsVoltage(const uint16_t *raw, uint32_t len);

#endif
