#ifndef FFT_MEASURE_FML_H
#define FFT_MEASURE_FML_H

#include <stdbool.h>
#include <stdint.h>

#define FFT_MEASURE_FML_LENGTH (4096U)

typedef enum {
    FFT_MEASURE_WAVEFORM_UNKNOWN = 0,
    FFT_MEASURE_WAVEFORM_SINE,
    FFT_MEASURE_WAVEFORM_TRIANGLE
} FFTMeasure_FML_Waveform;

typedef struct {
    bool valid;
    uint32_t sampleRateHz;
    uint32_t peakBinMilli;
    uint32_t frequencyMilliHz;
    uint16_t peakMagnitude;
} FFTMeasure_FML_Result;

void FFTMeasure_FML_Init(void);
bool FFTMeasure_FML_AnalyzeFrame(const uint16_t *raw, uint32_t length,
    uint32_t sampleRateHz, uint32_t minFrequencyHz, uint32_t maxFrequencyHz,
    FFTMeasure_FML_Result *result);
FFTMeasure_FML_Waveform FFTMeasure_FML_ClassifyWaveform(
    uint32_t fundamentalMilliHz);

#endif
