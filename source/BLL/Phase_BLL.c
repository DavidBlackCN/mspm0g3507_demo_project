#include "BLL/Phase_BLL.h"

#include <math.h>
#include <string.h>

#define PHASE_BLL_PI (3.14159265358979323846f)
#define PHASE_BLL_MIN_FREQUENCY_HZ (1000U)
#define PHASE_BLL_MAX_FREQUENCY_HZ (100000U)
#define PHASE_BLL_MIN_VPP_RAW (62U)
#define PHASE_BLL_MIN_FIT_QUALITY_PPM (940000U)

typedef struct {
    float mean;
    float vpp;
    float cosine;
    float sine;
    float quality;
} phase_bll_fit_t;

static uint32_t phase_bll_raw_to_millivolt(float raw)
{
    if (raw <= 0.0f) {
        return 0U;
    }
    return (uint32_t)((raw * 3300.0f / 4095.0f) + 0.5f);
}

static int32_t phase_bll_wrap_millideg(int32_t phaseMilliDeg)
{
    while (phaseMilliDeg > 180000) {
        phaseMilliDeg -= 360000;
    }
    while (phaseMilliDeg <= -180000) {
        phaseMilliDeg += 360000;
    }
    return phaseMilliDeg;
}

bool Phase_BLL_EstimateFrequency(const uint16_t *channel1, uint32_t length,
    uint32_t sampleRateHz, uint32_t *frequencyMilliHz)
{
    uint16_t minimum = 0xFFFFU;
    uint16_t maximum = 0U;
    uint32_t lowThreshold;
    uint32_t highThreshold;
    bool armed;
    uint64_t crossings[8];
    uint32_t crossingCount = 0U;
    uint64_t periodMilliSamples;

    if (channel1 == 0 || frequencyMilliHz == 0 || length < 4U ||
        sampleRateHz == 0U) {
        return false;
    }

    for (uint32_t index = 0U; index < length; index++) {
        if (channel1[index] < minimum) minimum = channel1[index];
        if (channel1[index] > maximum) maximum = channel1[index];
    }
    if ((uint32_t)maximum - minimum < PHASE_BLL_MIN_VPP_RAW) {
        return false;
    }

    lowThreshold = minimum + ((uint32_t)maximum - minimum) / 4U;
    highThreshold = maximum - ((uint32_t)maximum - minimum) / 4U;
    armed = channel1[0] <= lowThreshold;
    for (uint32_t index = 1U; index < length && crossingCount < 8U; index++) {
        uint32_t previous = channel1[index - 1U];
        uint32_t current = channel1[index];

        if (current <= lowThreshold) {
            armed = true;
        }
        if (armed && current >= highThreshold) {
            uint32_t fraction = 0U;
            if (current > previous) {
                fraction = (uint32_t)((((uint64_t)(highThreshold - previous) *
                    1000U) + (current - previous) / 2U) /
                    (current - previous));
                if (fraction > 1000U) fraction = 1000U;
            }
            crossings[crossingCount++] = (uint64_t)(index - 1U) * 1000U +
                fraction;
            armed = false;
        }
    }
    if (crossingCount < 2U) {
        return false;
    }

    periodMilliSamples = (crossings[crossingCount - 1U] - crossings[0]) /
        (crossingCount - 1U);
    if (periodMilliSamples == 0U) {
        return false;
    }
    *frequencyMilliHz = (uint32_t)(((uint64_t)sampleRateHz * 1000000ULL +
        periodMilliSamples / 2U) / periodMilliSamples);
    return *frequencyMilliHz >= PHASE_BLL_MIN_FREQUENCY_HZ * 1000U &&
        *frequencyMilliHz <= PHASE_BLL_MAX_FREQUENCY_HZ * 1000U;
}

