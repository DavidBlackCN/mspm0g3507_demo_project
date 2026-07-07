#ifndef DAC8830_SPI_H
#define DAC8830_SPI_H

#include <stdint.h>
#include "ti_msp_dl_config.h"

/*
 * DAC8830 software SPI pins for the MSPM0G3507 bring-up.
 * Change these definitions if your wiring uses different pins.
 *
 * CS1  -> PB9
 * CS2  -> PB10
 * SDI  -> PB11
 * SCLK -> PB12
 */
#define DAC8830_CS1_PORT       GPIOB
#define DAC8830_CS1_PIN        DL_GPIO_PIN_9
#define DAC8830_CS1_IOMUX      IOMUX_PINCM26

#define DAC8830_CS2_PORT       GPIOB
#define DAC8830_CS2_PIN        DL_GPIO_PIN_10
#define DAC8830_CS2_IOMUX      IOMUX_PINCM27

#define DAC8830_SDI_PORT       GPIOB
#define DAC8830_SDI_PIN        DL_GPIO_PIN_11
#define DAC8830_SDI_IOMUX      IOMUX_PINCM28

#define DAC8830_SCLK_PORT      GPIOB
#define DAC8830_SCLK_PIN       DL_GPIO_PIN_12
#define DAC8830_SCLK_IOMUX     IOMUX_PINCM29

void DAC8830_SPI_GPIO_Init(void);
void DAC8830_SPI_WriteChannel1(uint16_t data);
void DAC8830_SPI_WriteChannel2(uint16_t data);
void DAC8830_SPI_WriteBoth(uint16_t data);

#endif
