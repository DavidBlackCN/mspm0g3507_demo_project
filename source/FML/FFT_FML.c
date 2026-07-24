#include "FML/FFT_FML.h"

#include "arm_const_structs.h"
#include "arm_math.h"
#include <math.h>
#include <stdbool.h>
#include <string.h>

#ifndef PI
#define PI (3.14159265358979323846f)
#endif

static q15_t gFftComplexBuffer[FFT_FML_LENGTH * 2U] __attribute__((aligned(4)));
static q15_t gSpectrumBuffer[FFT_FML_SPECTRUM_LENGTH] __attribute__((aligned(4)));
static q15_t gWindowBuffer[FFT_FML_LENGTH] __attribute__((aligned(4)));
static FFT_FML_Result gFftResult;
static bool gWindowReady;
static const uint16_t *gAnalyzedRaw;
static uint32_t gAnalyzedStep;
static uint32_t gAnalyzedLength;

static void FFT_FML_UpdateLegacyPeaks(void);

static q15_t FFT_FML_SaturateQ15(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return (q15_t) value;
}

static void FFT_FML_GenerateHanningWindow(void)
{
    for (uint32_t i = 0U; i < FFT_FML_LENGTH; i++) {
        float phase = (2.0f * PI * (float) i) / (float) (FFT_FML_LENGTH - 1U);
        float window = 0.5f * (1.0f - cosf(phase));
        gWindowBuffer[i] = FFT_FML_SaturateQ15((int32_t) (window * 32767.0f + 0.5f));
    }
    gWindowReady = true;
}

static uint64_t FFT_FML_BinPower(uint32_t bin)
{
    int32_t real;
    int32_t imag;

    if (bin >= FFT_FML_SPECTRUM_LENGTH) {
        return 0U;
    }

    real = (int32_t) gFftComplexBuffer[2U * bin];
    imag = (int32_t) gFftComplexBuffer[(2U * bin) + 1U];
    return ((uint64_t) ((int64_t) real * real)) +
        ((uint64_t) ((int64_t) imag * imag));
}

static uint32_t FFT_FML_CalculateMean(const uint16_t *raw, uint32_t count,
    uint32_t step)
{
    uint64_t sum = 0U;

    for (uint32_t i = 0U; i < count; i++) {
        sum += raw[i * step];
    }
    return (uint32_t) ((sum + (count / 2U)) / count);
}

static const FFT_FML_Result *FFT_FML_AnalyzeStridedFrame(const uint16_t *raw,
    uint32_t len, uint32_t step, uint32_t sample_rate_hz)
{
    uint32_t usable;
    uint32_t mean;

    if (raw == 0 || step == 0U || sample_rate_hz == 0U || len < step) {
        return 0;
    }
    if (!gWindowReady) {
        FFT_FML_GenerateHanningWindow();
    }

    usable = len / step;
    if (usable > FFT_FML_LENGTH) {
        usable = FFT_FML_LENGTH;
    }
    if (usable == 0U) {
        return 0;
    }

    mean = FFT_FML_CalculateMean(raw, usable, step);
    memset(gFftComplexBuffer, 0, sizeof(gFftComplexBuffer));
    memset(gSpectrumBuffer, 0, sizeof(gSpectrumBuffer));
    memset(&gFftResult, 0, sizeof(gFftResult));

    for (uint32_t i = 0U; i < usable; i++) {
        int32_t centered = ((int32_t) raw[i * step] - (int32_t) mean) << 4;
        int32_t windowed = (centered * (int32_t) gWindowBuffer[i]) >> 15;
        gFftComplexBuffer[2U * i] = FFT_FML_SaturateQ15(windowed);
    }

    arm_cfft_q15(&arm_cfft_sR_q15_len2048, gFftComplexBuffer, 0, 1);
    arm_cmplx_mag_q15(gFftComplexBuffer, gSpectrumBuffer,
        FFT_FML_SPECTRUM_LENGTH);

    gFftResult.fft_length = FFT_FML_LENGTH;
    gFftResult.spectrum_length = FFT_FML_SPECTRUM_LENGTH;
    gFftResult.sample_rate_hz = sample_rate_hz;
    gFftResult.mean_raw = mean;
    gFftResult.spectrum = (const uint16_t *) gSpectrumBuffer;
    gAnalyzedRaw = raw;
    gAnalyzedStep = step;
    gAnalyzedLength = usable;
    FFT_FML_UpdateLegacyPeaks();
    return &gFftResult;
}

