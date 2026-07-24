---
name: econtest-thd-sweep-report
description: Safely run an econtest signal-generator and MSPM0 UART THD sweep, wait for each valid device result before switching points, reject false frequency locks, and generate a traceable Markdown accuracy report. Use for SDG6000X/SDG6000X-E triangle or sine THD validation and test-report generation.
---

# Econtest THD sweep and report

Read `references/workflow.md` before using instruments. Use `econtest-signal-bench` for generator/scope work and `mspm0-thd-measurement` for firmware changes.

## Execute a sweep

1. Confirm the chain, common ground, ADC range, generator load, scope probe, and authorization to enable output.
2. With output OFF, configure and read back waveform, frequency, amplitude, offset, symmetry, and `HZ`/`50` load.
3. Enable only the intended output, send UART `measure`, and wait for a complete `RESULT valid=1` and `flags=0x0000` line. Do not use a fixed delay.
4. Disable and read back the output before the next point. On timeout, instrument error, or unexpected output state, mark the point inconclusive.
5. Explicitly turn both channels OFF and independently read them back at the end. Preserve raw UART rows and scope evidence.

## Judge and report

Require UART `valid=1`, zero flags, reported frequency within a declared tolerance (1% default), no clipping, and credible ADC span. Never include a frequency-mislocked point in error statistics.

Create a UTF-8 CSV, then run:

```powershell
python .agents/skills/econtest-thd-sweep-report/scripts/generate_thd_report.py `
  --input results.csv --output THD_REPORT.md --theory-milli-pct 11809
```

Add the chain, settings, source/scope evidence, theoretical definition, rejected points, and final OFF readback. A theoretical generator comparison is not a calibrated THD reference without a traceable source harmonic specification or independent THD reading.
