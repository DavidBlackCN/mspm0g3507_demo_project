#include "BLL/FFTMeasure_BLL.h"

#include "FML/USART_FML.h"
#include <stdio.h>
#include <string.h>

#define FFT_MEASURE_BLL_RESOLUTION_MILLI_HZ (100000U)

void FFTMeasure_BLL_BuildResult(const FFTMeasure_FML_Result *coarse,
    const FFTMeasure_FML_Result *fine, FFTMeasure_BLL_Result *result)
{
    if (result == 0) {
        return;
    }

    memset(result, 0, sizeof(*result));
    if (coarse == 0 || fine == 0 || !coarse->valid || !fine->valid) {
        return;
    }

    result->valid = true;
    result->frequencyMilliHz = ((fine->frequencyMilliHz +
        (FFT_MEASURE_BLL_RESOLUTION_MILLI_HZ / 2U)) /
        FFT_MEASURE_BLL_RESOLUTION_MILLI_HZ) *
        FFT_MEASURE_BLL_RESOLUTION_MILLI_HZ;
}

int FFTMeasure_BLL_SendFrequency(const FFTMeasure_BLL_Result *result)
{
    char message[48];
    int count;

    if (result == 0 || !result->valid) {
        return -1;
    }

    count = snprintf(message, sizeof(message),
        "frequency=%lu Hz\r\n",
        (unsigned long) (result->frequencyMilliHz / 1000U));
    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_ComputerAsync(message);
}

int FFTMeasure_BLL_SendWaveform(FFTMeasure_FML_Waveform waveform)
{
    const char *name;

    if (waveform == FFT_MEASURE_WAVEFORM_SINE) {
        name = "sine";
    } else if (waveform == FFT_MEASURE_WAVEFORM_TRIANGLE) {
        name = "triangle";
    } else {
        name = "unknown";
    }
    char message[32];
    int count = snprintf(message, sizeof(message), "waveform=%s\r\n", name);

    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_ComputerAsync(message);
}

int FFTMeasure_BLL_SendFailure(const char *reason)
{
    char message[96];
    int count;

    if (reason == 0) {
        reason = "unknown";
    }
    count = snprintf(message, sizeof(message),
        "FFT_MEASURE valid=0 reason=%s\r\n", reason);
    if (count <= 0 || count >= (int) sizeof(message)) {
        return -1;
    }
    return Usart_Send_ComputerAsync(message);
}
