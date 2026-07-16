# CMake And OpenOCD Workflow

Use this reference when CMakeLists.txt, a CMake preset, and an OpenOCD
configuration are the active project workflow.

Treat the root CMake files, declared toolchain file, and project OpenOCD
configuration as the configuration source. Build through the existing build
directory and target. Do not create a new build directory or invent a compiler
path when the project already declares a preset or toolchain.

Keep generated build directories, object files, maps, firmware outputs, and
generated SysConfig files inspection-only. Check the selected target and actual
linker input before changing CMake flags.

Use the project-provided OpenOCD interface and target configuration when
available. MSPM0 frequently requires an OpenOCD build with TI MSPM0 support;
an unrelated installation can fail before it ever reaches firmware validation.
Treat a message such as no matching CMSIS-DAP device as an adapter-discovery
problem, not a SysConfig or application failure.

Before programming, identify the connected probe and confirm that the selected
OpenOCD configuration targets that probe. For actual flash, verification, retry,
and target-lock rules, read flash_openocd.md.
