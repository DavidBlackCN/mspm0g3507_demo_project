# Dual ADC Phase Measurement

## Hardware Connection

```text
PA25 / ADC0 CH2 <- channel 1, reference signal
PA17 / ADC1 CH2 <- channel 2, signal under test
GND             <- common signal ground
```

Both ADC inputs are unipolar and must remain in the 0 V to 3.3 V range. A
bipolar source, including a direct DDS output, requires a suitable analog
front end that provides DC bias, gain or attenuation, and input protection.

## API Use

The phase task is intentionally not enabled by `source/hello_world.c`. To run
the one-shot phase measurement task, replace the active task calls with:

```c
#include "API/Phase_API.h"

Phase_API_Init();
while (1) {
    Phase_API_Process();
}
```

The task captures a 1 MS/s discovery frame from both ADCs, estimates frequency
from channel 1, selects a timer-realizable near-coherent frame, then fits the
fundamental of both channels. UART0 uses 115200 8N1 and sends a nonblocking
VOFA CSV result. If the UART TX ring is temporarily full, the API retains the
completed result and retries from the foreground state machine:

```text
30.125,10000.000,1.000,0.998
```

The four columns are `phase_deg`, `frequency_hz`, `channel1_vpp_v`, and
`channel2_vpp_v`. Invalid measurements also keep this four-column numeric
format: the first value is `-999.000` and the second value is an error code:
`1` capture start, `2` discovery error, `3` discovery timeout, `4` analysis
error, or `5` coherent-frame timeout.

`phase_deg` is defined as phase(channel 2 / PA17) minus phase(channel 1 /
PA25), normalized to `(-180, 180]` degrees. The present implementation targets
1 kHz to 100 kHz sine-like signals. Its analog-path phase calibration table is
not yet established, so equal-source calibration and board-level verification
are required before using the result as an accuracy claim.

## Resource Ownership

The task owns ADC0, ADC1, TIMG0, DMA_CH0, and DMA_CH2 while a frame is active.
It must not run with `ADC_API`, `FFTMeasure_API`, or `THD_API`, which share
ADC0, TIMG0, and DMA_CH0. DAC0/TIMG6/DMA_CH1 and the AD9910 GPIO interface are
not directly used by this task.
