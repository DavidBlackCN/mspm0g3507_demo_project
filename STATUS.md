# MSPM0G3507 信号题项目状态

本文档记录当前立创天猛星 MSPM0G3507 信号题基础项目的固件状态、验证现象和后续任务。

## 当前激活固件

当前入口：

```text
source/hello_world.c -> DAC8830Demo_Init() / DAC8830Demo_Process()
```

当前行为：

```text
DAC8830 OUTA 输出慢速正弦波
DAC8830 OUTB 保持 0 mV
UART 在复位后打印一次启动/状态信息
```

串口参数：

```text
115200 8N1
```

复位后期望串口输出：

```text
dac8830 demo boot
dac8830 OUTA sine +/-5000mV, OUTB 0mV
```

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
已知后置任务问题: EIDE Copy ELF 任务使用 `cp`，在 Windows 下会失败
```

`cp` 失败发生在 hex 生成之后，不影响烧录 `build/Debug/MSPM0G3507.hex`。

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
| DAC8830 | 当前激活 | OUTA 正弦，OUTB 0 mV |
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
MSPM0G3507 没有 FPU，浮点计算要谨慎使用。
SysConfig 生成文件当前存在本地调试修改，重新生成前需要谨慎比对。
```

## 建议下一步

1. 用示波器确认 DAC8830 OUTA 正弦的实际幅度和频率，并记录结果。
2. 决定最终信号题输出使用 DAC8830 还是 AD9833，或两者各自承担不同角色。
3. 增加一个集中配置或编译开关，用于选择当前激活 demo。
4. 用已知频率输入重新验证 ADC/FFT 误差。
5. 在单模块都稳定后，再设计最终信号分离 API 状态机。

