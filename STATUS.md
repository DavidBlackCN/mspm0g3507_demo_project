# MSPM0G3507 信号题项目状态

本文档记录当前立创天猛星 MSPM0G3507 信号题基础项目的固件状态、验证现象和后续任务。

## 当前激活固件

当前入口：

```text
source/hello_world.c -> WaveDemo_Init() / WaveDemo_Process()
```

当前行为：

```text
主任务运行片内 DAC0 查表波形输出 demo
DAC0 输出脚为 PA15，DMA_CH1 循环搬运 64 点缓冲区到 DAC FIFO
TIMG6 零事件经事件通道 2 触发 DAC FIFO；主循环不需要轮询输出
上电默认输出 1000 mVpp、1 kHz 正弦波；UART 不输出波形数据
ADS8688、方波测频和 DAC8830 demo 保留，但当前不初始化或运行
```

串口参数：

```text
115200 8N1
```

复位后串口输出示例：

```text
WaveDemo_Init() 后 DAC0/PA15 持续输出默认正弦波
调用 WaveDemo_Set() 后输出切换为请求的 Vpp、频率和波形
```

运行时参数接口：

```c
WaveDemo_Set(2000U, 1000U, WAVE_DEMO_SINE);      // 2.0 Vpp, 1 kHz 正弦
WaveDemo_Set(1000U, 500U, WAVE_DEMO_SQUARE);     // 1.0 Vpp, 500 Hz 方波
WaveDemo_Set(3300U, 50U, WAVE_DEMO_TRIANGLE);    // 3.3 Vpp, 50 Hz 三角波
```

`vppMilliVolt` 限制为 0–3300 mV，`frequencyHz` 限制为 1–15625 Hz；
`WaveDemo_GetFrequencyMilliHz()` 可读取 TIMG6 分频取整后的实际频率。
切换波形或 Vpp 时只重写 DMA 源缓冲区，DMA_CH1 不会被停用；切换瞬间最多可能看到一个由旧/新查表点组成的过渡周期，之后连续输出新波形。

以下为历史 DAC8830 验证记录，当前 ADS8688 固件不运行 DAC8830：

当 DAC8830 模块硬件量程设置为 `±10 V` 时，OUTA 预期现象：

```text
正弦波中心接近 0 V
电压范围约 -5 V 到 +5 V
频率约 15 Hz，实际频率会受软件 SPI 开销影响
```

已观察到的验证现象：

```text
复位后可看到 UART 启动信息。
固定 0 mV DAC8830 demo 中，OUTA 实测约 20 mV，接近 0 V，作为初始验证正常。
在 0 mV 验证后，已把 DAC8830 demo 改成 OUTA 正弦输出。
```

## 构建状态

最近验证过的构建命令：

```powershell
& "c:\Users\DavidBlackCN\.vscode\extensions\cl.eide-3.27.2\res\tools\win32\unify_builder\unify_builder.exe" -p build\Debug\builder.params --no-color
```

构建结果：

```text
固件编译/链接: 成功
生成镜像: build/Debug/MSPM0G3507.hex
ADS8688 驱动: 已加入构建源列表并通过编译
ADS8688 CH1 单通道 demo: 已编译/链接成功，待烧录和外部模块验证
方波测频模块: SysConfig 生成成功，全部源码编译/链接成功
片内 DAC0 波形 demo: SysConfig 已生成，全部源码编译/链接成功，待烧录和示波器验证
已知后置任务问题: EIDE Copy ELF 任务使用 `cp`，在 Windows 下会失败
```

本次构建的资源占用：FLASH 12192 B（9.30%），SRAM 912 B（2.78%）。

`cp` 失败发生在 hex 生成之后，不影响烧录 `build/Debug/MSPM0G3507.hex`。

已新增 `Tools/build.ps1`、`Tools/flash.ps1` 和 `Tools/serial_tool.py`，分别对应 EIDE Debug 构建、CMSIS-DAP/OpenOCD 编程校验复位和 UART0 USB 串口观察。工具路径需要由用户在 Git 忽略的 `Tools/config/local.ps1` 中填写。2026-07-23 已使用脚本通过 Horco CMSIS-DAP（VID:PID `faed:4873`）完成编译、烧录、校验和复位；`mspm0l.cfg` 已将 OpenOCD CRC 校验工作区指定到 G3507 SRAM 的 `0x20200000`，校验不再超时回退。该结果仅证明烧录工具校验成功，DAC 波形仍待示波器实测。

本次 SysConfig 使用 1.26.2 重新生成，结果为 0 error、2 个 DAC12 引脚分配提示 warning（无建议解，已由配置明确使用 DAC0/PA15）；另有既有的 Flash、ADC 和外设低功耗保留 info。生成成功不代表 PA15 上已经观察到模拟输出。

