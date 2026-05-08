#ifndef CC_COMMANDS_H_
#define CC_COMMANDS_H_

#include "cc_uart_cmd.h"

extern const UART_Command cmd_table[];
extern const uint32_t cmd_table_count;

void CMD_PrintBanner(void);

#endif
