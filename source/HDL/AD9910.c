#include "HDL/AD9910.h"

#define AD9910_RAM_DEFAULT_SAMPLES       (50U)
#define AD9910_RAM_MAX_SAMPLES            (1024U)
#define AD9910_TRIANGLE_RAM_RATE          (5U)
#define AD9910_RAM_POSITIVE_PHASE         (0x4000U)
#define AD9910_RAM_NEGATIVE_PHASE         (0xC000U)
#define AD9910_SERIAL_DELAY_CYCLES        (4U)

static void ad9910_delay_cycles(uint32_t cycles)
{
    if (cycles != 0U) {
        delay_cycles(cycles);
    }
}

static void ad9910_delay_ms(uint32_t milliseconds)
{
    while (milliseconds-- != 0U) {
        delay_cycles(CPUCLK_FREQ / 1000U);
    }
}

static void ad9910_set(GPIO_Regs *port, uint32_t pin)
{
    DL_GPIO_setPins(port, pin);
}

static void ad9910_clear(GPIO_Regs *port, uint32_t pin)
{
    DL_GPIO_clearPins(port, pin);
}

static void ad9910_csb_high(void)
{
    ad9910_set(AD9910_CSB_PORT, AD9910_CSB_PIN);
}

static void ad9910_csb_low(void)
{
    ad9910_clear(AD9910_CSB_PORT, AD9910_CSB_PIN);
}

static void ad9910_sclk_high(void)
{
    ad9910_set(AD9910_SCLK_PORT, AD9910_SCLK_PIN);
}

static void ad9910_sclk_low(void)
{
    ad9910_clear(AD9910_SCLK_PORT, AD9910_SCLK_PIN);
}

static void ad9910_sdio_high(void)
{
    ad9910_set(AD9910_SDIO_PORT, AD9910_SDIO_PIN);
}

static void ad9910_sdio_low(void)
{
    ad9910_clear(AD9910_SDIO_PORT, AD9910_SDIO_PIN);
}

static void ad9910_io_update(void)
{
    ad9910_clear(AD9910_IO_UPDATE_PORT, AD9910_IO_UPDATE_PIN);
    ad9910_delay_cycles(10U);
    ad9910_set(AD9910_IO_UPDATE_PORT, AD9910_IO_UPDATE_PIN);
    ad9910_delay_cycles(10U);
    ad9910_clear(AD9910_IO_UPDATE_PORT, AD9910_IO_UPDATE_PIN);
}

static void ad9910_write_byte(uint8_t data)
{
    uint8_t bit;

    ad9910_sclk_low();
    for (bit = 0U; bit < 8U; bit++) {
        if ((data & 0x80U) != 0U) {
            ad9910_sdio_high();
        } else {
            ad9910_sdio_low();
        }

        ad9910_delay_cycles(AD9910_SERIAL_DELAY_CYCLES);
        ad9910_sclk_high();
        ad9910_delay_cycles(AD9910_SERIAL_DELAY_CYCLES);
        ad9910_sclk_low();
        data <<= 1U;
    }
}

static void ad9910_write_u32(uint32_t data)
{
    ad9910_write_byte((uint8_t)(data >> 24U));
    ad9910_write_byte((uint8_t)(data >> 16U));
    ad9910_write_byte((uint8_t)(data >> 8U));
    ad9910_write_byte((uint8_t)data);
}

static uint32_t ad9910_frequency_to_ftw(uint32_t frequency_hz)
{
    uint64_t numerator = ((uint64_t)frequency_hz << 32U) +
                         (AD9910_SYSCLK_HZ / 2ULL);

    return (uint32_t)(numerator / AD9910_SYSCLK_HZ);
}

static uint16_t ad9910_phase_to_pow(uint16_t phase_degrees)
{
    return (uint16_t)(((uint32_t)(phase_degrees % 360U) * 65536UL + 180UL) /
                      360UL);
}

