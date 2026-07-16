#ifndef FREQUENCY_FML_H
#define FREQUENCY_FML_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    FREQUENCY_FML_MODE_CAPTURE = 0,
    FREQUENCY_FML_MODE_GATED_COUNT
} Frequency_FML_Mode;

typedef struct {
    uint32_t frequencyMilliHz;
    uint32_t sequence;
    Frequency_FML_Mode mode;
    bool valid;
} Frequency_FML_Sample;

void Frequency_FML_Init(void);
bool Frequency_FML_GetSample(Frequency_FML_Sample *sample);

#endif
