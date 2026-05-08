# F767IGT6-DAC8563

STM32F767IGT6 驱动 DAC8563 双通道 16 位数模转换器固件项目，实现高精度振镜扫描控制。

## 概述

基于 STM32F767IGT6（Cortex-M7, 216MHz），通过 SPI1 接口控制 DAC8563 双通道 16 位 DAC。采用**定时器驱动 + 非阻塞架构**：

- **TIM2 定时器**（默认 100μs）驱动 DAC 输出更新
- **预计算缓冲区**（4096 点）在 main loop 中生成扫描轨迹
- **串口中断接收**实时解析控制命令
- **7 种扫描模式**，运行时可动态切换

### 主要特性

- **双通道同步输出** — TIM2 ISR 中同时写入通道 A/B，保证 XY 同步
- **7 种扫描模式** — 光栅、圆形、李萨如、对角线、螺旋、常量、斜坡
- **非阻塞架构** — 串口命令实时响应，扫描过程不阻塞
- **动态调速** — 每点间隔 10μs ~ 100ms 可调
- **循环/单次** — 支持连续循环或单次扫描
- **±10V 输出** — 配合外部参考电压和增益配置

## 硬件要求

- **MCU**：STM32F767IGTx (LQFP176)
- **DAC**：DAC8563 双通道 16 位 SPI DAC
- **时钟**：HSE 25MHz 外部晶振，PLL 倍频至 216MHz

### 引脚连接

| MCU 引脚 | 功能 | 连接对象 |
|----------|------|----------|
| PA5 | SPI1_SCK | DAC8563 SCLK |
| PA7 | SPI1_MOSI | DAC8563 DIN |
| PC4 | GPIO 输出 | DAC8563 SYNC (CS) |
| PC5 | GPIO 输出 | 状态指示灯 |
| PB14/PB15 | USART1 TX/RX | 调试串口 (115200 8N1) |

## 软件要求

| 工具 | 版本 |
|------|------|
| STM32CubeIDE | 任意版本 |
| Keil MDK-ARM | v5.32+ |
| STM32CubeMX | v6.17.0 |
| STM32Cube FW_F7 | v1.17.4 |

## 快速开始

### 使用 STM32CubeIDE

1. 打开 STM32CubeIDE
2. `File` > `Import` > `Existing Projects into Workspace`
3. 选择项目根目录，导入
4. 构建并下载到目标板

### 使用 Keil MDK-ARM

1. 打开 `MDK-ARM/F767IGT6-DAC8563.uvprojx`
2. 编译并下载

## 项目结构

```
F767IGT6-DAC8563/
├── Core/                        # HAL 库初始化与启动代码 (CubeMX 生成)
│   ├── Inc/
│   │   ├── main.h               # 引脚宏定义
│   │   ├── tim.h                # TIM2 头文件
│   │   └── stm32f7xx_it.h       # 中断声明
│   ├── Src/
│   │   ├── main.c               # 主程序入口 + 串口命令回调
│   │   ├── tim.c                # TIM2 初始化 (PSC=107, ARR=99)
│   │   ├── spi.c                # SPI1 初始化
│   │   ├── usart.c              # USART1 初始化
│   │   ├── gpio.c               # GPIO 初始化
│   │   └── stm32f7xx_it.c       # TIM2_IRQHandler
│   └── Startup/
├── User/                        # 用户自定义代码 (核心逻辑)
│   ├── cc_DAC8563.c/h           # DAC8563 底层 SPI 驱动
│   ├── cc_galvo.c/h             # 振镜扫描引擎 (预计算 + 定时器驱动)
│   ├── cc_uart_cmd.c/h          # 串口命令处理器 (中断接收 + 解析)
│   └── cc_delay.h               # 微秒/纳秒延时 (辅助)
├── Drivers/                     # STM32 HAL/LL 驱动库 + CMSIS
├── MDK-ARM/                     # Keil 项目文件
├── Docs/                        # 参考文档与原理图
├── F767IGT6-DAC8563.ioc         # CubeMX 硬件配置 (项目核心)
└── STM32F767IGTX_FLASH.ld       # 链接脚本
```

## 架构说明

```
TIM2 ISR (每 100μs)
  └─ Galvo_TimerIRQHandler()
       ├─ 从预计算缓冲区读取当前点 (X/Y)
       ├─ SPI 写入 DAC8563 通道 A/B
       └─ scan_index++ (循环或停止)

main loop
  ├─ UART_Cmd_Process()     ← 实时响应串口命令
  └─ HAL_Delay(500) LED 闪烁指示运行状态

UART RX ISR
  └─ 逐字节接收 → 行缓冲区 → 置位命令就绪标志
```

