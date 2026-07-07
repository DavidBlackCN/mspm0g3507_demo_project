#include "BLL/FFT_BLL.h"

#include "FML/FFT_FML.h"
#include "FML/USART_FML.h"
#include <stdio.h>

#define Q15_DECIMAL_SCALE (100000U)

static uint32_t FFT_BLL_Q15Scaled(uint16_t value)
{
    return (((uint32_t) value * Q15_DECIMAL_SCALE) + 16384U) / 32768U;
}

static uint32_t FFT_BLL_NormalizedScaled(uint16_t value, uint16_t peak)
{
    if (peak == 0U) {
        return 0U;
    }

    return (((uint32_t) value * Q15_DECIMAL_SCALE) + ((uint32_t) peak / 2U)) /
        (uint32_t) peak;
}

static int FFT_BLL_SendScaledLine(uint32_t scaled)
{
    char msg[16];
    int count;

    if (scaled >= Q15_DECIMAL_SCALE) {
        count = snprintf(msg, sizeof(msg), "1.00000\r\n");
    } else {
        count = snprintf(msg, sizeof(msg), "0.%05lu\r\n",
            (unsigned long) scaled);
    }

    if (count <= 0 || count >= (int) sizeof(msg)) {
        return -1;
    }

    return Usart_Send_Computer(msg);
}

static void FFT_BLL_SplitBin(float bin, uint32_t *integer,
    uint32_t *fraction)
{
    uint32_t milli_bin;

    if (bin < 0.0f) {
        bin = 0.0f;
    }

    milli_bin = (uint32_t) ((bin * 1000.0f) + 0.5f);
    *integer = milli_bin / 1000U;
    *fraction = milli_bin % 1000U;
}

static void FFT_BLL_SplitFreqFromBin(float bin, uint32_t sample_rate_hz,
    uint32_t fft_length, uint32_t *integer, uint32_t *fraction)
{
    float freq_hz;
    uint32_t centi_hz;

    if (fft_length == 0U) {
        *integer = 0U;
        *fraction = 0U;
        return;
    }

    freq_hz = (bin * (float) sample_rate_hz) / (float) fft_length;
    if (freq_hz < 0.0f) {
        freq_hz = 0.0f;
    }

    centi_hz = (uint32_t) ((freq_hz * 100.0f) + 0.5f);

    *integer = centi_hz / 100U;
    *fraction = centi_hz % 100U;
}

static void FFT_BLL_SplitQ15(uint16_t value, uint32_t *integer,
    uint32_t *fraction)
{
    uint32_t scaled = FFT_BLL_Q15Scaled(value);

    if (scaled >= Q15_DECIMAL_SCALE) {
        *integer = 1U;
        *fraction = 0U;
    } else {
        *integer = 0U;
        *fraction = scaled;
    }
}

static void FFT_BLL_SplitSignedFloat(float value, const char **sign,
    uint32_t *integer, uint32_t *fraction)
{
    int32_t scaled;

    if (value < 0.0f) {
        *sign = "-";
        value = -value;
    } else {
        *sign = "";
    }

    scaled = (int32_t) ((value * (float) Q15_DECIMAL_SCALE) + 0.5f);
    *integer = (uint32_t) scaled / Q15_DECIMAL_SCALE;
    *fraction = (uint32_t) scaled % Q15_DECIMAL_SCALE;
}

static int FFT_BLL_SendSpectrumData(const FFT_FML_Result *result)
{
    if (Usart_Send_Computer("spectrum begin\r\n") != 0) {
        return -1;
    }

    for (uint32_t i = 0U; i < result->spectrum_length; i++) {
        uint32_t scaled = FFT_BLL_NormalizedScaled(result->spectrum[i],
            result->peak_value);
        if (FFT_BLL_SendScaledLine(scaled) != 0) {
            return -1;
        }
    }

    return Usart_Send_Computer("spectrum end\r\n");
}

static int FFT_BLL_SendSummary(const FFT_FML_Result *result)
{
    char msg[160];
    uint32_t freq_int;
    uint32_t freq_frac;
    uint32_t amp_int;
    uint32_t amp_frac;
    uint32_t vpp_int;
    uint32_t vpp_frac;
    uint32_t phase_int;
    uint32_t phase_frac;
    uint32_t bin_int;
    uint32_t bin_frac;
    const char *phase_sign;
    int count;

    FFT_BLL_SplitFreqFromBin(result->peak_bin, result->sample_rate_hz,
        result->fft_length, &freq_int, &freq_frac);
    FFT_BLL_SplitBin(result->peak_bin, &bin_int, &bin_frac);
    FFT_BLL_SplitQ15(result->peak_value, &amp_int, &amp_frac);
    FFT_BLL_SplitQ15(result->vpp_value, &vpp_int, &vpp_frac);
    FFT_BLL_SplitSignedFloat(result->peak_phase_rad, &phase_sign,
        &phase_int, &phase_frac);

    count = snprintf(msg, sizeof(msg),
        "FFT peak=%lu bin=%lu.%03lu freq=%lu.%02luHz amp=%lu.%05lu vpp=%lu.%05lu phase=%s%lu.%05lurad\r\n",
        (unsigned long) result->peak_index,
        (unsigned long) bin_int,
        (unsigned long) bin_frac,
        (unsigned long) freq_int,
        (unsigned long) freq_frac,
        (unsigned long) amp_int,
        (unsigned long) amp_frac,
        (unsigned long) vpp_int,
        (unsigned long) vpp_frac,
        phase_sign,
        (unsigned long) phase_int,
        (unsigned long) phase_frac);

    if (count <= 0 || count >= (int) sizeof(msg)) {
        return -1;
    }
    if (Usart_Send_Computer(msg) != 0) {
        return -1;
    }

    FFT_BLL_SplitFreqFromBin(result->second_peak_bin, result->sample_rate_hz,
        result->fft_length, &freq_int, &freq_frac);
    FFT_BLL_SplitBin(result->second_peak_bin, &bin_int, &bin_frac);
    FFT_BLL_SplitQ15(result->second_peak_value, &amp_int, &amp_frac);

    count = snprintf(msg, sizeof(msg),
        "FFT second=%lu bin=%lu.%03lu freq=%lu.%02luHz amp=%lu.%05lu\r\n",
        (unsigned long) result->second_peak_index,
        (unsigned long) bin_int,
        (unsigned long) bin_frac,
        (unsigned long) freq_int,
        (unsigned long) freq_frac,
        (unsigned long) amp_int,
        (unsigned long) amp_frac);

    if (count <= 0 || count >= (int) sizeof(msg)) {
        return -1;
    }

    return Usart_Send_Computer(msg);
}

int FFT_BLL_AnalyzeAndSendRawFrame(const uint16_t *raw, uint32_t len,
    uint32_t sample_rate_hz)
{
    const FFT_FML_Result *result;

    result = FFT_FML_AnalyzeRawFrame(raw, len, sample_rate_hz);

    if (result == 0) {
        return -1;
    }

    if (FFT_BLL_SendSpectrumData(result) != 0) {
        return -1;
    }

    return FFT_BLL_SendSummary(result);
}
