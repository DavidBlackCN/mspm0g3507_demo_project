# MSPM0G3507 信号题项目状态

本文档记录当前立创天猛星 MSPM0G3507 信号题基础项目的固件状态、验证现象和后续任务。

## 当前激活固件

当前入口：

```text
source/hello_world.c -> Frequency_API_Init() / Frequency_API_Process()
```

当前行为：

```text
主任务只运行 PA12 方波测频
每次产生新结果时通过 UART0 打印频率和测量模式
DAC8830 demo 不再初始化或运行
```

串口参数：

```text
115200 8N1
```

复位后串口输出示例：

```text
frequency demo boot, input=PA12
frequency=1000.000 Hz mode=capture
frequency=100000.000 Hz mode=gated
```

以下为历史 DAC8830 验证记录，当前测频固件不运行 DAC8830：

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
方波测频模块: SysConfig 生成成功，全部源码编译/链接成功
已知后置任务问题: EIDE Copy ELF 任务使用 `cp`，在 Windows 下会失败
```

`cp` 失败发生在 hex 生成之后，不影响烧录 `build/Debug/MSPM0G3507.hex`。

最新测频优化尚未编译，按要求留给用户手动构建。优化内容：时基由内部 32 MHz SYSOSC 改为板载 40 MHz HFXT + SYSPLL 80 MHz；高频统计改为最近 10 个 100 ms 窗口的滑动和。SysConfig 1.26.2 已重新生成且无 warning，只有外围保留和 ADC 配置相关 info。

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
PB13 -> DAISY / SDO-1
PB14 -> SDO
PB15 -> SDI
PB16 -> SCLK
PB17 -> nCS
PB18 -> RST/PD
```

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
| ADS8688 | 已移植，待硬件验证 | 软件 SPI，支持 program register 读写、手动通道读取和 AUTO_RST 8 通道扫描 |
| 方波测频 | 当前激活，待硬件标定 | PA12 输入；低/中频 0.5 Hz 步进，高频 10 Hz 步进；UART0 打印 |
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
ADS8688 默认引脚为 PB13-PB18，当前只完成源码和构建验证，尚未证明外部模块供电、接线、量程和读数正确。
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
4. 按实际 ADS8688 模块接线核对 PB13-PB18，先用 `ADS8688Demo_API` 观察 8 通道 raw code 是否随输入变化。
5. 增加一个集中配置或编译开关，用于选择当前激活 demo。
6. 用已知频率输入重新验证 ADC/FFT 误差。
7. 在单模块都稳定后，再设计最终信号分离 API 状态机。

