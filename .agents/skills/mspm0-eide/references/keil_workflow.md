# Keil Workflow

Use this reference only when a Keil/uVision project and its *.uvprojx file are
the active project entrypoint.

Treat the project .syscfg, user sources, user headers, and the scatter file as
the relevant editable surfaces. Update the uVision project only when the
requested feature requires a real source, include-path, library, or target
change. Do not translate CCS defaults into a Keil project.

Treat Objects/, Listings/, *.uvoptx, build logs, maps, images, and generated
SysConfig files as inspection-only. The scatter file, not a CCS linker command
file, is the memory-layout source of truth.

Build through the configured uVision target. Keil does not require a CCS
targetConfigs/*.ccxml file. Before flashing or debugging, use the debugger
configured by the active uVision project and confirm it against the physical
probe. Do not reuse OpenOCD or CCS settings without evidence that the project
intentionally supports them.
