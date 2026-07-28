# MSPM0G3507 信号题项目开发指南

本文档说明当前 MSPM0G3507 信号题基础项目的结构、模块职责和后续开发规则。项目目标板是立创天猛星 MSPM0G3507。

## 1. 项目目标

本项目是电赛信号题方向的模块化固件基础工程。当前重点不是一次性完成最终题目，而是先把可观测、可复用的基础模块跑通，再逐步集成。

当前已有模块：

```text
UART 文本输出，可用于串口监视器和 VOFA
AD9833 外部 DDS，软件 SPI 控制
DAC8830 外部 DAC，软件 SPI 控制
ADS8688 外部 8 通道 ADC，软件 SPI 控制
ADC0 定时触发采样，TIMER_0 事件 + DMA CH0
CMSIS-DSP Q15 2048 点 FFT、1～5 次谐波功率积分和 THD
PA12 方波频率测量，范围 1 Hz-1 MHz
片内 DAC0 查表输出，支持正弦/方波/三角波、Vpp 和频率调节
```

当前激活固件：

```text
FFT measure + DAC demo: ADC0 从 PA25 连续完成 4096 点粗测和 4096 点精测，均使用 Hanning 加窗 Q15 FFT；测量范围 1 kHz–100 kHz，结果按 100 Hz 步进经 UART0 输出。同时 PA15/DAC0 经 TIMG6、DAC FIFO 和 DMA_CH1 持续输出波形
```

## 2. 分层规则

保留现有四层目录结构：

```text
source/API/   应用层 demo 和任务流程编排
source/BLL/   业务/数据格式化层
source/FML/   MCU 外设和算法层
source/HDL/   外部芯片驱动和底层软件总线
```

各层职责：

```text
API 调用 BLL/FML/HDL，组合成一个可运行 demo 或任务。
BLL 负责采样数据、频谱数据、串口文本等业务级格式化。
FML 负责 MSPM0 片上外设和算法实现。
HDL 负责外部芯片和它们专用的软件 SPI 引脚。
```

原则：API/BLL 层尽量不要直接散落 TI DriverLib 调用；片上外设放在 FML，外部芯片放在 HDL。

## 3. 主入口规则

当前激活 demo 由 `source/hello_world.c` 选择。虽然文件名仍叫 `hello_world.c`，但它已经不是 hello-world 示例。

当前入口：

```c
#include "API/Phase_API.h"
#include "ti_msp_dl_config.h"

int main(void)
{
    SYSCFG_DL_init();
    Phase_API_Init();

    while (1) {
        Phase_API_Process();
    }
}
```

相位任务完成发现帧、相干帧和非阻塞结果发送后停止。切换 demo 时，只修改 API 头文件和 init/process 调用。不要删除暂时不用的模块。

## 4. 硬件初始化现状

当前 `source/ti_msp_dl_config.c` 和 `source/ti_msp_dl_config.h` 是 SysConfig 风格的初始化文件。它们目前配置了：

```text
CPU 时钟: 40 MHz HFXT + SYSPLL，CPUCLK 80 MHz
UART0:    PA10 TX, PA11 RX, 115200 8N1
TIMER_0:  TIMG0 周期事件发布者
ADC12_0:  ADC0 C2 / PA25, 12 bit, VDDA 参考
DMA_CH0:  ADC0 结果搬运到 SRAM 帧缓冲区
LED:      PB22
FREQ_CAPTURE: TIMA0 CCP3 / PA12，输入捕获或边沿计数
FREQ_GATE:    TIMG7，100 ms 高频门控
DAC_WAVE_TIMER: TIMG6，经事件通道 2 触发 DAC FIFO
DAC0:      PA15 输出，12 bit、VDDA/VSSA 参考、FIFO + DMA_CH1
```

## 4.1 片内 DAC 波形输出

相关文件：

```text
source/API/WaveDemo_API.c
source/API/WaveDemo_API.h
empty_mspm0g3507.syscfg
```

接线与测试：

```text
PA15 / DAC0 OUT -> 示波器 CH1 探头尖端
开发板 GND      -> 示波器地夹
示波器建议       -> DC 耦合、10x 探头、高阻输入
```

初始化后默认输出 1000 mVpp、1 kHz 正弦波。前台调用接口即可改参：

