#include "API/ADC_API.h"

#include "BLL/ADC_BLL.h"
#include "BLL/FFT_BLL.h"
#include "FML/ADC_FML.h"
#include "FML/FFT_FML.h"

typedef enum {
    ADC_API_STATE_IDLE = 0,
    ADC_API_STATE_CAPTURING,
    ADC_API_STATE_PRINTING,
    ADC_API_STATE_DONE
} ADC_API_State;

static ADC_API_State gAdcApiState;

void ADC_API_Init(void)
{
    ADC_FML_Init();
    FFT_FML_Init();
    gAdcApiState = ADC_API_STATE_IDLE;
}

void ADC_API_Process(void)
{
    switch (gAdcApiState) {
        case ADC_API_STATE_IDLE:
            ADC_FML_StartFrame();
            gAdcApiState = ADC_API_STATE_CAPTURING;
            break;
        case ADC_API_STATE_CAPTURING:
            if (ADC_FML_IsFrameReady()) {
                gAdcApiState = ADC_API_STATE_PRINTING;
            }
            break;
        case ADC_API_STATE_PRINTING:
            (void) ADC_BLL_SendRawFrameAsVoltage(
                ADC_FML_GetFrameBuffer(), ADC_FML_GetFrameLength());
            (void) FFT_BLL_AnalyzeAndSendRawFrame(
                ADC_FML_GetFrameBuffer(), ADC_FML_GetFrameLength(),
                ADC_FML_SAMPLE_RATE_HZ);
            gAdcApiState = ADC_API_STATE_DONE;
            break;
        case ADC_API_STATE_DONE:
            break;
        default:
            gAdcApiState = ADC_API_STATE_DONE;
            break;
    }
}
