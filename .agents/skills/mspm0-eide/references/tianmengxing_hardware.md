# Tianmengxing MSPM0G3507 Hardware

Use this reference only when the board is explicitly the LCKFB Tianmengxing
MSPM0G3507 or when its documented pin and clock behavior is relevant.

The board documentation marks A21, A23, A02, A18, A10, and A11 as special
pins. Generated files may spell them PA21, PA23, PA02, PA18, PA10, and PA11.
When choosing pins for ordinary GPIO, UART, PWM, SPI, I2C, or timer work,
prefer another valid pin. If the user explicitly chooses one, or an existing
project already uses it, keep the board caveat visible and do not silently move
the assignment.

Validated board observations are evidence for this board, not universal MSPM0
facts. PB22 is the onboard LED. An 80 MHz configuration previously used a
40 MHz HFXT on PA5/PA6, SYSPLL, and a 4 MHz MFCLK for UART. Confirm the local
generated CPU clock, HFXT pin assignments, and clock tree rather than copying
those values into another project.

SysConfig may generate while warning that an HFXT solution changed. Report that
warning and inspect the generated HFXT and CPU-clock macros. A successful build
does not prove the external oscillator is running. For frequency measurement,
investigate the reference clock before changing only the calculation formula.

After changing the clock tree, perform a system or board reset before judging
timing. A past test ran near the old 32 MHz timing after a plain load and began
behaving correctly after reset. Treat this as a reset-state clue, not a reason
to add arbitrary delays.

For connected UART modules, verify crossed TX/RX, common ground, supply and
logic levels, and occupied serial ports. For PWM or timer tests, verify the
actual output pin and polarity with appropriate hardware observation before
claiming success.
