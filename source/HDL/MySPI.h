#ifndef MYSPI_H
#define MYSPI_H

#include <stdint.h>
#include "ti_msp_dl_config.h"

/*
 * AD9833 software SPI pins for the current MSPM0G3507 bring-up.
 * Change these three definitions if your wiring uses different pins.
 *
 * FSYNC/CS -> PB6
 * DIN/SDA  -> PB7
 * SCLK/SCK -> PB8
 */
#define AD9833_FSYNC_PORT       GPIOB
#define AD9833_FSYNC_PIN        DL_GPIO_PIN_6
#define AD9833_FSYNC_IOMUX      IOMUX_PINCM23

#define AD9833_SDA_PORT         GPIOB
#define AD9833_SDA_PIN          DL_GPIO_PIN_7
#define AD9833_SDA_IOMUX        IOMUX_PINCM24

#define AD9833_SCK_PORT         GPIOB
#define AD9833_SCK_PIN          DL_GPIO_PIN_8
#define AD9833_SCK_IOMUX        IOMUX_PINCM25

void AD9833_SPI_GPIO_Init(void);
uint8_t AD9833_SPI_Write(const uint8_t *data, uint8_t bytesNumber);
uint8_t AD9833_SPI_Read(uint8_t *data, uint8_t bytesNumber);

#endif
