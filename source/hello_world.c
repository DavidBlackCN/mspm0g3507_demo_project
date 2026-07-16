#include "API/Frequency_API.h"
#include "ti_msp_dl_config.h"

int main(void)
{
    SYSCFG_DL_init();
    Frequency_API_Init();

    while (1) {
        Frequency_API_Process();
    }
}
