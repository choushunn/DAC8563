#include "cc_galvo.h"
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static GalvoPoint scan_buffer[SCAN_BUF_SIZE];
static volatile uint32_t scan_length;
static volatile uint32_t scan_index;
static volatile uint8_t scan_active;
static DAC8563_Config *galvo_dac;
static GalvoParams current_params;

static void write_point(uint32_t idx)
{
    DAC8563_SetChannelValue(galvo_dac, DAC_CHANNEL_A, scan_buffer[idx].ch1);
    DAC8563_SetChannelValue(galvo_dac, DAC_CHANNEL_B, scan_buffer[idx].ch2);
}

void Galvo_Init(DAC8563_Config *dac)
{
    galvo_dac = dac;
    scan_length = 0;
    scan_index = 0;
    scan_active = 0;

    current_params.dac = dac;
    current_params.mode = SCAN_MODE_STOP;
    current_params.amplitude_x = 10.0f;
    current_params.amplitude_y = 10.0f;
    current_params.freq_ratio = 1.0f;
    current_params.phase_shift = 0.0f;
    current_params.num_points = 1000;
    current_params.timer_period_us = 100;
    current_params.loop_enabled = 1;
}

void Galvo_SetParams(const GalvoParams *params)
{
    if (params == NULL) return;

    current_params.mode = params->mode;
    current_params.amplitude_x = params->amplitude_x;
    current_params.amplitude_y = params->amplitude_y;
    current_params.freq_ratio = params->freq_ratio;
    current_params.phase_shift = params->phase_shift;
    current_params.num_points = params->num_points;
    current_params.loop_enabled = params->loop_enabled;

    if (params->timer_period_us > 0) {
        current_params.timer_period_us = params->timer_period_us;
        Galvo_SetTimerPeriodUs(current_params.timer_period_us);
    }
}

const GalvoParams *Galvo_GetParams(void)
{
    return &current_params;
}

void Galvo_Start(void)
{
    if (scan_length == 0) return;
    scan_index = 0;
    scan_active = 1;
    TIM2->CNT = 0;
    TIM2->SR = 0;
    TIM2->DIER |= TIM_DIER_UIE;
    TIM2->CR1 |= TIM_CR1_CEN;
}

void Galvo_Stop(void)
{
    scan_active = 0;
    TIM2->DIER &= ~TIM_DIER_UIE;
    TIM2->CR1 &= ~TIM_CR1_CEN;
}

uint8_t Galvo_IsRunning(void)
{
    return scan_active;
}

void Galvo_SetTimerPeriodUs(uint32_t period_us)
{
    if (period_us < 10) period_us = 10;
    if (period_us > 100000) period_us = 100000;

    TIM2->CR1 &= ~TIM_CR1_CEN;
    TIM2->CNT = 0;
    TIM2->ARR = period_us - 1;
    current_params.timer_period_us = period_us;
}

uint8_t Galvo_GeneratePattern(void)
{
    switch (current_params.mode) {
        case SCAN_MODE_STOP:
            Galvo_Stop();
            return 1;
        case SCAN_MODE_RASTER:
            Galvo_GenerateRaster(current_params.amplitude_x, current_params.amplitude_y, 64, 64);
            break;
        case SCAN_MODE_CIRCULAR:
            Galvo_GenerateCircular(current_params.amplitude_x, current_params.num_points);
            break;
        case SCAN_MODE_LISSAJOUS:
            Galvo_GenerateLissajous(current_params.amplitude_x, current_params.amplitude_y,
                current_params.freq_ratio, current_params.phase_shift, current_params.num_points);
            break;
        case SCAN_MODE_DIAGONAL:
            Galvo_GenerateDiagonal(current_params.amplitude_x, current_params.num_points);
            break;
        case SCAN_MODE_SPIRAL:
            Galvo_GenerateSpiral(current_params.amplitude_x, current_params.num_points);
            break;
        case SCAN_MODE_CONSTANT:
            Galvo_GenerateConstant(current_params.amplitude_x, current_params.amplitude_y);
            break;
        case SCAN_MODE_RAMP:
            Galvo_GenerateRamp(current_params.amplitude_x, current_params.amplitude_y, 0.5f);
            break;
        default:
            return 0;
    }
    return 1;
}

void Galvo_GenerateConstant(float voltage_x, float voltage_y)
{
    uint16_t val_x = DAC8563_ConvertVoltageToValue(galvo_dac, voltage_x);
    uint16_t val_y = DAC8563_ConvertVoltageToValue(galvo_dac, voltage_y);

    DAC8563_SetChannelValue(galvo_dac, DAC_CHANNEL_A, val_x);
    DAC8563_SetChannelValue(galvo_dac, DAC_CHANNEL_B, val_y);

    scan_length = 1;
    scan_buffer[0].ch1 = val_x;
    scan_buffer[0].ch2 = val_y;
    current_params.mode = SCAN_MODE_CONSTANT;
}

