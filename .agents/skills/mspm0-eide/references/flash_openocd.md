# OpenOCD Flash

Use this reference when the selected backend is OpenOCD, normally with EIDE and
DAPLink/CMSIS-DAP.

First detect the connected probe with the packaged read-only detector or the
user's established hardware information. Confirm the project uploader,
interface configuration, target configuration, and program image. Stop and ask
when no probe is detected, several probes are visible, or project configuration
conflicts with the physical probe.

Prefer EIDE's configured Flash action for an EIDE project. For a command-line
diagnosis, reuse its project OpenOCD configuration and a built image under
build/<target>. The bundled openocd_debug.py helper can inspect, flash, or run
to a symbol, but do not invoke it for an ordinary source-only change.

Use an MSPM0-capable OpenOCD installation. The usual explicit ingredients are a
CMSIS-DAP/DAPLink interface configuration, an MSPM0 target configuration, and a
single intended .elf, .hex, or .bin image. Supply a base address for a raw .bin
when required. Choose the image explicitly if more than one build output exists.

Keep operations serial: do not run a second OpenOCD, GDB, IDE upload, or helper
against the same probe. A flash operation should write, verify, reset, and run
only when the user requested programming. Do not disable verification unless the
user accepts that risk.

Treat adapter discovery, transport, target access, and verification failures as
different problems. Retry a flaky connection only after reconnecting and, when
appropriate, lowering adapter speed. Do not automatically unlock, mass erase,
factory reset, or recover a protected target. Stop and ask for the user's known
manual recovery procedure.

Flash-tool success proves only that the tool reported success. Confirm board
behavior separately through the requested serial, logic, visual, or instrument
observation.
