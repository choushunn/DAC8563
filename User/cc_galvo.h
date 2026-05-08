#ifndef CC_GALVO_H_
#define CC_GALVO_H_

#include "main.h"
#include "cc_DAC8563.h"

#define SCAN_BUF_SIZE   4096

typedef enum {
    SCAN_MODE_STOP      = 0,
    SCAN_MODE_RASTER    = 1,
    SCAN_MODE_CIRCULAR  = 2,
    SCAN_MODE_LISSAJOUS = 3,
    SCAN_MODE_DIAGONAL  = 4,
    SCAN_MODE_SPIRAL    = 5,
    SCAN_MODE_CONSTANT  = 6,
    SCAN_MODE_RAMP      = 7,
} ScanMode;

typedef struct {
    uint16_t ch1;
    uint16_t ch2;
} GalvoPoint;

typedef struct {
    DAC8563_Config *dac;
    ScanMode mode;
    float amplitude_x;
    float amplitude_y;
    float freq_ratio;
    float phase_shift;
    uint32_t num_points;
    uint32_t timer_period_us;
    uint8_t loop_enabled;
} GalvoParams;

void Galvo_Init(DAC8563_Config *dac);
void Galvo_SetParams(const GalvoParams *params);
const GalvoParams *Galvo_GetParams(void);
uint8_t Galvo_GeneratePattern(void);
void Galvo_Start(void);
void Galvo_Stop(void);
uint8_t Galvo_IsRunning(void);
void Galvo_SetTimerPeriodUs(uint32_t period_us);
void Galvo_TimerIRQHandler(void);

void Galvo_GenerateConstant(float voltage_x, float voltage_y);
void Galvo_GenerateRaster(float amp_x, float amp_y, uint32_t x_steps, uint32_t y_steps);
void Galvo_GenerateCircular(float amp, uint32_t points);
void Galvo_GenerateLissajous(float amp_x, float amp_y, float ratio, float phase, uint32_t points);
void Galvo_GenerateDiagonal(float amp, uint32_t points);
void Galvo_GenerateSpiral(float amp, uint32_t points);
void Galvo_GenerateRamp(float volt_min, float volt_max, float step);

#endif
