# EIDE Build

Use this reference for a VSCode Embedded IDE build, generation, compiler-path,
or linker problem.

Recognize the workflow from .eide/eide.yml and
build/<target>/builder.params. The latter records the active target, source
list, output directory, compiler family, actual GNU Arm toolchain location, and
often the EIDE builder location. Treat these as project evidence, not values to
replace casually.

Use EIDE Build or Rebuild first when the user is working in VSCode. For a
command-line diagnosis, reuse the generated command shape:

    unify_builder.exe -p build/<target>/builder.params --no-color

When builder.params declares EIDE_BUILDER_DIR, use its unify_builder.exe rather
than guessing a global installation path. Do not rewrite EIDE toolchain paths
to make an ad hoc terminal command work. If the command-line builder is
unavailable, ask for the EIDE build log.

Editable surfaces normally include the root .syscfg and application files under
source or include. Generated or tool-owned surfaces include build/,
builder.params, compile_commands.json, source/ti_msp_dl_config.*, and the
generated linker and option files under source. Read them to diagnose names,
libraries, and linker inputs; do not patch them as a normal fix.

The community MSPM0G3507 template can include a large copied examples directory.
It is reference material, not an additional application target. Do not let its
.syscfg files or sources influence active-project detection.

For errors after a SysConfig change, first compare the edited .syscfg, the
generated header, and the EIDE source list. For unresolved symbols, continue
with link_errors.md. For flashing, keep the configured uploader explicit and
use flash_openocd.md only when OpenOCD is the selected backend.
