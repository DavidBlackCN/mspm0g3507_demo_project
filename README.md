# MSPM0G3507 电赛信号题基础项目

本仓库是面向电赛信号题的 MSPM0G3507 基础固件项目。当前目标开发板是立创天猛星 MSPM0G3507，不是旧 README 中提到的模板板卡。

当前固件入口是 ADS8688 四通道手动轮询 demo：通过 GPIO 软件 SPI 依次对 CH1-CH4 下发 `MAN_Ch_n` 命令、读取 16 bit 转换结果，并经 UART0 输出 FireWater 格式的电压帧。该 demo 不使用硬件 SPI、AUTO_RST 自动扫描、DMA 或片内 ADC；其他 demo 均保留但当前不运行。

## 硬件目标

```text
开发板:   立创天猛星 MSPM0G3507
MCU:      TI MSPM0G3507, Cortex-M0+
当前时钟: 板载 40 MHz HFXT + SYSPLL，CPUCLK 80 MHz
工具链:   arm-none-eabi-gcc, EIDE 工程
SDK 风格: TI DriverLib / SysConfig 生成初始化代码
```

## 当前固件行为

复位后，[source/hello_world.c](source/hello_world.c) 执行：

```c
SYSCFG_DL_init();
ADS8688Demo_Init();

while (1) {
    ADS8688Demo_Process();
}
```

上电先异步输出 `ok`，随后输出 `samples:ch1,ch2,ch3,ch4`。CH1-CH4 均配置为 `+-10.24 V`，电压按 `code / 65536` 换算；UART0 是 PA10/PA11、115200 8N1，输出每 64 个四通道采集帧节流一次。THD 的 UART 命令实现仍保留在 `THD_API`，但当前不响应命令。

## 项目结构

```text
source/API/   应用层 demo 和任务流程编排
source/BLL/   业务/数据格式化层，例如 UART 文本输出、FFT 摘要输出
source/FML/   MCU 外设和算法层，例如 UART、ADC、FFT
source/HDL/   外部芯片驱动和软件 SPI 驱动
libraries/    模板中保留的 TI 设备头文件和 DriverLib 源码
examples/     SDK 示例参考，当前固件不使用
```

分层约定：

```text
API: 决定当前固件运行哪个 demo 或任务
BLL: 负责数据格式化、串口输出格式、频谱摘要等业务级逻辑
FML: 封装 MSPM0 片上外设和可复用算法
HDL: 封装 AD9833、DAC8830 等外部芯片
```

## 主要模块

| 模块 | 文件 | 当前状态 |
| --- | --- | --- |
| UART 命令/输出 | `FML/USART_FML.*`, `BLL/USART_BLL.*` | 已保留；当前 DAC demo 不使用命令协议 |
| THD 测量 | `API/THD_API.*`, `BLL/THD_BLL.*`, `FML/ADC_FML.*`, `FML/FFT_FML.*` | 已保留，当前主任务不运行 |
| 片内 DAC 波形输出 | `API/WaveDemo_API.*` | 当前激活；默认 1 kHz、1000 mVpp 正弦波 |
| AD9833 DDS | `HDL/MySPI.*`, `HDL/AD9833.*`, `API/AD9833Demo_API.*` | 已移植，之前验证过 1 kHz 正弦 |
| AD9910 DDS | `HDL/AD9910.*`, `API/AD9910_API.*` | 已从 H750 工程迁移，当前主任务不运行，待构建和硬件验证 |
| ADC 帧采样 | `FML/ADC_FML.*`, `BLL/ADC_BLL.*`, `API/ADC_API.*` | 已实现单帧采样 |
| FFT 粗测/精测频率 | `FML/FFTMeasure_FML.*`, `BLL/FFTMeasure_BLL.*`, `API/FFTMeasure_API.*` | 当前激活；1–100 kHz，100 Hz 输出步进 |
| FFT 频谱 | `FML/FFT_FML.*`, `BLL/FFT_BLL.*` | CMSIS-DSP Q15 2048 点 CFFT |
| 双 ADC 相位测量 | `FML/DualADCPhase_FML.*`, `BLL/Phase_BLL.*`, `API/Phase_API.*` | 已移植，默认不启用；ADC0/PA25 与 ADC1/PA17 同步采样 |
| DAC8830 输出 | `HDL/DAC8830_SPI.*`, `HDL/DAC8830.*`, `API/DAC8830Demo_API.*` | 已保留，当前主任务不运行 |
| ADS8688 采集 | `HDL/ADS8688.*`, `BLL/ADS8688_BLL.h`, `API/ADS8688Demo_API.*` | 当前激活；CH1-CH4 手动轮询，待硬件验证 |
| 方波测频 | `FML/Frequency_FML.*`, `BLL/Frequency_BLL.*`, `API/Frequency_API.*` | 已保留，PA12 输入并通过 UART 打印 |

