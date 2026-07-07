# MSPM0G3507 电赛信号题基础项目

本仓库是面向电赛信号题的 MSPM0G3507 基础固件项目。当前目标开发板是立创天猛星 MSPM0G3507，不是旧 README 中提到的模板板卡。

当前固件入口是 DAC8830 验证 demo：通过 DAC8830 模块让 OUTA 输出低频正弦波，OUTB 保持 0 mV。项目中同时保留了 UART/VOFA 输出、AD9833 控制、ADC+DMA 采样和 Q15 FFT 分析等已移植模块，方便后续组合成完整信号题方案。

## 硬件目标

```text
开发板:   立创天猛星 MSPM0G3507
MCU:      TI MSPM0G3507, Cortex-M0+
当前时钟: SYSOSC base, SysConfig 输出为 32 MHz
工具链:   arm-none-eabi-gcc, EIDE 工程
SDK 风格: TI DriverLib / SysConfig 生成初始化代码
```

## 当前固件行为

复位后，[source/hello_world.c](source/hello_world.c) 执行：

```c
SYSCFG_DL_init();
DAC8830Demo_Init();

while (1) {
    DAC8830Demo_Process();
}
```

串口期望输出：

```text
dac8830 demo boot
dac8830 OUTA sine +/-5000mV, OUTB 0mV
```

如果 DAC8830 模块硬件量程设置为 `±10 V`，示波器上应看到：

```text
OUTA: 约 -5 V 到 +5 V 的低频正弦，频率约 15 Hz
OUTB: 约 0 V
```

正弦频率故意设置得很低，便于示波器观察。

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
| UART/VOFA 软件正弦 | `API/WaveDemo_API.*` | 保留用于 VOFA 验证 |
| AD9833 DDS | `HDL/MySPI.*`, `HDL/AD9833.*`, `API/AD9833Demo_API.*` | 已移植，之前验证过 1 kHz 正弦 |
| ADC 帧采样 | `FML/ADC_FML.*`, `BLL/ADC_BLL.*`, `API/ADC_API.*` | 已实现单帧采样 |
| FFT 频谱 | `FML/FFT_FML.*`, `BLL/FFT_BLL.*` | CMSIS-DSP Q15 1024 点 CFFT |
| DAC8830 输出 | `HDL/DAC8830_SPI.*`, `HDL/DAC8830.*`, `API/DAC8830Demo_API.*` | 当前激活 demo，OUTA 正弦 |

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