void AD9910_GPIO_Init(void)
{
    DL_GPIO_initDigitalOutput(AD9910_CSB_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_SCLK_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_SDIO_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_IO_UPDATE_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_MASTER_RESET_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_PROFILE0_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_PROFILE1_IOMUX);
    DL_GPIO_initDigitalOutput(AD9910_PROFILE2_IOMUX);

    ad9910_csb_high();
    ad9910_sclk_low();
    ad9910_sdio_low();
    ad9910_clear(AD9910_IO_UPDATE_PORT, AD9910_IO_UPDATE_PIN);
    ad9910_clear(AD9910_MASTER_RESET_PORT, AD9910_MASTER_RESET_PIN);
    ad9910_clear(AD9910_PROFILE0_PORT, AD9910_PROFILE0_PIN);
    ad9910_clear(AD9910_PROFILE1_PORT, AD9910_PROFILE1_PIN);
    ad9910_clear(AD9910_PROFILE2_PORT, AD9910_PROFILE2_PIN);

    DL_GPIO_enableOutput(AD9910_CSB_PORT, AD9910_CSB_PIN);
    DL_GPIO_enableOutput(AD9910_SCLK_PORT, AD9910_SCLK_PIN);
    DL_GPIO_enableOutput(AD9910_SDIO_PORT, AD9910_SDIO_PIN);
    DL_GPIO_enableOutput(AD9910_IO_UPDATE_PORT, AD9910_IO_UPDATE_PIN);
    DL_GPIO_enableOutput(AD9910_MASTER_RESET_PORT, AD9910_MASTER_RESET_PIN);
    DL_GPIO_enableOutput(AD9910_PROFILE0_PORT, AD9910_PROFILE0_PIN);
    DL_GPIO_enableOutput(AD9910_PROFILE1_PORT, AD9910_PROFILE1_PIN);
    DL_GPIO_enableOutput(AD9910_PROFILE2_PORT, AD9910_PROFILE2_PIN);
}

void AD9910_WriteRegister(uint8_t address, const uint8_t *data, uint8_t length)
{
    uint8_t index;

    if ((data == 0) || (length == 0U)) {
        return;
    }

    ad9910_csb_low();
    ad9910_write_byte(address);
    for (index = 0U; index < length; index++) {
        ad9910_write_byte(data[index]);
    }
    ad9910_csb_high();
}

void AD9910_Init(void)
{
    static const uint8_t cfr3[] = {0x25U, 0x0FU, 0x41U, 0x50U};
    static const uint8_t auxiliary_dac[] = {0x00U, 0x00U, 0x00U, 0x7FU};

    ad9910_set(AD9910_MASTER_RESET_PORT, AD9910_MASTER_RESET_PIN);
    ad9910_delay_ms(5U);
    ad9910_clear(AD9910_MASTER_RESET_PORT, AD9910_MASTER_RESET_PIN);
    ad9910_delay_ms(1U);

    AD9910_WriteRegister(0x02U, cfr3, sizeof(cfr3));
    AD9910_WriteRegister(0x03U, auxiliary_dac, sizeof(auxiliary_dac));
    ad9910_io_update();
}

void AD9910_SingleProfile_Init(void)
{
    static const uint8_t cfr1[] = {0x00U, 0x40U, 0x00U, 0x00U};
    static const uint8_t cfr2[] = {0x01U, 0x40U, 0x08U, 0x20U};

    AD9910_WriteRegister(0x00U, cfr1, sizeof(cfr1));
    AD9910_WriteRegister(0x01U, cfr2, sizeof(cfr2));
    ad9910_io_update();
}

void AD9910_ParallelProfile_Init(void)
{
    static const uint8_t cfr1[] = {0x00U, 0x40U, 0x00U, 0x00U};
    static const uint8_t cfr2[] = {0x01U, 0x40U, 0x08U, 0x30U};

    AD9910_WriteRegister(0x00U, cfr1, sizeof(cfr1));
    AD9910_WriteRegister(0x01U, cfr2, sizeof(cfr2));
    ad9910_io_update();
}

