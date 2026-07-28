#ifndef AD9910_API_H
#define AD9910_API_H

#include <stdint.h>

typedef enum {
    AD9910_API_STATUS_OK = 0,
    AD9910_API_STATUS_ERROR
} AD9910_API_Status;

typedef enum {
    AD9910_API_WAVE_SINE = 0,
    AD9910_API_WAVE_TRIANGLE,
    AD9910_API_WAVE_SQUARE
} AD9910_API_Waveform;

void AD9910_API_Init(void);
void AD9910_API_OutputSine(uint32_t frequency_hz, uint32_t amplitude_mvpp);
void AD9910_output_sine(uint32_t frequency_hz, uint32_t amplitude_mvpp);
AD9910_API_Status AD9910_API_DirectMvppToAmplitudeCode(
    uint32_t amplitude_mvpp, uint16_t *amplitude_code);
AD9910_API_Status AD9910_API_StartSineByAmplitudeCode(
    uint32_t frequency_hz, uint16_t amplitude_code);
AD9910_API_Status AD9910_API_StartWaveform(AD9910_API_Waveform waveform,
                                            uint32_t frequency_hz,
                                            uint32_t amplitude_mvpp);

#endif