```c
WaveDemo_Set(2000U, 1000U, WAVE_DEMO_SINE);
WaveDemo_Set(1000U, 500U, WAVE_DEMO_SQUARE);
WaveDemo_Set(3300U, 50U, WAVE_DEMO_TRIANGLE);
```

在 1–3906 Hz 范围内，每周期使用 256 个 DAC 更新点；更高频率会自动减少循环表长，保持 DAC FIFO 触发不超过 1 MS/s，最低为每周期 16 点。参数范围为 0–3300 mVpp、1–62500 Hz；例如 10 kHz 使用 100 点/周期和 1 MS/s 触发。`WaveDemo_GetFrequencyMilliHz()` 返回定时器分频取整后的实际频率（mHz）。波形/Vpp/频率更新会短暂停止 TIMG6 和 DMA_CH1 后重装循环表，因此不能将切换当作相位连续或无毛刺切换；高频下的波形平滑度会随每周期采样点减少而下降。

当前调试阶段没有启用低功耗 standby 策略，目的是避免 SWD/MEM-AP 访问异常。

## 5. UART 和 VOFA

相关文件：

```text
source/FML/USART_FML.c
source/FML/USART_FML.h
source/BLL/USART_BLL.c
source/BLL/USART_BLL.h
```

UART 当前使用 `DL_UART_Main_transmitDataBlocking()` 阻塞发送。

串口参数：

```text
115200 8N1
PA10 / UART0 TX
PA11 / UART0 RX
```

VOFA 友好的数值输出格式：

```text
1.23456\r\n
```

`WaveDemo_API` 保留为纯 UART 软件正弦输出 demo，可用于验证串口和 VOFA 显示链路。

## 6. AD9833 使用说明

相关文件：

```text
source/HDL/MySPI.c
source/HDL/MySPI.h
source/HDL/AD9833.c
source/HDL/AD9833.h
source/API/AD9833Demo_API.c
```

默认接线：

```text
PB6 -> AD9833 FSYNC / CS
PB7 -> AD9833 DIN / SDA
PB8 -> AD9833 SCLK / SCK
```

当前参数：

```c
#define AD9833_FCLK_HZ (10000000.0f)
```

如果 AD9833 模块晶振不是 10 MHz，必须修改 `AD9833_FCLK_HZ`，否则输出频率会不准。

`AD9833Demo_API` 会配置固定 1 kHz 正弦输出。当前主入口没有激活它。

## 7. DAC8830 使用说明

相关文件：

```text
source/HDL/DAC8830_SPI.c
source/HDL/DAC8830_SPI.h
source/HDL/DAC8830.c
source/HDL/DAC8830.h
source/API/DAC8830Demo_API.c
```

默认接线：

```text
PB9  -> DAC8830 CS1
PB10 -> DAC8830 CS2
PB11 -> DAC8830 SDI
PB12 -> DAC8830 SCLK
```

驱动写入 16 bit、MSB first 的数据帧。`DAC8830_SetVoltageMvA/B/Both()` 会把毫伏值换算成 16 bit DAC 码值。

当前软件默认输出模式仍是 `±10 V`，毫伏接口换算如下：

```text
-10000 mV -> code 0
0 mV      -> 中间码
+10000 mV -> code 65535
```

驱动已经支持 DAC8830 模块的四种常用跳线模式。硬件跳线改变后，软件应同步选择对应模式，再使用 `DAC8830_SetVoltageMvA/B/Both()`：

```c
DAC8830_SetOutputMode(DAC8830_OUTPUT_BIPOLAR_10V);
DAC8830_SetOutputMode(DAC8830_OUTPUT_BIPOLAR_5V);
DAC8830_SetOutputMode(DAC8830_OUTPUT_UNIPOLAR_5V);
DAC8830_SetOutputMode(DAC8830_OUTPUT_UNIPOLAR_10V);
```

也可以使用更短的快捷函数：

```c
DAC8830_SelectBipolar10V();
DAC8830_SelectBipolar5V();
DAC8830_SelectUnipolar5V();
DAC8830_SelectUnipolar10V();
```

当前内置模式对应的毫伏量程：

```text
DAC8830_OUTPUT_BIPOLAR_10V:  -10000 到 +10000 mV
DAC8830_OUTPUT_BIPOLAR_5V:   -5000 到 +5000 mV
DAC8830_OUTPUT_UNIPOLAR_5V:  0 到 4096 mV
DAC8830_OUTPUT_UNIPOLAR_10V: 0 到 8192 mV
```

