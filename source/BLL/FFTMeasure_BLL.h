#ifndef FFT_MEASURE_BLL_H
#define FFT_MEASURE_BLL_H

#include <stdbool.h>
#include <stdint.h>

#include "FML/FFTMeasure_FML.h"

typedef struct {
    bool valid;
    uint32_t frequencyMilliHz;
} FFTMeasure_BLL_Result;

void FFTMeasure_BLL_BuildResult(const FFTMeasure_FML_Result *coarse,
    const FFTMeasure_FML_Result *fine, FFTMeasure_BLL_Result *result);
int FFTMeasure_BLL_SendFrequency(const FFTMeasure_BLL_Result *result);
int FFTMeasure_BLL_SendWaveform(FFTMeasure_FML_Waveform waveform);
int FFTMeasure_BLL_SendFailure(const char *reason);

#endif
