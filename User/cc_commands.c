#include "cc_commands.h"
#include "cc_galvo.h"
#include <stdio.h>

static void Cmd_Help(const char *cmd, const char *args);
static void Cmd_Mode(const char *cmd, const char *args);
static void Cmd_Start(const char *cmd, const char *args);
static void Cmd_Stop(const char *cmd, const char *args);
static void Cmd_Amp(const char *cmd, const char *args);
static void Cmd_Rate(const char *cmd, const char *args);
static void Cmd_Points(const char *cmd, const char *args);
static void Cmd_Set(const char *cmd, const char *args);
static void Cmd_Status(const char *cmd, const char *args);
static void Cmd_Loop(const char *cmd, const char *args);
static void Cmd_Lissajous(const char *cmd, const char *args);

const UART_Command cmd_table[] = {
    {"HELP",    "HELP                    - show this help", Cmd_Help},
    {"MODE",    "MODE <n>                - set scan mode 0=stop 1=raster 2=circular 3=lissajous 4=diagonal 5=spiral 6=const 7=ramp", Cmd_Mode},
    {"START",   "START                   - start scanning", Cmd_Start},
    {"STOP",    "STOP                    - stop scanning", Cmd_Stop},
    {"AMP",     "AMP <x> <y>             - set X/Y amplitude (V)", Cmd_Amp},
    {"RATE",    "RATE <us>               - set point interval (10-100000 us)", Cmd_Rate},
    {"POINTS",  "POINTS <n>              - set number of points (max 4096)", Cmd_Points},
    {"SET",     "SET <ch> <v>            - set channel voltage (V)", Cmd_Set},
    {"STATUS",  "STATUS                  - show current status", Cmd_Status},
    {"LOOP",    "LOOP <0/1>              - loop mode 0=single 1=loop", Cmd_Loop},
    {"LISSAJOUS","LISSAJOUS <a> <b> <r> <p>- set lissajous params: amp_x amp_y freq_ratio phase", Cmd_Lissajous},
};

const uint32_t cmd_table_count = sizeof(cmd_table) / sizeof(cmd_table[0]);

void CMD_PrintBanner(void)
{
    UART_Cmd_Printf("\r\nF767IGT6-DAC8563 Galvo Control\r\n");
    UART_Cmd_Printf("Type HELP for commands\r\n");
}

static void Cmd_Help(const char *cmd, const char *args)
{
    UART_Cmd_Printf("--- F767IGT6-DAC8563 Galvo Control ---\r\n");
    for (uint32_t i = 0; i < cmd_table_count; i++) {
        UART_Cmd_Printf("  %s\r\n", cmd_table[i].help);
    }
}

