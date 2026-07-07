#include "BLL/ADC_BLL.h"

#include "BLL/USART_BLL.h"
#include "FML/ADC_FML.h"
#include "FML/USART_FML.h"

int ADC_BLL_SendRawFrameAsVoltage(const uint16_t *raw, uint32_t len)
{
    if (raw == 0) {
        return -1;
    }

    if (Usart_Send_Computer("raw begin\r\n") != 0) {
        return -1;
    }

    for (uint32_t i = 0U; i < len; i++) {
        if (Usart_Send_Float_Line(ADC_FML_RawToVoltage(raw[i])) != 0) {
            return -1;
        }
    }

    return Usart_Send_Computer("raw end\r\n");
}
