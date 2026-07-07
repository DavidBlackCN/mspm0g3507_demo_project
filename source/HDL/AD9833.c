#include "HDL/AD9833.h"

#define AD9833_FREQ_RATIO   (268435456.0f / AD9833_FCLK_HZ)

static void ad9833_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

uint8_t AD9833_Init(void)
{
    AD9833_SPI_GPIO_Init();
    AD9833_SetRegisterValue(AD9833_REG_CMD | AD9833_RESET);
    return 1U;
}

void AD9833_Reset(void)
{
    AD9833_SetRegisterValue(AD9833_REG_CMD | AD9833_RESET);
    ad9833_delay_ms(10U);
}

void AD9833_ClearReset(void)
{
    AD9833_SetRegisterValue(AD9833_REG_CMD);
}

void AD9833_SetRegisterValue(uint16_t regValue)
{
    uint8_t data[3] = {0x03U, 0x00U, 0x00U};

    data[1] = (uint8_t) ((regValue & 0xFF00U) >> 8);
    data[2] = (uint8_t) (regValue & 0x00FFU);
    (void) AD9833_SPI_Write(data, 2U);
}

void AD9833_SetFrequencyQuick(float fout, uint16_t type)
{
    AD9833_SetFrequency(AD9833_REG_FREQ0, fout, type);
}

void AD9833_SetFrequency(uint16_t reg, float fout, uint16_t type)
{
    uint16_t freqHi = reg;
    uint16_t freqLo = reg;
    uint32_t val = (uint32_t) ((AD9833_FREQ_RATIO * fout) + 0.5f);

    freqHi |= (uint16_t) ((val & 0x0FFFC000UL) >> 14);
    freqLo |= (uint16_t) (val & 0x00003FFFUL);

    AD9833_SetRegisterValue(AD9833_B28 | type);
    AD9833_SetRegisterValue(freqLo);
    AD9833_SetRegisterValue(freqHi);
}

void AD9833_SetPhase(uint16_t reg, uint16_t val)
{
    uint16_t phase = reg;

    phase |= (uint16_t) (val & 0x0FFFU);
    AD9833_SetRegisterValue(phase);
}

void AD9833_Setup(uint16_t freq, uint16_t phase, uint16_t type)
{
    AD9833_SetRegisterValue(freq | phase | type);
}

void AD9833_SetWave(uint16_t type)
{
    AD9833_SetRegisterValue(type);
}
