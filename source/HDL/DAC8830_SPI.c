#include "HDL/DAC8830_SPI.h"

static void dac8830_spi_delay(void)
{
    delay_cycles(2U);
}

static void dac8830_cs1_high(void)
{
    DL_GPIO_setPins(DAC8830_CS1_PORT, DAC8830_CS1_PIN);
}

static void dac8830_cs1_low(void)
{
    DL_GPIO_clearPins(DAC8830_CS1_PORT, DAC8830_CS1_PIN);
}

static void dac8830_cs2_high(void)
{
    DL_GPIO_setPins(DAC8830_CS2_PORT, DAC8830_CS2_PIN);
}

static void dac8830_cs2_low(void)
{
    DL_GPIO_clearPins(DAC8830_CS2_PORT, DAC8830_CS2_PIN);
}

static void dac8830_sdi_high(void)
{
    DL_GPIO_setPins(DAC8830_SDI_PORT, DAC8830_SDI_PIN);
}

static void dac8830_sdi_low(void)
{
    DL_GPIO_clearPins(DAC8830_SDI_PORT, DAC8830_SDI_PIN);
}

static void dac8830_sclk_high(void)
{
    DL_GPIO_setPins(DAC8830_SCLK_PORT, DAC8830_SCLK_PIN);
}

static void dac8830_sclk_low(void)
{
    DL_GPIO_clearPins(DAC8830_SCLK_PORT, DAC8830_SCLK_PIN);
}

static void dac8830_spi_write16(uint16_t data)
{
    for (uint8_t i = 0U; i < 16U; i++) {
        if ((data & 0x8000U) != 0U) {
            dac8830_sdi_high();
        } else {
            dac8830_sdi_low();
        }

        dac8830_spi_delay();
        dac8830_sclk_high();
        dac8830_spi_delay();
        dac8830_sclk_low();
        dac8830_spi_delay();
        data <<= 1U;
    }
}

void DAC8830_SPI_GPIO_Init(void)
{
    DL_GPIO_initDigitalOutput(DAC8830_CS1_IOMUX);
    DL_GPIO_initDigitalOutput(DAC8830_CS2_IOMUX);
    DL_GPIO_initDigitalOutput(DAC8830_SDI_IOMUX);
    DL_GPIO_initDigitalOutput(DAC8830_SCLK_IOMUX);

    dac8830_cs1_high();
    dac8830_cs2_high();
    dac8830_sdi_low();
    dac8830_sclk_low();

    DL_GPIO_enableOutput(DAC8830_CS1_PORT, DAC8830_CS1_PIN);
    DL_GPIO_enableOutput(DAC8830_CS2_PORT, DAC8830_CS2_PIN);
    DL_GPIO_enableOutput(DAC8830_SDI_PORT, DAC8830_SDI_PIN);
    DL_GPIO_enableOutput(DAC8830_SCLK_PORT, DAC8830_SCLK_PIN);
}

void DAC8830_SPI_WriteChannel1(uint16_t data)
{
    dac8830_sclk_low();
    dac8830_cs1_low();
    dac8830_spi_delay();
    dac8830_spi_write16(data);
    dac8830_spi_delay();
    dac8830_cs1_high();
}

void DAC8830_SPI_WriteChannel2(uint16_t data)
{
    dac8830_sclk_low();
    dac8830_cs2_low();
    dac8830_spi_delay();
    dac8830_spi_write16(data);
    dac8830_spi_delay();
    dac8830_cs2_high();
}

void DAC8830_SPI_WriteBoth(uint16_t data)
{
    dac8830_sclk_low();
    dac8830_cs1_low();
    dac8830_cs2_low();
    dac8830_spi_delay();
    dac8830_spi_write16(data);
    dac8830_spi_delay();
    dac8830_cs1_high();
    dac8830_cs2_high();
}
