#include "API/DAC8830Demo_API.h"
#include "ti_msp_dl_config.h"

int main(void)
{
    SYSCFG_DL_init();
    DAC8830Demo_Init();

    while (1) {
        DAC8830Demo_Process();
    }
}
