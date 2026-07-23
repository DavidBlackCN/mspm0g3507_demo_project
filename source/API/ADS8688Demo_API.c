#include "API/ADS8688Demo_API.h"

#include "FML/USART_FML.h"
#include "HDL/ADS8688.h"
#include "ti_msp_dl_config.h"
#include <stdio.h>

#define ADS8688_DEMO_SAMPLE_DELAY_MS    (10U)
#define ADS8688_DEMO_CHANNEL            (1U)
#define ADS8688_DEMO_RANGE              ADS8688_RANGE_BIPOLAR_0_625_VREF
#define ADS8688_DEMO_POWER_DOWN_MASK    (0xFDU)

static uint16_t gAds8688Sample;

static void ads8688_demo_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void ads8688_demo_print_sample(void)
{
    char msg[16];
    int count = snprintf(msg, sizeof(msg),
        "%u\r\n", (unsigned int) gAds8688Sample);

    if (count > 0 && count < (int) sizeof(msg)) {
        (void) Usart_Send_Computer(msg);
    }
}

void ADS8688Demo_Init(void)
{
    ADS8688_GPIO_Init();

    ads8688_demo_delay_ms(20U);
    ADS8688_WriteCommandReg(ADS8688_CMD_RST);
    ads8688_demo_delay_ms(1U);

    ADS8688_EnableAutoChannels(0xFFU);
    (void) ADS8688_ReadProgramRegister(ADS8688_REG_AUTO_SEQ_EN);

    ADS8688_EnableAutoChannels(0x00U);
    ADS8688_SetChannelPowerDown(ADS8688_DEMO_POWER_DOWN_MASK);
    ADS8688_SetChannelRange(ADS8688_DEMO_CHANNEL, ADS8688_DEMO_RANGE);
    (void) ADS8688_ReadProgramRegister(ADS8688_REG_AUTO_SEQ_EN);
    (void) ADS8688_ReadProgramRegister(ADS8688_REG_CH_PWR_DN);
    (void) ADS8688_ReadProgramRegister(
        (uint8_t) (ADS8688_REG_RANGE_CH0 + ADS8688_DEMO_CHANNEL));
    ADS8688_SelectManualChannel(ADS8688_DEMO_CHANNEL);
}

void ADS8688Demo_Process(void)
{
    gAds8688Sample = ADS8688_ReadManualChannel(ADS8688_DEMO_CHANNEL);
    ads8688_demo_print_sample();
    ads8688_demo_delay_ms(ADS8688_DEMO_SAMPLE_DELAY_MS);
}

uint16_t ADS8688Demo_GetSample(void)
{
    return gAds8688Sample;
}
