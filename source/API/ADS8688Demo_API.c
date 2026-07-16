#include "API/ADS8688Demo_API.h"

#include "FML/USART_FML.h"
#include "HDL/ADS8688.h"
#include "ti_msp_dl_config.h"
#include <stdio.h>

#define ADS8688_DEMO_SAMPLE_DELAY_MS    (100U)
#define ADS8688_DEMO_RANGE              ADS8688_RANGE_BIPOLAR_0_625_VREF

static uint16_t gAds8688Samples[ADS8688_CHANNEL_COUNT];

static void ads8688_demo_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void ads8688_demo_print_samples(void)
{
    char msg[96];
    int count = snprintf(msg, sizeof(msg),
        "ads8688 raw %04X %04X %04X %04X %04X %04X %04X %04X\r\n",
        (unsigned int) gAds8688Samples[0],
        (unsigned int) gAds8688Samples[1],
        (unsigned int) gAds8688Samples[2],
        (unsigned int) gAds8688Samples[3],
        (unsigned int) gAds8688Samples[4],
        (unsigned int) gAds8688Samples[5],
        (unsigned int) gAds8688Samples[6],
        (unsigned int) gAds8688Samples[7]);

    if (count > 0 && count < (int) sizeof(msg)) {
        (void) Usart_Send_Computer(msg);
    }
}

void ADS8688Demo_Init(void)
{
    uint8_t initValue;

    (void) Usart_Send_Computer("ads8688 demo boot\r\n");

    initValue = ADS8688_Init();
    ADS8688_SetChannelPowerDown(0x00U);
    ADS8688_EnableAutoChannels(0xFFU);
    ADS8688_SetAllChannelRanges(ADS8688_DEMO_RANGE);
    ADS8688_EnterAutoRstMode();

    (void) Usart_Send_Computer("ads8688 auto scan ch0-ch7 range 0.625*Vref\r\n");

    if (initValue != 0xFFU) {
        (void) Usart_Send_Computer("ads8688 warn auto-seq readback != 0xFF\r\n");
    }
}

void ADS8688Demo_Process(void)
{
    (void) ADS8688_ReadAutoRstData(gAds8688Samples, ADS8688_CHANNEL_COUNT);
    ads8688_demo_print_samples();
    ads8688_demo_delay_ms(ADS8688_DEMO_SAMPLE_DELAY_MS);
}

const uint16_t *ADS8688Demo_GetSamples(void)
{
    return gAds8688Samples;
}
