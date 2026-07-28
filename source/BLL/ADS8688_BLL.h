#ifndef ADS8688_BLL_H
#define ADS8688_BLL_H

#include <stdint.h>

#include "HDL/ADS8688.h"

/* Voltage is returned in microvolts to keep the capture path FPU-free. */
static inline int32_t ADS8688_BLL_CodeToMicrovolts(uint16_t code,
                                                     ADS8688_Range range)
{
    int32_t minimumMicrovolts;
    uint32_t spanMicrovolts;

    switch (range) {
        case ADS8688_RANGE_BIPOLAR_5V12:
            minimumMicrovolts = -5120000;
            spanMicrovolts = 10240000U;
            break;
        case ADS8688_RANGE_BIPOLAR_2V56:
            minimumMicrovolts = -2560000;
            spanMicrovolts = 5120000U;
            break;
        case ADS8688_RANGE_UNIPOLAR_10V24:
            minimumMicrovolts = 0;
            spanMicrovolts = 10240000U;
            break;
        case ADS8688_RANGE_UNIPOLAR_5V12:
            minimumMicrovolts = 0;
            spanMicrovolts = 5120000U;
            break;
        case ADS8688_RANGE_BIPOLAR_10V24:
        default:
            minimumMicrovolts = -10240000;
            spanMicrovolts = 20480000U;
            break;
    }

    return minimumMicrovolts + (int32_t)(((uint64_t)code * spanMicrovolts +
        32768ULL) / 65536ULL);
}

#endif
