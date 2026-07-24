---
name: mspm0-thd-measurement
description: Implement, review, build, flash, or hardware-validate the MSPM0G3507 ADC-based THD measurement firmware in this EIDE project. Use for THD algorithms, coherent ADC sampling, UART measurement commands, harmonic calculation, and low-amplitude/high-frequency validity diagnosis.
---

# MSPM0G3507 THD measurement

Treat the local project and `STATUS.md` as current truth. Read `references/implementation.md` before changing this path.

## Implement or change

1. Read `STATUS.md`, `GUIDE.md`, `empty_mspm0g3507.syscfg`, and `source/ti_msp_dl_config.h`; preserve uncommitted work.
2. Keep ADC/DMA/timer in `FML`, analysis and text formatting in `BLL`, command/state orchestration in `API`, and only `THD_API` in `hello_world.c`.
3. Keep capture asynchronous. Never print UART data from timer/DMA critical paths.
4. Use an integer number of samples per estimated period when possible. Do not silently change timer, DMA, or ADC ownership without SysConfig.
5. Report failure explicitly. A syntactically valid result is insufficient when an estimated fundamental differs materially from the expected source frequency.

## Verify

- Build with `Tools/build.ps1` only when requested; distinguish HEX generation from board proof.
- Flash only with explicit authorization and a verified CMSIS-DAP target.
- Use UART0 at 115200 8N1. Send `measure` and wait for a complete `RESULT`; prefer `Tools/serial_tool.py --wait-valid-result`.
- For a triangle check, compare like with like: current firmware integrates harmonics 2--5, whose ideal THD is 11.809%, not the all-harmonic triangle value.

## Diagnose low-level results

Treat `valid=1 flags=0x0000` as insufficient for a swept known-frequency test. Check `f_mHz`, ADC code span, clipping, source/load setting, analogue bandwidth, and ground. Do not report a coarse frequency mislock as a THD accuracy point.
