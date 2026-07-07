#ifndef FFT_BLL_H
#define FFT_BLL_H

#include <stdint.h>

int FFT_BLL_AnalyzeAndSendRawFrame(const uint16_t *raw, uint32_t len,
    uint32_t sample_rate_hz);

#endif
