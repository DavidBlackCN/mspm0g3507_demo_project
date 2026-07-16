#ifndef ADS8688_H
#define ADS8688_H

#include <stdint.h>
#include "ti_msp_dl_config.h"

/*
 * ADS8688 software SPI pins for the MSPM0G3507 bring-up.
 * Change these definitions if your wiring uses different pins.
 *
 * DAISY/SDO-1 -> PB13
 * SDO         -> PB14
 * SDI         -> PB15
 * SCLK        -> PB16
 * nCS         -> PB17
 * RST/PD      -> PB18
 */
#define ADS8688_DAISY_PORT       GPIOB
#define ADS8688_DAISY_PIN        DL_GPIO_PIN_13
#define ADS8688_DAISY_IOMUX      IOMUX_PINCM30

#define ADS8688_SDO_PORT         GPIOB
#define ADS8688_SDO_PIN          DL_GPIO_PIN_14
#define ADS8688_SDO_IOMUX        IOMUX_PINCM31

#define ADS8688_SDI_PORT         GPIOB
#define ADS8688_SDI_PIN          DL_GPIO_PIN_15
#define ADS8688_SDI_IOMUX        IOMUX_PINCM32

#define ADS8688_SCLK_PORT        GPIOB
#define ADS8688_SCLK_PIN         DL_GPIO_PIN_16
#define ADS8688_SCLK_IOMUX       IOMUX_PINCM33

#define ADS8688_CS_PORT          GPIOB
#define ADS8688_CS_PIN           DL_GPIO_PIN_17
#define ADS8688_CS_IOMUX         IOMUX_PINCM43

#define ADS8688_RST_PD_PORT      GPIOB
#define ADS8688_RST_PD_PIN       DL_GPIO_PIN_18
#define ADS8688_RST_PD_IOMUX     IOMUX_PINCM44

#define ADS8688_CHANNEL_COUNT    (8U)

#define ADS8688_CMD_NO_OP        (0x0000U)
#define ADS8688_CMD_STDBY        (0x8200U)
#define ADS8688_CMD_PWR_DN       (0x8300U)
#define ADS8688_CMD_RST          (0x8500U)
#define ADS8688_CMD_AUTO_RST     (0xA000U)
#define ADS8688_CMD_MAN_CH_0     (0xC000U)
#define ADS8688_CMD_MAN_CH_1     (0xC400U)
#define ADS8688_CMD_MAN_CH_2     (0xC800U)
#define ADS8688_CMD_MAN_CH_3     (0xCC00U)
#define ADS8688_CMD_MAN_CH_4     (0xD000U)
#define ADS8688_CMD_MAN_CH_5     (0xD400U)
#define ADS8688_CMD_MAN_CH_6     (0xD800U)
#define ADS8688_CMD_MAN_CH_7     (0xDC00U)
#define ADS8688_CMD_MAN_AUX      (0xE000U)

#define ADS8688_REG_AUTO_SEQ_EN  (0x01U)
#define ADS8688_REG_CH_PWR_DN    (0x02U)
#define ADS8688_REG_RANGE_CH0    (0x05U)

typedef enum {
    ADS8688_RANGE_BIPOLAR_2_5_VREF = 0x00U,
    ADS8688_RANGE_BIPOLAR_1_25_VREF = 0x01U,
    ADS8688_RANGE_BIPOLAR_0_625_VREF = 0x02U,
    ADS8688_RANGE_UNIPOLAR_2_5_VREF = 0x03U,
    ADS8688_RANGE_UNIPOLAR_1_25_VREF = 0x04U
} ADS8688_Range;

void ADS8688_GPIO_Init(void);
uint8_t ADS8688_Init(void);
void ADS8688_WriteCommandReg(uint16_t command);
void ADS8688_WriteProgramRegister(uint8_t address, uint8_t data);
uint8_t ADS8688_ReadProgramRegister(uint8_t address);
void ADS8688_SetChannelRange(uint8_t channel, ADS8688_Range range);
void ADS8688_SetAllChannelRanges(ADS8688_Range range);
void ADS8688_EnableAutoChannels(uint8_t channelMask);
void ADS8688_SetChannelPowerDown(uint8_t channelMask);
void ADS8688_EnterAutoRstMode(void);
void ADS8688_SelectManualChannel(uint8_t channel);
uint16_t ADS8688_ReadManualData(void);
uint8_t ADS8688_ReadAutoRstData(uint16_t *outputData, uint8_t channelCount);
uint16_t ADS8688_ReadManualChannel(uint8_t channel);

#endif
