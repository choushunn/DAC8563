#ifndef CC_UART_CMD_H_
#define CC_UART_CMD_H_

#include "main.h"

#define UART_RX_BUF_SIZE  128

typedef void (*UART_CmdCallback)(const char *cmd, const char *args);

typedef struct {
    const char *name;
    const char *help;
    UART_CmdCallback callback;
} UART_Command;

void UART_Cmd_Init(UART_HandleTypeDef *huart);
void UART_Cmd_Register(const UART_Command *cmd_table, uint32_t count);
void UART_Cmd_Process(void);
void UART_Cmd_Print(const char *str);
void UART_Cmd_Printf(const char *fmt, ...);

#endif