void Galvo_GenerateRaster(float amp_x, float amp_y, uint32_t x_steps, uint32_t y_steps)
{
    uint32_t total = x_steps * y_steps;
    if (total > SCAN_BUF_SIZE || x_steps == 0 || y_steps == 0) {
        float ratio = (float)x_steps / (float)y_steps;
        x_steps = (uint32_t)(sqrtf((float)SCAN_BUF_SIZE * ratio));
        if (x_steps == 0) x_steps = 1;
        y_steps = SCAN_BUF_SIZE / x_steps;
        if (y_steps == 0) y_steps = 1;
        total = x_steps * y_steps;
    }

    uint32_t idx = 0;
    for (uint32_t iy = 0; iy < y_steps && idx < total; iy++) {
        for (uint32_t ix = 0; ix < x_steps && idx < total; ix++) {
            float vx = -amp_x + (2.0f * amp_x * ix) / (x_steps - 1);
            float vy = -amp_y + (2.0f * amp_y * iy) / (y_steps - 1);
            scan_buffer[idx].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
            scan_buffer[idx].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
            idx++;
        }
    }
    scan_length = idx;
}

void Galvo_GenerateCircular(float amp, uint32_t points)
{
    if (points > SCAN_BUF_SIZE) points = SCAN_BUF_SIZE;
    if (points < 4) points = 4;

    for (uint32_t i = 0; i < points; i++) {
        float angle = 2.0f * (float)M_PI * i / points;
        float vx = amp * cosf(angle);
        float vy = amp * sinf(angle);
        scan_buffer[i].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
        scan_buffer[i].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
    }
    scan_length = points;
}

void Galvo_GenerateLissajous(float amp_x, float amp_y, float ratio, float phase, uint32_t points)
{
    if (points > SCAN_BUF_SIZE) points = SCAN_BUF_SIZE;
    if (points < 4) points = 4;

    for (uint32_t i = 0; i < points; i++) {
        float angle = 2.0f * (float)M_PI * i / points;
        float vx = amp_x * sinf(angle);
        float vy = amp_y * sinf(ratio * angle + phase);
        scan_buffer[i].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
        scan_buffer[i].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
    }
    scan_length = points;
}

void Galvo_GenerateDiagonal(float amp, uint32_t points)
{
    if (points > SCAN_BUF_SIZE) points = SCAN_BUF_SIZE;
    if (points < 2) points = 2;

    for (uint32_t i = 0; i < points; i++) {
        float t = 2.0f * (i / (float)points) - 1.0f;
        float vx = amp * t;
        float vy = amp * t;
        scan_buffer[i].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
        scan_buffer[i].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
    }
    scan_length = points;
}

void Galvo_GenerateSpiral(float amp, uint32_t points)
{
    if (points > SCAN_BUF_SIZE) points = SCAN_BUF_SIZE;
    if (points < 4) points = 4;

    for (uint32_t i = 0; i < points; i++) {
        float r = amp * (i / (float)points);
        float angle = 2.0f * (float)M_PI * 5 * i / points;
        float vx = r * cosf(angle);
        float vy = r * sinf(angle);
        scan_buffer[i].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
        scan_buffer[i].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
    }
    scan_length = points;
}

void Galvo_GenerateRamp(float volt_min, float volt_max, float step)
{
    if (step <= 0.0f) step = 0.5f;
    if (volt_min >= volt_max) {
        float t = volt_min;
        volt_min = volt_max;
        volt_max = t;
    }

    uint32_t count = 0;
    for (float vx = volt_min; vx <= volt_max + step * 0.5f; vx += step) {
        for (float vy = volt_min; vy <= volt_max + step * 0.5f; vy += step) {
            if (count >= SCAN_BUF_SIZE) {
                scan_length = count;
                return;
            }
            scan_buffer[count].ch1 = DAC8563_ConvertVoltageToValue(galvo_dac, vx);
            scan_buffer[count].ch2 = DAC8563_ConvertVoltageToValue(galvo_dac, vy);
            count++;
        }
    }
    scan_length = count;
}

void Galvo_TimerIRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) == 0) return;
    TIM2->SR = ~TIM_SR_UIF;

    if (!scan_active || scan_length == 0) return;

    write_point(scan_index);

    scan_index++;
    if (scan_index >= scan_length) {
        if (current_params.loop_enabled) {
            scan_index = 0;
        } else {
            scan_active = 0;
            TIM2->CR1 &= ~TIM_CR1_CEN;
        }
    }
}
