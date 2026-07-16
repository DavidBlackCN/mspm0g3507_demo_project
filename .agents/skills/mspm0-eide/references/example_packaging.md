# Example Packaging

Use this reference only when extracting a reusable skill example or applying an
existing packaged example to a project.

Keep an example compact: one example .syscfg, manifest metadata, a short
README, and only the source files that demonstrate the requested feature. Do
not copy a complete IDE project, build outputs, generated SysConfig files, SDK
trees, or probe configuration unless the example cannot be understood without a
small declared dependency.

Capture examples from a real, working project with the packaged capture script
when possible. State the board, device/package, SDK/tool version, clock,
peripheral ownership, pins, and validation level in the manifest or README.
Mark a pattern as source/build verified or hardware observed; do not imply that
every board or SDK variant was tested.

When applying an example, copy only the relevant .syscfg fields, local generated
name expectations, and application pattern. Preserve the destination project's
directory layout and ownership boundaries. Do not create BSP, app, or other
folders solely because the example used them. Prefer a matching local SDK
example when the packaged one differs in device, package, peripheral, or SDK.