void AD9910_SingleProfile_Set(uint8_t profile, uint32_t frequency_hz,
                              uint16_t amplitude_code, uint16_t phase_degrees)
{
    uint8_t data[8];
    uint32_t ftw;
    uint16_t pow;

    if (profile > 7U) {
        return;
    }
    if (amplitude_code > AD9910_AMPLITUDE_CODE_MAX) {
        amplitude_code = AD9910_AMPLITUDE_CODE_MAX;
    }

    ftw = ad9910_frequency_to_ftw(frequency_hz);
    pow = ad9910_phase_to_pow(phase_degrees);
    data[0] = (uint8_t)(amplitude_code >> 8U);
    data[1] = (uint8_t)amplitude_code;
    data[2] = (uint8_t)(pow >> 8U);
    data[3] = (uint8_t)pow;
    data[4] = (uint8_t)(ftw >> 24U);
    data[5] = (uint8_t)(ftw >> 16U);
    data[6] = (uint8_t)(ftw >> 8U);
    data[7] = (uint8_t)ftw;

    AD9910_WriteRegister((uint8_t)(0x0EU + profile), data, sizeof(data));
    ad9910_io_update();
}

void AD9910_RamWave_Init(uint16_t amplitude_code, uint16_t sample_count,
                         uint16_t address_step_rate,
                         AD9910_RamWaveform waveform)
{
    static const uint8_t ram_load_cfr1[] = {0x60U, 0x41U, 0x00U, 0x00U};
    static const uint8_t ram_run_cfr1[] = {0xE0U, 0x41U, 0x00U, 0x00U};
    uint8_t ram_profile[8];
    uint16_t sample;
    uint16_t end_address;

    if (amplitude_code > AD9910_AMPLITUDE_CODE_MAX) {
        amplitude_code = AD9910_AMPLITUDE_CODE_MAX;
    }
    if (sample_count < 2U) {
        sample_count = 2U;
    } else if (sample_count > AD9910_RAM_MAX_SAMPLES) {
        sample_count = AD9910_RAM_MAX_SAMPLES;
    }
    if (address_step_rate == 0U) {
        address_step_rate = 1U;
    }

    end_address = sample_count - 1U;
    ram_profile[0] = 0x00U;
    ram_profile[1] = (uint8_t)(address_step_rate >> 8U);
    ram_profile[2] = (uint8_t)address_step_rate;
    ram_profile[3] = (uint8_t)(end_address >> 2U);
    ram_profile[4] = (uint8_t)((end_address & 0x03U) << 6U);
    ram_profile[5] = 0x00U;
    ram_profile[6] = 0x00U;
    ram_profile[7] = 0x04U;

    AD9910_WriteRegister(0x00U, ram_load_cfr1, sizeof(ram_load_cfr1));
    AD9910_WriteRegister(0x0EU, ram_profile, sizeof(ram_profile));
    ad9910_io_update();

    ad9910_csb_low();
    ad9910_write_byte(0x16U);
    for (sample = 0U; sample < sample_count; sample++) {
        int32_t value;
        uint16_t magnitude;
        uint16_t phase;
        uint32_t ram_word;

        if (waveform == AD9910_RAM_WAVE_SQUARE) {
            value = (sample < (sample_count / 2U)) ?
                -(int32_t)amplitude_code : (int32_t)amplitude_code;
        } else {
            int32_t scaled = (4L * (int32_t)amplitude_code * (int32_t)sample) /
                             (int32_t)sample_count;
            value = (sample < ((sample_count + 1U) / 2U)) ?
                -(int32_t)amplitude_code + scaled :
                (3L * (int32_t)amplitude_code) - scaled;
        }

        magnitude = (uint16_t)((value < 0) ? -value : value);
        phase = (value < 0) ? AD9910_RAM_NEGATIVE_PHASE :
                              AD9910_RAM_POSITIVE_PHASE;
        ram_word = ((uint32_t)phase << 16U) | ((uint32_t)magnitude << 2U);
        ad9910_write_u32(ram_word);
    }
    ad9910_csb_high();

    AD9910_WriteRegister(0x00U, ram_run_cfr1, sizeof(ram_run_cfr1));
    ad9910_io_update();
}

void AD9910_TriangleWave_Init(uint16_t amplitude_code)
{
    AD9910_RamWave_Init(amplitude_code, AD9910_RAM_DEFAULT_SAMPLES,
                        AD9910_TRIANGLE_RAM_RATE, AD9910_RAM_WAVE_TRIANGLE);
}

