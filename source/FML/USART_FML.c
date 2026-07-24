#include "FML/USART_FML.h"

#include "ti_msp_dl_config.h"

#define USART_SEND_TIMEOUT_LOOPS    (CPUCLK_FREQ / 100U)
#define USART_RX_RING_LENGTH         (256U)
#define USART_RX_LINE_LENGTH         (96U)

static volatile uint8_t gUsartRxRing[USART_RX_RING_LENGTH];
static volatile uint16_t gUsartRxWrite;
static volatile uint16_t gUsartRxRead;
static volatile uint32_t gUsartRxOverflowCount;
static char gUsartLine[USART_RX_LINE_LENGTH];
static uint32_t gUsartLineLength;
static bool gUsartLineOverflow;

static void Usart_PushRxByte(uint8_t data)
{
    uint16_t next = (uint16_t) ((gUsartRxWrite + 1U) % USART_RX_RING_LENGTH);

    if (next == gUsartRxRead) {
        gUsartRxOverflowCount++;
        return;
    }
    gUsartRxRing[gUsartRxWrite] = data;
    gUsartRxWrite = next;
}

void Usart_Init(void)
{
    gUsartRxWrite = 0U;
    gUsartRxRead = 0U;
    gUsartRxOverflowCount = 0U;
    gUsartLineLength = 0U;
    gUsartLineOverflow = false;

    NVIC_ClearPendingIRQ(UART_0_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_0_INST_INT_IRQN);
}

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

int Usart_ReadLine(char *line, uint32_t lineSize)
{
    while (gUsartRxRead != gUsartRxWrite) {
        uint8_t data = gUsartRxRing[gUsartRxRead];
        gUsartRxRead = (uint16_t) ((gUsartRxRead + 1U) % USART_RX_RING_LENGTH);

        if (data == '\r') {
            continue;
        }
        if (data == '\n') {
            int status = gUsartLineOverflow ? -1 : 1;

            if (line == 0 || lineSize == 0U ||
                gUsartLineLength + 1U > lineSize) {
                status = -1;
            } else if (status > 0) {
                for (uint32_t i = 0U; i < gUsartLineLength; i++) {
                    line[i] = gUsartLine[i];
                }
                line[gUsartLineLength] = '\0';
            }
            gUsartLineLength = 0U;
            gUsartLineOverflow = false;
            return status;
        }

        if (data < 0x20U || data > 0x7EU ||
            gUsartLineLength + 1U >= USART_RX_LINE_LENGTH) {
            gUsartLineOverflow = true;
        } else if (!gUsartLineOverflow) {
            gUsartLine[gUsartLineLength++] = (char) data;
        }
    }
    return 0;
}

uint32_t Usart_GetRxOverflowCount(void)
{
    return gUsartRxOverflowCount;
}

void UART0_IRQHandler(void)
{
    DL_UART_IIDX pending = DL_UART_Main_getPendingInterrupt(UART_0_INST);

    if (pending == DL_UART_MAIN_IIDX_RX) {
        while (!DL_UART_Main_isRXFIFOEmpty(UART_0_INST)) {
            Usart_PushRxByte((uint8_t) DL_UART_Main_receiveData(UART_0_INST));
        }
    }
}
