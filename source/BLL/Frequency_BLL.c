#include "BLL/Frequency_BLL.h"

#include "FML/USART_FML.h"
#include <stdio.h>

#define FREQUENCY_LOW_STEP_MILLIHZ  (500UL)
#define FREQUENCY_HIGH_STEP_MILLIHZ (10000UL)
#define FREQUENCY_MIN_MILLIHZ       (1000UL)
#define FREQUENCY_MAX_MILLIHZ       (1000000000UL)

static Frequency_BLL_Result gResult;
static uint32_t gLastSequence;

static uint32_t frequency_round_to_step(uint32_t value, uint32_t step)
{
    return ((value + (step / 2U)) / step) * step;
}

void Frequency_BLL_Init(void)
{
    gResult.frequencyMilliHz = 0U;
    gResult.sequence = 0U;
    gResult.mode = FREQUENCY_FML_MODE_CAPTURE;
    gResult.valid = false;
    gLastSequence = 0U;
    Frequency_FML_Init();
}

void Frequency_BLL_Process(void)
{
    Frequency_FML_Sample sample;

    if (!Frequency_FML_GetSample(&sample) ||
        (sample.sequence == gLastSequence)) {
        return;
    }

    gLastSequence = sample.sequence;
    gResult.sequence = sample.sequence;
    gResult.mode = sample.mode;
    gResult.valid = sample.valid;
    if (!sample.valid ||
        (sample.frequencyMilliHz < FREQUENCY_MIN_MILLIHZ) ||
        (sample.frequencyMilliHz > FREQUENCY_MAX_MILLIHZ)) {
        gResult.valid = false;
        gResult.frequencyMilliHz = 0U;
    } else if (sample.mode == FREQUENCY_FML_MODE_CAPTURE) {
        gResult.frequencyMilliHz = frequency_round_to_step(
            sample.frequencyMilliHz, FREQUENCY_LOW_STEP_MILLIHZ);
    } else {
        gResult.frequencyMilliHz = frequency_round_to_step(
            sample.frequencyMilliHz, FREQUENCY_HIGH_STEP_MILLIHZ);
    }
}

bool Frequency_BLL_GetResult(Frequency_BLL_Result *result)
{
    if (result == 0) {
        return false;
    }

    *result = gResult;
    return true;
}

int Frequency_BLL_SendBootMessage(void)
{
    return Usart_Send_Computer("frequency demo boot, input=PA12\r\n");
}

int Frequency_BLL_SendResult(const Frequency_BLL_Result *result)
{
    char message[64];
    const char *mode;
    int length;

    if (result == 0) {
        return -1;
    }

    mode = (result->mode == FREQUENCY_FML_MODE_CAPTURE) ?
        "capture" : "gated";
    if (!result->valid) {
        length = snprintf(message, sizeof(message),
            "frequency=invalid mode=%s\r\n", mode);
    } else {
        uint32_t hz = result->frequencyMilliHz / 1000U;
        uint32_t milliHz = result->frequencyMilliHz % 1000U;
        length = snprintf(message, sizeof(message),
            "frequency=%lu.%03lu Hz mode=%s\r\n",
            (unsigned long) hz, (unsigned long) milliHz, mode);
    }

    if ((length <= 0) || (length >= (int) sizeof(message))) {
        return -1;
    }
    return Usart_Send_Computer(message);
}
