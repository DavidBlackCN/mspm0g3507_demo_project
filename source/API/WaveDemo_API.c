#include "API/WaveDemo_API.h"

#include "ti_msp_dl_config.h"
#include <stdint.h>

#define WAVE_DEMO_TABLE_LEN         (256U)
#define WAVE_DEMO_SINE_BASE_LEN      (64U)
#define WAVE_DEMO_VDDA_MV          (3300U)
#define WAVE_DEMO_MIN_FREQUENCY_HZ     (1U)
/* Keep the external DAC FIFO trigger at or below the 1 MS/s DAC limit. */
#define WAVE_DEMO_MAX_SAMPLE_RATE_HZ (1000000U)
#define WAVE_DEMO_MAX_FREQUENCY_HZ \
    (WAVE_DEMO_MAX_SAMPLE_RATE_HZ / WAVE_DEMO_TABLE_LEN)
#define WAVE_DEMO_TIMER_CLOCK_HZ ((uint32_t) CPUCLK_FREQ)
#define WAVE_DEMO_TIMER_MAX_COUNT  (65536U)

static uint16_t gWaveBuffer[WAVE_DEMO_TABLE_LEN];
static uint32_t gActualFrequencyMilliHz;
static uint16_t gTimerPrescale;

/* 64-point base table, linearly interpolated to the 256 DAC update points. */
static const int16_t gSineQ15[WAVE_DEMO_SINE_BASE_LEN] = {
    0, 3212, 6393, 9512, 12539, 15446, 18204, 20787,
    23170, 25329, 27245, 28898, 30273, 31356, 32137, 32609,
    32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329,
    23170, 20787, 18204, 15446, 12539, 9512, 6393, 3212,
    0, -3212, -6393, -9512, -12539, -15446, -18204, -20787,
    -23170, -25329, -27245, -28898, -30273, -31356, -32137, -32609,
    -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329,
    -23170, -20787, -18204, -15446, -12539, -9512, -6393, -3212
};

static int16_t wave_demo_get_q15(uint32_t index, WaveDemo_Waveform waveform)
{
    uint32_t quarter;

    if (waveform == WAVE_DEMO_SQUARE) {
        return (index < (WAVE_DEMO_TABLE_LEN / 2U)) ? 32767 : -32767;
    }

    quarter = WAVE_DEMO_TABLE_LEN / 4U;
    if (waveform == WAVE_DEMO_TRIANGLE) {
        if (index < quarter) {
            return (int16_t) (((int32_t) index * 32767) / (int32_t) quarter);
        }
        if (index < 2U * quarter) {
            return (int16_t) (32767 - (((int32_t) (index - quarter) * 32767) /
                (int32_t) quarter));
        }
        if (index < 3U * quarter) {
            return (int16_t) (-(((int32_t) (index - 2U * quarter) * 32767) /
                (int32_t) quarter));
        }
        return (int16_t) (-32767 + (((int32_t) (index - 3U * quarter) * 32767) /
            (int32_t) quarter));
    }

    {
        uint32_t base = index >> 2U;
        uint32_t fraction = index & 0x3U;
        int32_t first = gSineQ15[base];
        int32_t second = gSineQ15[(base + 1U) & (WAVE_DEMO_SINE_BASE_LEN - 1U)];

        return (int16_t) (first + ((second - first) * (int32_t) fraction) / 4);
    }
}

static void wave_demo_update_buffer(uint32_t vppMilliVolt,
                                    WaveDemo_Waveform waveform)
{
    uint32_t index;
    uint32_t amplitudeCode;
    uint32_t primask;

    if (vppMilliVolt > WAVE_DEMO_VDDA_MV) {
        vppMilliVolt = WAVE_DEMO_VDDA_MV;
    }
    if (waveform > WAVE_DEMO_TRIANGLE) {
        waveform = WAVE_DEMO_SINE;
    }

    amplitudeCode = (vppMilliVolt * 4095U + WAVE_DEMO_VDDA_MV) /
                    (2U * WAVE_DEMO_VDDA_MV);

    /* DMA remains enabled; this only makes the buffer rewrite atomic to CPU code. */
    primask = __get_PRIMASK();
    __disable_irq();
    for (index = 0U; index < WAVE_DEMO_TABLE_LEN; index++) {
        int32_t code = 2048 +
            ((int32_t) wave_demo_get_q15(index, waveform) *
             (int32_t) amplitudeCode) / 32767;

        if (code < 0) {
            code = 0;
        } else if (code > 4095) {
            code = 4095;
        }
        gWaveBuffer[index] = (uint16_t) code;
    }
    __set_PRIMASK(primask);
}

