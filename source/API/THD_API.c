#include "API/THD_API.h"

#include "BLL/THD_BLL.h"
#include "FML/ADC_FML.h"
#include "FML/FFT_FML.h"
#include "FML/USART_FML.h"
#include "ti_msp_dl_config.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define THD_API_MIN_FREQUENCY_HZ (900U)
#define THD_API_MAX_FREQUENCY_HZ (102000U)
#define THD_API_OVERSAMPLE_RATIO (40U)
#define THD_API_COARSE_SAMPLE_RATE_HZ (1000000U)
#define THD_API_FALLBACK_SAMPLE_RATE_HZ (64000U)
#define THD_API_COMMAND_LENGTH (96U)
#define THD_API_ACQUISITION_TIMEOUT_MS (100U)

typedef enum {
    THD_API_STATE_IDLE = 0,
    THD_API_STATE_COARSE_CAPTURE,
    THD_API_STATE_FINE_CAPTURE,
    THD_API_STATE_READY
} THD_API_State;

static THD_API_State gThdState;
static THD_BLL_Result gThdResult;
static uint32_t gThdMeasurementId;
static uint32_t gThdCaptureMs;
static bool gThdHasResult;
static volatile uint32_t gThdMilliseconds;
static uint32_t gThdMeasurementStartMs;

static void THD_API_Send(const char *message)
{
    (void) Usart_Send_Computer(message);
}

static uint32_t THD_API_CaptureMilliseconds(uint32_t length, uint32_t rate)
{
    if (rate == 0U) {
        return 0U;
    }
    return (uint32_t) ((((uint64_t) length * 1000ULL) + rate - 1U) / rate);
}

static uint32_t THD_API_SelectCoherentFrameLength(uint32_t requestedRate,
    uint32_t fundamentalMilliHz)
{
    uint32_t actualRate;
    uint32_t samplesPerCycle;
    uint32_t cycles;

    if (fundamentalMilliHz == 0U) {
        return ADC_FML_FINE_FRAME_LENGTH;
    }
    actualRate = ADC_FML_GetAchievableSampleRateHz(requestedRate);
    if (actualRate == 0U) {
        return ADC_FML_FINE_FRAME_LENGTH;
    }
    samplesPerCycle = (uint32_t) ((((uint64_t) actualRate * 1000ULL) +
        (fundamentalMilliHz / 2U)) / fundamentalMilliHz);
    if (samplesPerCycle < 2U || samplesPerCycle > ADC_FML_FINE_FRAME_LENGTH) {
        return ADC_FML_FINE_FRAME_LENGTH;
    }
    cycles = ADC_FML_FINE_FRAME_LENGTH / samplesPerCycle;
    if (cycles == 0U) {
        return ADC_FML_FINE_FRAME_LENGTH;
    }
    return cycles * samplesPerCycle;
}

static void THD_API_PublishResult(void)
{
    (void) THD_BLL_SendResult(gThdMeasurementId, &gThdResult, gThdCaptureMs);
    if (gThdResult.valid) {
        (void) THD_BLL_SendHarmonics(gThdMeasurementId, &gThdResult);
    }
    gThdHasResult = true;
    gThdState = THD_API_STATE_READY;
}

static void THD_API_Fail(uint32_t flags)
{
    THD_BLL_SetFailure(&gThdResult, flags);
    THD_API_PublishResult();
}

static bool THD_API_StartMeasurement(void)
{
    if (gThdState == THD_API_STATE_COARSE_CAPTURE ||
        gThdState == THD_API_STATE_FINE_CAPTURE) {
        return false;
    }

    gThdMeasurementId++;
    gThdCaptureMs = 0U;
    gThdMeasurementStartMs = gThdMilliseconds;
    gThdHasResult = false;
    THD_BLL_SetFailure(&gThdResult, THD_BLL_FLAG_ACQUISITION_FAILED);
    /* 4096 points at 1 MS/s spans 4.096 ms: at the 1 kHz lower bound this
     * always contains at least three rising crossings, irrespective of phase.
     * The coarse frame estimates only frequency, so 1 MS/s remains adequate
     * through 100 kHz while avoiding the former 2.048 ms ambiguity. */
    if (!ADC_FML_StartFrame(THD_API_COARSE_SAMPLE_RATE_HZ,
            ADC_FML_COARSE_FRAME_LENGTH)) {
        THD_API_Fail(THD_BLL_FLAG_ACQUISITION_FAILED);
        return true;
    }
    gThdState = THD_API_STATE_COARSE_CAPTURE;
    return true;
}

