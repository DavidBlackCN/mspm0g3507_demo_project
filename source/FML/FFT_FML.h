#ifndef FFT_FML_H
#define FFT_FML_H

#include <stdbool.h>
#include <stdint.h>

#define FFT_FML_LENGTH          (2048U)
#define FFT_FML_SPECTRUM_LENGTH (FFT_FML_LENGTH / 2U)
#define FFT_FML_HARMONIC_COUNT  (5U)
#define FFT_FML_HARMONIC_HALF_WIDTH (2U)

typedef struct {
    uint32_t fft_length;
    uint32_t spectrum_length;
    uint32_t sample_rate_hz;
    uint32_t mean_raw;
    uint32_t peak_index;
    uint32_t second_peak_index;
    float peak_bin;
    float second_peak_bin;
    uint16_t peak_value;
    uint16_t second_peak_value;
    uint16_t vpp_value;
    float peak_phase_rad;
    const uint16_t *spectrum;
    uint32_t fundamental_bin_milli;
    uint32_t fundamental_milli_hz;
    uint64_t harmonic_power[FFT_FML_HARMONIC_COUNT];
} FFT_FML_Result;

void FFT_FML_Init(void);
const FFT_FML_Result *FFT_FML_AnalyzeRawFrame(const uint16_t *raw,
    uint32_t len, uint32_t sample_rate_hz);
const FFT_FML_Result *FFT_FML_AnalyzeDecimatedRawFrame(const uint16_t *raw,
    uint32_t len, uint32_t decimation, uint32_t input_sample_rate_hz);
bool FFT_FML_CalculateHarmonics(uint32_t min_frequency_hz,
    uint32_t max_frequency_hz);
uint32_t FFT_FML_BinFreqMilliHz(uint32_t bin, uint32_t sample_rate_hz);

#endif
