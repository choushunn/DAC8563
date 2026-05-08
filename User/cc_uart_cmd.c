#include "cc_uart_cmd.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

static UART_HandleTypeDef *cmd_huart;
static uint8_t rx_byte;
static char rx_line[UART_RX_BUF_SIZE];
static volatile uint16_t rx_index;
static volatile uint8_t line_ready;

static char work_line[UART_RX_BUF_SIZE];
static const UART_Command *cmd_table;
static uint32_t cmd_count;

void UART_Cmd_Init(UART_HandleTypeDef *huart)
{
    cmd_huart = huart;
    rx_index = 0;
    line_ready = 0;
    memset(rx_line, 0, sizeof(rx_line));
    HAL_UART_Receive_IT(cmd_huart, &rx_byte, 1);
}

void UART_Cmd_Register(const UART_Command *table, uint32_t count)
{
    cmd_table = table;
    cmd_count = count;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    if (rx_index >= UART_RX_BUF_SIZE - 1) {
        rx_index = 0;
    }

    if (rx_byte == '\r' || rx_byte == '\n') {
        if (rx_index > 0) {
            rx_line[rx_index] = '\0';
            line_ready = 1;
        }
        rx_index = 0;
    } else if (rx_byte == '\b' || rx_byte == 0x7F) {
        if (rx_index > 0) rx_index--;
    } else {
        rx_line[rx_index++] = (char)rx_byte;
    }

    HAL_UART_Receive_IT(cmd_huart, &rx_byte, 1);
}

void UART_Cmd_Process(void)
{
    if (!line_ready) return;
    line_ready = 0;

    strncpy(work_line, rx_line, UART_RX_BUF_SIZE - 1);
    work_line[UART_RX_BUF_SIZE - 1] = '\0';

    char *cmd = work_line;
    while (*cmd == ' ' || *cmd == '\t') cmd++;
    if (*cmd == '\0' || *cmd == '#') return;

    char *args = cmd;
    while (*args && *args != ' ') args++;
    if (*args) {
        *args = '\0';
        args++;
        while (*args == ' ' || *args == '\t') args++;
    } else {
        args = "";
    }

    for (uint32_t i = 0; i < cmd_count; i++) {
        const char *name = cmd_table[i].name;
        const char *c = cmd;
        const char *n = name;
        while (*c && *n) {
            char cc = *c;
            char nn = *n;
            if (cc >= 'A' && cc <= 'Z') cc += 32;
            if (nn >= 'A' && nn <= 'Z') nn += 32;
            if (cc != nn) break;
            c++; n++;
        }
        if (*c == '\0' && *n == '\0') {
            if (cmd_table[i].callback) {
                cmd_table[i].callback(cmd, args);
            }
            return;
        }
    }

    UART_Cmd_Printf("ERR: unknown command '%s'. Type HELP\r\n", cmd);
}

void UART_Cmd_Print(const char *str)
{
    if (cmd_huart) {
        HAL_UART_Transmit(cmd_huart, (uint8_t *)str, strlen(str), HAL_MAX_DELAY);
    }
}

void UART_Cmd_Printf(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    UART_Cmd_Print(buf);
}
