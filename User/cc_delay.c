#include "cc_delay.h"

static uint8_t dwt_initialized;

static void dwt_init(void)
{
    if (dwt_initialized) return;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    dwt_initialized = 1;
}

void delay_us(uint32_t us)
{
    dwt_init();
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (HAL_RCC_GetSysClockFreq() / 1000000);
    while ((DWT->CYCCNT - start) < ticks);
}

void delay_ns(uint32_t ns)
{
    dwt_init();
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = ns * (HAL_RCC_GetSysClockFreq() / 1000000000);
    while ((DWT->CYCCNT - start) < ticks);
}
