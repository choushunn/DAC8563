#ifndef CC_DAC8563_H_
#define CC_DAC8563_H_

#include "main.h"
#include <stdint.h>

typedef enum {
    DAC8563_OK          = 0,
    DAC8563_ERR_NULL    = -1,
    DAC8563_ERR_CHANNEL = -2,
    DAC8563_ERR_RANGE   = -3,
    DAC8563_ERR_SPI     = -4,
} DAC8563_Status;

typedef enum {
    DAC_CHANNEL_A = 1,
    DAC_CHANNEL_B = 2,
    DAC_CHANNEL_BOTH = 3,
} DAC_Channel;

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    float vref;
} DAC8563_Config;

#define DAC8563_CMD_SETA              0x00
#define DAC8563_CMD_SETB              0x01
#define DAC8563_CMD_SET_ALL           0x07
#define DAC8563_CMD_SETA_UPDATE_ALL   0x10
#define DAC8563_CMD_SETB_UPDATE_ALL   0x11
#define DAC8563_CMD_SETA_UPDATEA      0x18
#define DAC8563_CMD_SETB_UPDATEB      0x19
#define DAC8563_CMD_UPDATE_ALL        0x0F
#define DAC8563_CMD_GAIN              0x02
#define DAC8563_CMD_PWR               0x20
#define DAC8563_CMD_RESET             0x28
#define DAC8563_CMD_LDAC_DIS          0x30
#define DAC8563_CMD_INTERNAL_REF      0x38

#define DAC8563_DATA_GAIN_B2_A2       0x0000
#define DAC8563_DATA_GAIN_B2_A1       0x0001
#define DAC8563_DATA_GAIN_B1_A2       0x0002
#define DAC8563_DATA_GAIN_B1_A1       0x0003
#define DAC8563_DATA_PWR_UP_A         0x0001
#define DAC8563_DATA_PWR_UP_B         0x0002
#define DAC8563_DATA_PWR_UP_ALL       0x0003
#define DAC8563_DATA_PWR_DOWN_A       0x0011
#define DAC8563_DATA_PWR_DOWN_B       0x0012
#define DAC8563_DATA_PWR_DOWN_ALL     0x0013
#define DAC8563_DATA_RESET            0x0001
#define DAC8563_DATA_LDAC_DIS         0x0003
#define DAC8563_DATA_INTERNAL_REF_EN  0x0001
#define DAC8563_DATA_INTERNAL_REF_DIS 0x0000

DAC8563_Status DAC8563_Init(DAC8563_Config *dac, SPI_HandleTypeDef *hspi,
    GPIO_TypeDef *cs_port, uint16_t cs_pin, float vref);

DAC8563_Status DAC8563_SetChannelValue(DAC8563_Config *dac, DAC_Channel channel, uint16_t value);
DAC8563_Status DAC8563_SetChannelVoltage(DAC8563_Config *dac, DAC_Channel channel, float voltage);
DAC8563_Status DAC8563_DisableChannel(DAC8563_Config *dac, DAC_Channel channel);

uint16_t DAC8563_ConvertVoltageToValue(const DAC8563_Config *dac, float voltage);

#endif
