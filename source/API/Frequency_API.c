#include "API/Frequency_API.h"

#include "BLL/Frequency_BLL.h"

static uint32_t gLastPrintedSequence;

void Frequency_API_Init(void)
{
    Frequency_BLL_Init();
    gLastPrintedSequence = 0U;
    (void) Frequency_BLL_SendBootMessage();
}

void Frequency_API_Process(void)
{
    Frequency_BLL_Process();

    Frequency_BLL_Result result;
    if (Frequency_BLL_GetResult(&result) &&
        (result.sequence != gLastPrintedSequence)) {
        gLastPrintedSequence = result.sequence;
        (void) Frequency_BLL_SendResult(&result);
    }
}

bool Frequency_API_GetResult(Frequency_API_Result *result)
{
    Frequency_BLL_Result bllResult;

    if ((result == 0) || !Frequency_BLL_GetResult(&bllResult)) {
        return false;
    }

    result->frequencyMilliHz = bllResult.frequencyMilliHz;
    result->sequence = bllResult.sequence;
    result->mode = bllResult.mode;
    result->valid = bllResult.valid;
    return true;
}
