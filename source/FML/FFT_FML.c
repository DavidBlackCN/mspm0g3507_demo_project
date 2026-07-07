#include "FML/FFT_FML.h"

#include "arm_const_structs.h"
#include "arm_math.h"
#include <math.h>
#include <stdbool.h>
#include <string.h>

#ifndef PI
#define PI (3.14159265358979323846f)
#endif

#define FFT_FML_SECOND_MIN_PERCENT (5U)

static q15_t gFftComplexBuffer[FFT_FML_LENGTH * 2U] __attribute__((aligned(4)));
static q15_t gSpectrumBuffer[FFT_FML_SPECTRUM_LENGTH] __attribute__((aligned(4)));
static q15_t gWindowBuffer[FFT_FML_LENGTH] __attribute__((aligned(4)));
static FFT_FML_Result gFftResult;
static bool gWindowReady;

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

static uint32_t FFT_FML_CalcMeanRaw(const uint16_t *raw, uint32_t len)
{
    uint32_t sum = 0U;

    for (uint32_t i = 0U; i < len; i++) {
        sum += raw[i];
    }

    return (sum + (len / 2U)) / len;
}

static void FFT_FML_GenerateHanningWindow(void)
{
    for (uint32_t i = 0U; i < FFT_FML_LENGTH; i++) {
        float phase = (2.0f * PI * (float) i) / (float) (FFT_FML_LENGTH - 1U);
        float window = 0.5f * (1.0f - cosf(phase));
        int32_t q15 = (int32_t) ((window * 32767.0f) + 0.5f);
        gWindowBuffer[i] = FFT_FML_SaturateQ15(q15);
    }

    gWindowReady = true;
}

static void FFT_FML_FillComplexInput(const uint16_t *raw, uint32_t len,
    uint32_t mean_raw)
{
    uint32_t actual_len = len;

    if (actual_len > FFT_FML_LENGTH) {
        actual_len = FFT_FML_LENGTH;
    }

    memset(gFftComplexBuffer, 0, sizeof(gFftComplexBuffer));

    for (uint32_t i = 0U; i < actual_len; i++) {
        int32_t centered = ((int32_t) raw[i] - (int32_t) mean_raw) << 4;
        int32_t windowed = (centered * (int32_t) gWindowBuffer[i]) >> 15;

        gFftComplexBuffer[2U * i] = FFT_FML_SaturateQ15(windowed);
        gFftComplexBuffer[(2U * i) + 1U] = 0;
    }
}

static uint32_t FFT_FML_FindPeak(uint32_t ignore_start, uint32_t ignore_end)
{
    uint32_t best_index = 0U;
    uint16_t best_value = 0U;

    for (uint32_t i = FFT_FML_DC_INDEX; i < FFT_FML_SPECTRUM_LENGTH; i++) {
        uint16_t value = (uint16_t) gSpectrumBuffer[i];

        if (i >= ignore_start && i <= ignore_end) {
            continue;
        }

        if (value > best_value) {
            best_value = value;
            best_index = i;
        }
    }

    return best_index;
}

static uint32_t FFT_FML_GuardStart(uint32_t index)
{
    if (index <= FFT_FML_SECOND_GUARD) {
        return 0U;
    }
    return index - FFT_FML_SECOND_GUARD;
}

static uint32_t FFT_FML_GuardEnd(uint32_t index)
{
    uint32_t end = index + FFT_FML_SECOND_GUARD;

    if (end >= FFT_FML_SPECTRUM_LENGTH) {
        return FFT_FML_SPECTRUM_LENGTH - 1U;
    }

    return end;
}

