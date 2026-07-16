# CCS Workflow

Use this reference only when the active project is Code Composer Studio or CCS
Theia and contains its own project metadata or targetConfigs/*.ccxml.

Edit the .syscfg, user sources, user headers, and project settings only when a
request truly requires a build-configuration change. Treat Debug/ and Release/
generated SysConfig sources, device options, linker scripts, makefiles, object
files, maps, and .out images as inspection-only.

Use the generated CCS build flow when it exists. Do not expect its Debug
makefiles in an EIDE, Keil, or CMake project. If a CCS build rule includes the
same linker command file twice, regenerate the build data in CCS before trying a
manual workaround.

Use a targetConfigs/*.ccxml file only for CCS/DSLite/DSS operations. It selects
the physical probe and must match the connected hardware. A valid build says
nothing about whether a J-Link, XDS110, or another probe can flash it.

For CCS-DSS actions, read debug_ccs_dss.md. For a user who actually works in
EIDE with DAPLink, do not switch to CCS merely because an old CCS file is
present.