注意：`+5 V` 跳线模式表示模块单极性供电/输出模式，DAC8830 实际满量程仍跟 VREF 走；当前模板按常见 VREF=4096 mV 处理，不再按 5000 mV 算码值。如果实测模块 VREF 或放大倍数不同，可用 `DAC8830_SetRangeMv(minMv, maxMv)` 覆盖软件量程。

DAC8830 demo 当前未由主任务调用；切换回该 demo 时，其输出参数为：

```text
OUTA: 64 点查表正弦，每点约 1 ms，幅度 ±5000 mV
OUTB: 0 mV
频率: 约 15 Hz，实际值会受软件 SPI 开销影响
```

## 8. ADS8688 使用说明

相关文件：

```text
source/HDL/ADS8688.c
source/HDL/ADS8688.h
source/API/ADS8688Demo_API.c
source/API/ADS8688Demo_API.h
```

默认接线：

```text
PA0  -> ADS8688 DAISY / SDO-1
PA1  -> ADS8688 SDO
PA8  -> ADS8688 SDI
PA9  -> ADS8688 SCLK
PB15 -> ADS8688 nCS
PB16 -> ADS8688 RST/PD
```

这组引脚避开当前工程其他模块的已占用引脚。GPIO 由 ADS8688 驱动初始化，不属于 SysConfig 生成配置。

驱动从 STM32F103 参考代码移植而来，保留 MSB first 软件 SPI 时序，并提供：

```c
ADS8688_Init();
ADS8688_WriteProgramRegister(addr, data);
ADS8688_ReadProgramRegister(addr);
ADS8688_SetChannelRange(channel, ADS8688_RANGE_BIPOLAR_10V24);
ADS8688_EnterAutoRstMode();
ADS8688_ReadAutoRstData(buffer, 8);
ADS8688_ReadManualChannel(channel);
ADS8688_ReadManualChannels(buffer, 4);
```

`ADS8688Demo_API` 启用 CH1-CH4、关闭 CH5-CH8，并将 CH1-CH4 均设为 `+-10.24 V`。每个采集帧都依次下发 `MAN_Ch_0` 到 `MAN_Ch_3`，再读取对应 16 bit 转换结果；每 64 帧通过 UART0 的 TX 中断环形缓冲异步输出一行 `samples:<CH1>,<CH2>,<CH3>,<CH4>`。电压按 `code / 65536` 换算，格式可直接用于 VOFA+ 文本 FireWater。底层驱动的 AUTO_RST 自动扫描接口仍然保留，但未通过实物验收，不应接入当前应用主链路。

初始化会完成 GPIO、复位、通道关闭和量程寄存器配置，再异步输出 `ok`。若只收到 `ok` 而没有 `samples:`，优先检查 ADS8688 供电、DAISY 是否接地、SDO 电平兼容性和 PA0/PA1/PA8/PA9/PB15/PB16 接线。

注意：ADS8688 是外部高压输入 ADC 模块，测试前必须确认模块供电、模拟输入量程、GND 共地、数字 IO 电平和通道输入没有超过模块允许范围。

## 9. AD9910 使用说明

相关文件：

```text
source/HDL/AD9910.c
source/HDL/AD9910.h
source/HDL/AD9910_Constants.h
source/API/AD9910_API.c
source/API/AD9910_API.h
```

驱动从 `h750_demo_project` 迁移，已替换 STM32 HAL GPIO 调用为 MSPM0 DriverLib 软件串行 GPIO 时序。默认接线为：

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

这些 GPIO 由 `AD9910_GPIO_Init()` 配置，不修改 SysConfig，也不在当前 `hello_world.c` 中自动初始化。调用前必须确认 AD9910 模块的供电、GND 共地、控制 IO 电平兼容性、SYSCLK/PLL 和模拟输出链路；MSPM0 GPIO 仅可接收或驱动符合其 3.3 V IO 规格的信号。

基础单 Profile 正弦接口：

```c
AD9910_API_Status status;

status = AD9910_API_StartWaveform(AD9910_API_WAVE_SINE,
                                  1000000U,
                                  500U);
```

第三个参数是 AD9910 模块直接输出端的目标 mVpp。正弦波也可使用原始 14 bit ASF 码：

