# CCS-DSS Debug

Use this reference only when the user explicitly wants CCS Debug Server
Scripting, CCS Theia, or UniFlash debug support and an active .ccxml target
configuration matches the connected probe.

CCS-DSS is separate from EIDE/OpenOCD. Do not use it as the default for an EIDE
project with DAPLink/CMSIS-DAP. It requires the CCS scripting runtime, a valid
targetConfigs/*.ccxml file, and a built program image when loading firmware.

Confirm the probe before connecting. Debug commands can halt the CPU and disturb
real-time control, motor, power, or safety-sensitive behavior. Warn the user
before using breakpoints, reset, register inspection, or program load on such a
target. Prefer logging or non-intrusive observation when it answers the question.

Use symbol loading rather than programming when firmware is already on the
board and only source-level information is needed. Prefer a symbol breakpoint
before a source-line breakpoint; a source line may not map to executable code.
If a line breakpoint fails, report that precisely and retry only with a nearby
executable line, symbol, or known address.

Do not use DSS to overwrite firmware the user did not ask to replace. Stop when
the .ccxml conflicts with the connected probe, a target may be locked, or the
project appears to be using EIDE/OpenOCD instead.
