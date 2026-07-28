#include "FML/FFTMeasure_FML.h"

#include "arm_const_structs.h"
#include "arm_math.h"
#include <math.h>
#include <string.h>

#ifndef PI
#define PI (3.14159265358979323846f)
#endif

#define FFT_MEASURE_FML_SPECTRUM_LENGTH (FFT_MEASURE_FML_LENGTH / 2U)
#define FFT_MEASURE_FML_HANN_EVEN_COUNT ((FFT_MEASURE_FML_LENGTH / 4U) + 1U)
#define FFT_MEASURE_FML_HARMONIC_HALF_WIDTH (2U)
#define FFT_MEASURE_FML_TRIANGLE_3RD_MIN_RATIO_PPM (5000U)

static q15_t gFftComplexBuffer[FFT_MEASURE_FML_LENGTH * 2U]
    __attribute__((aligned(4)));
static q15_t gHannEvenSamples[FFT_MEASURE_FML_HANN_EVEN_COUNT]
    __attribute__((aligned(4)));
static bool gWindowReady;
static uint32_t gLastSampleRateHz;

static q15_t fft_measure_saturate_q15(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return (q15_t) value;
}

static void fft_measure_generate_hann(void)
{
    for (uint32_t index = 0U; index < FFT_MEASURE_FML_HANN_EVEN_COUNT; index++) {
        float phase = (4.0f * PI * (float) index) /
            (float) (FFT_MEASURE_FML_LENGTH - 1U);
        float value = 0.5f * (1.0f - cosf(phase));

        gHannEvenSamples[index] = fft_measure_saturate_q15(
            (int32_t) (value * 32767.0f + 0.5f));
    }
    gWindowReady = true;
}

static q15_t fft_measure_hann_value(uint32_t index)
{
    uint32_t folded = (index < (FFT_MEASURE_FML_LENGTH / 2U)) ? index :
        (FFT_MEASURE_FML_LENGTH - 1U - index);
    uint32_t base = folded >> 1U;

    if ((folded & 1U) == 0U) {
        return gHannEvenSamples[base];
    }
    return (q15_t) (((int32_t) gHannEvenSamples[base] +
        (int32_t) gHannEvenSamples[base + 1U]) / 2);
}

static uint32_t fft_measure_calculate_mean(const uint16_t *raw)
{
    uint64_t sum = 0U;

    for (uint32_t index = 0U; index < FFT_MEASURE_FML_LENGTH; index++) {
        sum += raw[index];
    }
    return (uint32_t) ((sum + (FFT_MEASURE_FML_LENGTH / 2U)) /
        FFT_MEASURE_FML_LENGTH);
}

static uint64_t fft_measure_bin_power(uint32_t bin)
{
    int32_t real = gFftComplexBuffer[2U * bin];
    int32_t imaginary = gFftComplexBuffer[(2U * bin) + 1U];

    return (uint64_t) ((int64_t) real * real) +
        (uint64_t) ((int64_t) imaginary * imaginary);
}

static uint16_t fft_measure_peak_magnitude(uint32_t bin)
{
    int32_t real = gFftComplexBuffer[2U * bin];
    int32_t imaginary = gFftComplexBuffer[(2U * bin) + 1U];
    uint32_t magnitude;

    if (real < 0) {
        real = -real;
    }
    if (imaginary < 0) {
        imaginary = -imaginary;
    }
    magnitude = (uint32_t) real + (uint32_t) imaginary;
    return (magnitude > 65535U) ? 65535U : (uint16_t) magnitude;
}

