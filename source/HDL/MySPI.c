#include "HDL/MySPI.h"

static void ad9833_spi_delay(void)
{
    delay_cycles(2U);
}

static void ad9833_fsync_high(void)
{
    DL_GPIO_setPins(AD9833_FSYNC_PORT, AD9833_FSYNC_PIN);
}

static void ad9833_fsync_low(void)
{
    DL_GPIO_clearPins(AD9833_FSYNC_PORT, AD9833_FSYNC_PIN);
}

static void ad9833_sda_high(void)
{
    DL_GPIO_setPins(AD9833_SDA_PORT, AD9833_SDA_PIN);
}

static void ad9833_sda_low(void)
{
    DL_GPIO_clearPins(AD9833_SDA_PORT, AD9833_SDA_PIN);
}

static void ad9833_sck_high(void)
{
    DL_GPIO_setPins(AD9833_SCK_PORT, AD9833_SCK_PIN);
}

static void ad9833_sck_low(void)
{
    DL_GPIO_clearPins(AD9833_SCK_PORT, AD9833_SCK_PIN);
}

void AD9833_SPI_GPIO_Init(void)
{
    DL_GPIO_initDigitalOutput(AD9833_FSYNC_IOMUX);
    DL_GPIO_initDigitalOutput(AD9833_SDA_IOMUX);
    DL_GPIO_initDigitalOutput(AD9833_SCK_IOMUX);

    ad9833_fsync_high();
    ad9833_sda_high();
    ad9833_sck_high();

    DL_GPIO_enableOutput(AD9833_FSYNC_PORT, AD9833_FSYNC_PIN);
    DL_GPIO_enableOutput(AD9833_SDA_PORT, AD9833_SDA_PIN);
    DL_GPIO_enableOutput(AD9833_SCK_PORT, AD9833_SCK_PIN);
}

uint8_t AD9833_SPI_Write(const uint8_t *data, uint8_t bytesNumber)
{
    uint8_t i;
    uint8_t j;

    if (data == 0 || bytesNumber == 0U) {
        return 0U;
    }

    ad9833_sck_high();
    ad9833_fsync_low();
    ad9833_spi_delay();

    for (i = 0U; i < bytesNumber; i++) {
        uint8_t writeData = data[i + 1U];

        for (j = 0U; j < 8U; j++) {
            if ((writeData & 0x80U) != 0U) {
                ad9833_sda_high();
            } else {
                ad9833_sda_low();
            }

            ad9833_spi_delay();
            ad9833_sck_low();
            ad9833_spi_delay();
            writeData <<= 1U;
            ad9833_sck_high();
            ad9833_spi_delay();
        }
    }

    ad9833_sda_high();
    ad9833_fsync_high();

    return i;
}

uint8_t AD9833_SPI_Read(uint8_t *data, uint8_t bytesNumber)
{
    (void) data;
    return bytesNumber;
}
