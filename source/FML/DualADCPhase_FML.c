#include "FML/DualADCPhase_FML.h"

#include "ti_msp_dl_config.h"

static volatile uint16_t gChannel1Buffer[DUAL_ADC_PHASE_FML_FRAME_LENGTH]
    __attribute__((aligned(4)));
static volatile uint16_t gChannel2Buffer[DUAL_ADC_PHASE_FML_FRAME_LENGTH]
    __attribute__((aligned(4)));
static volatile bool gAdc0Done;
static volatile bool gAdc1Done;
static volatile bool gFrameReady;
static volatile bool gSampling;
static uint32_t gFrameLength;
static uint32_t gActualSampleRateHz;

static void dual_adc_phase_stop_capture(void)
{
    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);
    DL_ADC12_disableConversions(ADC12_1_INST);
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_disableChannel(DMA, DMA_ADC1_CHAN_ID);
}

static void dual_adc_phase_finish_if_ready(void)
{
    if (gSampling && gAdc0Done && gAdc1Done) {
        dual_adc_phase_stop_capture();
        gSampling = false;
        gFrameReady = true;
    }
}

void DualADCPhase_FML_Init(void)
{
    gAdc0Done = false;
    gAdc1Done = false;
    gFrameReady = false;
    gSampling = false;
    gFrameLength = 0U;
    gActualSampleRateHz = 0U;

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID,
        (uint32_t)DL_ADC12_getMemResultAddress(ADC12_0_INST,
            ADC12_0_ADCMEM_0));
    DL_DMA_setSrcAddr(DMA, DMA_ADC1_CHAN_ID,
        (uint32_t)DL_ADC12_getMemResultAddress(ADC12_1_INST,
            ADC12_1_ADCMEM_0));

    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(ADC12_1_INST_INT_IRQN);
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    NVIC_EnableIRQ(ADC12_1_INST_INT_IRQN);
}

bool DualADCPhase_FML_StartFrame(uint32_t requestedSampleRateHz,
    uint32_t frameLength)
{
    uint32_t divider;

    if (gSampling || frameLength == 0U ||
        frameLength > DUAL_ADC_PHASE_FML_FRAME_LENGTH ||
        requestedSampleRateHz < DUAL_ADC_PHASE_FML_MIN_SAMPLE_RATE_HZ ||
        requestedSampleRateHz > DUAL_ADC_PHASE_FML_MAX_SAMPLE_RATE_HZ) {
        return false;
    }

    divider = DUAL_ADC_PHASE_FML_TIMER_CLOCK_HZ / requestedSampleRateHz;
    if (divider == 0U) {
        return false;
    }

    dual_adc_phase_stop_capture();
    gAdc0Done = false;
    gAdc1Done = false;
    gFrameReady = false;
    gFrameLength = frameLength;
    gActualSampleRateHz = DUAL_ADC_PHASE_FML_TIMER_CLOCK_HZ / divider;

    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gChannel1Buffer[0]);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, frameLength);
    DL_DMA_setDestAddr(DMA, DMA_ADC1_CHAN_ID, (uint32_t)&gChannel2Buffer[0]);
    DL_DMA_setTransferSize(DMA, DMA_ADC1_CHAN_ID, frameLength);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_enableChannel(DMA, DMA_ADC1_CHAN_ID);

    DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_DMA_DONE);
    DL_ADC12_clearInterruptStatus(ADC12_1_INST, DL_ADC12_INTERRUPT_DMA_DONE);
    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(ADC12_1_INST_INT_IRQN);
    DL_ADC12_enableDMA(ADC12_0_INST);
    DL_ADC12_enableDMA(ADC12_1_INST);
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_ADC12_enableConversions(ADC12_1_INST);
    DL_TimerG_setLoadValue(TIMER_0_INST, divider - 1U);
    DL_TimerG_setTimerCount(TIMER_0_INST, divider - 1U);

    gSampling = true;
    DL_TimerG_startCounter(TIMER_0_INST);
    return true;
}

bool DualADCPhase_FML_IsFrameReady(void)
{
    return gFrameReady;
}

bool DualADCPhase_FML_IsSampling(void)
{
    return gSampling;
}

void DualADCPhase_FML_AbortFrame(void)
{
    dual_adc_phase_stop_capture();
    gAdc0Done = false;
    gAdc1Done = false;
    gFrameReady = false;
    gSampling = false;
    gFrameLength = 0U;
    gActualSampleRateHz = 0U;
}

uint32_t DualADCPhase_FML_GetFrameLength(void)
{
    return gFrameLength;
}

uint32_t DualADCPhase_FML_GetActualSampleRateHz(void)
{
    return gActualSampleRateHz;
}

const uint16_t *DualADCPhase_FML_GetChannel1Buffer(void)
{
    return (const uint16_t *)gChannel1Buffer;
}

const uint16_t *DualADCPhase_FML_GetChannel2Buffer(void)
{
    return (const uint16_t *)gChannel2Buffer;
}

bool DualADCPhase_FML_OnAdc0Interrupt(void)
{
    if (!gSampling) {
        return false;
    }

    if (DL_ADC12_getPendingInterrupt(ADC12_0_INST) == DL_ADC12_IIDX_DMA_DONE) {
        gAdc0Done = true;
        dual_adc_phase_finish_if_ready();
    }
    return true;
}

void ADC12_1_INST_IRQHandler(void)
{
    if (DL_ADC12_getPendingInterrupt(ADC12_1_INST) == DL_ADC12_IIDX_DMA_DONE) {
        if (gSampling) {
            gAdc1Done = true;
            dual_adc_phase_finish_if_ready();
        }
    }
}
