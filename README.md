# MSPM0G3507 电赛信号题基础项目

本仓库是面向电赛信号题的 MSPM0G3507 基础固件项目。当前目标开发板是立创天猛星 MSPM0G3507，不是旧 README 中提到的模板板卡。

当前固件入口是片内 DAC0 波形输出 demo：DMA 循环向 DAC FIFO 搬运 64 点查表缓冲区，TIMG6 事件决定输出频率。方波测频、DAC8830、UART/VOFA、ADS8688、AD9833、ADC+DMA 和 Q15 FFT 等模块仍保留在工程中，但主任务不运行这些 demo。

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
WaveDemo_Init();

while (1) {
    WaveDemo_Process();
}
```

默认输出为 PA15 上的 1000 mVpp、1 kHz 正弦波，不需要主循环参与 DMA 或 DAC 输出。用户在前台代码中调用：

```c
WaveDemo_Set(2000U, 1000U, WAVE_DEMO_SINE);
WaveDemo_Set(1000U, 500U, WAVE_DEMO_SQUARE);
WaveDemo_Set(3300U, 50U, WAVE_DEMO_TRIANGLE);
```

`vppMilliVolt` 的有效范围为 0–3300 mV，`frequencyHz` 的有效范围为 1–15625 Hz；频率取整后的实际值可由 `WaveDemo_GetFrequencyMilliHz()` 获取。波形/Vpp 切换只改 DMA 循环源缓冲区，不停 DMA。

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
| UART 输出 | `FML/USART_FML.*`, `BLL/USART_BLL.*` | 可用，UART0 阻塞发送 |
| 片内 DAC 波形输出 | `API/WaveDemo_API.*` | 当前激活；PA15、DAC0 FIFO + DMA_CH1、TIMG6 事件，正弦/方波/三角波 |
| AD9833 DDS | `HDL/MySPI.*`, `HDL/AD9833.*`, `API/AD9833Demo_API.*` | 已移植，之前验证过 1 kHz 正弦 |
| ADC 帧采样 | `FML/ADC_FML.*`, `BLL/ADC_BLL.*`, `API/ADC_API.*` | 已实现单帧采样 |
| FFT 频谱 | `FML/FFT_FML.*`, `BLL/FFT_BLL.*` | CMSIS-DSP Q15 1024 点 CFFT |
| DAC8830 输出 | `HDL/DAC8830_SPI.*`, `HDL/DAC8830.*`, `API/DAC8830Demo_API.*` | 已保留，当前主任务不运行 |
| ADS8688 采集 | `HDL/ADS8688.*`, `API/ADS8688Demo_API.*` | 当前激活 demo，软件 SPI 手动读取 CH1 并打印原始码 |
| 方波测频 | `FML/Frequency_FML.*`, `BLL/Frequency_BLL.*`, `API/Frequency_API.*` | 已保留，PA12 输入并通过 UART 打印 |

## 引脚表

### UART0

```text
PA10 / UART0 TX -> USB-TTL RX 或板载 CH340 RXD
PA11 / UART0 RX <- USB-TTL TX 或板载 CH340 TXD
GND             -> GND
串口参数         -> 115200 8N1
```

### ADC 输入

```text
PA25 / ADC0 C2 -> 待测模拟信号
GND            -> 信号地
输入范围        -> 0 V 到 3.3 V
```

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

这 6 个信号脚避开当前 UART、ADC、测频、LED、AD9833、DAC8830 和 HFXT 引脚。默认 ADS8688 demo 只启用 CH1，关闭 CH0 和 CH2-CH7，并把 CH1 量程设为 `0.625*Vref` 后使用手动通道模式读取。如果实际接线不同，集中修改 `source/HDL/ADS8688.h` 顶部引脚宏即可。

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

// AD9833 固定 1 kHz 输出
AD9833Demo_Init();

// ADS8688 手动读取 CH1，串口打印 raw code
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

