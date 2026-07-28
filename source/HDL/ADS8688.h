#ifndef ADS8688_H
#define ADS8688_H

#include <stdint.h>
#include "ti_msp_dl_config.h"

/*
 * ADS8688 software SPI pins for the MSPM0G3507 bring-up.
 * Change these definitions if your wiring uses different pins.
 *
 * Tianmengxing headers:
 * DAISY/SDO-1 -> PA0 (drive low for stand-alone mode)
 * SDO         -> PA1
 * SDI         -> PA8
 * SCLK        -> PA9
 * nCS         -> PB15
 * RST/PD      -> PB16
 */
#define ADS8688_DAISY_PORT       GPIOA
#define ADS8688_DAISY_PIN        DL_GPIO_PIN_0
#define ADS8688_DAISY_IOMUX      IOMUX_PINCM1

#define ADS8688_SDO_PORT         GPIOA
#define ADS8688_SDO_PIN          DL_GPIO_PIN_1
#define ADS8688_SDO_IOMUX        IOMUX_PINCM2

#define ADS8688_SDI_PORT         GPIOA
#define ADS8688_SDI_PIN          DL_GPIO_PIN_8
#define ADS8688_SDI_IOMUX        IOMUX_PINCM19

#define ADS8688_SCLK_PORT        GPIOA
#define ADS8688_SCLK_PIN         DL_GPIO_PIN_9
#define ADS8688_SCLK_IOMUX       IOMUX_PINCM20

#define ADS8688_CS_PORT          GPIOB
#define ADS8688_CS_PIN           DL_GPIO_PIN_15
#define ADS8688_CS_IOMUX         IOMUX_PINCM32

#define ADS8688_RST_PD_PORT      GPIOB
#define ADS8688_RST_PD_PIN       DL_GPIO_PIN_16
#define ADS8688_RST_PD_IOMUX     IOMUX_PINCM33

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
    ADS8688_RANGE_BIPOLAR_10V24 = 0x00U,
    ADS8688_RANGE_BIPOLAR_5V12 = 0x01U,
    ADS8688_RANGE_BIPOLAR_2V56 = 0x02U,
    ADS8688_RANGE_UNIPOLAR_10V24 = 0x03U,
    ADS8688_RANGE_UNIPOLAR_5V12 = 0x04U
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
uint8_t ADS8688_ReadManualChannels(uint16_t *outputData, uint8_t channelCount);

#endif