static void wave_demo_set_frequency(uint32_t frequencyHz)
{
    uint32_t desiredSampleRate;
    uint32_t prescale;
    uint32_t counts;
    uint64_t denominator;
    DL_TimerG_ClockConfig clockConfig = {
        .clockSel = DL_TIMER_CLOCK_BUSCLK,
        .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
        .prescale = 0U,
    };

    if (frequencyHz < WAVE_DEMO_MIN_FREQUENCY_HZ) {
        frequencyHz = WAVE_DEMO_MIN_FREQUENCY_HZ;
    } else if (frequencyHz > WAVE_DEMO_MAX_FREQUENCY_HZ) {
        frequencyHz = WAVE_DEMO_MAX_FREQUENCY_HZ;
    }

    desiredSampleRate = frequencyHz * WAVE_DEMO_TABLE_LEN;
    denominator = (uint64_t) desiredSampleRate * WAVE_DEMO_TIMER_MAX_COUNT;
    prescale = (uint32_t) (((uint64_t) WAVE_DEMO_TIMER_CLOCK_HZ + denominator - 1U) /
                           denominator);
    if (prescale < 1U) {
        prescale = 1U;
    } else if (prescale > 256U) {
        prescale = 256U;
    }

    denominator = (uint64_t) desiredSampleRate * prescale;
    counts = (uint32_t) (((uint64_t) WAVE_DEMO_TIMER_CLOCK_HZ + denominator / 2U) /
                         denominator);
    if (counts < 1U) {
        counts = 1U;
    } else if (counts > WAVE_DEMO_TIMER_MAX_COUNT) {
        counts = WAVE_DEMO_TIMER_MAX_COUNT;
    }

    if (gTimerPrescale != prescale) {
        /* Only TIMG6 pauses for a divider update; DMA_CH1 is never disabled. */
        DL_TimerG_stopCounter(DAC_WAVE_TIMER_INST);
        DL_TimerG_disableClock(DAC_WAVE_TIMER_INST);
        clockConfig.prescale = (uint8_t) (prescale - 1U);
        DL_TimerG_setClockConfig(DAC_WAVE_TIMER_INST, &clockConfig);
        DL_TimerG_enableClock(DAC_WAVE_TIMER_INST);
        gTimerPrescale = (uint16_t) prescale;
    }

    DL_TimerG_setLoadValue(DAC_WAVE_TIMER_INST, counts - 1U);
    DL_TimerG_startCounter(DAC_WAVE_TIMER_INST);
    gActualFrequencyMilliHz = (uint32_t) (((uint64_t) WAVE_DEMO_TIMER_CLOCK_HZ * 1000U) /
        ((uint64_t) prescale * counts * WAVE_DEMO_TABLE_LEN));
}

void WaveDemo_Init(void)
{
    gTimerPrescale = 0U;
    wave_demo_update_buffer(1000U, WAVE_DEMO_SINE);

    DL_DMA_setSrcAddr(DMA, DMA_DAC0_CHAN_ID, (uint32_t) &gWaveBuffer[0]);
    DL_DMA_setDestAddr(DMA, DMA_DAC0_CHAN_ID, (uint32_t) &(DAC0->DATA0));
    DL_DMA_setTransferSize(DMA, DMA_DAC0_CHAN_ID, WAVE_DEMO_TABLE_LEN);
    DL_DMA_enableChannel(DMA, DMA_DAC0_CHAN_ID);

    wave_demo_set_frequency(1000U);
}

void WaveDemo_Set(uint32_t vppMilliVolt, uint32_t frequencyHz,
                  WaveDemo_Waveform waveform)
{
    wave_demo_update_buffer(vppMilliVolt, waveform);
    wave_demo_set_frequency(frequencyHz);
}

uint32_t WaveDemo_GetFrequencyMilliHz(void)
{
    return gActualFrequencyMilliHz;
}

void WaveDemo_Process(void)
{
    /* DAC, DMA and TIMG6 run autonomously after WaveDemo_Init(). */
}
