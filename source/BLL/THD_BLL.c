#include "BLL/THD_BLL.h"

#include "FML/USART_FML.h"
#include <stdio.h>
#include <string.h>

#define THD_BLL_INPUT_MIN_CODES (8U)
#define THD_BLL_ADC_CLIP_LOW    (2U)
#define THD_BLL_ADC_CLIP_HIGH   (4093U)
#define THD_BLL_MIN_FREQUENCY_MILLI_HZ (900000U)
/* Accept normal generator/clock tolerance around the 100 kHz contest limit.
 * The analysis layer still rejects sources beyond 102 kHz. */
#define THD_BLL_MAX_FREQUENCY_MILLI_HZ (102000000U)

static uint64_t THD_BLL_IntegerSqrt(uint64_t value)
{
    uint64_t root = 0U;
    uint64_t bit = 1ULL << 62U;

    while (bit > value) {
        bit >>= 2U;
    }
    while (bit != 0U) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1U) + bit;
        } else {
            root >>= 1U;
        }
        bit >>= 2U;
    }
    return root;
}

static void THD_BLL_CopyOnePeriod(const uint16_t *raw, uint32_t rawLength,
    uint32_t sampleRateHz, uint32_t frequencyMilliHz, THD_BLL_Result *result)
{
    uint64_t periodMilliSamples;

    if (raw == 0 || rawLength < 2U || frequencyMilliHz == 0U) {
        return;
    }
    periodMilliSamples = ((uint64_t) sampleRateHz * 1000000ULL) /
        frequencyMilliHz;

    for (uint32_t point = 0U; point < THD_BLL_WAVEFORM_LENGTH; point++) {
        uint64_t position = (periodMilliSamples * point) / THD_BLL_WAVEFORM_LENGTH;
        uint32_t index = (uint32_t) (position / 1000ULL);
        uint32_t fraction = (uint32_t) (position % 1000ULL);
        uint32_t next = index + 1U;
        uint32_t value;

        if (next >= rawLength) {
            next = rawLength - 1U;
        }
        value = ((uint32_t) raw[index] * (1000U - fraction)) +
            ((uint32_t) raw[next] * fraction);
        result->waveform[point] = (uint16_t) ((value + 500U) / 1000U);
    }
}

void THD_BLL_SetFailure(THD_BLL_Result *result, uint32_t flags)
{
    if (result == 0) {
        return;
    }
    memset(result, 0, sizeof(*result));
    result->valid = false;
    result->flags = flags;
}

bool THD_BLL_BuildResult(const FFT_FML_Result *fft, const uint16_t *raw,
    uint32_t rawLength, THD_BLL_Result *result)
{
    uint64_t harmonic_sum;
    uint64_t fundamental_root;
    uint64_t harmonic_root;
    uint64_t sum = 0U;
    uint16_t min = 0xFFFFU;
    uint16_t max = 0U;

    if (fft == 0 || raw == 0 || rawLength < 2U || result == 0) {
        return false;
    }

    memset(result, 0, sizeof(*result));
    for (uint32_t i = 0U; i < rawLength; i++) {
        if (raw[i] < min) {
            min = raw[i];
        }
        if (raw[i] > max) {
            max = raw[i];
        }
        sum += raw[i];
    }

    result->adc_min = min;
    result->adc_max = max;
    result->adc_mean = (uint16_t) ((sum + (rawLength / 2U)) / rawLength);
    result->sample_rate_hz = fft->sample_rate_hz;
    result->fundamental_milli_hz = fft->fundamental_milli_hz;

    if (result->fundamental_milli_hz < THD_BLL_MIN_FREQUENCY_MILLI_HZ ||
        result->fundamental_milli_hz > THD_BLL_MAX_FREQUENCY_MILLI_HZ) {
        result->flags |= THD_BLL_FLAG_FREQUENCY_RANGE;
    }
    if ((uint32_t) max - min < THD_BLL_INPUT_MIN_CODES) {
        result->flags |= THD_BLL_FLAG_INPUT_TOO_SMALL;
    }
    if (min <= THD_BLL_ADC_CLIP_LOW || max >= THD_BLL_ADC_CLIP_HIGH) {
        result->flags |= THD_BLL_FLAG_INPUT_CLIPPED;
    }
    if (fft->harmonic_power[0] == 0U) {
        result->flags |= THD_BLL_FLAG_FUNDAMENTAL_MISSING;
    }
    if (result->flags != THD_BLL_FLAG_NONE) {
        return false;
    }

    fundamental_root = THD_BLL_IntegerSqrt(fft->harmonic_power[0]);
    if (fundamental_root == 0U) {
        result->flags |= THD_BLL_FLAG_FUNDAMENTAL_MISSING;
        return false;
    }

    harmonic_sum = 0U;
    for (uint32_t harmonic = 0U; harmonic < FFT_FML_HARMONIC_COUNT; harmonic++) {
        uint64_t root = THD_BLL_IntegerSqrt(fft->harmonic_power[harmonic]);

        result->harmonic_ratio_ppm[harmonic] = (uint32_t)
            ((root * 1000000ULL + (fundamental_root / 2U)) / fundamental_root);
        if (harmonic > 0U) {
            harmonic_sum += fft->harmonic_power[harmonic];
        }
    }

    harmonic_root = THD_BLL_IntegerSqrt(harmonic_sum);
    result->thd_milli_percent = (uint32_t) ((harmonic_root * 100000ULL +
        (fundamental_root / 2U)) / fundamental_root);
    result->harmonic_ratio_ppm[0] = 1000000U;
    result->valid = true;
    THD_BLL_CopyOnePeriod(raw, rawLength, result->sample_rate_hz,
        result->fundamental_milli_hz, result);
    return true;
}

