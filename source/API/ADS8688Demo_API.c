#include "API/ADS8688Demo_API.h"

#include "BLL/ADS8688_BLL.h"
#include "FML/USART_FML.h"
#include "HDL/ADS8688.h"
#include "ti_msp_dl_config.h"
#include <stdio.h>

#define ADS8688_DEMO_CHANNEL_COUNT        (4U)
#define ADS8688_DEMO_POWER_DOWN_MASK      (0xF0U)
#define ADS8688_DEMO_RANGE                ADS8688_RANGE_BIPOLAR_10V24
#define ADS8688_DEMO_OUTPUT_DECIMATION    (64U)
#define ADS8688_DEMO_LINE_CAPACITY        (96U)

static uint16_t gAds8688Samples[ADS8688_DEMO_CHANNEL_COUNT];
static uint32_t gAds8688FrameIndex;
static uint32_t gAds8688OutputErrorCount;

static uint32_t ads8688_demo_abs_microvolts(int32_t microvolts)
{
    return microvolts < 0 ? (uint32_t)(-microvolts) : (uint32_t)microvolts;
}

static void ads8688_demo_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void ads8688_demo_send_firewater(void)
{
    char line[ADS8688_DEMO_LINE_CAPACITY];
    int32_t microvolts[ADS8688_DEMO_CHANNEL_COUNT];
    char values[ADS8688_DEMO_CHANNEL_COUNT][16];
    int count;

    for (uint8_t channel = 0U; channel < ADS8688_DEMO_CHANNEL_COUNT; channel++) {
        uint32_t absoluteMicrovolts;

        microvolts[channel] = ADS8688_BLL_CodeToMicrovolts(
            gAds8688Samples[channel], ADS8688_DEMO_RANGE);
        absoluteMicrovolts = ads8688_demo_abs_microvolts(microvolts[channel]);
        (void)snprintf(values[channel], sizeof(values[channel]), "%s%lu.%06lu",
            microvolts[channel] < 0 ? "-" : "",
            (unsigned long)(absoluteMicrovolts / 1000000U),
            (unsigned long)(absoluteMicrovolts % 1000000U));
    }

    count = snprintf(line, sizeof(line),
        "samples:%s,%s,%s,%s\r\n", values[0], values[1], values[2], values[3]);

    if (count <= 0 || count >= (int)sizeof(line) ||
        Usart_Send_ComputerAsync(line) != 0) {
        gAds8688OutputErrorCount++;
    }
}

void ADS8688Demo_Init(void)
{
    gAds8688FrameIndex = 0U;
    gAds8688OutputErrorCount = 0U;
    Usart_Init();

    ADS8688_GPIO_Init();
    ads8688_demo_delay_ms(1U);
    ADS8688_WriteCommandReg(ADS8688_CMD_RST);
    ads8688_demo_delay_ms(1U);
    ADS8688_EnableAutoChannels(0x00U);
    ADS8688_SetChannelPowerDown(ADS8688_DEMO_POWER_DOWN_MASK);
    for (uint8_t channel = 0U; channel < ADS8688_DEMO_CHANNEL_COUNT; channel++) {
        ADS8688_SetChannelRange(channel, ADS8688_DEMO_RANGE);
    }

    (void)Usart_Send_ComputerAsync("ok\r\n");
}

void ADS8688Demo_Process(void)
{
    if (ADS8688_ReadManualChannels(gAds8688Samples,
                                   ADS8688_DEMO_CHANNEL_COUNT) !=
        ADS8688_DEMO_CHANNEL_COUNT) {
        return;
    }

    gAds8688FrameIndex++;
    if ((gAds8688FrameIndex % ADS8688_DEMO_OUTPUT_DECIMATION) == 0U) {
        ads8688_demo_send_firewater();
    }
}

uint16_t ADS8688Demo_GetSample(uint8_t channel)
{
    return channel < ADS8688_DEMO_CHANNEL_COUNT ? gAds8688Samples[channel] : 0U;
}

uint32_t ADS8688Demo_GetOutputErrorCount(void)
{
    return gAds8688OutputErrorCount;
}
