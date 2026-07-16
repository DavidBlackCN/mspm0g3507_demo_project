# SysConfig Core

Use this reference when a request changes pinmux, clocks, peripheral instances,
DMA, interrupt ownership, or generated initialization.

Treat the active project .syscfg file as the configuration source. Preserve its
existing metadata and comment form, including cli arguments, device, package,
product, and version information. Some templates use line comments for metadata;
do not convert them to block-comment syntax unless the surrounding file already
uses a valid block comment.

Work from local evidence:

1. Identify the active .syscfg rather than an SDK example or copied examples
   directory.
2. Find the nearest existing instance with the same peripheral and package.
3. Edit only the requested module, assignment, clock, or interrupt setting.
4. Inspect the generated ti_msp_dl_config.h for instances, pins, IRQs, DMA
   channels, and initialization function names.
5. Build or explicitly regenerate only when the task requires generated output.

Keep peripheral setup in SysConfig where it is supported. Put runtime behavior
in application code. Do not hand-initialize a peripheral that SysConfig already
owns unless the requested behavior cannot be represented and the reason is
clear.

For an unfamiliar field or enum, consult the current project first, then one
matching local example, the matching TI SDK module metadata, and finally
SysConfig output for the same device, package, and SDK. Do not copy a schema
from another device or tool version. Limit SDK searches to the relevant module
or one example; do not recursively dump the whole SDK.

For EIDE projects, the root .syscfg normally generates source/ti_msp_dl_config.c
and source/ti_msp_dl_config.h. Treat syscfg.sh as a manual helper. Prefer EIDE
Build/Rebuild; run the helper only when the user explicitly asks to regenerate
or a build diagnosis proves that it is necessary.

After a clock, pin, DMA, or interrupt change, check the generated header and
the application call site together. A generation warning is still a warning:
report it separately even if the build succeeds. A successful generated file or
build does not prove that the physical board uses the intended clock or pin.