static uint32_t FFT_FML_InterpolatePeakMilliBin(uint32_t bin)
{
    int64_t left;
    int64_t center;
    int64_t right;
    int64_t denominator;
    int64_t delta;

    if (bin == 0U || bin + 1U >= FFT_FML_SPECTRUM_LENGTH) {
        return bin * 1000U;
    }

    left = (int64_t) FFT_FML_BinPower(bin - 1U);
    center = (int64_t) FFT_FML_BinPower(bin);
    right = (int64_t) FFT_FML_BinPower(bin + 1U);
    denominator = left - (2LL * center) + right;
    if (denominator == 0LL) {
        return bin * 1000U;
    }

    delta = (500LL * (left - right)) / denominator;
    if (delta > 500LL) {
        delta = 500LL;
    } else if (delta < -500LL) {
        delta = -500LL;
    }
    return (uint32_t) ((int64_t) (bin * 1000U) + delta);
}

static uint64_t FFT_FML_IntegratePower(uint32_t center_bin)
{
    uint64_t sum = 0U;
    uint32_t start;
    uint32_t end;

    if (center_bin >= FFT_FML_SPECTRUM_LENGTH) {
        return 0U;
    }
    start = (center_bin > FFT_FML_HARMONIC_HALF_WIDTH) ?
        (center_bin - FFT_FML_HARMONIC_HALF_WIDTH) : 0U;
    end = center_bin + FFT_FML_HARMONIC_HALF_WIDTH;
    if (end >= FFT_FML_SPECTRUM_LENGTH) {
        end = FFT_FML_SPECTRUM_LENGTH - 1U;
    }
    for (uint32_t bin = start; bin <= end; bin++) {
        sum += FFT_FML_BinPower(bin);
    }
    return sum;
}

static void FFT_FML_UpdateLegacyPeaks(void)
{
    uint32_t peak = 1U;
    uint32_t second = 0U;
    uint64_t peak_power = 0U;
    uint64_t second_power = 0U;

    for (uint32_t bin = 1U; bin < FFT_FML_SPECTRUM_LENGTH; bin++) {
        uint64_t power = FFT_FML_BinPower(bin);

        if (power > peak_power) {
            peak_power = power;
            peak = bin;
        }
    }
    for (uint32_t bin = 1U; bin < FFT_FML_SPECTRUM_LENGTH; bin++) {
        uint32_t distance = (bin > peak) ? (bin - peak) : (peak - bin);
        uint64_t power = FFT_FML_BinPower(bin);

        if (distance > 3U && power > second_power) {
            second_power = power;
            second = bin;
        }
    }

    gFftResult.peak_index = peak;
    gFftResult.second_peak_index = second;
    gFftResult.peak_value = (uint16_t) gSpectrumBuffer[peak];
    gFftResult.second_peak_value = (uint16_t) gSpectrumBuffer[second];
    gFftResult.vpp_value = (gFftResult.peak_value > 16383U) ? 32767U :
        (uint16_t) (gFftResult.peak_value * 2U);
    gFftResult.peak_bin = (float) peak;
    gFftResult.second_peak_bin = (float) second;
    gFftResult.peak_phase_rad = atan2f(
        (float) gFftComplexBuffer[(2U * peak) + 1U],
        (float) gFftComplexBuffer[2U * peak]);
}

void FFT_FML_Init(void)
{
    if (!gWindowReady) {
        FFT_FML_GenerateHanningWindow();
    }
    memset(gFftComplexBuffer, 0, sizeof(gFftComplexBuffer));
    memset(gSpectrumBuffer, 0, sizeof(gSpectrumBuffer));
    memset(&gFftResult, 0, sizeof(gFftResult));
    gFftResult.fft_length = FFT_FML_LENGTH;
    gFftResult.spectrum_length = FFT_FML_SPECTRUM_LENGTH;
    gFftResult.spectrum = (const uint16_t *) gSpectrumBuffer;
}

const FFT_FML_Result *FFT_FML_AnalyzeRawFrame(const uint16_t *raw,
    uint32_t len, uint32_t sample_rate_hz)
{
    return FFT_FML_AnalyzeStridedFrame(raw, len, 1U, sample_rate_hz);
}

const FFT_FML_Result *FFT_FML_AnalyzeDecimatedRawFrame(const uint16_t *raw,
    uint32_t len, uint32_t decimation, uint32_t input_sample_rate_hz)
{
    if (decimation == 0U || input_sample_rate_hz < decimation) {
        return 0;
    }
    return FFT_FML_AnalyzeStridedFrame(raw, len, decimation,
        input_sample_rate_hz / decimation);
}

