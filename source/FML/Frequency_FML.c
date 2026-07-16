#include "FML/Frequency_FML.h"

#include "ti_msp_dl_config.h"

#define FREQUENCY_CAPTURE_CLOCK_HZ       (312500UL)
#define FREQUENCY_CAPTURE_MODULUS        \
    ((uint64_t) FREQ_CAPTURE_INST_LOAD_VALUE + 1ULL)
#define FREQUENCY_CAPTURE_WINDOW_TICKS   (31250ULL)
#define FREQUENCY_CAPTURE_TIMEOUT_TICKS  (468750ULL)
#define FREQUENCY_HIGH_ENTRY_TICKS       (31ULL)
#define FREQUENCY_HIGH_EXIT_EDGES        (800UL)
#define FREQUENCY_HIGH_EXIT_WINDOWS      (2U)
#define FREQUENCY_EDGE_COUNTER_LOAD      (60000UL)
#define FREQUENCY_HIGH_AVERAGE_WINDOWS   (10U)
#define FREQUENCY_CAPTURE_CLOCK_PRESCALE (255U)
#define FREQUENCY_HIGH_CLOCK_PRESCALE    (0U)

static volatile uint32_t gCaptureWraps;
static volatile uint64_t gCaptureBaseTimestamp;
static volatile uint64_t gCaptureLastTimestamp;
static volatile uint32_t gCapturePeriods;
static volatile bool gCaptureHasBase;

static volatile uint32_t gHighWraps;
static volatile uint64_t gHighLastTotal;
static volatile bool gHighHasBaseline;
static volatile uint8_t gHighLowWindows;
static volatile uint32_t
    gHighWindowEdges[FREQUENCY_HIGH_AVERAGE_WINDOWS];
static volatile uint32_t gHighWindowSum;
static volatile uint8_t gHighWindowIndex;
static volatile uint8_t gHighWindowCount;

static volatile uint32_t gSampleSequence;
static volatile uint32_t gSampleFrequencyMilliHz;
static volatile Frequency_FML_Mode gSampleMode;
static volatile bool gSampleValid;

static void frequency_publish(
    uint32_t frequencyMilliHz, bool valid, Frequency_FML_Mode mode)
{
    gSampleSequence++;
    gSampleFrequencyMilliHz = frequencyMilliHz;
    gSampleValid = valid;
    gSampleMode = mode;
    gSampleSequence++;
}

static void frequency_set_timer_clock(uint8_t prescale)
{
    const DL_TimerA_ClockConfig clockConfig = {
        .clockSel = DL_TIMER_CLOCK_BUSCLK,
        .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
        .prescale = prescale,
    };

    DL_TimerA_disableClock(FREQ_CAPTURE_INST);
    DL_TimerA_setClockConfig(FREQ_CAPTURE_INST, &clockConfig);
}

static void frequency_configure_capture(void)
{
    const DL_TimerA_CaptureConfig captureConfig = {
        .captureMode = DL_TIMER_CAPTURE_MODE_EDGE_TIME,
        .period = FREQ_CAPTURE_INST_LOAD_VALUE,
        .startTimer = DL_TIMER_STOP,
        .edgeCaptMode = DL_TIMER_CAPTURE_EDGE_DETECTION_MODE_RISING,
        .inputChan = DL_TIMER_INPUT_CHAN_3,
        .inputInvMode = DL_TIMER_CC_INPUT_INV_NOINVERT,
    };

    DL_TimerG_stopCounter(FREQ_GATE_INST);
    DL_TimerA_stopCounter(FREQ_CAPTURE_INST);
    DL_TimerA_disableInterrupt(FREQ_CAPTURE_INST,
        DL_TIMERA_INTERRUPT_CC3_DN_EVENT |
        DL_TIMERA_INTERRUPT_ZERO_EVENT |
        DL_TIMERA_INTERRUPT_LOAD_EVENT);
    DL_TimerA_clearInterruptStatus(FREQ_CAPTURE_INST,
        DL_TIMERA_INTERRUPT_CC3_DN_EVENT |
        DL_TIMERA_INTERRUPT_ZERO_EVENT |
        DL_TIMERA_INTERRUPT_LOAD_EVENT);
    NVIC_ClearPendingIRQ(FREQ_CAPTURE_INST_INT_IRQN);

    frequency_set_timer_clock(FREQUENCY_CAPTURE_CLOCK_PRESCALE);
    DL_TimerA_initCaptureMode(FREQ_CAPTURE_INST, &captureConfig);
    DL_TimerA_enableInterrupt(FREQ_CAPTURE_INST,
        DL_TIMERA_INTERRUPT_CC3_DN_EVENT |
        DL_TIMERA_INTERRUPT_ZERO_EVENT);
    DL_TimerA_enableClock(FREQ_CAPTURE_INST);

    gCaptureWraps = 0U;
    gCaptureBaseTimestamp = 0ULL;
    gCaptureLastTimestamp = 0ULL;
    gCapturePeriods = 0U;
    gCaptureHasBase = false;
    DL_TimerA_startCounter(FREQ_CAPTURE_INST);
}

