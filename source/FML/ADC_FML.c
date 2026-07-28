#include "FML/ADC_FML.h"

#include "FML/DualADCPhase_FML.h"

#include "ti_msp_dl_config.h"

static volatile uint16_t gAdcRawBuffer[ADC_FML_MAX_FRAME_LENGTH];
static volatile bool gAdcFrameReady;
static volatile bool gAdcSampling;
static uint32_t gAdcFrameLength;
static uint32_t gAdcActualSampleRateHz;

void ADC_FML_Init(void)
{
    gAdcFrameReady = false;
    gAdcSampling = false;
    gAdcFrameLength = 0U;
    gAdcActualSampleRateHz = 0U;

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID,
        (uint32_t) DL_ADC12_getMemResultAddress(
            ADC12_0_INST, ADC12_0_ADCMEM_0));

    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
}

uint32_t ADC_FML_GetAchievableSampleRateHz(uint32_t requestedSampleRateHz)
{
    uint32_t divider;

    if (requestedSampleRateHz < ADC_FML_MIN_SAMPLE_RATE_HZ ||
        requestedSampleRateHz > ADC_FML_MAX_SAMPLE_RATE_HZ) {
        return 0U;
    }
    divider = ADC_FML_TIMER_CLOCK_HZ / requestedSampleRateHz;
    if (divider == 0U) {
        return 0U;
    }
    return ADC_FML_TIMER_CLOCK_HZ / divider;
}

bool ADC_FML_StartFrame(uint32_t requestedSampleRateHz, uint32_t frameLength)
{
    uint32_t divider;

    if (frameLength == 0U || frameLength > ADC_FML_MAX_FRAME_LENGTH ||
        requestedSampleRateHz < ADC_FML_MIN_SAMPLE_RATE_HZ ||
        requestedSampleRateHz > ADC_FML_MAX_SAMPLE_RATE_HZ) {
        return false;
    }

    divider = ADC_FML_TIMER_CLOCK_HZ / requestedSampleRateHz;
    if (divider == 0U) {
        return false;
    }

    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);

    gAdcFrameReady = false;
    gAdcSampling = true;
    gAdcFrameLength = frameLength;
    gAdcActualSampleRateHz = ADC_FML_GetAchievableSampleRateHz(
        requestedSampleRateHz);

    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) &gAdcRawBuffer[0]);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, frameLength);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_DMA_DONE);
    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    DL_ADC12_enableDMA(ADC12_0_INST);
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_TimerG_setLoadValue(TIMER_0_INST, divider - 1U);
    DL_TimerG_setTimerCount(TIMER_0_INST, divider - 1U);
    DL_TimerG_startCounter(TIMER_0_INST);

    return true;
}

bool ADC_FML_IsFrameReady(void)
{
    return gAdcFrameReady;
}

const uint16_t *ADC_FML_GetFrameBuffer(void)
{
    return (const uint16_t *) gAdcRawBuffer;
}

uint32_t ADC_FML_GetFrameLength(void)
{
    return gAdcFrameLength;
}

uint32_t ADC_FML_GetActualSampleRateHz(void)
{
    return gAdcActualSampleRateHz;
}

bool ADC_FML_IsSampling(void)
{
    return gAdcSampling;
}

void ADC_FML_AbortFrame(void)
{
    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_DMA_DONE);
    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    gAdcSampling = false;
    gAdcFrameReady = false;
    gAdcFrameLength = 0U;
    gAdcActualSampleRateHz = 0U;
}

float ADC_FML_RawToVoltage(uint16_t raw)
{
    return ((float) raw * ADC_FML_REFERENCE_VOLTAGE) / ADC_FML_MAX_RAW_VALUE;
}

void ADC12_0_INST_IRQHandler(void)
{
    if (DualADCPhase_FML_OnAdc0Interrupt()) {
        return;
    }

    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
        case DL_ADC12_IIDX_DMA_DONE:
            if (gAdcSampling) {
                gAdcSampling = false;
                gAdcFrameReady = true;
                DL_TimerG_stopCounter(TIMER_0_INST);
                DL_ADC12_disableConversions(ADC12_0_INST);
                DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
            }
            break;
        default:
            break;
    }
}
