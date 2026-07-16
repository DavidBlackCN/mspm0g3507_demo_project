# Timer Capture And Edge Counting

Use this reference for timer input capture, frequency measurement, period
measurement, pulse counting, or switching between low-frequency capture and
high-frequency edge counting.

Start with the signal, timer clock, mode, prescaler, counter width, expected
frequency range, and the acceptable resolution and latency. A CCP input is
synchronized to TIMCLK, so a pulse must satisfy the timer-clock sampling
requirements. Do not assume a capture setup can observe arbitrarily narrow
pulses.

When one timer supports both low-frequency capture and high-frequency edge
counting, validate the entire timer configuration on every mode switch. Changing
only the count mode is not enough: a prescaler chosen for long low-frequency
periods can cap the high-frequency input range. Calculate the timer clock after
all dividers, the counter overflow interval, capture quantization, and the
maximum edge rate that the input path can sustain.

A prior MSPM0 project observed missed counts near 156.25 kHz with a heavily
prescaled TIMA0 input. Treat that as a project-specific warning, not a universal
chip limit. Recalculate using the current CPU/timer clock and the actual signal
path. For a 1 MHz requirement, a high-frequency mode often needs a much faster
timer clock or no prescaling.

Reconfigure a live timer in a deliberate order:

1. Stop the counter.
2. Disable its interrupt sources and clear pending flags.
3. Gate or disable the timer clock if the device sequence requires it.
4. Set clock, divider, mode, capture/count inputs, and period values.
5. Reinitialize the peripheral as required by the local DriverLib setup.
6. Re-enable the clock, clear flags again, enable interrupts, and start.

Keep capture ISRs short. Store timestamps or counts in volatile state and do
calculation or display work outside the ISR. After changing the clock tree,
rebuild, inspect the generated timer values, and reset the board before treating
the measurement as valid.
