#include "HDL/ADS8688.h"

static void ads8688_spi_delay(void)
{
    delay_cycles(CPUCLK_FREQ / 2000000U);
}

static void ads8688_cs_high(void)
{
    DL_GPIO_disableOutput(ADS8688_CS_PORT, ADS8688_CS_PIN);
    delay_cycles(CPUCLK_FREQ / 100000U);
}

static void ads8688_cs_low(void)
{
    DL_GPIO_clearPins(ADS8688_CS_PORT, ADS8688_CS_PIN);
    DL_GPIO_enableOutput(ADS8688_CS_PORT, ADS8688_CS_PIN);
}

static void ads8688_sclk_high(void)
{
    DL_GPIO_setPins(ADS8688_SCLK_PORT, ADS8688_SCLK_PIN);
}

static void ads8688_sclk_low(void)
{
    DL_GPIO_clearPins(ADS8688_SCLK_PORT, ADS8688_SCLK_PIN);
}

static void ads8688_sdi_high(void)
{
    DL_GPIO_setPins(ADS8688_SDI_PORT, ADS8688_SDI_PIN);
}

static void ads8688_sdi_low(void)
{
    DL_GPIO_clearPins(ADS8688_SDI_PORT, ADS8688_SDI_PIN);
}

static void ads8688_daisy_low(void)
{
    DL_GPIO_clearPins(ADS8688_DAISY_PORT, ADS8688_DAISY_PIN);
}

static void ads8688_rst_pd_high(void)
{
    DL_GPIO_setPins(ADS8688_RST_PD_PORT, ADS8688_RST_PD_PIN);
}

static uint8_t ads8688_sdo_read(void)
{
    return (DL_GPIO_readPins(ADS8688_SDO_PORT, ADS8688_SDO_PIN) != 0U) ? 1U : 0U;
}

static void ads8688_spi_write_byte(uint8_t data)
{
    for (uint8_t i = 0U; i < 8U; i++) {
        if ((data & 0x80U) != 0U) {
            ads8688_sdi_high();
        } else {
            ads8688_sdi_low();
        }

        ads8688_spi_delay();
        ads8688_sclk_high();
        ads8688_spi_delay();
        ads8688_sclk_low();
        ads8688_spi_delay();
        data <<= 1U;
    }
}

static uint8_t ads8688_spi_read_byte(void)
{
    uint8_t data = 0U;

    for (uint8_t i = 0U; i < 8U; i++) {
        data <<= 1U;
        ads8688_sclk_high();
        ads8688_spi_delay();
        if (ads8688_sdo_read() != 0U) {
            data |= 0x01U;
        }
        ads8688_sclk_low();
        ads8688_spi_delay();
    }

    return data;
}