void AD9910_DrgTriangle_Init(uint16_t amplitude_code, uint16_t ramp_rate,
                             uint8_t dac_fsc_code)
{
    static const uint8_t drg_cfr1[] = {0x00U, 0x41U, 0x40U, 0x00U};
    static const uint8_t drg_cfr2[] = {0x01U, 0x6EU, 0x08U, 0x20U};
    uint8_t dac_control[] = {0x00U, 0x00U, 0x00U, dac_fsc_code};
    uint8_t drg_limit[8];
    uint8_t drg_step[8];
    uint8_t drg_rate[4];
    uint32_t upper_limit;
    uint32_t step_size;
    uint8_t index;

    if (amplitude_code > AD9910_AMPLITUDE_CODE_MAX) {
        amplitude_code = AD9910_AMPLITUDE_CODE_MAX;
    }
    if (ramp_rate == 0U) {
        ramp_rate = 1U;
    }

    upper_limit = (uint32_t)amplitude_code << 18U;
    step_size = (upper_limit + 25UL) / 50UL;
    upper_limit = step_size * 50UL;
    for (index = 0U; index < 4U; index++) {
        uint8_t shift = (uint8_t)(24U - (8U * index));
        drg_limit[index] = (uint8_t)(upper_limit >> shift);
        drg_limit[index + 4U] = 0U;
        drg_step[index] = (uint8_t)(step_size >> shift);
        drg_step[index + 4U] = drg_step[index];
    }
    drg_rate[0] = (uint8_t)(ramp_rate >> 8U);
    drg_rate[1] = (uint8_t)ramp_rate;
    drg_rate[2] = drg_rate[0];
    drg_rate[3] = drg_rate[1];

    AD9910_SingleProfile_Init();
    AD9910_SingleProfile_Set(0U, 0U, AD9910_AMPLITUDE_CODE_MAX, 90U);
    AD9910_WriteRegister(0x03U, dac_control, sizeof(dac_control));
    AD9910_WriteRegister(0x0BU, drg_limit, sizeof(drg_limit));
    AD9910_WriteRegister(0x0CU, drg_step, sizeof(drg_step));
    AD9910_WriteRegister(0x0DU, drg_rate, sizeof(drg_rate));
    AD9910_WriteRegister(0x00U, drg_cfr1, sizeof(drg_cfr1));
    AD9910_WriteRegister(0x01U, drg_cfr2, sizeof(drg_cfr2));
    ad9910_io_update();
}

void AD9910_SetProfile(uint8_t profile)
{
    if (profile > 7U) {
        return;
    }

    if ((profile & 0x01U) != 0U) {
        ad9910_set(AD9910_PROFILE0_PORT, AD9910_PROFILE0_PIN);
    } else {
        ad9910_clear(AD9910_PROFILE0_PORT, AD9910_PROFILE0_PIN);
    }
    if ((profile & 0x02U) != 0U) {
        ad9910_set(AD9910_PROFILE1_PORT, AD9910_PROFILE1_PIN);
    } else {
        ad9910_clear(AD9910_PROFILE1_PORT, AD9910_PROFILE1_PIN);
    }
    if ((profile & 0x04U) != 0U) {
        ad9910_set(AD9910_PROFILE2_PORT, AD9910_PROFILE2_PIN);
    } else {
        ad9910_clear(AD9910_PROFILE2_PORT, AD9910_PROFILE2_PIN);
    }
    ad9910_io_update();
}

void AD9910_Singal_Profile_Init(void)
{
    AD9910_SingleProfile_Init();
}

void AD9910_Parallel_Profile_Init(void)
{
    AD9910_ParallelProfile_Init();
}

void AD9910_Singal_Profile_Set(uint8_t profile, uint32_t frequency_hz,
                               uint16_t amplitude_code, uint16_t phase_degrees)
{
    AD9910_SingleProfile_Set(profile, frequency_hz, amplitude_code,
                             phase_degrees);
}

void Set_Profile(uint8_t profile)
{
    AD9910_SetProfile(profile);
}
