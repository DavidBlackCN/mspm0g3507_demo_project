---
name: mspm0-eide
description: TI MSPM0 firmware development rules centered on VSCode Embedded IDE (EIDE), GNU Arm Embedded Toolchain, SysConfig, DriverLib, OpenOCD, and DAPLink/CMSIS-DAP. Use when inspecting or changing an MSPM0 project, editing .syscfg or DriverLib C/C++, building an EIDE project, resolving EIDE link errors, flashing or debugging an MSPM0 board, or working with an LCKFB Tianmengxing MSPM0G3507 board. Also route CCS, Keil, and CMake projects to their matching workflow reference when those files are the active project entrypoint.
---

# MSPM0 EIDE

Use the local project as the source of truth. Start with the files relevant to
the request; do not load unrelated IDE, probe, or SDK material.

## Non-Negotiable Rules

- Treat .syscfg as the source for pinmux, clocks, peripheral instances,
  interrupts, DMA ownership, and generated initialization.
- Edit application sources and the requested .syscfg surface. Do not
  hand-edit SysConfig or build outputs: ti_msp_dl_config.*, linker scripts,
  object files, maps, firmware images, generated makefiles, or build folders.
- Read the local generated header before using instance, pin, IRQ, DMA, or
  initialization names. Use its exact SYSCFG_DL_init() spelling and macros.
- Preserve SysConfig metadata, including cli arguments, version, device,
  package, and product arguments.
- Do not invent SysConfig fields, enum values, devices, packages, board names,
  SDK/tool versions, compiler paths, or probe settings. Verify them locally.
- Keep unrelated code and user changes intact. Change the smallest surface
  that completes the request.
- Do not change the device, SDK, compiler, IDE, uploader, or debug probe
  without explicit user approval.
- Report SysConfig warnings separately from generation or build success.
- Report source, generation, build, flash-tool, and observed-hardware results
  as distinct validation levels. Do not claim board behavior without observing it.
- Before flashing or intrusive debugging, identify the physical probe. Stop and
  ask when it is unknown, ambiguous, or conflicts with project configuration.

## Project Discovery

For a VSCode Embedded IDE project, recognize .eide/eide.yml or
build/<target>/builder.params. Treat the root .syscfg and application sources as
editable. In the common MSPM0G3507 template, treat source/ti_msp_dl_config.*,
source/device_linker.lds, source/device.opt, and source/device.lds.genlibs as
generated or tool-owned.

Prefer EIDE Build/Rebuild and its configured GNU Arm toolchain. Reuse the
toolchain and output paths in builder.params; do not guess a compiler path.
Treat syscfg.sh as a manual regeneration helper, not an ordinary development
step. Ignore an EIDE template's copied examples directory unless the user asks
to inspect it.

For another project type, select its actual entrypoint instead: CCS
targetConfigs/*.ccxml, Keil *.uvprojx, or CMakeLists.txt. Do not require a CCS
.ccxml for an EIDE/OpenOCD, Keil, or CMake workflow.

## Conditional Checks

Run scripts/check_syscfg.py <project> only when first examining an unfamiliar
MSPM0 project, changing .syscfg, clocks, pins, interrupts, DMA, or peripheral
ownership, or when the user requests generation, build, flash, or debug.

For explanations, code review, documentation, algorithm changes, and a known
local fix unrelated to SysConfig, inspect only the requested files. Do not run
the checker by default.

Use --brief for a fast project summary, --json for tools, --commands only when
command suggestions are useful, and --probe only for flash/debug work. Probe
detection is read-only; it is not permission to program the target.

## Task Routing

| Request | First action | Read only if needed |
| --- | --- | --- |
| Explain, review, or report | Read relevant source/config | None |
| C/C++ or DriverLib behavior | Inspect local macros, ISR, ownership | references/driverlib_runtime_rules.md |
| Pins, clocks, DMA, or SysConfig | Inspect .syscfg and generated header | references/syscfg_core.md |
| Timer capture or edge counting | Inspect timer clock and mode | references/timer_capture_and_count.md |
| EIDE build or link failure | Inspect builder.params, log, map/genlibs | references/eide_build.md or references/link_errors.md |
| CCS project | Inspect project and .ccxml entrypoints | references/ccs_workflow.md |
| Keil project | Inspect the .uvprojx entrypoint | references/keil_workflow.md |
| CMake project | Inspect CMakeLists.txt and preset | references/cmake_openocd.md |
| Tianmengxing board symptom | Check pins, clock, and board evidence | references/tianmengxing_hardware.md |
| OpenOCD flash | Detect and confirm probe | references/flash_openocd.md |
| CCS-DSS debug | Confirm .ccxml and probe | references/debug_ccs_dss.md |
| Package an example | Inspect the selected project surface | references/example_packaging.md |

Read at most one reference for ordinary source work. Flash and complicated
debug sessions may require one workflow reference plus one backend reference.

## Focused Evidence

Limit searches to the project module or one official example. Do not recursively
scan an entire SDK, documentation tree, or build directory. Use targeted globs,
result limits, and local context around a symbol. For a link error, inspect the
missing symbol, the active map/genlibs data, and the actual static library
before searching farther.

For unfamiliar SysConfig schema, consult evidence in this order: the current
project, one matching local example, the matching SDK module metadata, then
SysConfig output. Do not copy fields across devices, packages, or SDK versions.

## Hardware Boundaries

For external modules, obtain the wiring or datasheet, supply and logic levels,
protocol, address/mode/reset pins, and timing requirements before writing a
driver. When firmware evidence is sound but behavior fails, explicitly check
power, ground, wiring, pull-ups, level shifting, module mode, and the test
method.

For Tianmengxing-specific pins, clocks, HFXT, UART, PWM, or reset behavior,
read references/tianmengxing_hardware.md. Keep the board caveat visible when
the user chooses a special pin.
