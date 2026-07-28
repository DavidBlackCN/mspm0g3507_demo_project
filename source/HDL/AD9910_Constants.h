#ifndef AD9910_CONSTANTS_H
#define AD9910_CONSTANTS_H

#include <stdint.h>

/* AD9910 amplitude scale factor is a 14-bit unsigned value. */
#define AD9910_AMPLITUDE_CODE_MAX             (0x3FFFU)

/*
 * These defaults come from the H750 reference board. Confirm the AD9910
 * module SYSCLK/PLL configuration and the analog output calibration before
 * using frequency or Vpp values as measurement references.
 */
#define AD9910_SYSCLK_HZ                       (1000000000ULL)
#define AD9910_OUTPUT_FULL_SCALE_MVPP          (7200U)
#define AD9910_OUTPUT_AMPLIFIER_GAIN           (10U)
#define AD9910_OUTPUT_DIRECT_FULL_SCALE_MVPP \
    (AD9910_OUTPUT_FULL_SCALE_MVPP / AD9910_OUTPUT_AMPLIFIER_GAIN)

#endif
