#include "FML/ADC_FML.h"

#include "ti_msp_dl_config.h"

static volatile uint16_t gAdcRawBuffer[ADC_FML_FRAME_LENGTH];
static volatile bool gAdcFrameReady;
static volatile bool gAdcSampling;

void ADC_FML_Init(void)
{
    gAdcFrameReady = false;
    gAdcSampling = false;

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID,
        (uint32_t) DL_ADC12_getMemResultAddress(
            ADC12_0_INST, ADC12_0_ADCMEM_0));

    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
}

void ADC_FML_StartFrame(void)
{
    DL_TimerG_stopCounter(TIMER_0_INST);
    DL_ADC12_disableConversions(ADC12_0_INST);

    gAdcFrameReady = false;
    gAdcSampling = true;

    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) &gAdcRawBuffer[0]);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_FML_FRAME_LENGTH);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_ADC12_clearInterruptStatus(ADC12_0_INST, DL_ADC12_INTERRUPT_DMA_DONE);
    NVIC_ClearPendingIRQ(ADC12_0_INST_INT_IRQN);
    DL_ADC12_enableDMA(ADC12_0_INST);
    DL_ADC12_enableConversions(ADC12_0_INST);
    DL_TimerG_setTimerCount(TIMER_0_INST, TIMER_0_INST_LOAD_VALUE);
    DL_TimerG_startCounter(TIMER_0_INST);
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
    return ADC_FML_FRAME_LENGTH;
}

float ADC_FML_RawToVoltage(uint16_t raw)
{
    return ((float) raw * ADC_FML_REFERENCE_VOLTAGE) / ADC_FML_MAX_RAW_VALUE;
}

void ADC12_0_INST_IRQHandler(void)
{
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
