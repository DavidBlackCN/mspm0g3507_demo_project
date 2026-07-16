# DriverLib Runtime Rules

Use this reference when changing C/C++ runtime behavior, interrupts, timing,
clocks, or an external-module driver.

Call the local generated SysConfig initialization function before using a
generated peripheral. Read ti_msp_dl_config.h for its exact spelling and use
the local macros for ports, pins, instances, IRQs, DMA channels, and capture
indexes. Do not copy names from an example unless the current header defines
them.

Keep pinmux, clocks, peripheral initialization, DMA setup, and interrupt
ownership in .syscfg where the tool supports them. Use DriverLib in application
code for runtime behavior. Avoid direct register configuration unless the user
requests it or DriverLib cannot express the operation and the reason is clear.

For an interrupt handler:

- Clear or consume the relevant event.
- Do the minimum work needed to record state.
- Use volatile only for data shared with non-interrupt code.
- Move parsing, delays, formatted I/O, slow buses, and control work to a main
  loop or task.

For a periodic timer, let SysConfig own the timer instance, mode, event, clock,
and pinmux. In application code, enable the generated IRQ, start the counter,
handle the generated timer event, and keep the ISR short. Recheck generated
load values after any CPU-clock change.

If FreeRTOS is present, map the existing task, queue, notification, and ISR
boundaries before editing. Do not add a blocking call to an ISR or replace an
existing synchronization pattern merely to resemble an example. Confirm whether
the requested period belongs to hardware timing, an RTOS task, a trigger chain,
or polling.

Use generated CPU and timer clock values after every clock-tree change.
delay_cycles depends on CPUCLK, so treat it as a smoke-test convenience; use a
timer or the existing scheduler for real timing. Do not copy a clock tree,
solver line, or delay value across projects without verifying the local
device, package, generated header, and clock tree.

For sensors, displays, motor drivers, servos, radios, and custom modules,
obtain the datasheet or wiring table, supply and logic levels, protocol,
address/mode/reset pins, and required timing before writing a driver. If
firmware evidence looks sound but behavior fails, investigate power, ground,
level shifting, pull-ups, module mode, address pins, chip select, TX/RX
crossover, and test procedure before rewriting the application.
