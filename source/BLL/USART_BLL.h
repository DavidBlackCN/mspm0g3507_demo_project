#ifndef USART_BLL_H
#define USART_BLL_H

#include <stdint.h>

int Usart_Send_Float_Line(float value);
int Usart_Send_ADC_Data(float *data, uint32_t len);

#endif
