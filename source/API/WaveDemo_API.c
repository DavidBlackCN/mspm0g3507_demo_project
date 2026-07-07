#include "API/WaveDemo_API.h"

#include "BLL/USART_BLL.h"
#include "FML/USART_FML.h"
#include "ti_msp_dl_config.h"
#include <stdint.h>

#define WAVE_DEMO_SAMPLE_DELAY_MS (1U)
#define WAVE_DEMO_TABLE_LEN       (64U)
#define WAVE_DEMO_OFFSET_V        (1.65f)
#define WAVE_DEMO_AMPLITUDE_V     (1.0f)

static const float gSineTable[WAVE_DEMO_TABLE_LEN] = {
    0.000000f, 0.098017f, 0.195090f, 0.290285f, 0.382683f, 0.471397f,
    0.555570f, 0.634393f, 0.707107f, 0.773010f, 0.831470f, 0.881921f,
    0.923880f, 0.956940f, 0.980785f, 0.995185f, 1.000000f, 0.995185f,
    0.980785f, 0.956940f, 0.923880f, 0.881921f, 0.831470f, 0.773010f,
    0.707107f, 0.634393f, 0.555570f, 0.471397f, 0.382683f, 0.290285f,
    0.195090f, 0.098017f, 0.000000f, -0.098017f, -0.195090f, -0.290285f,
    -0.382683f, -0.471397f, -0.555570f, -0.634393f, -0.707107f, -0.773010f,
    -0.831470f, -0.881921f, -0.923880f, -0.956940f, -0.980785f, -0.995185f,
    -1.000000f, -0.995185f, -0.980785f, -0.956940f, -0.923880f, -0.881921f,
    -0.831470f, -0.773010f, -0.707107f, -0.634393f, -0.555570f, -0.471397f,
    -0.382683f, -0.290285f, -0.195090f, -0.098017f
};

static uint32_t gSineIndex;

static void wave_demo_delay_ms(uint32_t ms)
{
    while (ms-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

void WaveDemo_Init(void)
{
    gSineIndex = 0U;
}

void WaveDemo_Process(void)
{
    float value = WAVE_DEMO_OFFSET_V +
        (WAVE_DEMO_AMPLITUDE_V * gSineTable[gSineIndex]);

    Usart_Send_Float_Line(value);

    gSineIndex++;
    if (gSineIndex >= WAVE_DEMO_TABLE_LEN) {
        gSineIndex = 0U;
    }

    wave_demo_delay_ms(WAVE_DEMO_SAMPLE_DELAY_MS);
}

