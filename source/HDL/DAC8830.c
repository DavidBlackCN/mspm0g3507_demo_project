#include "HDL/DAC8830.h"

#include "HDL/DAC8830_SPI.h"

int16_t DAC8830_ZeroCode[2] = {0, 0};

void DAC8830_Init(void)
{
    DAC8830_SPI_GPIO_Init();
}

void DAC8830_WriteChannelA(uint16_t code)
{
    DAC8830_SPI_WriteChannel1(code);
}

void DAC8830_WriteChannelB(uint16_t code)
{
    DAC8830_SPI_WriteChannel2(code);
}

void DAC8830_WriteBoth(uint16_t code)
{
    DAC8830_SPI_WriteBoth(code);
}

uint16_t DAC8830_VoltageMvToCode(int32_t voltageMv, int16_t zeroCode)
{
    int32_t shiftedMv;
    uint32_t code;

    if (voltageMv > DAC8830_MAX_MV) {
        voltageMv = DAC8830_MAX_MV;
    } else if (voltageMv < DAC8830_MIN_MV) {
        voltageMv = DAC8830_MIN_MV;
    }

    shiftedMv = voltageMv + DAC8830_SHIFT_MV - (int32_t) zeroCode;
    if (shiftedMv <= 0L) {
        return 0U;
    }
    if (shiftedMv >= DAC8830_RANGE_MV) {
        return (uint16_t) DAC8830_CODE_MAX;
    }

    code = ((uint32_t) shiftedMv * DAC8830_CODE_MAX +
            ((uint32_t) DAC8830_RANGE_MV / 2UL)) /
           (uint32_t) DAC8830_RANGE_MV;
    return (uint16_t) code;
}

void DAC8830_SetVoltageMvA(int32_t voltageMv)
{
    DAC8830_WriteChannelA(DAC8830_VoltageMvToCode(
        voltageMv, DAC8830_ZeroCode[0]));
}

void DAC8830_SetVoltageMvB(int32_t voltageMv)
{
    DAC8830_WriteChannelB(DAC8830_VoltageMvToCode(
        voltageMv, DAC8830_ZeroCode[1]));
}

void DAC8830_SetVoltageMvBoth(int32_t voltageMv)
{
    DAC8830_WriteChannelA(DAC8830_VoltageMvToCode(
        voltageMv, DAC8830_ZeroCode[0]));
    DAC8830_WriteChannelB(DAC8830_VoltageMvToCode(
        voltageMv, DAC8830_ZeroCode[1]));
}
