# Implemented THD path

- Entry: `source/hello_world.c` calls `THD_API_Init()` and `THD_API_Process()`.
- `THD_API` runs coarse/fine captures and owns `help/version/status/measure/result/harmonics/wave/abort` plus timeout.
- `ADC_FML` uses ADC0/PA25, TIMER0, DMA CH0; maximum rate is 4 MS/s from 40 MHz.
- `FFT_FML` estimates the fundamental using 25%/75% hysteretic upward crossings and calculates 1--5 harmonic powers.
- `THD_BLL` computes `sqrt(sum(U2..U5 squared))/U1`, emits integer fields, and checks span, clipping, frequency range, missing fundamental, acquisition failure, and abort.

```text
coarse: 4096 samples at 1 MS/s
fine:   requested min(40 * f0, 4 MS/s), quantized to timer rate;
        length chosen as whole cycles, at most 2048 samples
```

```text
RESULT id=<n> valid=<0|1> f_mHz=<mHz> thd_milli_pct=<0.001 %>
       fs_hz=<Hz> capture_ms=<ms> flags=0xNNNN adc_min=<code> adc_max=<code>
HARMONICS id=<n> ratio_ppm=<U1>,<U2>,<U3>,<U4>,<U5>
```

The direct CFFT uses a Hann window for spectrum inspection. THD uses the coherent/synchronous path; do not mix their amplitude-calibration assumptions.
