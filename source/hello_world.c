#include "API/ADS8688Demo_API.h"
#include "FML/USART_FML.h"
#include "ti_msp_dl_config.h"

void NMI_Handler(void)
{
    const char *message;

    switch (DL_SYSCTL_getPendingNonMaskableInterrupt()) {
        case DL_SYSCTL_NMI_IIDX_BORLVL:
            message = "fault nmi brownout\r\n";
            break;
        case DL_SYSCTL_NMI_IIDX_WWDT0_FAULT:
            message = "fault nmi wwdt0\r\n";
            break;
        case DL_SYSCTL_NMI_IIDX_WWDT1_FAULT:
            message = "fault nmi wwdt1\r\n";
            break;
        case DL_SYSCTL_NMI_IIDX_LFCLK_FAIL:
            message = "fault nmi lfclk\r\n";
            break;
        case DL_SYSCTL_NMI_IIDX_FLASH_DED:
            message = "fault nmi flash ded\r\n";
            break;
        case DL_SYSCTL_NMI_IIDX_SRAM_DED:
            message = "fault nmi sram ded\r\n";
            break;
        default:
            message = "fault nmi unknown\r\n";
            break;
    }

    (void)Usart_Send_Computer(message);
    while (1) {
        __NOP();
    }
}

void HardFault_Handler(void)
{
    (void)Usart_Send_Computer("fault hardfault\r\n");
    while (1) {
        __NOP();
    }
}

int main(void)
{
    SYSCFG_DL_init();
    ADS8688Demo_Init();

    while (1) {
        ADS8688Demo_Process();
    }
}
