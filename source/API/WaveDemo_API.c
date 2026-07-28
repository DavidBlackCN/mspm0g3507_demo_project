#include "API/WaveDemo_API.h"

#include "ti_msp_dl_config.h"
#include <stdint.h>

#define WAVE_DEMO_MAX_TABLE_LEN     (256U)
#define WAVE_DEMO_MIN_TABLE_LEN      (16U)
#define WAVE_DEMO_SINE_BASE_LEN      (64U)
#define WAVE_DEMO_VDDA_MV          (3300U)
#define WAVE_DEMO_MIN_FREQUENCY_HZ     (1U)
/* Keep the external DAC FIFO trigger at or below the 1 MS/s DAC limit. */
#define WAVE_DEMO_MAX_SAMPLE_RATE_HZ (1000000U)
#define WAVE_DEMO_MAX_FREQUENCY_HZ \
    (WAVE_DEMO_MAX_SAMPLE_RATE_HZ / WAVE_DEMO_MIN_TABLE_LEN)
#define WAVE_DEMO_TIMER_CLOCK_HZ ((uint32_t) CPUCLK_FREQ)
#define WAVE_DEMO_TIMER_MAX_COUNT  (65536U)

static uint16_t gWaveBuffer[WAVE_DEMO_MAX_TABLE_LEN];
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

static uint32_t wave_demo_clamp_frequency(uint32_t frequencyHz)
{
    if (frequencyHz < WAVE_DEMO_MIN_FREQUENCY_HZ) {
        return WAVE_DEMO_MIN_FREQUENCY_HZ;
    }
    if (frequencyHz > WAVE_DEMO_MAX_FREQUENCY_HZ) {
        return WAVE_DEMO_MAX_FREQUENCY_HZ;
    }
    return frequencyHz;
}

static uint32_t wave_demo_get_table_length(uint32_t frequencyHz)
{
    uint32_t tableLength = WAVE_DEMO_MAX_SAMPLE_RATE_HZ / frequencyHz;

    if (tableLength > WAVE_DEMO_MAX_TABLE_LEN) {
        return WAVE_DEMO_MAX_TABLE_LEN;
    }
    if (tableLength < WAVE_DEMO_MIN_TABLE_LEN) {
        return WAVE_DEMO_MIN_TABLE_LEN;
    }
    return tableLength;
}

static int16_t wave_demo_get_q15(uint32_t index, uint32_t tableLength,
                                 WaveDemo_Waveform waveform)
{
    uint32_t phase;

    if (waveform == WAVE_DEMO_SQUARE) {
        return (index < (tableLength / 2U)) ? 32767 : -32767;
    }

    if (waveform == WAVE_DEMO_TRIANGLE) {
        phase = index * 4U;
        if (phase < tableLength) {
            return (int16_t) ((phase * 32767U) / tableLength);
        }
        if (phase < 2U * tableLength) {
            return (int16_t) (32767 - (((phase - tableLength) * 32767U) /
                tableLength));
        }
        if (phase < 3U * tableLength) {
            return (int16_t) (-((int32_t) ((phase - 2U * tableLength) * 32767U) /
                (int32_t) tableLength));
        }
        return (int16_t) (-32767 + (((phase - 3U * tableLength) * 32767U) /
            tableLength));
    }

    {
        uint32_t scaledIndex = index * WAVE_DEMO_SINE_BASE_LEN;
        uint32_t base = scaledIndex / tableLength;
        uint32_t fraction = scaledIndex % tableLength;
        int32_t first = gSineQ15[base];
        int32_t second = gSineQ15[(base + 1U) & (WAVE_DEMO_SINE_BASE_LEN - 1U)];

        return (int16_t) (first + ((second - first) * (int32_t) fraction) /
            (int32_t) tableLength);
    }
}

static void wave_demo_update_buffer(uint32_t vppMilliVolt,
                                    uint32_t tableLength,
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

    primask = __get_PRIMASK();
    __disable_irq();
    for (index = 0U; index < tableLength; index++) {
        int32_t code = 2048 +
            ((int32_t) wave_demo_get_q15(index, tableLength, waveform) *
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

static void wave_demo_set_frequency(uint32_t frequencyHz, uint32_t tableLength)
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

    desiredSampleRate = frequencyHz * tableLength;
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
        DL_TimerG_disableClock(DAC_WAVE_TIMER_INST);
        clockConfig.prescale = (uint8_t) (prescale - 1U);
        DL_TimerG_setClockConfig(DAC_WAVE_TIMER_INST, &clockConfig);
        DL_TimerG_enableClock(DAC_WAVE_TIMER_INST);
        gTimerPrescale = (uint16_t) prescale;
    }

    DL_TimerG_setLoadValue(DAC_WAVE_TIMER_INST, counts - 1U);
    DL_TimerG_startCounter(DAC_WAVE_TIMER_INST);
    gActualFrequencyMilliHz = (uint32_t) (((uint64_t) WAVE_DEMO_TIMER_CLOCK_HZ * 1000U) /
        ((uint64_t) prescale * counts * tableLength));
}

static void wave_demo_apply(uint32_t vppMilliVolt, uint32_t frequencyHz,
                            WaveDemo_Waveform waveform)
{
    uint32_t tableLength;

    frequencyHz = wave_demo_clamp_frequency(frequencyHz);
    tableLength = wave_demo_get_table_length(frequencyHz);

    DL_TimerG_stopCounter(DAC_WAVE_TIMER_INST);
    DL_DMA_disableChannel(DMA, DMA_DAC0_CHAN_ID);
    wave_demo_update_buffer(vppMilliVolt, tableLength, waveform);
    DL_DMA_setSrcAddr(DMA, DMA_DAC0_CHAN_ID, (uint32_t) &gWaveBuffer[0]);
    DL_DMA_setTransferSize(DMA, DMA_DAC0_CHAN_ID, (uint16_t) tableLength);
    DL_DMA_enableChannel(DMA, DMA_DAC0_CHAN_ID);
    wave_demo_set_frequency(frequencyHz, tableLength);
}

void WaveDemo_Init(void)
{
    gTimerPrescale = 0U;
    DL_DMA_setDestAddr(DMA, DMA_DAC0_CHAN_ID, (uint32_t) &(DAC0->DATA0));
    wave_demo_apply(1000U, 1000U, WAVE_DEMO_SINE);
}

void WaveDemo_Set(uint32_t vppMilliVolt, uint32_t frequencyHz,
                  WaveDemo_Waveform waveform)
{
    wave_demo_apply(vppMilliVolt, frequencyHz, waveform);
}

uint32_t WaveDemo_GetFrequencyMilliHz(void)
{
    return gActualFrequencyMilliHz;
}

void WaveDemo_Process(void)
{
    /* DAC, DMA and TIMG6 run autonomously after WaveDemo_Init(). */
}
