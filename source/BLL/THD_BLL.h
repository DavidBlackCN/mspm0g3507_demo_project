#ifndef THD_BLL_H
#define THD_BLL_H

#include <stdbool.h>
#include <stdint.h>

#include "FML/FFT_FML.h"

#define THD_BLL_WAVEFORM_LENGTH (64U)

enum {
    THD_BLL_FLAG_NONE = 0U,
    THD_BLL_FLAG_FREQUENCY_RANGE = (1U << 0),
    THD_BLL_FLAG_INPUT_TOO_SMALL = (1U << 1),
    THD_BLL_FLAG_INPUT_CLIPPED = (1U << 2),
    THD_BLL_FLAG_FUNDAMENTAL_MISSING = (1U << 3),
    THD_BLL_FLAG_ACQUISITION_FAILED = (1U << 4),
    THD_BLL_FLAG_ABORTED = (1U << 5)
};

typedef struct {
    bool valid;
    uint32_t flags;
    uint32_t fundamental_milli_hz;
    uint32_t sample_rate_hz;
    uint32_t thd_milli_percent;
    uint32_t harmonic_ratio_ppm[FFT_FML_HARMONIC_COUNT];
    uint16_t adc_min;
    uint16_t adc_max;
    uint16_t adc_mean;
    uint16_t waveform[THD_BLL_WAVEFORM_LENGTH];
} THD_BLL_Result;

bool THD_BLL_BuildResult(const FFT_FML_Result *fft, const uint16_t *raw,
    uint32_t rawLength, THD_BLL_Result *result);
void THD_BLL_SetFailure(THD_BLL_Result *result, uint32_t flags);
int THD_BLL_SendResult(uint32_t id, const THD_BLL_Result *result,
    uint32_t elapsedMs);
int THD_BLL_SendHarmonics(uint32_t id, const THD_BLL_Result *result);
int THD_BLL_SendWave(uint32_t id, const THD_BLL_Result *result);

#endif
