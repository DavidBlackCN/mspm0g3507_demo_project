#include "API/Phase_API.h"

#include "BLL/Phase_BLL.h"
#include "FML/DualADCPhase_FML.h"
#include "FML/USART_FML.h"
#include "ti_msp_dl_config.h"
#include <stdio.h>

#define PHASE_API_DISCOVERY_SAMPLE_RATE_HZ (1000000U)
#define PHASE_API_CAPTURE_WAIT_LOOPS       (CPUCLK_FREQ / 10U)

typedef enum {
    PHASE_API_STATE_START_DISCOVERY = 0,
    PHASE_API_STATE_WAIT_DISCOVERY,
    PHASE_API_STATE_WAIT_COHERENT,
    PHASE_API_STATE_SEND_RESULT,
    PHASE_API_STATE_DONE
} phase_api_state_t;

static phase_api_state_t gPhaseApiState;
static uint32_t gMeasuredFrequencyMilliHz;
static uint32_t gCoherentSampleRateHz;
static uint32_t gCoherentFrameLength;
static uint32_t gPhaseCapturePollCount;
static char gPhasePendingMessage[192];

static void phase_api_set_failure(uint32_t failureCode)
{
    /* VOFA data order: phase_deg, frequency_hz, ch1_vpp_v, ch2_vpp_v. */
    (void)snprintf(gPhasePendingMessage, sizeof(gPhasePendingMessage),
        "-999.000,%lu.000,0.000,0.000\r\n", (unsigned long)failureCode);
    gPhaseApiState = PHASE_API_STATE_SEND_RESULT;
}

static bool phase_api_start_capture(uint32_t sampleRateHz, uint32_t frameLength)
{
    if (!DualADCPhase_FML_StartFrame(sampleRateHz, frameLength)) {
        return false;
    }
    gPhaseCapturePollCount = 0U;
    return true;
}

static bool phase_api_select_coherent_rate(uint32_t frequencyMilliHz,
    uint32_t *sampleRateHz, uint32_t *frameLength)
{
    uint32_t bestRate = 0U;
    uint32_t bestLength = 0U;
    uint64_t bestError = UINT64_MAX;

    if (sampleRateHz == 0 || frameLength == 0 || frequencyMilliHz == 0U) {
        return false;
    }

    for (uint32_t divider = 20U; divider <= 80U; divider++) {
        uint32_t rate = DUAL_ADC_PHASE_FML_TIMER_CLOCK_HZ / divider;
        for (uint32_t length = 1024U;
             length <= DUAL_ADC_PHASE_FML_FRAME_LENGTH; length++) {
            uint64_t cyclesMilli = ((uint64_t)frequencyMilliHz * length +
                rate / 2U) / rate;
            uint64_t nearestCycles = (cyclesMilli + 500U) / 1000U;
            uint64_t error;

            if (nearestCycles < 2U) {
                continue;
            }
            error = (cyclesMilli > nearestCycles * 1000U) ?
                (cyclesMilli - nearestCycles * 1000U) :
                (nearestCycles * 1000U - cyclesMilli);
            if (error < bestError ||
                (error == bestError && length > bestLength)) {
                bestError = error;
                bestRate = rate;
                bestLength = length;
            }
        }
    }

    /* The selected frame closes to within 1.8 electrical degrees. */
    if (bestRate == 0U || bestLength == 0U || bestError > 5U) {
        return false;
    }
    *sampleRateHz = bestRate;
    *frameLength = bestLength;
    return true;
}

void Phase_API_Init(void)
{
    DualADCPhase_FML_Init();
    Usart_Init();
    gMeasuredFrequencyMilliHz = 0U;
    gCoherentSampleRateHz = 0U;
    gCoherentFrameLength = 0U;
    gPhaseCapturePollCount = 0U;
    gPhasePendingMessage[0] = '\0';
    gPhaseApiState = PHASE_API_STATE_START_DISCOVERY;
}

