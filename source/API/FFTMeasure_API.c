#include "API/FFTMeasure_API.h"

#include "BLL/FFTMeasure_BLL.h"
#include "FML/ADC_FML.h"
#include "FML/FFTMeasure_FML.h"
#include "FML/USART_FML.h"

#define FFT_MEASURE_API_MIN_FREQUENCY_HZ (1000U)
#define FFT_MEASURE_API_MAX_FREQUENCY_HZ (100000U)
#define FFT_MEASURE_API_COARSE_SAMPLE_RATE_HZ (1000000U)
#define FFT_MEASURE_API_FINE_SAMPLE_RATE_HZ (400000U)
#define FFT_MEASURE_API_SHAPE_SAMPLE_RATE_HZ (1000000U)
#define FFT_MEASURE_API_FINE_SEARCH_GUARD_HZ (1500U)

typedef enum {
    FFT_MEASURE_API_STATE_START_COARSE = 0,
    FFT_MEASURE_API_STATE_WAIT_COARSE,
    FFT_MEASURE_API_STATE_WAIT_FINE,
    FFT_MEASURE_API_STATE_WAIT_SHAPE,
    FFT_MEASURE_API_STATE_DONE
} FFTMeasure_API_State;

static FFTMeasure_API_State gFftMeasureState;
static FFTMeasure_FML_Result gCoarseResult;
static FFTMeasure_FML_Result gFineResult;
static FFTMeasure_BLL_Result gMeasureResult;

static bool fft_measure_api_start_frame(uint32_t sampleRateHz)
{
    return ADC_FML_StartFrame(sampleRateHz, FFT_MEASURE_FML_LENGTH);
}

static uint32_t fft_measure_api_fine_min_frequency(void)
{
    uint32_t coarseHz = (gCoarseResult.frequencyMilliHz + 500U) / 1000U;

    if (coarseHz <= FFT_MEASURE_API_MIN_FREQUENCY_HZ +
        FFT_MEASURE_API_FINE_SEARCH_GUARD_HZ) {
        return FFT_MEASURE_API_MIN_FREQUENCY_HZ;
    }
    return coarseHz - FFT_MEASURE_API_FINE_SEARCH_GUARD_HZ;
}

static uint32_t fft_measure_api_fine_max_frequency(void)
{
    uint32_t coarseHz = (gCoarseResult.frequencyMilliHz + 500U) / 1000U;

    if (coarseHz >= FFT_MEASURE_API_MAX_FREQUENCY_HZ -
        FFT_MEASURE_API_FINE_SEARCH_GUARD_HZ) {
        return FFT_MEASURE_API_MAX_FREQUENCY_HZ;
    }
    return coarseHz + FFT_MEASURE_API_FINE_SEARCH_GUARD_HZ;
}

void FFTMeasure_API_Init(void)
{
    ADC_FML_Init();
    FFTMeasure_FML_Init();
    Usart_Init();
    gFftMeasureState = FFT_MEASURE_API_STATE_START_COARSE;
}

void FFTMeasure_API_Process(void)
{
    switch (gFftMeasureState) {
        case FFT_MEASURE_API_STATE_START_COARSE:
            if (!fft_measure_api_start_frame(FFT_MEASURE_API_COARSE_SAMPLE_RATE_HZ)) {
                (void) FFTMeasure_BLL_SendFailure("coarse_capture_start");
                gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
            } else {
                gFftMeasureState = FFT_MEASURE_API_STATE_WAIT_COARSE;
            }
            break;

        case FFT_MEASURE_API_STATE_WAIT_COARSE:
            if (ADC_FML_IsFrameReady()) {
                if (!FFTMeasure_FML_AnalyzeFrame(ADC_FML_GetFrameBuffer(),
                        ADC_FML_GetFrameLength(), ADC_FML_GetActualSampleRateHz(),
                        FFT_MEASURE_API_MIN_FREQUENCY_HZ,
                        FFT_MEASURE_API_MAX_FREQUENCY_HZ, &gCoarseResult)) {
                    (void) FFTMeasure_BLL_SendFailure("coarse_fft");
                    gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
                } else if (!fft_measure_api_start_frame(
                        FFT_MEASURE_API_FINE_SAMPLE_RATE_HZ)) {
                    (void) FFTMeasure_BLL_SendFailure("fine_capture_start");
                    gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
                } else {
                    gFftMeasureState = FFT_MEASURE_API_STATE_WAIT_FINE;
                }
            }
            break;

        case FFT_MEASURE_API_STATE_WAIT_FINE:
            if (ADC_FML_IsFrameReady()) {
                if (!FFTMeasure_FML_AnalyzeFrame(ADC_FML_GetFrameBuffer(),
                        ADC_FML_GetFrameLength(), ADC_FML_GetActualSampleRateHz(),
                        fft_measure_api_fine_min_frequency(),
                        fft_measure_api_fine_max_frequency(), &gFineResult)) {
                    (void) FFTMeasure_BLL_SendFailure("fine_fft");
                    gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
                } else {
                    FFTMeasure_BLL_BuildResult(&gCoarseResult, &gFineResult,
                        &gMeasureResult);
                    (void) FFTMeasure_BLL_SendFrequency(&gMeasureResult);
                    if (!fft_measure_api_start_frame(
                            FFT_MEASURE_API_SHAPE_SAMPLE_RATE_HZ)) {
                        (void) FFTMeasure_BLL_SendFailure("shape_capture_start");
                        gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
                    } else {
                        gFftMeasureState = FFT_MEASURE_API_STATE_WAIT_SHAPE;
                    }
                }
            }
            break;

        case FFT_MEASURE_API_STATE_WAIT_SHAPE:
            if (ADC_FML_IsFrameReady()) {
                FFTMeasure_FML_Waveform waveform;

                if (!FFTMeasure_FML_AnalyzeFrame(ADC_FML_GetFrameBuffer(),
                        ADC_FML_GetFrameLength(), ADC_FML_GetActualSampleRateHz(),
                        fft_measure_api_fine_min_frequency(),
                        fft_measure_api_fine_max_frequency(), &gFineResult)) {
                    (void) FFTMeasure_BLL_SendFailure("shape_fft");
                } else {
                    waveform = FFTMeasure_FML_ClassifyWaveform(
                        gMeasureResult.frequencyMilliHz);
                    (void) FFTMeasure_BLL_SendWaveform(waveform);
                }
                gFftMeasureState = FFT_MEASURE_API_STATE_DONE;
            }
            break;

        case FFT_MEASURE_API_STATE_DONE:
        default:
            break;
    }
}
