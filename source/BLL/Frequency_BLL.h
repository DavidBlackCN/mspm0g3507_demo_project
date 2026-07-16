#ifndef FREQUENCY_BLL_H
#define FREQUENCY_BLL_H

#include <stdbool.h>
#include <stdint.h>

#include "FML/Frequency_FML.h"

typedef struct {
    uint32_t frequencyMilliHz;
    uint32_t sequence;
    Frequency_FML_Mode mode;
    bool valid;
} Frequency_BLL_Result;

void Frequency_BLL_Init(void);
void Frequency_BLL_Process(void);
bool Frequency_BLL_GetResult(Frequency_BLL_Result *result);
int Frequency_BLL_SendBootMessage(void);
int Frequency_BLL_SendResult(const Frequency_BLL_Result *result);

#endif
