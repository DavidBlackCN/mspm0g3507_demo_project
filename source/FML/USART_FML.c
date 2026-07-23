#include "FML/USART_FML.h"

#include "ti_msp_dl_config.h"

#define USART_SEND_TIMEOUT_LOOPS    (CPUCLK_FREQ / 100U)

int Usart_Send_Bytes(const uint8_t *data, uint32_t len)
{
    if (data == 0) {
        return -1;
    }

    for (uint32_t i = 0; i < len; i++) {
        uint32_t timeout = USART_SEND_TIMEOUT_LOOPS;

        while (DL_UART_Main_isTXFIFOFull(UART_0_INST)) {
            if (timeout-- == 0U) {
                return -2;
            }
        }
        DL_UART_Main_transmitData(UART_0_INST, data[i]);
    }

    uint32_t timeout = USART_SEND_TIMEOUT_LOOPS;
    while (DL_UART_Main_isBusy(UART_0_INST)) {
        if (timeout-- == 0U) {
            return -3;
        }
    }

    return 0;
}

int Usart_Send_Computer(const char *msg)
{
    uint32_t len = 0;

    if (msg == 0) {
        return -1;
    }

    while (msg[len] != '\0') {
        len++;
    }

    return Usart_Send_Bytes((const uint8_t *) msg, len);
}