void Phase_API_Process(void)
{
    if (gPhaseApiState == PHASE_API_STATE_START_DISCOVERY) {
        if (!phase_api_start_capture(PHASE_API_DISCOVERY_SAMPLE_RATE_HZ,
                DUAL_ADC_PHASE_FML_FRAME_LENGTH)) {
            phase_api_set_failure(1U);
        } else {
            gPhaseApiState = PHASE_API_STATE_WAIT_DISCOVERY;
        }
    } else if (gPhaseApiState == PHASE_API_STATE_WAIT_DISCOVERY &&
        DualADCPhase_FML_IsFrameReady()) {
        uint32_t frequencyMilliHz;

        if (!Phase_BLL_EstimateFrequency(DualADCPhase_FML_GetChannel1Buffer(),
                DualADCPhase_FML_GetFrameLength(),
                DualADCPhase_FML_GetActualSampleRateHz(), &frequencyMilliHz) ||
            !phase_api_select_coherent_rate(frequencyMilliHz,
                &gCoherentSampleRateHz, &gCoherentFrameLength) ||
            !phase_api_start_capture(gCoherentSampleRateHz,
                gCoherentFrameLength)) {
            phase_api_set_failure(2U);
        } else {
            gMeasuredFrequencyMilliHz = frequencyMilliHz;
            gPhaseApiState = PHASE_API_STATE_WAIT_COHERENT;
        }
    } else if (gPhaseApiState == PHASE_API_STATE_WAIT_DISCOVERY) {
        if (++gPhaseCapturePollCount >= PHASE_API_CAPTURE_WAIT_LOOPS) {
            DualADCPhase_FML_AbortFrame();
            phase_api_set_failure(3U);
        }
    } else if (gPhaseApiState == PHASE_API_STATE_WAIT_COHERENT &&
        DualADCPhase_FML_IsFrameReady()) {
        Phase_BLL_Result result;

        if (!Phase_BLL_Analyze(DualADCPhase_FML_GetChannel1Buffer(),
                DualADCPhase_FML_GetChannel2Buffer(),
                DualADCPhase_FML_GetFrameLength(),
                DualADCPhase_FML_GetActualSampleRateHz(),
                gMeasuredFrequencyMilliHz, &result)) {
            phase_api_set_failure(4U);
        } else {
            uint32_t phaseAbsMilliDeg = (result.phaseMilliDeg < 0) ?
                (uint32_t)(-result.phaseMilliDeg) :
                (uint32_t)result.phaseMilliDeg;

            (void)snprintf(gPhasePendingMessage, sizeof(gPhasePendingMessage),
                "%s%lu.%03lu,%lu.000,%lu.%03lu,%lu.%03lu\r\n",
                result.phaseMilliDeg < 0 ? "-" : "",
                (unsigned long)(phaseAbsMilliDeg / 1000U),
                (unsigned long)(phaseAbsMilliDeg % 1000U),
                (unsigned long)((result.frequencyMilliHz + 500U) / 1000U),
                (unsigned long)(result.channel1MilliVpp / 1000U),
                (unsigned long)(result.channel1MilliVpp % 1000U),
                (unsigned long)(result.channel2MilliVpp / 1000U),
                (unsigned long)(result.channel2MilliVpp % 1000U));
            gPhaseApiState = PHASE_API_STATE_SEND_RESULT;
        }
    } else if (gPhaseApiState == PHASE_API_STATE_WAIT_COHERENT) {
        if (++gPhaseCapturePollCount >= PHASE_API_CAPTURE_WAIT_LOOPS) {
            DualADCPhase_FML_AbortFrame();
            phase_api_set_failure(5U);
        }
    } else if (gPhaseApiState == PHASE_API_STATE_SEND_RESULT) {
        /* A full UART TX ring is retried later; no sampling path waits here. */
        if (Usart_Send_ComputerAsync(gPhasePendingMessage) == 0) {
            gPhaseApiState = PHASE_API_STATE_DONE;
        }
    }
}