int THD_BLL_SendResult(uint32_t id, const THD_BLL_Result *result,
    uint32_t elapsedMs)
{
    char message[192];
    int count;

    if (result == 0) {
        return -1;
    }
    count = snprintf(message, sizeof(message),
        "RESULT id=%lu valid=%u f_mHz=%lu thd_milli_pct=%lu fs_hz=%lu capture_ms=%lu flags=0x%04lX adc_min=%u adc_max=%u\r\n",
        (unsigned long) id, result->valid ? 1U : 0U,
        (unsigned long) result->fundamental_milli_hz,
        (unsigned long) result->thd_milli_percent,
        (unsigned long) result->sample_rate_hz,
        (unsigned long) elapsedMs, (unsigned long) result->flags,
        result->adc_min, result->adc_max);
    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_Computer(message);
}

int THD_BLL_SendHarmonics(uint32_t id, const THD_BLL_Result *result)
{
    char message[176];
    int count;

    if (result == 0) {
        return -1;
    }
    count = snprintf(message, sizeof(message),
        "HARMONICS id=%lu ratio_ppm=%lu,%lu,%lu,%lu,%lu\r\n",
        (unsigned long) id,
        (unsigned long) result->harmonic_ratio_ppm[0],
        (unsigned long) result->harmonic_ratio_ppm[1],
        (unsigned long) result->harmonic_ratio_ppm[2],
        (unsigned long) result->harmonic_ratio_ppm[3],
        (unsigned long) result->harmonic_ratio_ppm[4]);
    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_Computer(message);
}

int THD_BLL_SendWave(uint32_t id, const THD_BLL_Result *result)
{
    char message[64];
    int count;

    if (result == 0 || !result->valid) {
        return -1;
    }
    count = snprintf(message, sizeof(message), "WAVE BEGIN id=%lu count=%u unit=adc_code\r\n",
        (unsigned long) id, THD_BLL_WAVEFORM_LENGTH);
    if (count <= 0 || count >= (int) sizeof(message) ||
        Usart_Send_Computer(message) != 0) {
        return -1;
    }
    for (uint32_t point = 0U; point < THD_BLL_WAVEFORM_LENGTH; point++) {
        count = snprintf(message, sizeof(message), "%u\r\n", result->waveform[point]);
        if (count <= 0 || count >= (int) sizeof(message) ||
            Usart_Send_Computer(message) != 0) {
            return -1;
        }
    }
    count = snprintf(message, sizeof(message), "WAVE END id=%lu\r\n", (unsigned long) id);
    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_Computer(message);
}
