/*
 * cc_DAC8563.c
 *
 *  Created on: Mar 22, 2025
 *      Author: SP
 */

#include "cc_DAC8563.h"

/**
 * DAC8563初始化函数
 *
 * @param dac DAC8563设备结构体指针
 * @param hspi SPI句柄指针
 * @param cs_port CS引脚所在的GPIO端口
 * @param cs_pin CS引脚号
 * @param vref 参考电压值
 */
void DAC8563_Init(DAC8563_Config *dac, SPI_HandleTypeDef *hspi, GPIO_TypeDef *cs_port, uint16_t cs_pin, float vref) {
    dac->hspi = hspi;  // 保存SPI句柄
    dac->cs_port = cs_port;  // 保存CS引脚所在的GPIO端口
    dac->cs_pin = cs_pin;  // 保存CS引脚号
    dac->vref = vref;  // 保存参考电压值

    // 使用默认设置初始化DAC8563
    // 复位所有寄存器
    DAC8563_WriteCommandData(dac, DAC8563_CMD_RESET, DAC8563_DATA_RESET);
    // 使能DAC通道A和B
    DAC8563_WriteCommandData(dac, DAC8563_CMD_PWR, DAC8563_DATA_PWR_UP_ALL);
    // 使能内部参考电压
    DAC8563_WriteCommandData(dac, DAC8563_CMD_INTERNAL_REF,
    DAC8563_DATA_INTERNAL_REF_EN);
    // 设置增益
    DAC8563_WriteCommandData(dac, DAC8563_CMD_GAIN, DAC8563_DATA_GAIN_B2_A2);
    // 禁用LDAC
    DAC8563_WriteCommandData(dac, DAC8563_CMD_LDAC_DIS, DAC8563_DATA_LDAC_DIS);
}

/**
 * 向DAC8563写入命令和数据
 *
 * @param dac DAC8563设备结构体指针
 * @param command 命令字节
 * @param data 数据字节
 */
void DAC8563_WriteCommandData(DAC8563_Config *dac, uint8_t command, uint16_t data) {
    uint8_t txData[3];  // 定义一个3字节的数组用于存储要发送的数据
    txData[0] = command;  // 第一个字节为命令字节
    txData[1] = (data >> 8) & 0xFF;  // 第二个字节为数据的高8位
    txData[2] = data & 0xFF;  // 第三个字节为数据的低8位
    // 拉低LATCH引脚
    // TODO:LATCH 引脚的作用是什么？
//    HAL_GPIO_WritePin(LATCH_GPIO_Port, LATCH_Pin, GPIO_PIN_RESET);
    // 拉低片选信号
    HAL_GPIO_WritePin(dac->cs_port, dac->cs_pin, GPIO_PIN_RESET);
    // 通过SPI发送数据
    HAL_SPI_Transmit(dac->hspi, txData, sizeof(txData), HAL_MAX_DELAY);
    // 拉高片选信号
    HAL_GPIO_WritePin(dac->cs_port, dac->cs_pin, GPIO_PIN_SET);
    // 拉高LATCH引脚
//    HAL_GPIO_WritePin(LATCH_GPIO_Port, LATCH_Pin, GPIO_PIN_SET);
}

/**
 * 禁用DAC通道
 *
 * @param dac DAC8563设备结构体指针
 * @param channel 通道号（1或2）
 */
void DAC8563_DisableChannel(DAC8563_Config *dac, uint8_t channel) {
    switch (channel) {
        case 0:  // 如果是通道1
            DAC8563_WriteCommandData(dac, DAC8563_CMD_PWR,
            DAC8563_DATA_PWR_DOWN_ALL);  // 禁用通道AB
            break;
        case 1:  // 如果是通道1
            DAC8563_WriteCommandData(dac, DAC8563_CMD_PWR,
            DAC8563_DATA_PWR_DOWN_A);  // 禁用通道A
            break;
        case 2:  // 如果是通道2
            DAC8563_WriteCommandData(dac, DAC8563_CMD_PWR,
            DAC8563_DATA_PWR_DOWN_B);  // 禁用通道B
            break;
        default:  // 默认情况下
            break;
    }
}
/**
 * 设置DAC通道的值
 *
 * @param dac DAC8563设备结构体指针
 * @param channel 通道号（1或2）
 * @param value 要设置的值
 */