static uint32_t fft_measure_interpolate_peak(uint32_t bin)
{
    int64_t left;
    int64_t center;
    int64_t right;
    int64_t denominator;
    int64_t delta;

    if (bin == 0U || bin + 1U >= FFT_MEASURE_FML_SPECTRUM_LENGTH) {
        return bin * 1000U;
    }

    left = (int64_t) fft_measure_bin_power(bin - 1U);
    center = (int64_t) fft_measure_bin_power(bin);
    right = (int64_t) fft_measure_bin_power(bin + 1U);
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

static uint64_t fft_measure_integrate_power(uint32_t centerBin)
{
    uint32_t startBin;
    uint32_t endBin;
    uint64_t sum = 0U;

    if (centerBin >= FFT_MEASURE_FML_SPECTRUM_LENGTH) {
        return 0U;
    }
    startBin = (centerBin > FFT_MEASURE_FML_HARMONIC_HALF_WIDTH) ?
        (centerBin - FFT_MEASURE_FML_HARMONIC_HALF_WIDTH) : 1U;
    endBin = centerBin + FFT_MEASURE_FML_HARMONIC_HALF_WIDTH;
    if (endBin >= FFT_MEASURE_FML_SPECTRUM_LENGTH) {
        endBin = FFT_MEASURE_FML_SPECTRUM_LENGTH - 1U;
    }
    for (uint32_t bin = startBin; bin <= endBin; bin++) {
        sum += fft_measure_bin_power(bin);
    }
    return sum;
}

void FFTMeasure_FML_Init(void)
{
    if (!gWindowReady) {
        fft_measure_generate_hann();
    }
    memset(gFftComplexBuffer, 0, sizeof(gFftComplexBuffer));
    gLastSampleRateHz = 0U;
}

bool FFTMeasure_FML_AnalyzeFrame(const uint16_t *raw, uint32_t length,
    uint32_t sampleRateHz, uint32_t minFrequencyHz, uint32_t maxFrequencyHz,
    FFTMeasure_FML_Result *result)
{
    uint32_t mean;
    uint32_t startBin;
    uint32_t endBin;
    uint32_t peakBin = 0U;
    uint64_t peakPower = 0U;
    uint32_t peakBinMilli;

    if (raw == 0 || result == 0 || length != FFT_MEASURE_FML_LENGTH ||
        sampleRateHz == 0U || minFrequencyHz == 0U ||
        maxFrequencyHz < minFrequencyHz ||
        ((uint64_t) maxFrequencyHz * 2ULL) >= sampleRateHz) {
        return false;
    }
    if (!gWindowReady) {
        fft_measure_generate_hann();
    }

    mean = fft_measure_calculate_mean(raw);
    memset(gFftComplexBuffer, 0, sizeof(gFftComplexBuffer));
    for (uint32_t index = 0U; index < FFT_MEASURE_FML_LENGTH; index++) {
        int32_t centered = ((int32_t) raw[index] - (int32_t) mean) << 3U;
        int32_t windowed = (centered * (int32_t) fft_measure_hann_value(index)) >> 15;

        gFftComplexBuffer[2U * index] = fft_measure_saturate_q15(windowed);
    }

    arm_cfft_q15(&arm_cfft_sR_q15_len4096, gFftComplexBuffer, 0, 1);
    startBin = (uint32_t) ((((uint64_t) minFrequencyHz *
        FFT_MEASURE_FML_LENGTH) + sampleRateHz - 1U) / sampleRateHz);
    endBin = (uint32_t) (((uint64_t) maxFrequencyHz *
        FFT_MEASURE_FML_LENGTH) / sampleRateHz);
    if (startBin == 0U) {
        startBin = 1U;
    }
    if (endBin >= FFT_MEASURE_FML_SPECTRUM_LENGTH) {
        endBin = FFT_MEASURE_FML_SPECTRUM_LENGTH - 1U;
    }
    if (startBin > endBin) {
        return false;
    }

    for (uint32_t bin = startBin; bin <= endBin; bin++) {
        uint64_t power = fft_measure_bin_power(bin);

        if (power > peakPower) {
            peakPower = power;
            peakBin = bin;
        }
    }
    if (peakPower == 0U) {
        return false;
    }

    peakBinMilli = fft_measure_interpolate_peak(peakBin);
    memset(result, 0, sizeof(*result));
    result->valid = true;
    result->sampleRateHz = sampleRateHz;
    result->peakBinMilli = peakBinMilli;
    result->frequencyMilliHz = (uint32_t) (((uint64_t) peakBinMilli *
        sampleRateHz + (FFT_MEASURE_FML_LENGTH / 2U)) / FFT_MEASURE_FML_LENGTH);
    result->peakMagnitude = fft_measure_peak_magnitude(peakBin);
    gLastSampleRateHz = sampleRateHz;
    return true;
}

FFTMeasure_FML_Waveform FFTMeasure_FML_ClassifyWaveform(
    uint32_t fundamentalMilliHz)
{
    uint32_t fundamentalBin;
    uint32_t thirdBin;
    uint64_t fundamentalPower;
    uint64_t thirdPower;

    if (gLastSampleRateHz == 0U || fundamentalMilliHz == 0U ||
        ((uint64_t) fundamentalMilliHz * 6ULL) >=
            (uint64_t) gLastSampleRateHz * 1000ULL) {
        return FFT_MEASURE_WAVEFORM_UNKNOWN;
    }

    fundamentalBin = (uint32_t) ((((uint64_t) fundamentalMilliHz *
        FFT_MEASURE_FML_LENGTH) + ((uint64_t) gLastSampleRateHz * 500ULL)) /
        ((uint64_t) gLastSampleRateHz * 1000ULL));
    thirdBin = fundamentalBin * 3U;
    fundamentalPower = fft_measure_integrate_power(fundamentalBin);
    thirdPower = fft_measure_integrate_power(thirdBin);
    if (fundamentalPower == 0U) {
        return FFT_MEASURE_WAVEFORM_UNKNOWN;
    }

    if (thirdPower * 1000000ULL >= fundamentalPower *
        FFT_MEASURE_FML_TRIANGLE_3RD_MIN_RATIO_PPM) {
        return FFT_MEASURE_WAVEFORM_TRIANGLE;
    }
    return FFT_MEASURE_WAVEFORM_SINE;
}
