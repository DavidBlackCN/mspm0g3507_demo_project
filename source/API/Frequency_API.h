#ifndef FREQUENCY_API_H
#define FREQUENCY_API_H

#include <stdbool.h>
#include <stdint.h>

#include "FML/Frequency_FML.h"

typedef struct {
    uint32_t frequencyMilliHz;
    uint32_t sequence;
    Frequency_FML_Mode mode;
    bool valid;
} Frequency_API_Result;

void Frequency_API_Init(void);
void Frequency_API_Process(void);
bool Frequency_API_GetResult(Frequency_API_Result *result);

#endif