最新测频优化已随本次 Debug 构建通过编译/链接；其硬件验证仍待完成。优化内容：时基由内部 32 MHz SYSOSC 改为板载 40 MHz HFXT + SYSPLL 80 MHz；高频统计改为最近 10 个 100 ms 窗口的滑动和。

高频实测发现约 150 kHz 以上开始偏低，例如输入 160 kHz 时显示约 152.5 kHz。原因已定位为高频边沿计数仍沿用捕获模式的 TIMA0 `/256` 分频，312.5 kHz TIMCLK 无法可靠同步更高频率的 CCP 输入。现已改为捕获模式使用 312.5 kHz、高频计数模式动态切换到 80 MHz；修复后按要求未自动编译，等待手动构建和 160 kHz 至 1 MHz 实测。

手动构建曾在 `ti_msp_dl_config.c` 的 `SYSPLL_ERR_01` 规避代码处报告
`undefined reference to DL_SYSCTL_enableSYSPLL`。原因是项目内置 DriverLib
头文件早于 MSPM0 SDK 2.10 生成代码；现已将 SDK 2.10 的同名内联实现最小
回补到项目 DriverLib 头文件。修复后按用户要求未自动重新编译，等待手动验证。

## 当前接线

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
输入限制        -> 保持在 0 V 到 3.3 V 范围内
```

### 片内 DAC 波形输出

```text
PA15 / DAC0 OUT -> 示波器探头尖端
GND             -> 示波器地夹
输出范围         -> 约 0 V 到 VDDA；本工程按 VDDA=3.3 V 限制 Vpp
推荐负载         -> 高阻示波器或高阻后级，不能直接短路或驱动低阻负载
```

当前资源占用：DAC0、PA15、DMA_CH1、TIMG6 和事件通道 2。ADC0 的 DMA_CH0、TIMG0 和 TIMG7 保持原有归属。

### 方波测频输入

```text
PA12 / TIMA0 CCP3 <- 方波信号
GND               -> 信号源 GND
数字电平           -> 0 V 到 3.3 V
测量范围           -> 1 Hz 到 1 MHz
```

### AD9833 软件 SPI

```text
PB6 -> FSYNC / CS
PB7 -> DIN / SDA
PB8 -> SCLK / SCK
```

### DAC8830 软件 SPI

```text
PB9  -> CS1
PB10 -> CS2
PB11 -> SDI
PB12 -> SCLK
```

### ADS8688 软件 SPI

```text
PA0  -> DAISY / SDO-1
PA1  -> SDO
PA8  -> SDI
PA9  -> SCLK
PB15 -> nCS
PB16 -> RST/PD
```

以上 6 个信号脚集中在天猛星下方排针顶部的 2x4 区域；GPIO 由 ADS8688 软件驱动初始化。

### 用户 LED

```text
PB22 -> 板载 LED，由 SysConfig 初始化；当前 DAC8830 demo 未使用
```

## 模块状态

| 模块 | 状态 | 说明 |
| --- | --- | --- |
| UART0 | 可用 | 阻塞发送，115200 8N1 |
| VOFA 文本输出 | 之前已验证 | `WaveDemo_API` 输出数值型正弦数据 |
| AD9833 | 已移植，之前已验证 | 默认 10 MHz 参考时钟，1 kHz 正弦 demo |
| ADC0 + DMA | 已实现 | 1024 点，2 MSPS，单帧采样 |
| FFT | 已实现 | CMSIS-DSP Q15 1024 点 CFFT |
| DAC8830 | 已保留，当前不运行 | 可按需切回 OUTA 正弦 demo |
| ADS8688 | 当前激活，待硬件验证 | 软件 SPI 手动读取 CH1，关闭 CH0 和 CH2-CH7，每约 100 ms 通过 UART0 打印原始码 |
| 方波测频 | 已保留，待硬件标定 | PA12 输入；低/中频 0.5 Hz 步进，高频 10 Hz 步进；UART0 打印 |
| 最终信号分离应用 | 尚未集成 | 需要结合 MSPM0 性能重新设计 API 状态机 |

## ADC/FFT 单帧模式

如需切回 ADC/FFT 验证，把 `source/hello_world.c` 改为：

```c
#include "API/ADC_API.h"