## 引脚表

### UART0

```text
PA10 / UART0 TX -> 外接 USB-to-TTL RXD
PA11 / UART0 RX <- 外接 USB-to-TTL TXD
GND             -> GND
串口参数         -> 115200 8N1
USB-to-TTL VCC   -> 不连接（开发板独立供电，适配器使用 3.3 V 逻辑）
```

### ADC 输入

```text
PA25 / ADC0 C2 -> 待测模拟信号
GND            -> 信号地
输入范围        -> 0 V 到 3.3 V
```

### 双 ADC 相位测量

```text
PA25 / ADC0 CH2 <- 通道 1 / 参考信号
PA17 / ADC1 CH2 <- 通道 2 / 被测信号
GND             <- 两路信号公共地
输入范围         -> 两路均必须保持 0 V 到 3.3 V
```

相位正方向为 `PA17 - PA25`。相位任务与 `ADC_API`、`FFTMeasure_API`、`THD_API` 互斥，因为它们共用 ADC0、TIMG0 和 DMA_CH0；调用和模拟前端要求见 `PHASE_MEASUREMENT.md`。

### 片内 DAC 波形输出

```text
PA15 / DAC0 OUT -> 示波器探头尖端或高阻模拟后级
GND             -> 示波器地
输出范围         -> 约 0 V 到 VDDA（本工程按 VDDA=3.3 V 计算 Vpp）
```

DAC 输出不适合直接驱动低阻负载、耳机或短路；需要带负载时应增加运放缓冲级。其资源占用为 DAC0、PA15、DMA_CH1、TIMG6 和事件通道 2，不与 ADC 的 DMA_CH0 冲突。

### 方波测频输入

```text
PA12 / TIMA0 CCP3 <- 0 V 到 3.3 V 方波
GND               -> 信号源 GND
范围              -> 1 Hz 到 1 MHz
低/中频输出步进     -> 0.5 Hz
高频输出步进        -> 10 Hz
```

PA12 必须输入满足 MSPM0 数字 IO 电平要求的方波；不得直接接入负电压、5 V 方波或模拟高压信号。低/中频模式采用 TIMA0 上升沿时间捕获，TIMA0 时钟为 312.5 kHz。高频模式切换 TIMA0 到 80 MHz 后进行边沿计数，由 TIMG7 提供 100 ms 基础门控，并对最近 10 个窗口进行连续滑动统计；有效测量窗为 1 s，但仍每 100 ms 更新一次结果。

测频时基来自板载 40 MHz HFXT，而不是内部 SYSOSC。烧录时钟配置变更后的固件后应执行一次系统复位或按下开发板复位键，确保 PLL 时钟树完整生效。

### AD9833 软件 SPI

```text
PB6 -> AD9833 FSYNC / CS
PB7 -> AD9833 DIN / SDA
PB8 -> AD9833 SCLK / SCK
GND -> AD9833 GND
VCC -> 按模块要求供电
```

### DAC8830 软件 SPI

```text
PB9  -> DAC8830 CS1
PB10 -> DAC8830 CS2
PB11 -> DAC8830 SDI
PB12 -> DAC8830 SCLK
GND  -> DAC8830 GND
VCC  -> 按模块要求供电
```

当前 DAC8830 软件换算默认模块硬件量程为 `±10 V`。如果模块跳线帽选择了其他量程，需要同步修改 `source/HDL/DAC8830.h` 中的电压换算宏。

### ADS8688 软件 SPI

```text
PA0  -> ADS8688 DAISY / SDO-1
PA1  -> ADS8688 SDO
PA8  -> ADS8688 SDI
PA9  -> ADS8688 SCLK
PB15 -> ADS8688 nCS
PB16 -> ADS8688 RST/PD
GND  -> ADS8688 GND
VCC  -> 按 ADS8688 模块要求供电，并确认逻辑电平兼容 MSPM0
```

这 6 个信号脚避开当前 UART、ADC、测频、LED、AD9833、DAC8830 和 HFXT 引脚。默认 ADS8688 demo 启用 CH1-CH4、关闭 CH5-CH8，并把 CH1-CH4 配为 `+-10.24 V`，依次使用手动通道模式读取。它输出 `samples:<CH1>,<CH2>,<CH3>,<CH4>`，可在 VOFA+ 中选择文本 FireWater 观察；不要把未通过实物验收的 AUTO_RST 自动扫描接回主链路。如果实际接线不同，集中修改 `source/HDL/ADS8688.h` 顶部引脚宏即可。

