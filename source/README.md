# Source Directory Notes

This directory contains the active firmware source for the LCSC Tianmengxing MSPM0G3507 signal base project.

## Entry

`hello_world.c` is the firmware entry. Despite the historical filename, it is no longer a hello-world example. It currently starts `DAC8830Demo_API`.

## Layers

```text
API/  Runnable demos and task-level orchestration
BLL/  Formatting and business-level data handling
FML/  MSPM0 peripheral wrappers and algorithm modules
HDL/  External chip drivers and software SPI buses
```

## Generated Files

`ti_msp_dl_config.c` and `ti_msp_dl_config.h` are SysConfig-style board initialization files. They currently configure UART0, TIMG0, ADC0, DMA CH0, and PB22 LED support.

Regenerate them carefully because local bring-up edits are present.