int main(void)
{
    SYSCFG_DL_init();
    ADC_API_Init();

    while (1) {
        ADC_API_Process();
    }
}
```

期望 UART 输出顺序：

```text
raw begin
<1024 行电压数据>
raw end
spectrum begin
<512 行归一化频谱数据>
spectrum end
FFT peak=<...>
FFT second=<...>
```

注意：该模式只采集一帧并停止，适合验证，不是连续采样流模式。

## DAC8830 状态说明

当前 DAC8830 驱动默认 `±10 V` 输出模式，电压换算如下：

```text
-10000 mV -> code 0
0 mV      -> 中间码
+10000 mV -> code 65535
```

实际模拟输出范围由 DAC8830 模块硬件跳线和 VREF 决定。现在软件已提供模式切换接口，不需要再手改 `RANGE/SHIFT/MIN/MAX` 宏：

```c
DAC8830_SelectBipolar10V();   // -10000 到 +10000 mV
DAC8830_SelectBipolar5V();    // -5000 到 +5000 mV
DAC8830_SelectUnipolar5V();   // 0 到 4096 mV，满量程跟 VREF
DAC8830_SelectUnipolar10V();  // 0 到 8192 mV
```

如果实测模块 VREF 或放大倍数不同，可用 `DAC8830_SetRangeMv(minMv, maxMv)` 覆盖当前软件量程。

当前 demo 常量：

```text
DAC8830_DEMO_TABLE_LEN       = 64
DAC8830_DEMO_SAMPLE_DELAY_MS = 1
DAC8830_DEMO_OUTPUT_MODE     = DAC8830_OUTPUT_BIPOLAR_10V
DAC8830_DEMO_AMPLITUDE_MV    = 5000
```

## 已知问题和注意事项

```text
EIDE 后置 `cp` 任务在 Windows 下会失败，但 hex 已成功生成。
当前固件是模块验证 demo，不是最终电赛应用。
UART 输出是阻塞式，不要放进高速采样循环。
ADC 输入必须保持在 MSPM0 ADC 允许范围内。
ADS8688 默认引脚为 PA0、PA1、PA8、PA9、PB15、PB16，当前只完成源码和构建验证，尚未证明外部模块供电、接线、量程和读数正确。
首次烧录单通道固件后，实物只输出 `ads8688 demo boot`，说明异常发生在原 `ADS8688_Init()` 返回之前。当前诊断固件已拆分 GPIO、复位、寄存器写入和寄存器读回阶段输出，等待根据最后一条串口信息继续定位。
第一版阶段诊断固件仍只输出 boot，已进一步把 GPIO 初始化拆成 01-17 编号操作；等待根据最后一个编号定位具体 PINCM、锁存或方向寄存器访问。
实物细分日志停在 `ads8688 gpio 16 cs output`。该日志是在操作前打印，只能说明下一条语句是 PB15 输出使能；器件头文件和 DriverLib 均支持 PB15，不能据此判定引脚或接线错误。已保留原接线，并加入 NMI/HardFault 串口诊断以确认 CPU 是否进入异常处理。
进一步对照确认 PB15 主动输出高电平时 CPU 仍运行，但板载 UART 暂时不可用；PB15 拉低后 UART 恢复。nCS 已改为开漏式控制：低电平主动驱动，高电平释放为高阻并使用内部上拉，不改变原接线。
方波测频已通过 SysConfig、编译和链接验证，尚未使用信号源/频率计完成 1 Hz-1 MHz 全量程硬件标定。
旧版 SYSOSC 时基在 10 kHz 实测显示 9890-9900 Hz；本次 HFXT 和 1 s 滑动窗口优化完成后尚待重新实测。
PA12 只允许符合 MSPM0 数字 IO 规格的 0 V-3.3 V 方波，外部高压或负压信号必须先限幅和整形。
MSPM0G3507 没有 FPU，浮点计算要谨慎使用。
根 `.syscfg` 已补齐 UART、ADC、DMA、ADC 触发定时器、LED 和测频资源，并重新生成配置文件。
```

## 建议下一步

1. 用校准信号源依次输入 1 Hz、10 Hz、1 kHz、10 kHz、100 kHz、1 MHz，记录测频误差和量程切换稳定性。
2. 用示波器确认 DAC8830 OUTA 正弦的实际幅度和频率，并记录结果。
3. 决定最终信号题输出使用 DAC8830 还是 AD9833，或两者各自承担不同角色。
4. 按实际 ADS8688 模块接线核对 PA0、PA1、PA8、PA9、PB15、PB16，先用诊断固件确认是否出现 `fault nmi ...` 或 `fault hardfault`，再观察 CH1 raw code 是否随输入变化。
5. 增加一个集中配置或编译开关，用于选择当前激活 demo。
6. 用已知频率输入重新验证 ADC/FFT 误差。
7. 在单模块都稳定后，再设计最终信号分离 API 状态机。

