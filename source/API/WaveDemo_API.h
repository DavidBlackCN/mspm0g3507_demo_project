#ifndef WAVE_DEMO_API_H
#define WAVE_DEMO_API_H

#include <stdint.h>

typedef enum {
    WAVE_DEMO_SINE = 0,
    WAVE_DEMO_SQUARE,
    WAVE_DEMO_TRIANGLE,
} WaveDemo_Waveform;

/* Start DAC0 on PA15 with a 1000 mVpp, 1 kHz sine wave. */
void WaveDemo_Init(void);

/*
 * vppMilliVolt is limited to 0..3300 mV (VDDA reference).
 * The DMA waveform uses 256 samples per cycle through 3906 Hz. Above that,
 * it automatically reduces to no fewer than 16 samples per cycle to keep the
 * DAC FIFO trigger at or below 1 MS/s; frequencyHz is limited to 1..62500 Hz.
 * Updating the waveform briefly stops TIMG6 and DMA_CH1, so it is not phase
 * continuous or glitch-free.
 */
void WaveDemo_Set(uint32_t vppMilliVolt, uint32_t frequencyHz,
                  WaveDemo_Waveform waveform);

/* Actual output frequency after timer-divider rounding, in mHz. */
uint32_t WaveDemo_GetFrequencyMilliHz(void);

/* Kept for the existing demo entry pattern; no foreground servicing is needed. */
void WaveDemo_Process(void);

#endif
