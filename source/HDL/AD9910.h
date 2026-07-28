#ifndef AD9910_H
#define AD9910_H

#include <stdint.h>

#include "HDL/AD9910_Constants.h"
#include "ti_msp_dl_config.h"

/*
 * Default AD9910 software serial and control pins. They are not owned by
 * SysConfig because this driver uses GPIO bit banging. Verify the actual
 * module wiring and logic-level compatibility before calling AD9910_Init().
 *
 * PB13 -> CSB          PB14 -> SCLK       PA13 -> SDIO
 * PA14 -> IO_UPDATE    PA16 -> MASTER_RESET
 * PB17 -> PROFILE0     PB18 -> PROFILE1   PB19 -> PROFILE2
 */
#define AD9910_CSB_PORT                 GPIOB
#define AD9910_CSB_PIN                  DL_GPIO_PIN_13
#define AD9910_CSB_IOMUX                IOMUX_PINCM30

#define AD9910_SCLK_PORT                GPIOB
#define AD9910_SCLK_PIN                 DL_GPIO_PIN_14
#define AD9910_SCLK_IOMUX               IOMUX_PINCM31

#define AD9910_SDIO_PORT                GPIOA
#define AD9910_SDIO_PIN                 DL_GPIO_PIN_13
#define AD9910_SDIO_IOMUX               IOMUX_PINCM35

#define AD9910_IO_UPDATE_PORT           GPIOA
#define AD9910_IO_UPDATE_PIN            DL_GPIO_PIN_14
#define AD9910_IO_UPDATE_IOMUX          IOMUX_PINCM36

#define AD9910_MASTER_RESET_PORT        GPIOA
#define AD9910_MASTER_RESET_PIN         DL_GPIO_PIN_16
#define AD9910_MASTER_RESET_IOMUX       IOMUX_PINCM38

#define AD9910_PROFILE0_PORT            GPIOB
#define AD9910_PROFILE0_PIN             DL_GPIO_PIN_17
#define AD9910_PROFILE0_IOMUX           IOMUX_PINCM43

#define AD9910_PROFILE1_PORT            GPIOB
#define AD9910_PROFILE1_PIN             DL_GPIO_PIN_18
#define AD9910_PROFILE1_IOMUX           IOMUX_PINCM44

#define AD9910_PROFILE2_PORT            GPIOB
#define AD9910_PROFILE2_PIN             DL_GPIO_PIN_19
#define AD9910_PROFILE2_IOMUX           IOMUX_PINCM45

typedef enum {
    AD9910_RAM_WAVE_TRIANGLE = 0,
    AD9910_RAM_WAVE_SQUARE
} AD9910_RamWaveform;

void AD9910_GPIO_Init(void);
void AD9910_Init(void);
void AD9910_WriteRegister(uint8_t address, const uint8_t *data, uint8_t length);
void AD9910_SingleProfile_Init(void);
void AD9910_ParallelProfile_Init(void);
void AD9910_SingleProfile_Set(uint8_t profile, uint32_t frequency_hz,
                              uint16_t amplitude_code, uint16_t phase_degrees);
void AD9910_RamWave_Init(uint16_t amplitude_code, uint16_t sample_count,
                         uint16_t address_step_rate,
                         AD9910_RamWaveform waveform);
void AD9910_TriangleWave_Init(uint16_t amplitude_code);
void AD9910_DrgTriangle_Init(uint16_t amplitude_code, uint16_t ramp_rate,
                             uint8_t dac_fsc_code);
void AD9910_SetProfile(uint8_t profile);

/* Compatibility spellings retained for source migrated from the H750 project. */
void AD9910_Singal_Profile_Init(void);
void AD9910_Parallel_Profile_Init(void);
void AD9910_Singal_Profile_Set(uint8_t profile, uint32_t frequency_hz,
                               uint16_t amplitude_code, uint16_t phase_degrees);
void Set_Profile(uint8_t profile);

#endif