```c
AD9910_API_StartSineByAmplitudeCode(1000000U, 0x2000U);
```

驱动还保留 Profile 选择、RAM 三角波/方波和 DRG 三角波接口。RAM 波形通过软件串行口写入，调用时间明显长于单 Profile 更新，不应放入中断或高速采样路径。

`source/HDL/AD9910_Constants.h` 中的 `AD9910_SYSCLK_HZ=1000000000`、`AD9910_OUTPUT_FULL_SCALE_MVPP=7200` 和十倍后级参数继承自 H750 参考板，只能作为待验证的默认值。实际模块 SYSCLK/PLL 或输出后级不同会导致频率或 Vpp 换算不准，需先按实物重新配置、校准并用示波器确认。

当前状态仅为源码迁移完成，尚未构建、烧录或进行硬件验证；切换主任务前需先核对该组接线与当前已连接外设没有冲突。

## 10. 方波测频说明

相关文件：

```text
source/FML/Frequency_FML.c
source/FML/Frequency_FML.h
source/BLL/Frequency_BLL.c
source/BLL/Frequency_BLL.h
source/API/Frequency_API.c
source/API/Frequency_API.h
```

输入接线：

```text
信号源 OUT -> PA12 / TIMA0 CCP3
信号源 GND -> 开发板 GND
输入电平   -> 0 V 到 3.3 V 数字方波
```

测量采用带滞回的双模式结构：

```text
捕获模式: TIMA0 以 312.5 kHz 计时，跨多个上升沿累计周期；输出按 0.5 Hz 取整
高频模式: TIMA0 动态切换到 80 MHz 后统计输入边沿，TIMG7 提供 100 ms 基础门控；对最近 10 窗滑动统计后按 10 Hz 取整
切入高频: 相邻捕获间隔不大于 31 tick，约 10 kHz 以上
退回捕获: 连续两个门宽低于 800 个边沿，约 8 kHz 以下
无信号:   捕获模式约 1.5 s 超时；高频模式门内为 0 时结果无效
有效范围: 1 Hz 到 1 MHz，范围外返回 `valid=false`
```

使用方法：

```c
Frequency_API_Init();

while (1) {
    Frequency_API_Process();

    Frequency_API_Result result;
    if (Frequency_API_GetResult(&result) && result.valid) {
        uint32_t milliHz = result.frequencyMilliHz;
    }
}
```

结果使用整数毫赫兹，避免 Cortex-M0+ 在主测量链路中进行浮点运算。当前入口未运行测频 demo；切回该 demo 后，每次产生新测量结果时在主循环中打印，定时器中断内不执行 UART 操作。

当前时基参考 STM32 示例工程使用外部 HSE 的做法，改为天猛星板载 40 MHz HFXT。此前内部 32 MHz SYSOSC 实测在 10 kHz 输入下显示约 9890-9900 Hz，属于约 1% 的系统时基偏差。高频滑动窗口在累计满 1 s 后开始输出，此后每 100 ms 更新一次，可抑制单个 100 ms 门宽的边沿量化跳变。烧录后需要执行系统复位，避免 PLL 配置未完全生效。

TIMA0 的 CCP 输入经过定时器时钟同步。高频边沿计数不能继续使用捕获模式的 `/256` 分频，否则 312.5 kHz TIMCLK 会在约 150 kHz 输入处开始漏计。当前 FML 在进入高频模式时按“停止计数、关闭定时器时钟、切换到 BUSCLK `/1`、重新初始化、开启时钟”的顺序将 TIMA0 提升到 80 MHz；返回捕获模式时恢复 `/256` 分频，因此不会牺牲低频分辨率。

如果构建在 `ti_msp_dl_config.c` 报告
`undefined reference to DL_SYSCTL_enableSYSPLL`，这是 SysConfig 生成的
`SYSPLL_ERR_01` 规避代码与项目旧版 DriverLib 头文件之间的版本差异。
本项目已在 DriverLib 的 MSPM0G3507 SYSCTL 头文件中回补 SDK 2.10 的内联
实现；不要在生成的 `ti_msp_dl_config.c` 中删除该调用，否则会绕过 TI 的 PLL
错误锁定规避流程。

串口格式：

```text
frequency demo boot, input=PA12
frequency=1234.500 Hz mode=capture
frequency=100000.000 Hz mode=gated
frequency=invalid mode=capture
```