static float FFT_FML_InterpolatePeakBin(uint32_t index)
{
    float y0;
    float y1;
    float y2;
    float denom;
    float delta;

    if (index <= FFT_FML_DC_INDEX ||
        index + 1U >= FFT_FML_SPECTRUM_LENGTH) {
        return (float) index;
    }

    y0 = (float) (uint16_t) gSpectrumBuffer[index - 1U];
    y1 = (float) (uint16_t) gSpectrumBuffer[index];
    y2 = (float) (uint16_t) gSpectrumBuffer[index + 1U];
    denom = y0 - (2.0f * y1) + y2;

    if (denom > -1.0e-12f && denom < 1.0e-12f) {
        return (float) index;
    }

    delta = 0.5f * (y0 - y2) / denom;
    if (delta > 0.5f) {
        delta = 0.5f;
    } else if (delta < -0.5f) {
        delta = -0.5f;
    }

    return (float) index + delta;
}

static void FFT_FML_UpdateResult(uint32_t sample_rate_hz, uint32_t mean_raw)
{
    uint32_t peak = FFT_FML_FindPeak(0U, 0U);
    uint32_t guard_start = FFT_FML_GuardStart(peak);
    uint32_t guard_end = FFT_FML_GuardEnd(peak);
    uint32_t second = FFT_FML_FindPeak(guard_start, guard_end);
    uint32_t peak_value = (uint32_t) (uint16_t) gSpectrumBuffer[peak];
    uint32_t second_value = (uint32_t) (uint16_t) gSpectrumBuffer[second];
    uint32_t vpp = ((uint32_t) (uint16_t) gSpectrumBuffer[peak]) * 2U;

    if ((second_value * 100U) < (peak_value * FFT_FML_SECOND_MIN_PERCENT)) {
        second = 0U;
        second_value = 0U;
    }

    if (vpp > 32767U) {
        vpp = 32767U;
    }

    gFftResult.fft_length = FFT_FML_LENGTH;
    gFftResult.spectrum_length = FFT_FML_SPECTRUM_LENGTH;
    gFftResult.sample_rate_hz = sample_rate_hz;
    gFftResult.mean_raw = mean_raw;
    gFftResult.peak_index = peak;
    gFftResult.second_peak_index = second;
    gFftResult.peak_bin = FFT_FML_InterpolatePeakBin(peak);
    gFftResult.second_peak_bin = FFT_FML_InterpolatePeakBin(second);
    gFftResult.peak_value = (uint16_t) gSpectrumBuffer[peak];
    gFftResult.second_peak_value = (uint16_t) second_value;
    gFftResult.vpp_value = (uint16_t) vpp;
    gFftResult.peak_phase_rad = atan2f(
        (float) gFftComplexBuffer[(2U * peak) + 1U],
        (float) gFftComplexBuffer[2U * peak]);
    gFftResult.spectrum = (const uint16_t *) gSpectrumBuffer;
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
    uint32_t actual_len = len;
    uint32_t mean_raw;

    if (raw == 0 || len == 0U) {
        return 0;
    }

    if (!gWindowReady) {
        FFT_FML_GenerateHanningWindow();
    }

    if (actual_len > FFT_FML_LENGTH) {
        actual_len = FFT_FML_LENGTH;
    }

    mean_raw = FFT_FML_CalcMeanRaw(raw, actual_len);
    FFT_FML_FillComplexInput(raw, actual_len, mean_raw);

    arm_cfft_q15(&arm_cfft_sR_q15_len1024, gFftComplexBuffer, 0, 1);
    arm_cmplx_mag_q15(gFftComplexBuffer, gSpectrumBuffer,
        FFT_FML_SPECTRUM_LENGTH);

    FFT_FML_UpdateResult(sample_rate_hz, mean_raw);

    return &gFftResult;
}

uint32_t FFT_FML_BinFreqMilliHz(uint32_t bin, uint32_t sample_rate_hz)
{
    uint64_t milli_hz = (uint64_t) bin * (uint64_t) sample_rate_hz * 1000ULL;

    milli_hz /= FFT_FML_LENGTH;

    if (milli_hz > 0xFFFFFFFFULL) {
        return 0xFFFFFFFFU;
    }

    return (uint32_t) milli_hz;
}
