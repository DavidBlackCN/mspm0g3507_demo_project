# Link Errors

Use this reference for undefined references, duplicate symbols, missing
generated functions, or an EIDE/CCS/CMake linker failure.

Start from the exact diagnostic. Identify the missing or duplicate symbol, then
inspect only:

1. Its declaration and expected implementation.
2. The active target source list or build rule.
3. The generated header and generated source when SysConfig owns the symbol.
4. The active linker inputs, map file, and generated library list.
5. The matching static library and SDK version, if the symbol is from DriverLib.

For EIDE, builder.params is the strongest evidence for the active source list,
output directory, compiler, and toolchain. Check whether the intended source was
omitted before changing include paths or linker flags. Inspect
source/device.lds.genlibs and the map only around the relevant library or
symbol; do not print or edit the complete generated files.

If generated code calls a DriverLib symbol that is absent from the linked SDK,
suspect an SDK/version mismatch. Compare the generated declaration, local
headers, library contents, and the SDK used by the project. Prefer moving to a
matching SDK or applying a documented, minimal compatibility change outside
generated files. Do not delete generated code merely to silence the linker.

For duplicate linker scripts or duplicate symbols, remove the duplicate input at
the active build-system source only after proving which rule introduces it.
Regenerate EIDE or CCS build data when it is tool-generated. Do not patch object
lists, generated makefiles, map files, or build output as a durable fix.