## 11. ADC 采样说明

相关文件：

```text
source/FML/ADC_FML.c
source/FML/ADC_FML.h
source/BLL/ADC_BLL.c
source/BLL/ADC_BLL.h
source/API/ADC_API.c
source/API/ADC_API.h
```

当前参数：

```text
ADC 输入:    ADC0 C2 / PA25
分辨率:      12 bit
参考电压:    VDDA，代码中按 3.3 V 处理
粗测帧:      4096 点，2 MSPS
精测帧:      2048 点，按基频动态设为 min(2 MSPS, 32 × 基频)
触发源:      TIMG0 事件
DMA:         CH0, ADCMEM0 -> SRAM
```

`ADC_API` 保留为旧的单帧频谱验证 demo。当前 `THD_API` 使用同一 ADC/DMA 资源完成粗测与精测，不在采样期间输出原始数据。

UART 无法实时承载 2 MSPS 连续数据流。打印必须发生在采样停止之后。

## 11.1 FFT 粗测和精测频率

相关文件：

```text
source/FML/FFTMeasure_FML.c
source/FML/FFTMeasure_FML.h
source/BLL/FFTMeasure_BLL.c
source/BLL/FFTMeasure_BLL.h
source/API/FFTMeasure_API.c
source/API/FFTMeasure_API.h
```

该模块独立于 `ADC_API` 的单帧文本输出状态机，但复用 `ADC_FML` 的 ADC0、TIMG0 和 DMA_CH0。因此不能与 `ADC_API`、`THD_API` 同时运行。当前流程为：

```text
粗测：4096 点，1 MS/s，Hanning 窗 + Q15 4096 点 CFFT，定位 1 kHz–100 kHz 峰值
精测：4096 点，400 kS/s，Hanning 窗 + Q15 4096 点 CFFT，在粗测值 ±1.5 kHz 内搜索峰值
波形识别：4096 点，1 MS/s，Hanning 窗 + Q15 4096 点 CFFT；比较基波与三次谐波能量
输出：三点抛物线插值后的频率按 100 Hz 步进量化，再输出正弦或三角波识别结果
```

精测 FFT 的原始 bin 间隔约为 97.7 Hz，满足 100 Hz 输出分辨率。测量完成后 UART0 输出示例：

```text
frequency=10000 Hz
waveform=sine
```

频率行是按 100 Hz 步进量化后的最终频率；波形行来自最后一帧 FFT 中基波与三次谐波能量的比较，当前只识别 `sine` 和 `triangle`，未满足条件时输出 `unknown`。频率和波形行通过 UART0 TX 中断环形缓冲非阻塞发送，采集和 FFT 分析路径不等待串口完成。当前仅完成源码实现，仍需用已知 1 kHz、10 kHz、100 kHz 的正弦和三角波输入进行构建和上板验证。

## 12. FFT 说明

相关文件：

```text
source/FML/FFT_FML.c
source/FML/FFT_FML.h
source/BLL/FFT_BLL.c
source/BLL/FFT_BLL.h
```

当前实现：

```text
CMSIS-DSP Q15 CFFT
FFT 长度: 2048
频谱长度: 1024
Hanning 窗
FFT 前去均值
基波峰值搜索和三点插值
基波及 2～5 次谐波附近的 Q15 复数功率积分
```

MSPM0G3507 是 Cortex-M0+，没有硬件 FPU。后续如果完整 FFT 性能不够，应优先考虑：

```text
降低 FFT 点数
对固定频点使用 Goertzel 算法
减少 UART 调试输出
用编译开关控制调试打印
```

## 13. THD USB-to-TTL 使用方法

接线：

```text
PA10 / UART0 TX -> USB-to-TTL RXD
PA11 / UART0 RX <- USB-to-TTL TXD
开发板 GND      -> USB-to-TTL GND
USB-to-TTL VCC  -> 不连接
USB-to-TTL 逻辑 -> 3.3 V
```

待测信号经模拟前端送入 PA25 / ADC0 C2。直接软件验证时，发生器必须与开发板共地，输出增加约 1.65 V DC Offset，且始终保持在 0～3.3 V；该直连方式不替代低幅度正式前端。

串口为 115200 8N1，命令以 CRLF 结束：