void DAC8563_SetChannelValue(DAC8563_Config *dac, uint8_t channel, uint16_t value) {
    switch (channel) {
        case 1:  // 如果是通道1
            DAC8563_WriteCommandData(dac, DAC8563_CMD_SETA_UPDATEA, value); // 使用通道1的命令字节写入数据
            break;
        case 2:  // 如果是通道2
            DAC8563_WriteCommandData(dac, DAC8563_CMD_SETB_UPDATEB, value); // 使用通道2的命令字节写入数据
            break;
        default:  // 默认情况下
            break;
    }
}

/**
 * 设置DAC通道的电压
 *
 * @param dac DAC8563设备结构体指针
 * @param channel 通道号（1或2）
 * @param voltage 要设置的电压值
 */
void DAC8563_SetChannelVoltage(DAC8563_Config *dac, uint8_t channel, float voltage) {
    uint16_t dacValue = DAC8563_ConvertVoltageToValue(dac, voltage); // 将电压值转换为DAC值
    DAC8563_SetChannelValue(dac, channel, dacValue);  // 设置通道的值
}

/**
 * 将单极性电压转换为DAC值
 *
 * @param dac DAC8563设备结构体指针
 * @param voltage 要转换的电压值
 * @return 转换后的DAC值
 */
uint16_t DAC8563_ConvertVoltageToValue(DAC8563_Config *dac, float voltage) {
    // return (uint16_t)((voltage / (2 * dac->vref)) * 65535);
    // 电压范围为 -vref 到 vref，转换公式为：(voltage + vref) / (2 * vref) * 65535
    return (uint16_t) (((voltage + dac->vref) / (2 * dac->vref)) * 65535);
}

/**
 * 使用DAC模块生成锯齿波
 *
 * @param dac DAC8563设备结构体指针
 * @param channel 通道号（1或2）
 * @param buffer 缓冲区（未使用）
 * @param size 波形点数
 * @param amplitude 幅度
 */
