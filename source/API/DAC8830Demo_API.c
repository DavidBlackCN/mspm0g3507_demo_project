#include "API/DAC8830Demo_API.h"

#include "FML/USART_FML.h"
#include "HDL/DAC8830.h"
#include "ti_msp_dl_config.h"

#define DAC8830_DEMO_TABLE_LEN       (64U)
#define DAC8830_DEMO_SAMPLE_DELAY_MS (1U)
#define DAC8830_DEMO_OUTPUT_MODE     (DAC8830_OUTPUT_BIPOLAR_10V)
#define DAC8830_DEMO_AMPLITUDE_MV    (5000L)

static const int16_t gDac8830SineTable[DAC8830_DEMO_TABLE_LEN] = {
    0, 490, 975, 1451, 1913, 2357, 2778, 3172,
    3536, 3865, 4157, 4410, 4619, 4785, 4904, 4976,
    5000, 4976, 4904, 4785, 4619, 4410, 4157, 3865,
    3536, 3172, 2778, 2357, 1913, 1451, 975, 490,
    0, -490, -975, -1451, -1913, -2357, -2778, -3172,
    -3536, -3865, -4157, -4410, -4619, -4785, -4904, -4976,
    -5000, -4976, -4904, -4785, -4619, -4410, -4157, -3865,
    -3536, -3172, -2778, -2357, -1913, -1451, -975, -490
};

static uint32_t gDac8830SineIndex;

static void dac8830_demo_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

void DAC8830Demo_Init(void)
{
    (void) Usart_Send_Computer("dac8830 demo boot\r\n");
    DAC8830_Init();
    DAC8830_SetOutputMode(DAC8830_DEMO_OUTPUT_MODE);
    DAC8830_SetVoltageMvB(0L);
    gDac8830SineIndex = 0U;
    (void) Usart_Send_Computer("dac8830 OUTA sine +/-5000mV, OUTB 0mV\r\n");
}

void DAC8830Demo_Process(void)
{
    int32_t voltageMv =
        ((int32_t) gDac8830SineTable[gDac8830SineIndex] *
         DAC8830_DEMO_AMPLITUDE_MV) / 5000L;

    DAC8830_SetVoltageMvA(voltageMv);

    gDac8830SineIndex++;
    if (gDac8830SineIndex >= DAC8830_DEMO_TABLE_LEN) {
        gDac8830SineIndex = 0U;
    }

    dac8830_demo_delay_ms(DAC8830_DEMO_SAMPLE_DELAY_MS);
}
