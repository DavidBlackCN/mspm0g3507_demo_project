#include "FML/USART_FML.h"

#include "ti_msp_dl_config.h"

int Usart_Send_Bytes(const uint8_t *data, uint32_t len)
{
    if (data == 0) {
        return -1;
    }

    for (uint32_t i = 0; i < len; i++) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, data[i]);
    }

    while (DL_UART_Main_isBusy(UART_0_INST)) {
        __NOP();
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
