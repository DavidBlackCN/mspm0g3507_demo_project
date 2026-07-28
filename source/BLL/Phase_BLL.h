#ifndef PHASE_BLL_H
#define PHASE_BLL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool valid;
    uint32_t frequencyMilliHz;
    int32_t phaseMilliDeg;
    uint32_t channel1MilliVpp;
    uint32_t channel2MilliVpp;
    uint32_t channel1MilliVdc;
    uint32_t channel2MilliVdc;
    uint32_t channel1FitQualityPpm;
    uint32_t channel2FitQualityPpm;
} Phase_BLL_Result;

bool Phase_BLL_EstimateFrequency(const uint16_t *channel1, uint32_t length,
    uint32_t sampleRateHz, uint32_t *frequencyMilliHz);
bool Phase_BLL_Analyze(const uint16_t *channel1, const uint16_t *channel2,
    uint32_t length, uint32_t sampleRateHz, uint32_t frequencyMilliHz,
    Phase_BLL_Result *result);

#endif
