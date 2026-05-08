/*
 * cc_DAC8563.h
 *
 *  Created on: Mar 22, 2025
 *      Author: SP
 */

#ifndef CC_DAC8563_H_
#define CC_DAC8563_H_

#include "main.h"  // Ensure this includes the STM32 HAL header files
#include "math.h"

/**
 * DAC8563配置结构体
 */
typedef struct {
    SPI_HandleTypeDef *hspi;  // SPI句柄指针
    GPIO_TypeDef *cs_port;  // CS引脚所在的GPIO端口
    uint16_t cs_pin;  // CS引脚号
    float vref;  // 参考电压值
} DAC8563_Config;
#define M_PI 3.1415926
// DAC8563 命令字节定义
#define DAC8563_CMD_SETA              0x00  // 设置通道A
#define DAC8563_CMD_SETB              0x01  // 设置通道B
#define DAC8563_CMD_SET_ALL           0x07  // 设置通道B
#define DAC8563_CMD_SETA_UPDATE_ALL   0x10  // 设置通道A并更新
#define DAC8563_CMD_SETB_UPDATE_ALL   0x11  // 设置通道B并更新
#define DAC8563_CMD_SETA_UPDATEA      0x18  // 设置通道A并更新
#define DAC8563_CMD_SETB_UPDATEB      0x19  // 设置通道B并更新
#define DAC8563_CMD_UPDATE_ALL        0x0F  // 更新所有通道
#define DAC8563_CMD_GAIN              0x02  // 设置增益
#define DAC8563_CMD_PWR               0x20  // 使能DAC通道
#define DAC8563_CMD_RESET             0x28  // 复位寄存器
#define DAC8563_CMD_LDAC_DIS          0x30  // 禁用LDAC
#define DAC8563_CMD_INTERNAL_REF      0x38  // 设置内部参考电压

// DAC8563 数据字节定义
#define DAC8563_DATA_GAIN_B2_A2       0x0000  // 增益设置：通道B x2，通道A x2
#define DAC8563_DATA_GAIN_B2_A1       0x0001  // 增益设置：通道B x2，通道A x1
#define DAC8563_DATA_GAIN_B1_A2       0x0002  // 增益设置：通道B x1，通道A x2
#define DAC8563_DATA_GAIN_B1_A1       0x0003  // 增益设置：通道B x1，通道A x1
#define DAC8563_DATA_PWR_UP_A         0x0001  // 使能DAC通道A
#define DAC8563_DATA_PWR_UP_B         0x0002  // 使能DAC通道B
#define DAC8563_DATA_PWR_UP_ALL       0x0003  // 使能DAC通道A和B
#define DAC8563_DATA_PWR_DOWN_A       0x0011  // 禁用DAC通道A
#define DAC8563_DATA_PWR_DOWN_B       0x0012  // 禁用DAC通道B
#define DAC8563_DATA_PWR_DOWN_ALL     0x0013  // 禁用DAC通道A和B
#define DAC8563_DATA_RESET            0x0001  // 复位寄存器
#define DAC8563_DATA_LDAC_DIS         0x0003  // 禁用LDAC
#define DAC8563_DATA_INTERNAL_REF_EN  0x0001  // 使能内部参考电压
#define DAC8563_DATA_INTERNAL_REF_DIS 0x0000  // 禁用内部参考电压

void DAC8563_Init(DAC8563_Config *dac, SPI_HandleTypeDef *hspi, GPIO_TypeDef *cs_port, uint16_t cs_pin, float vref);
void DAC8563_WriteCommandData(DAC8563_Config *dac, uint8_t command, uint16_t data);
void DAC8563_DisableChannel(DAC8563_Config *dac, uint8_t channel);

void DAC8563_SetChannelValue(DAC8563_Config *dac, uint8_t channel, uint16_t value);
void DAC8563_SetChannelVoltage(DAC8563_Config *dac, uint8_t channel, float voltage);
uint16_t DAC8563_ConvertVoltageToValue(DAC8563_Config *dac, float voltage);

void DAC8563_SineWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay);
void DAC8563_SawtoothWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay);
void DAC8563_TriangleWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay, float dutyCycle);
void DAC8563_SquareWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay, float dutyCycle);
void DAC8563_NegativeSawtoothWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay);
void DAC8563_NoiseWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay);
void DAC8563_GenerateVoltageSweep(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, float voltageMin, float voltageMax, float voltageStep,
        uint32_t delay);
void DAC8563_GenerateLissajous(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, float amplitude1, float amplitude2, float frequencyRatio,
        float phaseShift, uint32_t size, uint32_t delay);
void DAC8563_GenerateScanImage(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, uint8_t scanType, uint32_t size, float amplitude, uint32_t delay);

#endif /* CC_DAC8563_H_ */