硬件初始化全部在 `F767IGT6-DAC8563.ioc` 中配置，CubeMX 生成对应的初始化代码。用户代码只负责运行时的动态控制。

### TIM2 定时器配置

| 参数 | 值 | 说明 |
|------|-----|------|
| 时钟源 | APB1 Timer (108 MHz) | |
| Prescaler | 108 - 1 = 107 | 1 MHz → 1 μs/tick |
| Period | 100 - 1 = 99 | 默认周期 100 μs (10 kHz) |
| AutoReloadPreload | DISABLE | 立即生效 |
| NVIC 优先级 | 抢占 0，子 0 | 最高优先级 |

## 振镜扫描 API

### 扫描模式

| 模式 | 命令值 | 说明 |
|------|--------|------|
| STOP | `0` | 停止扫描 |
| RASTER | `1` | 光栅扫描 (64×64 网格) |
| CIRCULAR | `2` | 圆形扫描 |
| LISSAJOUS | `3` | 李萨如图形 |
| DIAGONAL | `4` | 对角线扫描 |
| SPIRAL | `5` | 螺旋扫描 |
| CONSTANT | `6` | 固定电压输出 |
| RAMP | `7` | 斜坡扫描 (X/Y 双向遍历) |

### 核心函数

| 函数 | 说明 |
|------|------|
| `Galvo_Init()` | 初始化扫描引擎状态 |
| `Galvo_GeneratePattern()` | 根据当前参数预计算扫描点 |
| `Galvo_Start()` | 启动定时器，开始 DAC 输出 |
| `Galvo_Stop()` | 停止输出 |
| `Galvo_SetTimerPeriodUs()` | 动态调整每点间隔 (10-100000 μs) |

### 轨迹生成函数

| 函数 | 说明 |
|------|------|
| `Galvo_GenerateConstant(x, y)` | 固定电压输出 |
| `Galvo_GenerateRaster(amp_x, amp_y, x_steps, y_steps)` | 光栅扫描 |
| `Galvo_GenerateCircular(amp, points)` | 圆形扫描 |
| `Galvo_GenerateLissajous(amp_x, amp_y, ratio, phase, points)` | 李萨如图形 |
| `Galvo_GenerateDiagonal(amp, points)` | 对角线扫描 |
| `Galvo_GenerateSpiral(amp, points)` | 螺旋扫描 |
| `Galvo_GenerateRamp(v_min, v_max, step)` | 斜坡扫描 |

## 串口控制协议

通过串口 (115200 8N1) 发送 ASCII 命令，以回车换行结束。

### 命令列表

| 命令 | 示例 | 说明 |
|------|------|------|
| `HELP` | `HELP` | 显示所有命令 |
| `MODE <n>` | `MODE 2` | 设置扫描模式 0-7 |
| `START` | `START` | 开始扫描 |
| `STOP` | `STOP` | 停止扫描 |
| `AMP <x> <y>` | `AMP 5 5` | 设置 X/Y 幅度 (V) |
| `RATE <us>` | `RATE 200` | 设置每点间隔 (μs) |
| `POINTS <n>` | `POINTS 500` | 设置扫描点数 (max 4096) |
| `SET <ch> <v>` | `SET 1 3.5` | 设置通道固定电压 (V) |
| `STATUS` | `STATUS` | 显示当前状态 |
| `LOOP <0/1>` | `LOOP 1` | 设置循环 0=单次 1=循环 |
| `LISSAJOUS <ax> <ay> <r> <p>` | `LISSAJOUS 5 5 2 1.57` | 设置李萨如参数 |

### 响应格式

- `OK: ...` — 命令执行成功
- `ERR: ...` — 命令执行失败

## 默认行为

上电后自动执行：

1. 初始化 DAC8563（使能内部参考电压、增益 x2、禁止 LDAC）
2. 禁用通道 B
3. 初始化振镜引擎和串口命令处理器
4. 生成 -10V 到 +10V 双向斜坡扫描（步进 0.5V）
5. 启动定时器开始连续循环扫描

## 数据缓冲区

- **缓冲区大小**：4096 点 (`SCAN_BUF_SIZE`)
- **数据类型**：`GalvoPoint` (2 × uint16_t = 4 bytes/点)
- **总占用**：16 KB (4096 × 4 bytes)
- **存储位置**：SRAM 静态数组

## License

[待补充]
