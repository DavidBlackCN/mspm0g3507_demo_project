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
 * 256 DAC updates are emitted per cycle; frequencyHz is limited to 1..3906 Hz
 * so the external DAC trigger does not exceed 1 MS/s. Shape/Vpp updates rewrite only the
 * repeating DMA source buffer; DMA_CH1 remains enabled during the update.
 */
void WaveDemo_Set(uint32_t vppMilliVolt, uint32_t frequencyHz,
                  WaveDemo_Waveform waveform);

/* Actual output frequency after timer-divider rounding, in mHz. */
uint32_t WaveDemo_GetFrequencyMilliHz(void);

/* Kept for the existing demo entry pattern; no foreground servicing is needed. */
void WaveDemo_Process(void);

#endif
