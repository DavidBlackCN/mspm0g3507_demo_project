#include "BLL/USART_BLL.h"

#include "FML/USART_FML.h"
#include <stdio.h>

#define VOFA_FLOAT_SCALE (100000.0f)

int Usart_Send_Float_Line(float value)
{
    char msg[24];
    uint32_t integer;
    uint32_t fraction;
    uint32_t scaled;
    int count;

    if (value < 0.0f) {
        value = 0.0f;
    }

    scaled = (uint32_t) ((value * VOFA_FLOAT_SCALE) + 0.5f);
    integer = scaled / 100000U;
    fraction = scaled % 100000U;

    count = snprintf(msg, sizeof(msg), "%lu.%05lu\r\n",
        (unsigned long) integer, (unsigned long) fraction);
    if (count <= 0 || count >= (int) sizeof(msg)) {
        return -1;
    }

    return Usart_Send_Computer(msg);
}

int Usart_Send_ADC_Data(float *data, uint32_t len)
{
    if (data == 0) {
        return -1;
    }

    for (uint32_t i = 0; i < len; i++) {
        if (Usart_Send_Float_Line(data[i]) != 0) {
            return -1;
        }
    }

    return 0;
}