static void Cmd_Mode(const char *cmd, const char *args)
{
    int mode;
    if (sscanf(args, "%d", &mode) != 1) {
        UART_Cmd_Printf("ERR: MODE <n> (0-7)\r\n");
        return;
    }
    if (mode < 0 || mode > 7) {
        UART_Cmd_Printf("ERR: mode must be 0-7\r\n");
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->mode = (ScanMode)mode;
    Galvo_GeneratePattern();
    UART_Cmd_Printf("OK: mode set to %d\r\n", mode);
}

static void Cmd_Start(const char *cmd, const char *args)
{
    if (!Galvo_IsRunning()) {
        Galvo_GeneratePattern();
        Galvo_Start();
    }
    const GalvoParams *p = Galvo_GetParams();
    UART_Cmd_Printf("OK: scanning started (mode=%d)\r\n", p->mode);
}

static void Cmd_Stop(const char *cmd, const char *args)
{
    Galvo_Stop();
    UART_Cmd_Printf("OK: scanning stopped\r\n");
}

static void Cmd_Amp(const char *cmd, const char *args)
{
    float x, y;
    if (sscanf(args, "%f %f", &x, &y) != 2) {
        UART_Cmd_Printf("ERR: AMP <x> <y>\r\n");
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->amplitude_x = x;
    p->amplitude_y = y;
    UART_Cmd_Printf("OK: amp x=%.2f y=%.2f\r\n", x, y);
}

static void Cmd_Rate(const char *cmd, const char *args)
{
    uint32_t us;
    if (sscanf(args, "%lu", &us) != 1) {
        UART_Cmd_Printf("ERR: RATE <us>\r\n");
        return;
    }
    Galvo_SetTimerPeriodUs(us);
    UART_Cmd_Printf("OK: rate set to %lu us\r\n", us);
}

static void Cmd_Points(const char *cmd, const char *args)
{
    uint32_t n;
    if (sscanf(args, "%lu", &n) != 1 || n > SCAN_BUF_SIZE) {
        UART_Cmd_Printf("ERR: POINTS <n> (max %d)\r\n", SCAN_BUF_SIZE);
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->num_points = n;
    UART_Cmd_Printf("OK: points set to %lu\r\n", n);
}

static void Cmd_Set(const char *cmd, const char *args)
{
    int ch;
    float v;
    if (sscanf(args, "%d %f", &ch, &v) != 2) {
        UART_Cmd_Printf("ERR: SET <ch> <v>\r\n");
        return;
    }
    if (ch < 1 || ch > 2) {
        UART_Cmd_Printf("ERR: channel must be 1 or 2\r\n");
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->mode = SCAN_MODE_CONSTANT;
    Galvo_GenerateConstant(
        (ch == 1) ? v : p->amplitude_x,
        (ch == 2) ? v : p->amplitude_y
    );
    Galvo_Start();
    UART_Cmd_Printf("OK: ch%d set to %.2fV\r\n", ch, v);
}

static void Cmd_Status(const char *cmd, const char *args)
{
    const GalvoParams *p = Galvo_GetParams();
    UART_Cmd_Printf("--- Status ---\r\n");
    UART_Cmd_Printf("  Mode:      %d\r\n", p->mode);
    UART_Cmd_Printf("  Running:   %s\r\n", Galvo_IsRunning() ? "YES" : "NO");
    UART_Cmd_Printf("  Amp X/Y:   %.2f / %.2f V\r\n", p->amplitude_x, p->amplitude_y);
    UART_Cmd_Printf("  Rate:      %lu us\r\n", p->timer_period_us);
    UART_Cmd_Printf("  Points:    %lu\r\n", p->num_points);
    UART_Cmd_Printf("  Loop:      %s\r\n", p->loop_enabled ? "ON" : "OFF");
    UART_Cmd_Printf("  Freq ratio: %.2f\r\n", p->freq_ratio);
    UART_Cmd_Printf("  Phase:     %.2f\r\n", p->phase_shift);
}

static void Cmd_Loop(const char *cmd, const char *args)
{
    int v;
    if (sscanf(args, "%d", &v) != 1) {
        UART_Cmd_Printf("ERR: LOOP <0/1>\r\n");
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->loop_enabled = (v != 0) ? 1 : 0;
    UART_Cmd_Printf("OK: loop %s\r\n", p->loop_enabled ? "ON" : "OFF");
}

static void Cmd_Lissajous(const char *cmd, const char *args)
{
    float ax, ay, ratio, phase;
    if (sscanf(args, "%f %f %f %f", &ax, &ay, &ratio, &phase) != 4) {
        UART_Cmd_Printf("ERR: LISSAJOUS <amp_x> <amp_y> <freq_ratio> <phase>\r\n");
        return;
    }
    GalvoParams *p = (GalvoParams *)Galvo_GetParams();
    p->amplitude_x = ax;
    p->amplitude_y = ay;
    p->freq_ratio = ratio;
    p->phase_shift = phase;
    p->mode = SCAN_MODE_LISSAJOUS;
    UART_Cmd_Printf("OK: lissajous params set\r\n");
}
