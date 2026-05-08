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
- **错误返回** — 所有驱动函数返回状态码，支持 SPI 通信错误检测
- **防御式编程** — 全接口 NULL 校验、参数范围钳位、类型安全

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
| Keil MDK-ARM | v5.32+ (ARMCC v5/v6 均可) |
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

## 软件架构

```
┌──────────────────────────────────────────────────┐
│  main.c                     入口/初始化/主循环    │
├──────────────────────────────────────────────────┤
│  cc_commands.h/c            命令回调层            │
├──────────────────────────────────────────────────┤
│  cc_galvo.h/c               扫描引擎层            │
├──────────────────────────────────────────────────┤
│  cc_DAC8563.h/c             DAC 驱动层            │
├──────────────────────────────────────────────────┤
│  cc_uart_cmd.h/c            串口命令框架           │
│  cc_delay.h/c               DWT 精密延时          │
└──────────────────────────────────────────────────┘
         Cortex-M7 HAL / Register Access
```

硬件初始化全部在 `F767IGT6-DAC8563.ioc` 中通过 CubeMX 配置，生成 `Core/` 下的初始化代码。用户代码仅负责运行时的动态控制。

## 项目结构

```
F767IGT6-DAC8563/
├── Core/                        # CubeMX 生成代码
│   ├── Inc/
│   │   ├── main.h               # 引脚宏定义
│   │   ├── tim.h                # TIM2 头文件
│   │   └── stm32f7xx_it.h       # 中断声明
│   ├── Src/
│   │   ├── main.c               # 主程序入口（仅初始化 + 主循环）
│   │   ├── tim.c                # TIM2 初始化 (PSC=107, ARR=99)
│   │   ├── spi.c                # SPI1 初始化 (54 MBit/s)
│   │   ├── usart.c              # USART1 初始化 (115200 8N1)
│   │   ├── gpio.c               # GPIO 初始化
│   │   └── stm32f7xx_it.c       # TIM2_IRQHandler → Galvo_TimerIRQHandler
│   └── Startup/
├── User/                        # 用户代码（核心逻辑）
│   ├── cc_DAC8563.h/c           # DAC8563 底层 SPI 驱动
│   │                           #   - 4 个公有 API，全部返回 DAC8563_Status
│   │                           #   - DAC_Channel 通道枚举 (A/B/BOTH)
│   │                           #   - 电压转换带 ±Vref 钳位保护
│   ├── cc_galvo.h/c             # 振镜扫描引擎
│   │                           #   - 7 种扫描模式预计算
│   │                           #   - TIM2 定时器驱动 DAC 输出
│   │                           #   - const 正确性 (Galvo_GetParams 返回 const)
│   ├── cc_uart_cmd.h/c          # 串口命令处理器
│   │                           #   - 中断逐字节接收，行缓冲
│   │                           #   - 工作缓冲区避免 ISR/main loop 竞态
│   │                           #   - 大小写不敏感命令匹配
│   ├── cc_commands.h/c          # 命令回调实现
│   │                           #   - 11 条串口命令
│   │                           #   - 参数校验与错误响应
│   ├── cc_delay.h/c             # DWT 精密延时
│   │                           #   - delay_us() / delay_ns()
│   │                           #   - 不操作 SysTick，不与 HAL_Delay 冲突
├── Drivers/                     # STM32 HAL/LL 驱动库 + CMSIS
├── MDK-ARM/                     # Keil 项目文件
├── Docs/                        # 参考文档与原理图
├── F767IGT6-DAC8563.ioc         # CubeMX 硬件配置（项目核心）
└── STM32F767IGTX_FLASH.ld       # 链接脚本
```

## 架构说明

```
TIM2 ISR (每 100μs)
  └─ Galvo_TimerIRQHandler()
       ├─ 从预计算缓冲区读取当前点 (X/Y)
       ├─ SPI 写入 DAC8563 通道 A/B (write_point)
       └─ scan_index++ (循环或停止)

main loop
  ├─ UART_Cmd_Process()     ← 实时响应串口命令
  └─ HAL_Delay(500) LED 闪烁指示运行状态

UART RX ISR
  └─ 逐字节接收 → rx_line 缓冲区 → 置位 line_ready 标志
```

### TIM2 定时器配置

| 参数 | 值 | 说明 |
|------|-----|------|
| 时钟源 | APB1 Timer (108 MHz) | |
| Prescaler | 108 - 1 = 107 | 1 MHz → 1 μs/tick |
| Period | 100 - 1 = 99 | 默认周期 100 μs (10 kHz) |
| AutoReloadPreload | DISABLE | 立即生效 |
| NVIC 优先级 | 抢占 0，子 0 | 最高优先级 |