static phase_bll_fit_t phase_bll_fit(const uint16_t *samples, uint32_t length,
    uint32_t sampleRateHz, uint32_t frequencyMilliHz)
{
    phase_bll_fit_t fit = {0};
    float omega = 2.0f * PHASE_BLL_PI * ((float)frequencyMilliHz / 1000.0f) /
        (float)sampleRateHz;
    float stepCos = cosf(omega);
    float stepSin = sinf(omega);
    float oscillatorCos = 1.0f;
    float oscillatorSin = 0.0f;
    float sumCos = 0.0f;
    float sumSin = 0.0f;
    float sumCos2 = 0.0f;
    float sumSin2 = 0.0f;
    float sumCosSin = 0.0f;
    float sumXCos = 0.0f;
    float sumXSin = 0.0f;
    float sumX = 0.0f;
    float sumX2 = 0.0f;
    uint16_t minimum = 0xFFFFU;
    uint16_t maximum = 0U;

    for (uint32_t index = 0U; index < length; index++) {
        float value = (float)samples[index];
        float oldCos;

        if (samples[index] < minimum) minimum = samples[index];
        if (samples[index] > maximum) maximum = samples[index];
        sumX += value;
        sumX2 += value * value;
        sumCos += oscillatorCos;
        sumSin += oscillatorSin;
        sumCos2 += oscillatorCos * oscillatorCos;
        sumSin2 += oscillatorSin * oscillatorSin;
        sumCosSin += oscillatorCos * oscillatorSin;
        sumXCos += value * oscillatorCos;
        sumXSin += value * oscillatorSin;
        oldCos = oscillatorCos;
        oscillatorCos = oldCos * stepCos - oscillatorSin * stepSin;
        oscillatorSin = oscillatorSin * stepCos + oldCos * stepSin;
    }

    fit.mean = sumX / (float)length;
    fit.vpp = (float)((uint32_t)maximum - minimum);
    sumCos2 -= sumCos * sumCos / (float)length;
    sumSin2 -= sumSin * sumSin / (float)length;
    sumCosSin -= sumCos * sumSin / (float)length;
    sumXCos -= sumX * sumCos / (float)length;
    sumXSin -= sumX * sumSin / (float)length;
    {
        float determinant = sumCos2 * sumSin2 - sumCosSin * sumCosSin;
        if (fabsf(determinant) > 1.0e-6f) {
            float totalPower;
            float explainedPower;

            fit.cosine = (sumXCos * sumSin2 - sumXSin * sumCosSin) /
                determinant;
            fit.sine = (sumXSin * sumCos2 - sumXCos * sumCosSin) /
                determinant;
            totalPower = sumX2 - sumX * sumX / (float)length;
            explainedPower = fit.cosine * sumXCos + fit.sine * sumXSin;
            fit.quality = (totalPower > 1.0f) ? explainedPower / totalPower : 0.0f;
        }
    }
    return fit;
}

bool Phase_BLL_Analyze(const uint16_t *channel1, const uint16_t *channel2,
    uint32_t length, uint32_t sampleRateHz, uint32_t frequencyMilliHz,
    Phase_BLL_Result *result)
{
    phase_bll_fit_t fit1;
    phase_bll_fit_t fit2;
    float phase1;
    float phase2;

    if (channel1 == 0 || channel2 == 0 || result == 0 || length < 4U ||
        sampleRateHz == 0U || frequencyMilliHz == 0U) {
        return false;
    }

    memset(result, 0, sizeof(*result));
    fit1 = phase_bll_fit(channel1, length, sampleRateHz, frequencyMilliHz);
    fit2 = phase_bll_fit(channel2, length, sampleRateHz, frequencyMilliHz);
    result->frequencyMilliHz = frequencyMilliHz;
    result->channel1MilliVpp = phase_bll_raw_to_millivolt(fit1.vpp);
    result->channel2MilliVpp = phase_bll_raw_to_millivolt(fit2.vpp);
    result->channel1MilliVdc = phase_bll_raw_to_millivolt(fit1.mean);
    result->channel2MilliVdc = phase_bll_raw_to_millivolt(fit2.mean);
    result->channel1FitQualityPpm = (fit1.quality <= 0.0f) ? 0U :
        (uint32_t)(fit1.quality * 1000000.0f + 0.5f);
    result->channel2FitQualityPpm = (fit2.quality <= 0.0f) ? 0U :
        (uint32_t)(fit2.quality * 1000000.0f + 0.5f);
    phase1 = atan2f(-fit1.sine, fit1.cosine) * 180000.0f / PHASE_BLL_PI;
    phase2 = atan2f(-fit2.sine, fit2.cosine) * 180000.0f / PHASE_BLL_PI;
    result->phaseMilliDeg = phase_bll_wrap_millideg((int32_t)(phase2 - phase1));
    result->valid = frequencyMilliHz >= PHASE_BLL_MIN_FREQUENCY_HZ * 1000U &&
        frequencyMilliHz <= PHASE_BLL_MAX_FREQUENCY_HZ * 1000U &&
        result->channel1MilliVpp >= 50U && result->channel2MilliVpp >= 50U &&
        result->channel1FitQualityPpm >= PHASE_BLL_MIN_FIT_QUALITY_PPM &&
        result->channel2FitQualityPpm >= PHASE_BLL_MIN_FIT_QUALITY_PPM;
    return result->valid;
}