bool FFT_FML_CalculateHarmonics(uint32_t min_frequency_hz,
    uint32_t max_frequency_hz)
{
    uint64_t crossings[32];
    uint32_t crossingCount = 0U;
    uint64_t periodMilliSamples;
    uint32_t mean;
    uint32_t span;
    uint32_t lowThreshold;
    uint32_t highThreshold;
    bool armed;
    uint16_t minimum = 0xFFFFU;
    uint16_t maximum = 0U;

    if (gFftResult.sample_rate_hz == 0U || gAnalyzedRaw == 0 ||
        gAnalyzedLength < 4U || min_frequency_hz == 0U ||
        max_frequency_hz < min_frequency_hz) {
        return false;
    }

    /*
     * Locate one rising crossing per period with a 25 % / 75 % Schmitt
     * window.  Counting both centre crossings is vulnerable to noise and
     * waveform steps near mid-scale: it can double the coarse frequency and
     * select an unstable fine-capture rate.  The coarse 1 kHz frame contains
     * only two periods, so this time-domain estimate is preferable to an FFT
     * peak search there.  Harmonic amplitudes below use a synchronous DFT at
     * this measured frequency.
     */
    for (uint32_t i = 0U; i < gAnalyzedLength; i++) {
        uint16_t value = gAnalyzedRaw[i * gAnalyzedStep];
        if (value < minimum) {
            minimum = value;
        }
        if (value > maximum) {
            maximum = value;
        }
    }
    span = (uint32_t) maximum - minimum;
    if (span < 4U) {
        return false;
    }
    lowThreshold = (uint32_t) minimum + (span / 4U);
    highThreshold = (uint32_t) maximum - (span / 4U);
    mean = ((uint32_t) minimum + maximum) / 2U;
    armed = gAnalyzedRaw[0] <= lowThreshold;

    for (uint32_t i = 1U; i < gAnalyzedLength && crossingCount < 32U; i++) {
        uint32_t previous = gAnalyzedRaw[(i - 1U) * gAnalyzedStep];
        uint32_t current = gAnalyzedRaw[i * gAnalyzedStep];

        if (current <= lowThreshold) {
            armed = true;
        }
        if (armed && current >= highThreshold) {
            uint32_t fraction = 0U;

            if (current > previous) {
                fraction = (uint32_t) ((((uint64_t) (highThreshold - previous) *
                    1000ULL) + ((current - previous) / 2U)) /
                    (current - previous));
                if (fraction > 1000U) {
                    fraction = 1000U;
                }
            }
            crossings[crossingCount++] = (uint64_t) (i - 1U) * 1000ULL +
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
    gFftResult.fundamental_milli_hz = (uint32_t) (((uint64_t)
        gFftResult.sample_rate_hz * 1000000ULL + periodMilliSamples / 2ULL) /
        periodMilliSamples);
    if (gFftResult.fundamental_milli_hz < min_frequency_hz * 1000U ||
        gFftResult.fundamental_milli_hz > max_frequency_hz * 1000U) {
        return false;
    }
    gFftResult.fundamental_bin_milli = (uint32_t) (((uint64_t)
        gFftResult.fundamental_milli_hz * FFT_FML_LENGTH * 1000ULL +
        gFftResult.sample_rate_hz / 2U) / gFftResult.sample_rate_hz);
    gFftResult.peak_index = (gFftResult.fundamental_bin_milli + 500U) / 1000U;
    gFftResult.peak_bin = (float) gFftResult.fundamental_bin_milli / 1000.0f;

    for (uint32_t harmonic = 1U; harmonic <= FFT_FML_HARMONIC_COUNT; harmonic++) {
        float angle = (2.0f * PI * (float) harmonic *
            ((float) gFftResult.fundamental_milli_hz / 1000.0f)) /
            (float) gFftResult.sample_rate_hz;
        int32_t cosineStep = (int32_t) (cosf(angle) * 1073741824.0f);
        int32_t sineStep = (int32_t) (sinf(angle) * 1073741824.0f);
        int32_t cosine = 1073741824;
        int32_t sine = 0;
        int64_t real = 0;
        int64_t imag = 0;

        for (uint32_t i = 0U; i < gAnalyzedLength; i++) {
            int32_t sample = (int32_t) gAnalyzedRaw[i * gAnalyzedStep] -
                (int32_t) mean;
            int32_t nextCosine;

            real += ((int64_t) sample * cosine) >> 20;
            imag -= ((int64_t) sample * sine) >> 20;
            nextCosine = (int32_t) ((((int64_t) cosine * cosineStep) -
                ((int64_t) sine * sineStep)) >> 30);
            sine = (int32_t) ((((int64_t) sine * cosineStep) +
                ((int64_t) cosine * sineStep)) >> 30);
            cosine = nextCosine;
        }
        gFftResult.harmonic_power[harmonic - 1U] =
            (uint64_t) (real * real) + (uint64_t) (imag * imag);
    }
    return gFftResult.harmonic_power[0] != 0U;
}

uint32_t FFT_FML_BinFreqMilliHz(uint32_t bin, uint32_t sample_rate_hz)
{
    uint64_t milli_hz = (uint64_t) bin * sample_rate_hz * 1000ULL;

    milli_hz /= FFT_FML_LENGTH;
    if (milli_hz > 0xFFFFFFFFULL) {
        return 0xFFFFFFFFU;
    }
    return (uint32_t) milli_hz;
}