static uint64_t frequency_get_high_total(void)
{
    uint32_t wraps = gHighWraps;
    uint32_t countBefore = DL_TimerA_getTimerCount(FREQ_CAPTURE_INST);
    uint32_t raw = DL_TimerA_getRawInterruptStatus(
        FREQ_CAPTURE_INST, DL_TIMERA_INTERRUPT_LOAD_EVENT);
    uint32_t countAfter = DL_TimerA_getTimerCount(FREQ_CAPTURE_INST);

    if (raw != 0U) {
        wraps++;
        countBefore = countAfter;
    }

    return ((uint64_t) wraps * FREQUENCY_EDGE_COUNTER_LOAD) +
        (FREQUENCY_EDGE_COUNTER_LOAD - countBefore);
}

static void frequency_configure_high_count(void)
{
    const DL_TimerA_CompareConfig compareConfig = {
        .compareMode = DL_TIMER_COMPARE_MODE_EDGE_COUNT,
        .count = FREQUENCY_EDGE_COUNTER_LOAD,
        .edgeDetectMode = DL_TIMER_COMPARE_EDGE_DETECTION_MODE_RISING,
        .inputChan = DL_TIMER_INPUT_CHAN_3,
        .inputInvMode = DL_TIMER_CC_INPUT_INV_NOINVERT,
        .startTimer = DL_TIMER_STOP,
    };

    DL_TimerA_stopCounter(FREQ_CAPTURE_INST);
    DL_TimerA_disableInterrupt(FREQ_CAPTURE_INST,
        DL_TIMERA_INTERRUPT_CC3_DN_EVENT |
        DL_TIMERA_INTERRUPT_ZERO_EVENT |
        DL_TIMERA_INTERRUPT_LOAD_EVENT);
    DL_TimerA_clearInterruptStatus(FREQ_CAPTURE_INST,
        DL_TIMERA_INTERRUPT_CC3_DN_EVENT |
        DL_TIMERA_INTERRUPT_ZERO_EVENT |
        DL_TIMERA_INTERRUPT_LOAD_EVENT);
    NVIC_ClearPendingIRQ(FREQ_CAPTURE_INST_INT_IRQN);

    frequency_set_timer_clock(FREQUENCY_HIGH_CLOCK_PRESCALE);
    DL_TimerA_initCompareMode(FREQ_CAPTURE_INST, &compareConfig);
    DL_TimerA_enableInterrupt(
        FREQ_CAPTURE_INST, DL_TIMERA_INTERRUPT_LOAD_EVENT);
    DL_TimerA_enableClock(FREQ_CAPTURE_INST);

    gHighWraps = 0U;
    gHighLastTotal = 0ULL;
    gHighHasBaseline = false;
    gHighLowWindows = 0U;
    gHighWindowSum = 0U;
    gHighWindowIndex = 0U;
    gHighWindowCount = 0U;
    for (uint32_t i = 0U; i < FREQUENCY_HIGH_AVERAGE_WINDOWS; i++) {
        gHighWindowEdges[i] = 0U;
    }

    DL_TimerG_stopCounter(FREQ_GATE_INST);
    DL_TimerG_setTimerCount(FREQ_GATE_INST, FREQ_GATE_INST_LOAD_VALUE);
    DL_TimerG_clearInterruptStatus(
        FREQ_GATE_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    NVIC_ClearPendingIRQ(FREQ_GATE_INST_INT_IRQN);
    DL_TimerA_startCounter(FREQ_CAPTURE_INST);
    DL_TimerG_startCounter(FREQ_GATE_INST);
}

void Frequency_FML_Init(void)
{
    gSampleSequence = 0U;
    gSampleFrequencyMilliHz = 0U;
    gSampleMode = FREQUENCY_FML_MODE_CAPTURE;
    gSampleValid = false;

    NVIC_ClearPendingIRQ(FREQ_CAPTURE_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(FREQ_GATE_INST_INT_IRQN);
    NVIC_EnableIRQ(FREQ_CAPTURE_INST_INT_IRQN);
    NVIC_EnableIRQ(FREQ_GATE_INST_INT_IRQN);
    frequency_configure_capture();
}

bool Frequency_FML_GetSample(Frequency_FML_Sample *sample)
{
    uint32_t sequenceBefore;
    uint32_t sequenceAfter;

    if (sample == 0) {
        return false;
    }

    do {
        sequenceBefore = gSampleSequence;
        if ((sequenceBefore & 1U) != 0U) {
            continue;
        }
        sample->frequencyMilliHz = gSampleFrequencyMilliHz;
        sample->valid = gSampleValid;
        sample->mode = gSampleMode;
        sequenceAfter = gSampleSequence;
    } while ((sequenceBefore != sequenceAfter) ||
             ((sequenceAfter & 1U) != 0U));

    sample->sequence = sequenceAfter;
    return true;
}

void FREQ_CAPTURE_INST_IRQHandler(void)
{
    switch (DL_TimerA_getPendingInterrupt(FREQ_CAPTURE_INST)) {
        case DL_TIMERA_IIDX_CC3_DN: {
            uint32_t capture = DL_TimerA_getCaptureCompareValue(
                FREQ_CAPTURE_INST, DL_TIMER_CC_3_INDEX);
            uint32_t current = DL_TimerA_getTimerCount(FREQ_CAPTURE_INST);
            uint32_t wraps = gCaptureWraps;
            uint32_t zeroPending = DL_TimerA_getRawInterruptStatus(
                FREQ_CAPTURE_INST, DL_TIMERA_INTERRUPT_ZERO_EVENT);
            uint64_t timestamp;

            if ((zeroPending != 0U) && (current <= capture)) {
                wraps++;
            }
            timestamp = ((uint64_t) wraps * FREQUENCY_CAPTURE_MODULUS) +
                ((uint64_t) FREQ_CAPTURE_INST_LOAD_VALUE - capture);

            if (!gCaptureHasBase) {
                gCaptureBaseTimestamp = timestamp;
                gCaptureLastTimestamp = timestamp;
                gCapturePeriods = 0U;
                gCaptureHasBase = true;
                break;
            }

            if ((timestamp - gCaptureLastTimestamp) <=
                FREQUENCY_HIGH_ENTRY_TICKS) {
                frequency_configure_high_count();
                frequency_publish(
                    0U, false, FREQUENCY_FML_MODE_GATED_COUNT);
                break;
            }

            gCaptureLastTimestamp = timestamp;
            gCapturePeriods++;
            if ((timestamp - gCaptureBaseTimestamp) >=
                FREQUENCY_CAPTURE_WINDOW_TICKS) {
                uint64_t ticks = timestamp - gCaptureBaseTimestamp;
                uint64_t numerator = (uint64_t) gCapturePeriods *
                    FREQUENCY_CAPTURE_CLOCK_HZ * 1000ULL;
                uint32_t frequencyMilliHz =
                    (uint32_t) ((numerator + (ticks / 2ULL)) / ticks);

                frequency_publish(frequencyMilliHz, true,
                    FREQUENCY_FML_MODE_CAPTURE);
                gCaptureBaseTimestamp = timestamp;
                gCapturePeriods = 0U;
            }
            break;
        }
        case DL_TIMERA_IIDX_ZERO:
            gCaptureWraps++;
            if (gCaptureHasBase) {
                uint64_t now =
                    (uint64_t) gCaptureWraps * FREQUENCY_CAPTURE_MODULUS;
                if ((now - gCaptureLastTimestamp) >
                    FREQUENCY_CAPTURE_TIMEOUT_TICKS) {
                    gCaptureHasBase = false;
                    frequency_publish(
                        0U, false, FREQUENCY_FML_MODE_CAPTURE);
                }
            }
            break;
        case DL_TIMERA_IIDX_LOAD:
            gHighWraps++;
            break;
        default:
            break;
    }
}

void FREQ_GATE_INST_IRQHandler(void)
{
    switch (DL_TimerG_getPendingInterrupt(FREQ_GATE_INST)) {
        case DL_TIMERG_IIDX_ZERO: {
            uint64_t total = frequency_get_high_total();

            if (!gHighHasBaseline) {
                gHighLastTotal = total;
                gHighHasBaseline = true;
                break;
            }

            uint32_t edges = (uint32_t) (total - gHighLastTotal);
            gHighLastTotal = total;

            gHighWindowSum -= gHighWindowEdges[gHighWindowIndex];
            gHighWindowEdges[gHighWindowIndex] = edges;
            gHighWindowSum += edges;
            gHighWindowIndex++;
            if (gHighWindowIndex >= FREQUENCY_HIGH_AVERAGE_WINDOWS) {
                gHighWindowIndex = 0U;
            }
            if (gHighWindowCount < FREQUENCY_HIGH_AVERAGE_WINDOWS) {
                gHighWindowCount++;
            }
            if (gHighWindowCount >= FREQUENCY_HIGH_AVERAGE_WINDOWS) {
                frequency_publish(gHighWindowSum * 1000UL,
                    gHighWindowSum != 0U,
                    FREQUENCY_FML_MODE_GATED_COUNT);
            }

            if (edges < FREQUENCY_HIGH_EXIT_EDGES) {
                gHighLowWindows++;
                if (gHighLowWindows >= FREQUENCY_HIGH_EXIT_WINDOWS) {
                    frequency_configure_capture();
                    frequency_publish(
                        0U, false, FREQUENCY_FML_MODE_CAPTURE);
                }
            } else {
                gHighLowWindows = 0U;
            }
            break;
        }
        default:
            break;
    }
}
