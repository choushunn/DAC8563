#include "cc_DAC8563.h"
#include "cc_delay.h"
#include <stdlib.h>

static DAC8563_Status write_command(DAC8563_Config *dac, uint8_t command, uint16_t data)
{
    if (dac == NULL) return DAC8563_ERR_NULL;

    uint8_t txData[3];
    txData[0] = command;
    txData[1] = (data >> 8) & 0xFF;
    txData[2] = data & 0xFF;

    HAL_GPIO_WritePin(dac->cs_port, dac->cs_pin, GPIO_PIN_RESET);
    HAL_StatusTypeDef hal_status = HAL_SPI_Transmit(dac->hspi, txData, sizeof(txData), HAL_MAX_DELAY);
    HAL_GPIO_WritePin(dac->cs_port, dac->cs_pin, GPIO_PIN_SET);

    return (hal_status == HAL_OK) ? DAC8563_OK : DAC8563_ERR_SPI;
}

DAC8563_Status DAC8563_Init(DAC8563_Config *dac, SPI_HandleTypeDef *hspi,
    GPIO_TypeDef *cs_port, uint16_t cs_pin, float vref)
{
    if (dac == NULL || hspi == NULL || cs_port == NULL) return DAC8563_ERR_NULL;
    if (vref <= 0.0f) return DAC8563_ERR_RANGE;

    dac->hspi = hspi;
    dac->cs_port = cs_port;
    dac->cs_pin = cs_pin;
    dac->vref = vref;

    DAC8563_Status ret;
    ret = write_command(dac, DAC8563_CMD_RESET, DAC8563_DATA_RESET);
    if (ret != DAC8563_OK) return ret;
    ret = write_command(dac, DAC8563_CMD_PWR, DAC8563_DATA_PWR_UP_ALL);
    if (ret != DAC8563_OK) return ret;
    ret = write_command(dac, DAC8563_CMD_INTERNAL_REF, DAC8563_DATA_INTERNAL_REF_EN);
    if (ret != DAC8563_OK) return ret;
    ret = write_command(dac, DAC8563_CMD_GAIN, DAC8563_DATA_GAIN_B2_A2);
    if (ret != DAC8563_OK) return ret;
    ret = write_command(dac, DAC8563_CMD_LDAC_DIS, DAC8563_DATA_LDAC_DIS);
    return ret;
}

DAC8563_Status DAC8563_SetChannelValue(DAC8563_Config *dac, DAC_Channel channel, uint16_t value)
{
    if (dac == NULL) return DAC8563_ERR_NULL;

    switch (channel) {
        case DAC_CHANNEL_A:
            return write_command(dac, DAC8563_CMD_SETA_UPDATEA, value);
        case DAC_CHANNEL_B:
            return write_command(dac, DAC8563_CMD_SETB_UPDATEB, value);
        default:
            return DAC8563_ERR_CHANNEL;
    }
}

DAC8563_Status DAC8563_SetChannelVoltage(DAC8563_Config *dac, DAC_Channel channel, float voltage)
{
    if (dac == NULL) return DAC8563_ERR_NULL;
    return DAC8563_SetChannelValue(dac, channel, DAC8563_ConvertVoltageToValue(dac, voltage));
}

DAC8563_Status DAC8563_DisableChannel(DAC8563_Config *dac, DAC_Channel channel)
{
    if (dac == NULL) return DAC8563_ERR_NULL;

    switch (channel) {
        case DAC_CHANNEL_A:
            return write_command(dac, DAC8563_CMD_PWR, DAC8563_DATA_PWR_DOWN_A);
        case DAC_CHANNEL_B:
            return write_command(dac, DAC8563_CMD_PWR, DAC8563_DATA_PWR_DOWN_B);
        case DAC_CHANNEL_BOTH:
            return write_command(dac, DAC8563_CMD_PWR, DAC8563_DATA_PWR_DOWN_ALL);
        default:
            return DAC8563_ERR_CHANNEL;
    }
}

uint16_t DAC8563_ConvertVoltageToValue(const DAC8563_Config *dac, float voltage)
{
    if (dac == NULL || dac->vref <= 0.0f) return 0;

    if (voltage > dac->vref) voltage = dac->vref;
    if (voltage < -dac->vref) voltage = -dac->vref;

    return (uint16_t)(((voltage + dac->vref) / (2.0f * dac->vref)) * 65535.0f);
}