static void THD_API_StartFineCapture(void)
{
    const FFT_FML_Result *coarse;
    uint32_t requestedRate;
    uint32_t fineLength;

    coarse = FFT_FML_AnalyzeDecimatedRawFrame(ADC_FML_GetFrameBuffer(),
        ADC_FML_GetFrameLength(), 2U, ADC_FML_GetActualSampleRateHz());
    if (coarse != 0 && FFT_FML_CalculateHarmonics(THD_API_MIN_FREQUENCY_HZ,
            THD_API_MAX_FREQUENCY_HZ)) {
        requestedRate = (uint32_t) ((((uint64_t) coarse->fundamental_milli_hz *
            THD_API_OVERSAMPLE_RATIO) + 500ULL) / 1000ULL);
    } else {
        /* A 2 ms coarse window can miss a stable 1 kHz crossing at an
         * unfavourable phase.  Fall back to a 32 ms frame, then estimate from
         * the fully populated fine capture instead of rejecting the command. */
        requestedRate = THD_API_FALLBACK_SAMPLE_RATE_HZ;
    }
    if (requestedRate < ADC_FML_MIN_SAMPLE_RATE_HZ) {
        requestedRate = ADC_FML_MIN_SAMPLE_RATE_HZ;
    }
    if (requestedRate > ADC_FML_MAX_SAMPLE_RATE_HZ) {
        requestedRate = ADC_FML_MAX_SAMPLE_RATE_HZ;
    }
    fineLength = THD_API_SelectCoherentFrameLength(requestedRate,
        coarse != 0 ? coarse->fundamental_milli_hz : 0U);

    if (!ADC_FML_StartFrame(requestedRate, fineLength)) {
        THD_API_Fail(THD_BLL_FLAG_ACQUISITION_FAILED);
        return;
    }
    /* The M0+ FFT analysis above is not acquisition time.  Start a fresh
     * timeout window for the second DMA frame. */
    gThdMeasurementStartMs = gThdMilliseconds;
    gThdState = THD_API_STATE_FINE_CAPTURE;
}

static void THD_API_FinishMeasurement(void)
{
    const FFT_FML_Result *fine;

    fine = FFT_FML_AnalyzeRawFrame(ADC_FML_GetFrameBuffer(),
        ADC_FML_GetFrameLength(), ADC_FML_GetActualSampleRateHz());
    if (fine == 0 || !FFT_FML_CalculateHarmonics(THD_API_MIN_FREQUENCY_HZ,
            THD_API_MAX_FREQUENCY_HZ)) {
        const uint16_t *raw = ADC_FML_GetFrameBuffer();
        uint16_t minimum = 0xFFFFU;
        uint16_t maximum = 0U;
        char diagnostic[128];

        for (uint32_t i = 0U; i < ADC_FML_GetFrameLength(); i++) {
            if (raw[i] < minimum) {
                minimum = raw[i];
            }
            if (raw[i] > maximum) {
                maximum = raw[i];
            }
        }
        (void) snprintf(diagnostic, sizeof(diagnostic),
            "DEBUG fs=%lu n=%lu min=%u max=%u first=%u,%u,%u,%u,%u,%u\r\n",
            (unsigned long) ADC_FML_GetActualSampleRateHz(),
            (unsigned long) ADC_FML_GetFrameLength(), minimum, maximum,
            raw[0], raw[1], raw[2], raw[3], raw[4], raw[5]);
        THD_API_Send(diagnostic);
        THD_API_Fail(THD_BLL_FLAG_FUNDAMENTAL_MISSING);
        return;
    }

    gThdCaptureMs += THD_API_CaptureMilliseconds(ADC_FML_GetFrameLength(),
        ADC_FML_GetActualSampleRateHz());
    (void) THD_BLL_BuildResult(fine, ADC_FML_GetFrameBuffer(),
        ADC_FML_GetFrameLength(), &gThdResult);
    THD_API_PublishResult();
}

static void THD_API_Normalize(char *command)
{
    for (uint32_t i = 0U; command[i] != '\0'; i++) {
        command[i] = (char) tolower((unsigned char) command[i]);
    }
}