void ADS8688_GPIO_Init(void)
{
    DL_GPIO_initDigitalOutput(ADS8688_DAISY_IOMUX);
    DL_GPIO_initDigitalInputFeatures(ADS8688_SDO_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
        DL_GPIO_HYSTERESIS_ENABLE, DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalOutput(ADS8688_SDI_IOMUX);
    DL_GPIO_initDigitalOutput(ADS8688_SCLK_IOMUX);
    DL_GPIO_initDigitalInputFeatures(ADS8688_CS_IOMUX,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_RESISTOR_PULL_UP,
        DL_GPIO_HYSTERESIS_ENABLE, DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalOutput(ADS8688_RST_PD_IOMUX);

    DL_GPIO_clearPins(ADS8688_CS_PORT, ADS8688_CS_PIN);
    ads8688_cs_high();
    ads8688_sclk_low();
    ads8688_sdi_low();
    /* Stand-alone mode requires DAISY to be held at DGND. */
    ads8688_daisy_low();
    ads8688_rst_pd_high();

    DL_GPIO_disableOutput(ADS8688_SDO_PORT, ADS8688_SDO_PIN);
    DL_GPIO_enableOutput(ADS8688_DAISY_PORT, ADS8688_DAISY_PIN);
    DL_GPIO_enableOutput(ADS8688_SDI_PORT, ADS8688_SDI_PIN);
    DL_GPIO_enableOutput(ADS8688_SCLK_PORT, ADS8688_SCLK_PIN);
    DL_GPIO_enableOutput(ADS8688_RST_PD_PORT, ADS8688_RST_PD_PIN);
}

uint8_t ADS8688_Init(void)
{
    ADS8688_GPIO_Init();
    ads8688_daisy_low();
    ads8688_rst_pd_high();
    delay_cycles(CPUCLK_FREQ / 1000U);

    ADS8688_WriteCommandReg(ADS8688_CMD_RST);
    ADS8688_EnableAutoChannels(0xFFU);

    return ADS8688_ReadProgramRegister(ADS8688_REG_AUTO_SEQ_EN);
}

void ADS8688_WriteCommandReg(uint16_t command)
{
    ads8688_cs_low();
    ads8688_spi_write_byte((uint8_t) ((command >> 8) & 0xFFU));
    ads8688_spi_write_byte((uint8_t) (command & 0xFFU));
    ads8688_cs_high();
}

void ADS8688_WriteProgramRegister(uint8_t address, uint8_t data)
{
    ads8688_cs_low();
    ads8688_spi_write_byte((uint8_t) ((address << 1U) | 0x01U));
    ads8688_spi_write_byte(data);
    ads8688_cs_high();
}

uint8_t ADS8688_ReadProgramRegister(uint8_t address)
{
    uint8_t data;

    ads8688_cs_low();
    ads8688_spi_write_byte((uint8_t) (address << 1U));
    (void) ads8688_spi_read_byte();
    data = ads8688_spi_read_byte();
    ads8688_cs_high();

    return data;
}

void ADS8688_SetChannelRange(uint8_t channel, ADS8688_Range range)
{
    if (channel >= ADS8688_CHANNEL_COUNT) {
        return;
    }

    ADS8688_WriteProgramRegister((uint8_t) (ADS8688_REG_RANGE_CH0 + channel),
                                 (uint8_t) range);
}

void ADS8688_SetAllChannelRanges(ADS8688_Range range)
{
    for (uint8_t channel = 0U; channel < ADS8688_CHANNEL_COUNT; channel++) {
        ADS8688_SetChannelRange(channel, range);
    }
}

void ADS8688_EnableAutoChannels(uint8_t channelMask)
{
    ADS8688_WriteProgramRegister(ADS8688_REG_AUTO_SEQ_EN, channelMask);
}

void ADS8688_SetChannelPowerDown(uint8_t channelMask)
{
    ADS8688_WriteProgramRegister(ADS8688_REG_CH_PWR_DN, channelMask);
}

void ADS8688_EnterAutoRstMode(void)
{
    ADS8688_WriteCommandReg(ADS8688_CMD_AUTO_RST);
}

void ADS8688_SelectManualChannel(uint8_t channel)
{
    static const uint16_t manualCommands[ADS8688_CHANNEL_COUNT] = {
        ADS8688_CMD_MAN_CH_0,
        ADS8688_CMD_MAN_CH_1,
        ADS8688_CMD_MAN_CH_2,
        ADS8688_CMD_MAN_CH_3,
        ADS8688_CMD_MAN_CH_4,
        ADS8688_CMD_MAN_CH_5,
        ADS8688_CMD_MAN_CH_6,
        ADS8688_CMD_MAN_CH_7
    };

    if (channel >= ADS8688_CHANNEL_COUNT) {
        return;
    }

    ADS8688_WriteCommandReg(manualCommands[channel]);
}

uint16_t ADS8688_ReadManualData(void)
{
    uint8_t high;
    uint8_t low;

    ads8688_cs_low();
    ads8688_spi_write_byte(0x00U);
    ads8688_spi_write_byte(0x00U);
    high = ads8688_spi_read_byte();
    low = ads8688_spi_read_byte();
    ads8688_cs_high();

    return (uint16_t) (((uint16_t) high << 8U) | low);
}

uint8_t ADS8688_ReadAutoRstData(uint16_t *outputData, uint8_t channelCount)
{
    if (outputData == 0) {
        return 0U;
    }

    if (channelCount > ADS8688_CHANNEL_COUNT) {
        channelCount = ADS8688_CHANNEL_COUNT;
    }

    for (uint8_t i = 0U; i < channelCount; i++) {
        outputData[i] = ADS8688_ReadManualData();
    }

    return channelCount;
}

uint16_t ADS8688_ReadManualChannel(uint8_t channel)
{
    ADS8688_SelectManualChannel(channel);
    return ADS8688_ReadManualData();
}

uint8_t ADS8688_ReadManualChannels(uint16_t *outputData, uint8_t channelCount)
{
    if (outputData == 0 || channelCount == 0U) {
        return 0U;
    }
    if (channelCount > ADS8688_CHANNEL_COUNT) {
        channelCount = ADS8688_CHANNEL_COUNT;
    }

    for (uint8_t channel = 0U; channel < channelCount; channel++) {
        outputData[channel] = ADS8688_ReadManualChannel(channel);
    }

    return channelCount;
}
