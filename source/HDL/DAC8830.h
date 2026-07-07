#ifndef DAC8830_H
#define DAC8830_H

#include <stdint.h>

#define DAC8830_RANGE_MV      (20000L)
#define DAC8830_SHIFT_MV      (10000L)
#define DAC8830_MIN_MV        (-10000L)
#define DAC8830_MAX_MV        (10000L)
#define DAC8830_CODE_MAX      (65535UL)

extern int16_t DAC8830_ZeroCode[2];

void DAC8830_Init(void);
void DAC8830_WriteChannelA(uint16_t code);
void DAC8830_WriteChannelB(uint16_t code);
void DAC8830_WriteBoth(uint16_t code);
uint16_t DAC8830_VoltageMvToCode(int32_t voltageMv, int16_t zeroCode);
void DAC8830_SetVoltageMvA(int32_t voltageMv);
void DAC8830_SetVoltageMvB(int32_t voltageMv);
void DAC8830_SetVoltageMvBoth(int32_t voltageMv);

#endif
