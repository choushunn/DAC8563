/*
 * cc_delay.h
 *
 *  Created on: Mar 21, 2025
 *      Author: SP
 */

#ifndef CC_DELAY_H_
#define CC_DELAY_H_

#include "stm32f7xx_hal.h"

/**
 * 微秒级延时函数
 *
 * 该函数通过配置SysTick定时器实现微秒级延时。
 * 它计算所需的时钟周期数，并使用SysTick定时器进行计数。
 * 在延时期间，CPU会处于等待状态，直到计数完成。
 *
 * @param us 延时时长（微秒）
 */
void delay_us(uint32_t us) {
    uint32_t ticks = us * (HAL_RCC_GetSysClockFreq() / 1000000); // 计算所需的时钟周期数
    SysTick->LOAD = ticks - 1; // 设置SysTick定时器的重装载值
    SysTick->VAL = 0; // 清零SysTick定时器的当前值
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk; // 启动SysTick定时器
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0)
        ; // 等待计数完成
    SysTick->CTRL = 0; // 禁用SysTick定时器
    SysTick->LOAD = 0; // 清零重装载值
    SysTick->VAL = 0; // 清零当前值
}

/**
 * 纳秒级延时函数
 *
 * 该函数通过使用DWT（Data Watchpoint and Trace）单元的循环计数器实现纳秒级延时。
 * 它首先启用循环计数器，然后等待计数值达到所需的时钟周期数。
 * 在延时期间，CPU会处于等待状态，直到计数完成。
 *
 * @param ns 延时时长（纳秒）
 */
void delay_ns(uint32_t ns) {
    DWT->CYCCNT = 0; // 清零循环计数器
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; // 启用循环计数器
    uint32_t cycles = ns * (HAL_RCC_GetSysClockFreq() / 1000000000); // 计算所需的时钟周期数
    while (DWT->CYCCNT < cycles)
        ; // 等待计数完成
    DWT->CTRL &= ~DWT_CTRL_CYCCNTENA_Msk; // 禁用循环计数器
}


#endif /* CC_DELAY_H_ */