void DAC8563_SawtoothWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay) {
    float slope = (2 * amplitude) / size;  // 每个点的电压变化量
    float voltage = amplitude;  // 初始电压为 -amplitude

    for (uint32_t i = 0; i < size; i++) {
        // 计算当前点的电压值
        voltage += slope;
        DAC8563_SetChannelVoltage(dac, channel, voltage);  // 设置通道的电压

        // 添加延时以控制波形频率
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成方波
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel 通道号（1 或 2）
 * @param buffer 缓冲区（未使用）
 * @param size 波形点数
 * @param amplitude 幅度
 * @param dutyCycle 占空比（范围为 0.0 到 1.0）
 */
void DAC8563_SquareWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay, float dutyCycle) {
    if (size == 0 || dutyCycle <= 0.0f || dutyCycle >= 1.0f) {
        // 如果点数为 0 或占空比不在有效范围内，直接返回
        return;
    }

    float high = amplitude;  // 高电平幅度
    float low = -amplitude;  // 低电平幅度

    uint32_t highTime = (uint32_t) (size * dutyCycle);  // 高电平持续的点数
    uint32_t lowTime = size - highTime;  // 低电平持续的点数

    for (uint32_t i = 0; i < size; i++) {
        if (i < highTime) {
            DAC8563_SetChannelVoltage(dac, channel, high);  // 设置高电平
        } else {
            DAC8563_SetChannelVoltage(dac, channel, low);  // 设置低电平
        }
        // 添加延时以控制波形频率
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成正弦波
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel 通道号（1 或 2）
 * @param buffer 缓冲区（用于存储正弦波的 DAC 值，若为 NULL 则直接输出）
 * @param size 波形点数
 * @param amplitude 幅度（最大幅值，单位为伏特）
 */
void DAC8563_SineWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay) {
    if (size == 0) {
        // 如果点数为 0，直接返回
        return;
    }

    // 确保幅度不超过参考电压范围
    if (amplitude > dac->vref) {
        amplitude = dac->vref;
    }

    // 生成正弦波
    for (uint32_t i = 0; i < size; i++) {
        // 计算当前点的正弦值
        float angle = (2.0f * M_PI * i) / size;  // 角度范围从 0 到 2π
        float voltage = amplitude * sin(angle);  // 计算正弦电压值

        // 将电压值转换为 DAC 值
        uint16_t dacValue = DAC8563_ConvertVoltageToValue(dac, voltage);

        // 如果未提供缓冲区，则直接输出到 DAC
        DAC8563_SetChannelValue(dac, channel, dacValue);

        // 添加延时以控制波形频率（可根据需要调整）
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成三角波
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel 通道号（1 或 2）
 * @param size 波形点数
 * @param amplitude 幅度
 * @param dutyCycle 占空比（范围为 0.0 到 1.0）
 */
void DAC8563_TriangleWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay, float dutyCycle) {
    if (size == 0 || dutyCycle <= 0.0f || dutyCycle >= 1.0f) {
        // 如果点数为 0 或占空比不在有效范围内，直接返回
        return;
    }

    uint32_t riseSize = (uint32_t) (size * dutyCycle);  // 上升部分的点数
    uint32_t fallSize = size - riseSize;  // 下降部分的点数

    float riseSlope = (2 * amplitude) / riseSize;  // 上升部分的斜率
    float fallSlope = -(2 * amplitude) / fallSize;  // 下降部分的斜率

    float voltage = -amplitude;  // 初始电压为 -amplitude

    // 上升部分
    for (uint32_t i = 0; i < riseSize; i++) {
        voltage += riseSlope;
        DAC8563_SetChannelVoltage(dac, channel, voltage);
        delay_us(delay);
    }

    // 下降部分
    for (uint32_t i = 0; i < fallSize; i++) {
        voltage += fallSlope;
        DAC8563_SetChannelVoltage(dac, channel, voltage);
        delay_us(delay);
    }

    // 重置电压值到初始状态，确保下一个周期开始时的电压值正确
    DAC8563_SetChannelVoltage(dac, channel, -amplitude);
}
/**
 * 使用 DAC 模块生成噪声波形
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel 通道号（1 或 2）
 * @param buffer 缓冲区（未使用）
 * @param size 波形点数
 * @param amplitude 幅度
 */
void DAC8563_NoiseWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay) {
    for (uint32_t i = 0; i < size; i++) {
        // 生成随机电压值
        float voltage = (float) (rand() % 65536) / 65536.0 * 2 * amplitude - amplitude;
        // 将电压值转换为 DAC 值
        uint16_t dacValue = DAC8563_ConvertVoltageToValue(dac, voltage);
        // 设置 DAC 通道的值
        DAC8563_SetChannelValue(dac, channel, dacValue);
        // 添加延时以控制波形频率
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成负锯齿波
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel 通道号（1 或 2）
 * @param buffer 缓冲区（未使用）
 * @param size 波形点数
 * @param amplitude 幅度
 */
void DAC8563_NegativeSawtoothWave(DAC8563_Config *dac, uint8_t channel, uint32_t size, float amplitude, uint32_t delay) {
    float slope = -(2 * amplitude) / size;  // 每个点的电压变化量（负斜率）
    float voltage = amplitude;  // 初始电压为 amplitude

    for (uint32_t i = 0; i < size; i++) {
        // 计算当前点的电压值
        voltage += slope;
        // 将电压值转换为 DAC 值
        uint16_t dacValue = DAC8563_ConvertVoltageToValue(dac, voltage);
        // 设置 DAC 通道的值
        DAC8563_SetChannelValue(dac, channel, dacValue);
        // 添加延时以控制波形频率
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成两个通道的电压扫描
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel1 第一个通道号
 * @param channel2 第二个通道号
 * @param voltageMin 最小电压值
 * @param voltageMax 最大电压值
 * @param voltageStep 电压步长
 */
void DAC8563_GenerateVoltageSweep(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, float voltageMin, float voltageMax, float voltageStep,
        uint32_t delay) {
    float voltage1, voltage2;

    for (voltage1 = voltageMin; voltage1 <= voltageMax; voltage1 += voltageStep) {
        DAC8563_SetChannelVoltage(dac, channel1, voltage1);

        for (voltage2 = voltageMin; voltage2 <= voltageMax; voltage2 += voltageStep) {
            DAC8563_SetChannelVoltage(dac, channel2, voltage2);
            delay_us(delay);  // 延时 ms
        }
        delay_us(delay);  // 延时 ms
    }
}

/**
 * 使用 DAC 模块生成李萨茹图形
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel1 第一个通道号
 * @param channel2 第二个通道号
 * @param amplitude1 通道1的幅度
 * @param amplitude2 通道2的幅度
 * @param frequencyRatio 频率比（通道2频率 / 通道1频率）
 * @param phaseShift 相位差（以弧度为单位）
 * @param size 扫描点数
 * @param delay_ms 每次更新之间的延时（毫秒）
 */
void DAC8563_GenerateLissajous(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, float amplitude1, float amplitude2, float frequencyRatio,
        float phaseShift, uint32_t size, uint32_t delay) {
    for (uint32_t i = 0; i < size; i++) {
        // 通道1的电压值（正弦波）
        float voltage1 = amplitude1 * sin(2 * M_PI * i / size);

        // 通道2的电压值（正弦波，带有频率比和相位差）
        float voltage2 = amplitude2 * sin(2 * M_PI * frequencyRatio * i / size + phaseShift);

        // 设置通道1的电压
        DAC8563_SetChannelVoltage(dac, channel1, voltage1);

        // 设置通道2的电压
        DAC8563_SetChannelVoltage(dac, channel2, voltage2);

        // 延时
        delay_us(delay);
    }
}

/**
 * 使用 DAC 模块生成二维扫描图像
 *
 * @param dac DAC8563 设备结构体指针
 * @param channel1 第一个通道号
 * @param channel2 第二个通道号
 * @param scanType 扫描类型（1: 矩形, 2: 圆形, 3: 对角线, 4: 三角形, 5: L形, 6: 星形, 7: 心形, 8: 螺旋形, 9: 椭圆形, 10: 正方形）
 * @param size 扫描点数
 * @param amplitude 幅度
 * @param delay 延时（微秒）
 * TODO:代码有错误，需要完善
 */
void DAC8563_GenerateScanImage(DAC8563_Config *dac, uint8_t channel1, uint8_t channel2, uint8_t scanType, uint32_t size, float amplitude, uint32_t delay) {
    float voltage1, voltage2;

    switch (scanType) {
        case 1: // 矩形扫描
//            for (uint32_t i = 0; i < size; i++) {
//                voltage1 = amplitude * sin(2 * M_PI * i / size); // X方向：正弦波
//                voltage2 = amplitude * sin(4 * M_PI * i / size); // Y方向：频率加倍的正弦波
//                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
//                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
//                delay_us(delay);
//            }
            break;

        case 2: // 圆形扫描
            for (uint32_t i = 0; i < size; i++) {
                voltage1 = amplitude * cos(2 * M_PI * i / size); // X方向：余弦波
                voltage2 = amplitude * sin(2 * M_PI * i / size); // Y方向：正弦波
                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
                delay_us(delay);
            }
            break;

        case 3: // 对角线扫描
            for (uint32_t i = 0; i < size; i++) {
                voltage1 = amplitude * (2.0 * (i / (float) size) - 1.0); // X方向：线性变化
                voltage2 = amplitude * (2.0 * (i / (float) size) - 1.0); // Y方向：线性变化
                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
                delay_us(delay);
            }
            break;

        case 4: // 三角形扫描
//            for (uint32_t i = 0; i < size; i++) {
//                voltage1 = amplitude * sin(2 * M_PI * i / size); // X方向：正弦波
//                voltage2 = amplitude * (2.0 * fabsf(fmodf(i / (float)size, 1.0f) - 0.5f) - 1.0f); // Y方向：三角波
//                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
//                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
//                delay_us(delay);
//            }
            break;

        case 5: // L形扫描
//            for (uint32_t i = 0; i < size; i++) {
//                voltage1 = amplitude * (i / (float)size); // X方向：线性变化
//                voltage2 = amplitude * (i / (float)size > 0.5 ? 1.0 : 0.0); // Y方向：方波
//                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
//                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
//                delay_us(delay);
//            }
            break;

        case 6: // 星形扫描
//            for (uint32_t i = 0; i < size; i++) {
//                float angle = 2 * M_PI * i / size;
//                voltage1 = amplitude * cos(5 * angle); // X方向：5倍频率的余弦波
//                voltage2 = amplitude * sin(5 * angle); // Y方向：5倍频率的正弦波
//                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
//                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
//                delay_us(delay);
//            }
            break;

        case 7: // 心形扫描
//            for (uint32_t i = 0; i < size; i++) {
//                float t = 2 * M_PI * i / size;
//                voltage1 = amplitude * 16 * pow(sin(t), 3); // X方向：心形公式
//                voltage2 = amplitude * (13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t)); // Y方向：心形公式
//                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
//                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
//                delay_us(delay);
//            }
            break;

        case 8: // 螺旋形扫描
            for (uint32_t i = 0; i < size; i++) {
                float r = amplitude * (i / (float) size);
                float angle = 2 * M_PI * i / size;
                voltage1 = r * cos(angle); // X方向：螺旋公式
                voltage2 = r * sin(angle); // Y方向：螺旋公式
                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
                delay_us(delay);
            }
            break;

        case 9: // 椭圆形扫描
            for (uint32_t i = 0; i < size; i++) {
                voltage1 = amplitude * cos(2 * M_PI * i / size); // X方向：余弦波
                voltage2 = amplitude * 0.5 * sin(2 * M_PI * i / size); // Y方向：半幅度的正弦波
                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
                delay_us(delay);
            }
            break;

        case 10: // 正方形扫描
            for (uint32_t i = 0; i < size; i++) {
                voltage1 = amplitude * (i / (float) size > 0.5 ? 1.0 : -1.0); // X方向：方波
                voltage2 = amplitude * (i / (float) size > 0.5 ? 1.0 : -1.0); // Y方向：方波
                DAC8563_SetChannelVoltage(dac, channel1, voltage1);
                DAC8563_SetChannelVoltage(dac, channel2, voltage2);
                delay_us(delay);
            }
            break;

        default:
            break;
    }
}
/*
 #########################################################################################################
 * 使用示例
 int main(void) {
 // 初始化硬件（SPI、GPIO 等）
 HAL_Init();

 // 初始化 DAC8563
 DAC8563_Config dacConfig;
 DAC8563_Init(&dacConfig, &hspi, GPIOB, GPIO_PIN_0, 5.0f);  // 假设参考电压为 5.0V

 while (1) {
 // 生成正弦波
 DAC8563_SineWave(&dacConfig, 1, NULL, 1000, 2.5);  // 生成 1000 个点的正弦波，幅值为 2.5V

 HAL_Delay(1000);  // 等待 1 秒

 // 生成锯齿波
 DAC8563_SawtoothWave(&dacConfig, 2, NULL, 1000, 2.5);  // 生成 1000 个点的锯齿波，幅值为 2.5V

 HAL_Delay(1000);  // 等待 1 秒

 // 生成三角波
 DAC8563_TriangleWave(&dacConfig, 1, NULL, 1000, 2.5, 0.5);  // 生成 1000 个点的三角波，幅值为 2.5V，占空比为 50%

 HAL_Delay(1000);  // 等待 1 秒

 // 生成方波
 DAC8563_SquareWave(&dacConfig, 1, NULL, 1000, 2.5, 0.3);  // 生成 1000 个点的方波，幅值为 2.5V，占空比为 30%

 HAL_Delay(1000);  // 等待 1 秒
 }
 }
 #########################################################################################################
 */

