#ifndef ADS8688_DEMO_API_H
#define ADS8688_DEMO_API_H

#include <stdint.h>

void ADS8688Demo_Init(void);
void ADS8688Demo_Process(void);
const uint16_t *ADS8688Demo_GetSamples(void);

#endif