### AD9910 软件串行接口

```text
PB13 -> AD9910 CSB
PB14 -> AD9910 SCLK
PA13 -> AD9910 SDIO
PA14 -> AD9910 IO_UPDATE
PA16 -> AD9910 MASTER_RESET
PB17 -> AD9910 PROFILE0
PB18 -> AD9910 PROFILE1
PB19 -> AD9910 PROFILE2
GND  -> AD9910 GND
```

该组为迁移驱动的默认 GPIO，当前不由 SysConfig 分配，且与当前 FFT + DAC 主任务的已用 GPIO 不冲突。AD9910 模块的供电、数字 IO 电平、参考时钟/PLL 配置及模拟输出后级必须以实物和数据手册为准；`AD9910_SYSCLK_HZ`、`AD9910_OUTPUT_FULL_SCALE_MVPP` 与 `AD9910_OUTPUT_AMPLIFIER_GAIN` 位于 `source/HDL/AD9910_Constants.h`，H750 工程的默认值尚未在本板校准。

## 构建

可以使用 EIDE 的 `Debug` 目标构建，也可以直接运行：

```powershell
& "c:\Users\DavidBlackCN\.vscode\extensions\cl.eide-3.27.2\res\tools\win32\unify_builder\unify_builder.exe" -p build\Debug\builder.params --no-color
```

主要产物：

```text
build/Debug/MSPM0G3507.hex
```

已知情况：EIDE 后置任务使用 `cp` 复制 ELF，在 Windows 下可能失败；该失败发生在 hex 生成之后，不影响烧录 `MSPM0G3507.hex`。

### 自动化脚本

`Tools/` 提供与本项目 EIDE/OpenOCD 配置对应的构建、烧录和 USB 串口脚本。首次使用先把 `Tools/config/local.ps1.example` 复制为 Git 忽略的 `Tools/config/local.ps1`，填写本机 EIDE `unify_builder.exe`、OpenOCD 及其 scripts 目录。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\build.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\flash.ps1
python .\Tools\serial_tool.py --list
python .\Tools\serial_tool.py --port COM6
```

烧录脚本会先构建，再通过 CMSIS-DAP 和仓库内 `mspm0l.cfg` 对 `MSPM0G3507.hex` 执行编程、校验和复位。烧录前须确认实际探针与目标板；串口默认 UART0 的 115200 8N1，端口号应先用 `--list` 确认。

项目内置 DriverLib 版本早于当前 SysConfig 生成代码，已在
`libraries/ti/driverlib/m0p/sysctl/dl_sysctl_mspm0g1x0x_g3x0x.h`
回补 MSPM0 SDK 2.10 的内联 API `DL_SYSCTL_enableSYSPLL()`，供
`SYSPLL_ERR_01` 规避代码使用。重新运行 SysConfig 不会覆盖该兼容修改。

## 切换当前 demo

当前运行入口由 `source/hello_world.c` 决定。切换 demo 时，只替换 API 头文件和 init/process 调用即可：

```c
// DAC8830 正弦输出
DAC8830Demo_Init();
DAC8830Demo_Process();

// ADC 原始波形 + FFT 单帧分析
ADC_API_Init();
ADC_API_Process();

// ADC DMA 两帧的 FFT 粗测 + 精测，UART 输出 100 Hz 步进频率
FFTMeasure_API_Init();
FFTMeasure_API_Process();

// 双 ADC 同步采样相位测量：完成一次发现帧和相干帧后输出结果
Phase_API_Init();
Phase_API_Process();

// AD9833 固定 1 kHz 输出
AD9833Demo_Init();

// AD9910 单 Profile 正弦输出，幅度为模块直接输出端的 mVpp
AD9910_API_StartWaveform(AD9910_API_WAVE_SINE, 1000000U, 500U);

// ADS8688 手动读取 CH1-CH4，串口输出 FireWater 电压帧
ADS8688Demo_Init();
ADS8688Demo_Process();

// PA12 方波频率测量，可与当前 DAC demo 后台并行
Frequency_API_Init();
Frequency_API_Process();

Frequency_API_Result frequency;
if (Frequency_API_GetResult(&frequency) && frequency.valid) {
    // frequency.frequencyMilliHz / 1000.0 为 Hz
}

// UART/VOFA 软件正弦
WaveDemo_Init();
WaveDemo_Process();
```

除非正在做集成验证，否则主循环中只保留一个激活 demo。

## 文档

继续开发前建议先阅读：

```text
GUIDE.md   当前项目开发指南和扩展规则
STATUS.md  当前状态、验证记录和下一步任务
```