static void THD_API_HandleCommand(char *command)
{
    char message[96];
    int count;

    THD_API_Normalize(command);
    if (strcmp(command, "help") == 0) {
        THD_API_Send("OK commands=help,version,status,measure,result,harmonics,wave,abort\r\n");
    } else if (strcmp(command, "version") == 0) {
        THD_API_Send("OK fw=thd-mspm0g3507 protocol=1 uart=115200-8n1\r\n");
    } else if (strcmp(command, "status") == 0) {
        const char *state = "idle";

        if (gThdState == THD_API_STATE_COARSE_CAPTURE ||
            gThdState == THD_API_STATE_FINE_CAPTURE) {
            state = "measuring";
        } else if (gThdState == THD_API_STATE_READY) {
            state = gThdResult.valid ? "ready" : "error";
        }
        count = snprintf(message, sizeof(message),
            "OK state=%s id=%lu rx_overflow=%lu\r\n", state,
            (unsigned long) gThdMeasurementId,
            (unsigned long) Usart_GetRxOverflowCount());
        if (count > 0 && count < (int) sizeof(message)) {
            THD_API_Send(message);
        }
    } else if (strcmp(command, "measure") == 0) {
        if (THD_API_StartMeasurement()) {
            count = snprintf(message, sizeof(message), "OK measure id=%lu\r\n",
                (unsigned long) gThdMeasurementId);
            if (count > 0 && count < (int) sizeof(message)) {
                THD_API_Send(message);
            }
        } else {
            THD_API_Send("ERR code=busy message=measurement_in_progress\r\n");
        }
    } else if (strcmp(command, "result") == 0) {
        if (gThdHasResult) {
            (void) THD_BLL_SendResult(gThdMeasurementId, &gThdResult, gThdCaptureMs);
        } else {
            THD_API_Send("ERR code=no_result\r\n");
        }
    } else if (strcmp(command, "harmonics") == 0) {
        if (gThdHasResult && gThdResult.valid) {
            (void) THD_BLL_SendHarmonics(gThdMeasurementId, &gThdResult);
        } else {
            THD_API_Send("ERR code=no_valid_result\r\n");
        }
    } else if (strcmp(command, "wave") == 0) {
        if (gThdHasResult && gThdResult.valid) {
            (void) THD_BLL_SendWave(gThdMeasurementId, &gThdResult);
        } else {
            THD_API_Send("ERR code=no_valid_result\r\n");
        }
    } else if (strcmp(command, "abort") == 0) {
        if (ADC_FML_IsSampling()) {
            ADC_FML_AbortFrame();
            THD_API_Fail(THD_BLL_FLAG_ABORTED);
            THD_API_Send("OK aborted\r\n");
        } else {
            THD_API_Send("ERR code=not_busy\r\n");
        }
    } else {
        THD_API_Send("ERR code=unknown_command\r\n");
    }
}

void THD_API_Init(void)
{
    ADC_FML_Init();
    FFT_FML_Init();
    Usart_Init();
    THD_BLL_SetFailure(&gThdResult, THD_BLL_FLAG_ACQUISITION_FAILED);
    gThdMeasurementId = 0U;
    gThdCaptureMs = 0U;
    gThdHasResult = false;
    gThdState = THD_API_STATE_IDLE;
    gThdMilliseconds = 0U;
    gThdMeasurementStartMs = 0U;
    (void) SysTick_Config(CPUCLK_FREQ / 1000U);
    THD_API_Send("THD demo boot; send help\r\n");
}

void THD_API_Process(void)
{
    char command[THD_API_COMMAND_LENGTH];
    int lineStatus;

    lineStatus = Usart_ReadLine(command, sizeof(command));
    if (lineStatus > 0) {
        THD_API_HandleCommand(command);
    } else if (lineStatus < 0) {
        THD_API_Send("ERR code=command_too_long_or_invalid\r\n");
    }

    if (gThdState == THD_API_STATE_COARSE_CAPTURE && ADC_FML_IsFrameReady()) {
        gThdCaptureMs += THD_API_CaptureMilliseconds(ADC_FML_GetFrameLength(),
            ADC_FML_GetActualSampleRateHz());
        THD_API_StartFineCapture();
    } else if (gThdState == THD_API_STATE_FINE_CAPTURE && ADC_FML_IsFrameReady()) {
        THD_API_FinishMeasurement();
    }

    if ((gThdState == THD_API_STATE_COARSE_CAPTURE ||
        gThdState == THD_API_STATE_FINE_CAPTURE) &&
        (uint32_t) (gThdMilliseconds - gThdMeasurementStartMs) >
            THD_API_ACQUISITION_TIMEOUT_MS) {
        ADC_FML_AbortFrame();
        THD_API_Fail(THD_BLL_FLAG_ACQUISITION_FAILED);
    }
}

void SysTick_Handler(void)
{
    gThdMilliseconds++;
}
