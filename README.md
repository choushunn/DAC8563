# F767IGT6-DAC8563

STM32F767IGT6 驱动 DAC8563 双通道 16 位数模转换器固件项目。

## 概述

本项目基于 STM32F767IGT6（Cortex-M7, 216MHz），通过 SPI1 接口控制 DAC8563 双通道 16 位 DAC，实现高精度模拟电压输出。支持独立通道控制、波形生成和振镜扫描等应用场景。

### 主要特性

- **双通道独立输出**：通道 A/B 各自独立设置电压
- **多种波形生成**：正弦波、三角波、锯齿波、方波、噪声波
- **电压扫描**：可配置范围的斜坡电压扫描（振镜控制）
- **李萨如图形**：双通道联动生成李萨如图形
- **扫描成像模式**：支持逐行/逐列扫描图像生成
- **±10V 输出**：配合外部参考电压和增益配置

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
| PB14/PB15 | USART1 TX/RX | 调试串口 |

## 软件要求

| 工具 | 版本 |
|------|------|
| STM32CubeIDE | 任意版本 |
| Keil MDK-ARM | v5.32+ |
| STM32CubeMX | v6.15.0 |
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
├── Core/                    # HAL 库初始化与启动代码
│   ├── Inc/                 # 头文件
│   │   └── main.h           # 引脚宏定义
│   ├── Src/                 # 源文件
│   │   ├── main.c           # 主程序入口
│   │   ├── spi.c            # SPI1 初始化
│   │   ├── usart.c          # USART1 初始化
│   │   └── gpio.c           # GPIO 初始化
│   └── Startup/             # 启动文件
├── User/                    # 用户自定义代码
│   ├── cc_DAC8563.c         # DAC8563 驱动
│   └── cc_DAC8563.h         # DAC8563 驱动头文件
├── Drivers/                 # STM32 HAL/LL 驱动库 + CMSIS
├── MDK-ARM/                 # Keil 项目文件
├── Docs/                    # 参考文档与原理图
├── F767IGT6-DAC8563.ioc     # CubeMX 硬件配置（项目核心）
└── STM32F767IGTX_FLASH.ld   # 链接脚本
```

## DAC8563 驱动 API

### 初始化和配置

| 函数 | 说明 |
|------|------|
| `DAC8563_Init()` | 初始化 DAC8563 配置 |
| `DAC8563_WriteCommandData()` | 发送命令和数据 |
| `DAC8563_DisableChannel()` | 禁用指定通道 |

### 电压输出

| 函数 | 说明 |
|------|------|
| `DAC8563_SetChannelValue()` | 设置通道原始值 (0-65535) |
| `DAC8563_SetChannelVoltage()` | 设置通道电压值 |
| `DAC8563_ConvertVoltageToValue()` | 电压值转 DAC 码值 |

### 波形生成

| 函数 | 说明 |
|------|------|
| `DAC8563_SineWave()` | 正弦波 |
| `DAC8563_TriangleWave()` | 三角波（可调占空比） |
| `DAC8563_SawtoothWave()` | 锯齿波 |
| `DAC8563_SquareWave()` | 方波 |
| `DAC8563_NoiseWave()` | 噪声波 |

### 扫描模式

| 函数 | 说明 |
|------|------|
| `DAC8563_GenerateVoltageSweep()` | 双通道电压斜坡扫描 |
| `DAC8563_GenerateLissajous()` | 李萨如图形生成 |
| `DAC8563_GenerateScanImage()` | 扫描成像模式 |

## 默认行为

当前固件在上电后执行：
1. 初始化 DAC8563（使能内部参考电压、双通道上电）
2. 禁用通道 B
3. 通道 A 循环输出 -10V 到 +10V 斜坡扫描（步进 0.5V，每步 10ms）

## License

[待补充]
