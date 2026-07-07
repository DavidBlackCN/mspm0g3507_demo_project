#ifndef USART_FML_H
#define USART_FML_H

#include <stdint.h>

int Usart_Send_Computer(const char *msg);
int Usart_Send_Bytes(const uint8_t *data, uint32_t len);

#endif
