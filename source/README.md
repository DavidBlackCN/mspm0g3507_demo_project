# Source Directory Notes

This directory contains the active firmware source for the LCSC Tianmengxing MSPM0G3507 signal base project.

## Entry

`hello_world.c` is the firmware entry. Despite the historical filename, it is no longer a hello-world example. It currently runs only `ADS8688Demo_API`, which reads ADS8688 channel 1 through software SPI and prints the raw sample through UART0.

## Layers

```text
API/  Runnable demos and task-level orchestration
BLL/  Formatting and business-level data handling
FML/  MSPM0 peripheral wrappers and algorithm modules
HDL/  External chip drivers and software SPI buses
```

## Generated Files

`ti_msp_dl_config.c` and `ti_msp_dl_config.h` are generated from the root `.syscfg`. They configure UART0, TIMG0, ADC0, DMA CH0, PB22, TIMA0/PA12 frequency capture, and the TIMG7 frequency gate.

The active clock tree uses the board's 40 MHz HFXT on PA5/PA6 and SYSPLL for an 80 MHz CPU clock so frequency measurement does not depend on SYSOSC accuracy.

Regenerate them through SysConfig; do not edit the generated pair directly.