```powershell
python .\Tools\serial_tool.py --list
python .\Tools\serial_tool.py --port COM6 --command "help"
python .\Tools\serial_tool.py --port COM6 --command "measure" --response-wait 10
python .\Tools\serial_tool.py --port COM6 --command "result"
python .\Tools\serial_tool.py --port COM6 --command "harmonics"
python .\Tools\serial_tool.py --port COM6 --command "wave"
```

`measure` 自动完成 4096 点粗测、2048 点精测和 1～5 次谐波处理。完成后输出 `RESULT`，有效结果随后输出 `HARMONICS`；`wave` 按需输出 64 点单周期 ADC 码。`capture_ms` 仅表示两帧采样窗口总时长，不是包含 FFT 和串口发送的端到端耗时。

当前命令：`help`、`version`、`status`、`measure`、`result`、`harmonics`、`wave` 和 `abort`。测量期间再次发 `measure` 会返回 busy；`abort` 仅停止正在进行的 ADC 帧。

## 14. 新功能开发流程

建议按这个顺序添加新功能：

1. 先用一个小 API demo 验证外设或算法。
2. 把引脚定义集中放在对应 HDL/FML 头文件中。
3. 上电打印简短 UART boot 行，方便确认当前固件入口。
4. 构建并确认 `build/Debug/MSPM0G3507.hex` 已重新生成。
5. 把测试现象和接线更新到 `STATUS.md`。

在新模块通过 UART、VOFA、示波器或逻辑分析仪验证之前，不要急着把它混入最终 ADC/FFT/DAC 集成流程。

## 15. 双 ADC 同步相位测量

双 ADC 相位测量模块位于 `source/FML/DualADCPhase_FML.*`、
`source/BLL/Phase_BLL.*` 和 `source/API/Phase_API.*`。它使用 ADC0 CH2 /
PA25 采集通道 1 参考信号，使用 ADC1 CH2 / PA17 采集通道 2 被测信号；
TIMG0 的同一 ZERO_EVENT 通过两个事件通道同步触发两路 ADC，DMA_CH0 和
DMA_CH2 分别搬运两路数据。

接线要求：两路信号与开发板共地，且 PA25、PA17 输入均必须为 0 V 到
3.3 V。负压、双极性或超过 3.3 V 的源必须先经过偏置、限幅和保护前端，
不能直接连接到 MCU ADC。结果定义为 `phase(PA17) - phase(PA25)`，范围
`(-180, 180]` 度。

任务先以 1 MS/s 同步采样一帧发现频率，再选取接近整数周期的可实现采样
率采集相干帧，对两路基波做正交拟合。当前 API 一次输出一个结果，UART0
以 VOFA CSV 格式非阻塞发送：`phase_deg,frequency_hz,ch1_vpp_v,ch2_vpp_v`；
TX 环形缓冲区暂满时保留结果并由主循环重试。调用方法、错误数值和互斥资源见
`PHASE_MEASUREMENT.md`。
相位模块与 `ADC_API`、`FFTMeasure_API` 和 `THD_API` 互斥，不能同时运行。
模拟前端相位误差尚未标定，必须先将同一信号同时接入两路做零相位校准，再
开展板级精度验证。

## 16. 自动编译、烧录与 USB 串口

仓库根目录 `Tools/` 已提供 EIDE 构建、CMSIS-DAP/OpenOCD 烧录和 UART0 串口脚本。首次使用时复制 `Tools/config/local.ps1.example` 为 Git 忽略的 `Tools/config/local.ps1`，并填写本机工具路径。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\build.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\flash.ps1
python .\Tools\serial_tool.py --list
python .\Tools\serial_tool.py --port COM6
python .\Tools\serial_tool.py --port COM6 --command "measure" --wait-valid-result --result-timeout 10
```

`build.ps1` 使用本工程 `build/Debug/builder.params`，并验证 `build/Debug/MSPM0G3507.hex` 已生成。`flash.ps1` 总是先构建，再经 CMSIS-DAP、`mspm0l.cfg` 和 OpenOCD 执行编程、校验和复位；仅在确认探针和用户明确授权烧录后调用。串口脚本默认 UART0 的 PA10/PA11、115200 8N1，端口号应先由 `--list` 确认。对自动扫点，使用 `--wait-valid-result`：脚本会等待完整的 `RESULT valid=1 ... flags=0x0000` 行或在 `--result-timeout` 后报超时，不能以固定延时替代该判定。

