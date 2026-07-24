#include "API/ADC_API.h"

#include "FML/ADC_FML.h"
#include "FML/USART_FML.h"
#include <stdio.h>

#define ADC_API_DIAG_SAMPLE_RATE_HZ (1000000U)
#define ADC_API_DIAG_SAMPLE_COUNT   (1024U)

typedef enum {
    ADC_API_STATE_IDLE = 0,
    ADC_API_STATE_CAPTURING,
    ADC_API_STATE_PRINTING,
    ADC_API_STATE_DONE
} ADC_API_State;

static ADC_API_State gAdcApiState;
static uint32_t gAdcApiPrintIndex;

void ADC_API_Init(void)
{
    ADC_FML_Init();
    Usart_Init();
    gAdcApiPrintIndex = 0U;
    gAdcApiState = ADC_API_STATE_IDLE;
}

void ADC_API_Process(void)
{
    switch (gAdcApiState) {
        case ADC_API_STATE_IDLE:
            (void) Usart_Send_Computer(
                "ADC_BEGIN requested_hz=1000000 samples=1024 unit=raw_code\r\n");
            if (ADC_FML_StartFrame(ADC_API_DIAG_SAMPLE_RATE_HZ,
                    ADC_API_DIAG_SAMPLE_COUNT)) {
                gAdcApiState = ADC_API_STATE_CAPTURING;
            } else {
                (void) Usart_Send_Computer("ADC_ERROR start_frame_failed\r\n");
                gAdcApiState = ADC_API_STATE_DONE;
            }
            break;
        case ADC_API_STATE_CAPTURING:
            if (ADC_FML_IsFrameReady()) {
                char message[80];

                (void) snprintf(message, sizeof(message),
                    "ADC_READY actual_hz=%lu samples=%lu\r\n",
                    (unsigned long) ADC_FML_GetActualSampleRateHz(),
                    (unsigned long) ADC_FML_GetFrameLength());
                (void) Usart_Send_Computer(message);
                gAdcApiPrintIndex = 0U;
                gAdcApiState = ADC_API_STATE_PRINTING;
            }
            break;
        case ADC_API_STATE_PRINTING:
            if (gAdcApiPrintIndex < ADC_FML_GetFrameLength()) {
                char message[40];
                const uint16_t *frame = ADC_FML_GetFrameBuffer();

                (void) snprintf(message, sizeof(message), "%lu,%u\r\n",
                    (unsigned long) gAdcApiPrintIndex,
                    frame[gAdcApiPrintIndex]);
                (void) Usart_Send_Computer(message);
                gAdcApiPrintIndex++;
            } else {
                (void) Usart_Send_Computer("ADC_END samples=1024\r\n");
                gAdcApiState = ADC_API_STATE_DONE;
            }
            break;
        case ADC_API_STATE_DONE:
            break;
        default:
            gAdcApiState = ADC_API_STATE_DONE;
            break;
    }
}
