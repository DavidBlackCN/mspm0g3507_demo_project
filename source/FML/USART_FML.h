#ifndef USART_FML_H
#define USART_FML_H

#include <stdbool.h>
#include <stdint.h>

void Usart_Init(void);
int Usart_Send_Computer(const char *msg);
int Usart_Send_Bytes(const uint8_t *data, uint32_t len);
int Usart_Send_ComputerAsync(const char *msg);
int Usart_ReadLine(char *line, uint32_t lineSize);
uint32_t Usart_GetRxOverflowCount(void);

#endif
