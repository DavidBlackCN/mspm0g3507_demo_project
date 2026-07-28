#include "API/AD9910_API.h"

#include "HDL/AD9910.h"

#define AD9910_API_MAX_FREQUENCY_HZ       (400000000UL)
#define AD9910_API_RAM_SAMPLE_COUNT_MIN   (50U)
#define AD9910_API_RAM_SAMPLE_COUNT_MAX   (1024U)
#define AD9910_API_RAM_STEP_RATE_MAX      (65535ULL)

typedef enum {
    AD9910_API_MODE_UNCONFIGURED = 0,
    AD9910_API_MODE_SINGLE_PROFILE,
    AD9910_API_MODE_RAM
} AD9910_API_OutputMode;

static uint8_t ad9910_api_initialized;
static AD9910_API_OutputMode ad9910_api_output_mode;

static AD9910_API_Status ad9910_api_get_ram_timing(uint32_t frequency_hz,
                                                    uint16_t *sample_count,
                                                    uint16_t *step_rate)
{
    uint64_t best_error = UINT64_MAX;
    uint16_t best_samples = 0U;
    uint16_t best_rate = 0U;
    uint16_t samples;

    if ((frequency_hz == 0U) || (sample_count == 0) || (step_rate == 0)) {
        return AD9910_API_STATUS_ERROR;
    }

    for (samples = AD9910_API_RAM_SAMPLE_COUNT_MIN;
         samples <= AD9910_API_RAM_SAMPLE_COUNT_MAX; samples++) {
        uint64_t unit = 4ULL * (uint64_t)frequency_hz * samples;
        uint64_t rate = (AD9910_SYSCLK_HZ + (unit / 2ULL)) / unit;
        uint64_t error;

        if ((rate == 0ULL) || (rate > AD9910_API_RAM_STEP_RATE_MAX)) {
            continue;
        }

        error = (unit * rate > AD9910_SYSCLK_HZ) ?
            (unit * rate - AD9910_SYSCLK_HZ) :
            (AD9910_SYSCLK_HZ - unit * rate);
        if ((error < best_error) ||
            ((error == best_error) && (samples > best_samples))) {
            best_error = error;
            best_samples = samples;
            best_rate = (uint16_t)rate;
        }
    }

    if (best_samples == 0U) {
        return AD9910_API_STATUS_ERROR;
    }

    *sample_count = best_samples;
    *step_rate = best_rate;
    return AD9910_API_STATUS_OK;
}

void AD9910_API_Init(void)
{
    if (ad9910_api_initialized != 0U) {
        return;
    }

    AD9910_GPIO_Init();
    AD9910_Init();
    ad9910_api_output_mode = AD9910_API_MODE_UNCONFIGURED;
    ad9910_api_initialized = 1U;
}

AD9910_API_Status AD9910_API_DirectMvppToAmplitudeCode(
    uint32_t amplitude_mvpp, uint16_t *amplitude_code)
{
    uint32_t code;

    if ((amplitude_code == 0) ||
        (amplitude_mvpp > AD9910_OUTPUT_DIRECT_FULL_SCALE_MVPP)) {
        return AD9910_API_STATUS_ERROR;
    }

    code = ((uint32_t)AD9910_AMPLITUDE_CODE_MAX * amplitude_mvpp +
            (AD9910_OUTPUT_DIRECT_FULL_SCALE_MVPP / 2U)) /
           AD9910_OUTPUT_DIRECT_FULL_SCALE_MVPP;
    *amplitude_code = (uint16_t)code;
    return AD9910_API_STATUS_OK;
}

AD9910_API_Status AD9910_API_StartSineByAmplitudeCode(
    uint32_t frequency_hz, uint16_t amplitude_code)
{
    if ((frequency_hz == 0U) ||
        (frequency_hz > AD9910_API_MAX_FREQUENCY_HZ) ||
        (amplitude_code > AD9910_AMPLITUDE_CODE_MAX)) {
        return AD9910_API_STATUS_ERROR;
    }

    AD9910_API_Init();
    if (ad9910_api_output_mode != AD9910_API_MODE_SINGLE_PROFILE) {
        AD9910_SingleProfile_Init();
        ad9910_api_output_mode = AD9910_API_MODE_SINGLE_PROFILE;
    }
    AD9910_SingleProfile_Set(0U, frequency_hz, amplitude_code, 0U);
    AD9910_SetProfile(0U);
    return AD9910_API_STATUS_OK;
}

void AD9910_output_sine(uint32_t frequency_hz, uint32_t amplitude_mvpp)
{
    uint32_t code;

    if ((frequency_hz == 0U) ||
        (frequency_hz > AD9910_API_MAX_FREQUENCY_HZ) ||
        (amplitude_mvpp > AD9910_OUTPUT_FULL_SCALE_MVPP)) {
        return;
    }

    code = ((uint32_t)AD9910_AMPLITUDE_CODE_MAX * amplitude_mvpp +
            (AD9910_OUTPUT_FULL_SCALE_MVPP / 2U)) /
           AD9910_OUTPUT_FULL_SCALE_MVPP;
    (void)AD9910_API_StartSineByAmplitudeCode(frequency_hz, (uint16_t)code);
}

void AD9910_API_OutputSine(uint32_t frequency_hz, uint32_t amplitude_mvpp)
{
    AD9910_output_sine(frequency_hz, amplitude_mvpp);
}

AD9910_API_Status AD9910_API_StartWaveform(AD9910_API_Waveform waveform,
                                            uint32_t frequency_hz,
                                            uint32_t amplitude_mvpp)
{
    uint16_t amplitude_code;
    uint16_t sample_count;
    uint16_t step_rate;

    if ((frequency_hz == 0U) || (waveform > AD9910_API_WAVE_SQUARE)) {
        return AD9910_API_STATUS_ERROR;
    }

    if (waveform == AD9910_API_WAVE_SINE) {
        if (AD9910_API_DirectMvppToAmplitudeCode(amplitude_mvpp,
                                                  &amplitude_code) !=
            AD9910_API_STATUS_OK) {
            return AD9910_API_STATUS_ERROR;
        }
        return AD9910_API_StartSineByAmplitudeCode(frequency_hz,
                                                    amplitude_code);
    }

    if ((AD9910_API_DirectMvppToAmplitudeCode(amplitude_mvpp,
                                               &amplitude_code) !=
         AD9910_API_STATUS_OK) ||
        (ad9910_api_get_ram_timing(frequency_hz, &sample_count, &step_rate) !=
         AD9910_API_STATUS_OK)) {
        return AD9910_API_STATUS_ERROR;
    }

    AD9910_API_Init();
    AD9910_RamWave_Init(amplitude_code, sample_count, step_rate,
                        (waveform == AD9910_API_WAVE_TRIANGLE) ?
                        AD9910_RAM_WAVE_TRIANGLE : AD9910_RAM_WAVE_SQUARE);
    AD9910_SetProfile(0U);
    ad9910_api_output_mode = AD9910_API_MODE_RAM;
    return AD9910_API_STATUS_OK;
}