## 驱动 API

### DAC8563 驱动 (cc_DAC8563.h)

| 函数 | 返回值 | 说明 |
|------|--------|------|
| `DAC8563_Init()` | `DAC8563_Status` | 初始化 SPI 配置、复位、上电、增益设置 |
| `DAC8563_SetChannelValue()` | `DAC8563_Status` | 设置通道原始值 (0-65535) |
| `DAC8563_SetChannelVoltage()` | `DAC8563_Status` | 设置通道电压 (±Vref) |
| `DAC8563_DisableChannel()` | `DAC8563_Status` | 禁用指定通道或全部 |
| `DAC8563_ConvertVoltageToValue()` | `uint16_t` | 电压转 DAC 码值 |

错误码定义：

| 错误码 | 值 | 说明 |
|--------|-----|------|
| `DAC8563_OK` | 0 | 成功 |
| `DAC8563_ERR_NULL` | -1 | 空指针 |
| `DAC8563_ERR_CHANNEL` | -2 | 无效通道 |
| `DAC8563_ERR_RANGE` | -3 | 参数越界 |
| `DAC8563_ERR_SPI` | -4 | SPI 通信失败 |

### 振镜扫描引擎 (cc_galvo.h)

| 函数 | 说明 |
|------|------|
| `Galvo_Init()` | 初始化扫描引擎状态 |
| `Galvo_GeneratePattern()` | 根据当前模式预计算扫描点 |
| `Galvo_Start()` | 启动 TIM2，开始 DAC 输出 |
| `Galvo_Stop()` | 停止 TIM2，关闭输出 |
| `Galvo_IsRunning()` | 查询是否正在运行 |
| `Galvo_SetTimerPeriodUs()` | 动态调整每点间隔 (10-100000 μs) |
| `Galvo_SetParams()` | 批量设置参数 |
| `Galvo_GetParams()` | 获取当前参数 (const 指针) |

### 扫描模式

| 模式 | 命令值 | 说明 |
|------|--------|------|
| STOP | `0` | 停止扫描 |
| RASTER | `1` | 光栅扫描 (保持宽高比自动缩放) |
| CIRCULAR | `2` | 圆形扫描 |
| LISSAJOUS | `3` | 李萨如图形 |
| DIAGONAL | `4` | 对角线扫描 |
| SPIRAL | `5` | 螺旋扫描 |
| CONSTANT | `6` | 固定电压输出 |
| RAMP | `7` | 斜坡扫描 (X/Y 双向遍历) |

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

通过串口 (115200 8N1) 发送 ASCII 命令，以回车换行结束。命令大小写不敏感。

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
- `ERR: ...` — 命令执行失败（含错误描述）

## 默认行为

上电后自动执行：

1. 初始化 DAC8563（使能内部参考电压、增益 x2、禁止 LDAC）
2. 禁用通道 B
3. 初始化振镜引擎和串口命令处理器
4. 生成 -10V 到 +10V 双向斜坡扫描（步进 0.5V）
5. 启动 TIM2 开始连续循环扫描

## 精密延时

`cc_delay.c` 基于 DWT (Data Watchpoint and Trace) 周期计数器实现，提供微秒和纳秒级阻塞延时。

与 SysTick 方案的区别：

| 特性 | 旧方案 (SysTick) | 新方案 (DWT) |
|------|------------------|---------------|
| 影响 HAL_Delay | ✅ 会破坏 | ❌ 不影响 |
| 精度 | 1μs | 1 周期 (~4.6ns @216MHz) |
| CPU 占用 | 修改 SysTick 寄存器 | 只读 CYCCNT 寄存器 |
| 兼容性 | 依赖 SysTick 中断 | 依赖 DWT 单元 (Cortex-M3+) |

## 设计原则

- **模块分层**：驱动层 → 引擎层 → 应用层，单向依赖
- **错误传播**：所有驱动函数返回状态码，不静默失败
- **防御式编程**：所有公有函数校验参数合法性
- **const 正确性**：getter 返回 const 指针，回调参数 const 限定
- **ISR 安全**：中断和主循环之间使用 volatile 标志和工作缓冲区
- **CubeMX 协同**：硬件初始化在 .ioc 中配置，用户代码不重复写寄存器

## 数据缓冲区

- **缓冲区大小**：4096 点 (`SCAN_BUF_SIZE`)
- **数据类型**：`GalvoPoint` (2 × uint16_t = 4 bytes/点)
- **总占用**：16 KB (4096 × 4 bytes)
- **存储位置**：SRAM 静态数组

## License

[待补充]
