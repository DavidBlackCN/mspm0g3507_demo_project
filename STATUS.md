# MSPM0G3507 信号题项目状态

本文档记录当前立创天猛星 MSPM0G3507 信号题基础项目的固件状态、验证现象和后续任务。

## 当前激活固件

当前入口：

```text
source/hello_world.c -> ADS8688Demo_Init() / ADS8688Demo_Process()
```

当前行为：

```text
主任务运行 ADS8688 四通道手动轮询：CH1-CH4 依次发送 `MAN_Ch_n` 命令并读取 16 bit 转换结果，均配置为 `+-10.24 V`；CH5-CH8 关闭
UART0（PA10/PA11，115200 8N1）上电异步输出 `ok`，随后每 64 个四通道采集帧输出 `samples:<CH1>,<CH2>,<CH3>,<CH4>` FireWater 电压帧；输出使用 TX 中断环形缓冲，不阻塞 GPIO 软件 SPI 采集循环
ADS8688 使用 PA0=DAISY、PA1=SDO、PA8=SDI、PA9=SCLK、PB15=nCS、PB16=RST/PD；不使用硬件 SPI、AUTO_RST 自动扫描、DMA、片内 ADC、定时器或 DAC
ADC、FFT、相位、THD、方波测频和 DAC demo 均保留，但当前不初始化或运行
```

2026-07-28 已参考 `ADS8688_PORTING.md` 与 H750 参考工程迁移 ADS8688 已验证的
四通道手动轮询方案：新增头文件内联的 `ADS8688_BLL`，以整数微伏完成 16 bit 原始码至电压的
换算；`ADS8688Demo_API` 配置 CH1-CH4 为 `+-10.24 V`、关闭 CH5-CH8，并逐路执行
`MAN_Ch_n` 后读取转换结果。当前入口已切至该 demo，UART0 先异步发送 `ok`，随后
每 64 帧发送 `samples:ch1,ch2,ch3,ch4` FireWater 文本帧。保留软件 SPI 与 PB15
开漏式 nCS 释放策略；未启用硬件 SPI、AUTO_RST 自动扫描或 DMA。本次未修改 SysConfig，
未运行 SysConfig 生成、Debug 构建、烧录或硬件验收。

2026-07-27 新增独立 `FFTMeasure_API/BLL/FML` 链路，不修改 `ADC_API` 的单帧
采样和电压文本输出状态机。该链路使用 ADC0/PA25、TIMG0 与 DMA_CH0 完成三帧
异步采样；每帧采集完成后才执行 FFT 和 UART 输出。粗测使用 1 MS/s 4096 点，
精测使用 400 kS/s 4096 点，并使用 Hanning 窗、CMSIS-DSP Q15 CFFT、频谱峰值和
三点抛物线插值；精测 bin 间隔约 97.7 Hz，最终量化到 100 Hz。最后一帧以 1 MS/s
计算基波与三次谐波能量，识别正弦波或三角波。该识别修改尚未重新构建、烧录或以
1/10/100 kHz 已知正弦/三角波信号上板验证。

2026-07-27 已为 FFT 测频主任务完成 Debug 构建并通过 Horco CMSIS-DAP v2
（VID:PID `faed:4873`）烧录。`FFT_MEASURE` 成功/失败行已改用 UART0 TX
中断环形缓冲非阻塞发送，采集和 FFT 分析状态机不等待串口发送完成。OpenOCD
报告 `Programming Finished`、`Verified OK` 和 `Resetting Target`；镜像为
`build/Debug/MSPM0G3507.hex`，资源占用为 FLASH 47208 B（36.02%）、SRAM
28520 B（87.04%）。SRAM 余量约 4.2 KiB，后续增加缓冲、深调用或大局部变量前
必须重新评估栈余量。EIDE 后置 `Copy ELF` 仍因 Windows 缺少 `cp` 失败，但发生
在 HEX 生成后，不影响本次编程、校验和复位。本次未在复位后监听 COM13，且尚未
使用已知 1/10/100 kHz 信号验证 FFT 测量结果。

2026-07-27 已为 ADC + DAC 主任务完成 Debug 构建并通过 Horco CMSIS-DAP v2
（VID:PID `faed:4873`）烧录。ADC 单帧串口输出已改为 `unit=V`，每行格式为
`序号,电压值`，按 VDDA=3.3 V 与 12 位满量程 4095 换算。OpenOCD 报告
`Programming Finished`、`Verified OK` 和 `Resetting Target`；镜像为
`build/Debug/MSPM0G3507.hex`，资源占用为 FLASH 15872 B（12.11%）、SRAM
9808 B（29.93%）。EIDE 后置 `Copy ELF` 仍因 Windows 缺少 `cp` 失败，但发生
在 HEX 生成后，不影响本次编程、校验和复位。尚未读取 UART0 的 ADC 帧或用
示波器重新观察 PA15，二者仍待实物复测。

2026-07-27 已修改 DAC 波形表策略以支持 10 kHz：原来固定 256 点/周期会将
`WaveDemo_Set(1000U, 10000U, WAVE_DEMO_SINE)` 限制到 3906 Hz；现在超过
3906 Hz 时自动缩短 DMA 循环表长，同时维持 DAC FIFO 触发不超过 1 MS/s。当前
10 kHz 请求对应 100 点/周期、1 MS/s 触发，按 80 MHz TIMG6 时钟计算可精确输出
10.000 kHz。该源码修改尚未重新构建、烧录或经示波器验证；目标板仍运行此前已
烧录的版本。

2026-07-24 DAC 初始 64 点版本通过 SDS2502X Plus 的 CH1 实测 PA15 输出：
1× 探头、1 MΩ、DC 耦合、0.2 V/div，单次采集后原生读数连续 5 次一致，频率
997.362923 Hz、Vpp 1.0467 V、均值 1.68432 V。相对默认 1 kHz、1.000 Vpp 请求，
频率误差 -0.264%、幅度偏高 4.67%；波形导出摘要为 1.020 Vpp、均值 1.689 V（BYTE
导出只作形状证据，不作精密幅度验收）。本次烧录的 OpenOCD 已报告 Programming Finished、
Verified OK 和 Resetting Target；示波器最终保持 STOP。切换前的 THD 源码和测试记录均保留，
后续可恢复 `THD_API` 主入口。

2026-07-24 根据示波器肉眼观察的明显阶梯，将 DAC 每周期更新点由 64 提升到 256，并将
`WaveDemo_Set()` 的运行时 TIMG6 触发率保持为 `输出频率 × 256`；最大输出频率相应限制为
3906 Hz，使 DAC FIFO 触发不超过 1 MS/s。默认 1 kHz 时，定时器实际按约 255.6 kHz 更新，
每级约 3.91 us（原来约 15.6 us）。重新构建、OpenOCD 写入和校验成功；单次采集后 CH1
原生 5 次读数一致：998.899917 Hz、1.0600 Vpp、均值 1.684633 V。波形 BYTE 导出摘要为
1.040 Vpp、均值 1.690 V，仅作形状证据；示波器最终保持 STOP。

2026-07-23 ADC 诊断实测：COM14 接收完整且无重复的 1024 点帧；以示波器原生读数
999.941 Hz 的正弦为参考，ADC 帧中点过零反算为 1001.49 Hz，偏差约 0.155%。
该结果证明当前 1 MSPS 定时触发和 DMA 顺序正常。当前已恢复 THD 主程序；
信号发生器 C1/C2 已关闭。

2026-07-23 THD 主程序实测：SDG6000X-E C1 设置为正弦 1 kHz、600 mVpp、
高阻负载；经 THS100 ×8 和 0.5 倍抬升电路后，示波器在 ADC 输入点原生测得
999.958955 Hz、2.383 Vpp。MCU（COM14）返回 `valid=1`、`f_mHz=999844`
（999.844 Hz）、`thd_milli_pct=422`（0.422%）、`adc_min=541`、
`adc_max=3427`、`fs_hz=31974`、`capture_ms=68`、`flags=0x0000`。
本轮已完成 Debug 构建、OpenOCD 写入及校验；该单点只证明端到端结果有效，
尚不构成失真度精度标定。测试结束后 C1/C2 均已关闭。

2026-07-23 三角波理论交叉验证：SDG6000X-E C1 设置为 RAMP、SYM=50、
1 kHz、600 mVpp、高阻负载；示波器在 ADC 输入点测得中位频率 999.866 Hz、
2.383 Vpp、均值 1.658 V。理想三角波的全带宽 THD 为
`sqrt(sum(1/n^4), n=3,5,...) = 12.115%`；当前固件只积分 2～5 次谐波，
故直接比较的理论值为 `sqrt(1/3^4 + 1/5^4) = 11.809%`。COM14 连续三帧分别为
11.006%、11.814%、11.867%；后两帧相对 11.809% 的误差分别为 +0.005 和
+0.058 个百分点，表明谐波计算在该工况正确。首帧偏低 0.803 个百分点，
需后续定位采样率/窗口同步的单帧重复性。测试结束后 C1/C2 均已关闭。

2026-07-23 THD 采样稳定性修复及边界实测：频率估计改为 25%/75% 滞回的单向上升
跨越，并将粗测固定为 1 MS/s、4096 点（4.096 ms），避免 1 kHz 起始相位使粗测
窗口不足两个完整周期。精测仍以 `32 × f0` 自适应，最高限于 2 MS/s；100 kHz
测量容差上限设为 102 kHz，以覆盖发生器正常频率容差并阻止越界源。

修复后 1 kHz、600 mVpp 对称三角波连续五帧为 11.611%～11.807%，全部使用约
32 kS/s；相对题目 2～5 次谐波理论值 11.809%，最大偏差 0.198 个百分点。100 kHz、
600 mVpp 同类输入连续三帧为 12.681%～12.978%，频率 99.980～100.000 kHz，全部
使用 2 MS/s，未再出现低采样率别名结果。高频值相对理想三角波偏高约 0.9～1.2 个
百分点，应作为发生器与模拟前端共同形成的实际输入谐波结果；仍在发挥部分 3% 绝对
误差门限内。Debug 构建、OpenOCD 写入和校验成功；最后一次 C1/C2 均已关闭。

2026-07-23 高频 4 MS/s 相干窗实测：确认 TIMG0 使用 40 MHz BUSCLK，运行时分频
`/10` 可向 ADC0 提供 4 MS/s 触发。精测上限已由 2 MS/s 提升为 4 MS/s，目标为
每基波约 40 点采样；帧长裁成整数个采样周期。100 kHz、600 mVpp 对称三角波连续
三帧均报告 `fs_hz=4000000`，频率 99.9875～100.0025 kHz、THD 12.606%～12.619%，
帧间范围仅 0.013 个百分点；最后一次 C1/C2 已关闭。

2026-07-23 三角波 5×5 矩阵实测：使用 1/10/25/50/100 kHz 与
30/150/300/450/600 mVpp 的对称三角波，逐点等待 UART 返回完整
`RESULT valid=1 ... flags=0x0000` 后才关闭并切换信号。以频率误差 ≤1% 作为
额外有效性门限，25 点中 21 点可统计，平均绝对 THD 误差 0.565 个百分点、最大
2.539 个百分点；1 kHz、300～600 mVpp 基本要求相关点最大误差 0.294 个百分点。
30 mVpp 的 10～100 kHz 四点发生频率误锁，不能作为发挥部分低幅度高频验收依据。
完整数据与结论见根目录 `THD_TRIANGLE_TEST_REPORT.md`。每个脚本点结束均发送 C1 OFF；最终独立回读曾发现 C1 为 ON/INVT（不属于本测试配置字段），已在收尾显式关闭并回读确认 C1/C2 OFF。

串口参数：

```text
115200 8N1
```

复位后串口输出示例：

```text
THD demo boot; send help
>>> measure
OK measure id=1
RESULT id=1 valid=... f_mHz=... thd_milli_pct=... fs_hz=... capture_ms=... flags=...
HARMONICS id=1 ratio_ppm=1000000,...
```

USB-to-TTL 接线：

```text
PA10 / UART0 TX -> USB-to-TTL RXD
PA11 / UART0 RX <- USB-to-TTL TXD
GND             -> USB-to-TTL GND
USB-to-TTL VCC  -> 不连接；适配器必须使用 3.3 V 逻辑
```

THD 固件已完成 Debug 构建、烧录和上述单点实测。新增 `THD_API.c` 与
`THD_BLL.c` 已被当前 EIDE 工程构建并写入目标板；无需手工编辑
`build/Debug/builder.params`。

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
ADS8688 旧 CH1 单通道 demo: 曾编译/链接成功，已被当前四通道手动轮询 demo 替代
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

2026-07-27 已从 H750 工程迁移双 ADC 同步采样相位测量模块：`DualADCPhase_FML`
使用 ADC0 CH2/PA25、ADC1 CH2/PA17、TIMG0 双 ZERO_EVENT 通道、DMA_CH0 和
DMA_CH2 完成 4096 点双路帧采集；`Phase_API` 先做 1 MS/s 发现帧，再选择近似
整数周期的相干帧，`Phase_BLL` 以正交基波拟合计算 `phase(PA17)-phase(PA25)`。
当前入口仍是 AD9910 10 kHz/1000 mVpp 主任务，未启用相位 API；本次已完成
SysConfig 生成（0 error，2 个既有 DAC 引脚分配 warning），尚未编译、烧录或
进行两路输入的硬件校准。相位模块与 ADC_API、FFTMeasure_API 和 THD_API 互斥。

2026-07-27 UART0 接线诊断完成后，当前 `hello_world.c` 已切回双 ADC 相位测量主
任务：调用 `Phase_API_Init()` 后持续调用 `Phase_API_Process()`。该任务测得结果按
FireWater/VOFA 四列数值格式非阻塞发送：`phase_deg,frequency_hz,ch1_vpp_v,ch2_vpp_v`；
ADC、DMA、TIMG0 的资源占用与 `ADC_API`、`FFTMeasure_API`、`THD_API` 互斥。

## 当前接线

### UART0

```text
PA10 / UART0 TX -> 外接 USB-to-TTL RXD
PA11 / UART0 RX <- 外接 USB-to-TTL TXD
GND             -> USB-to-TTL GND
USB-to-TTL VCC   -> 不连接；适配器使用 3.3 V 逻辑
串口参数         -> 115200 8N1
```

### ADC 输入

```text
PA25 / ADC0 C2 -> 待测模拟信号
GND            -> 信号地
输入限制        -> 保持在 0 V 到 3.3 V 范围内
```

### 双 ADC 相位测量输入

```text
PA25 / ADC0 CH2 <- CH1 / reference signal
PA17 / ADC1 CH2 <- CH2 / measured signal
GND             <- common signal ground
Input range     <- both channels must remain within 0 V to 3.3 V
```

相位定义为 `phase(PA17) - phase(PA25)`；不可将双极性、负压或高于 3.3 V 的
信号直接接入 PA25/PA17，必须先经偏置、限幅和保护模拟前端。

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

2026-07-27 已从 `D:\CodeStudy\电赛\signal_project\h750_demo_project` 迁移 AD9910 驱动至 `source/HDL/AD9910.*` 和 `source/API/AD9910_API.*`。迁移内容包括 MSB first 串行寄存器写入、IO_UPDATE、Master Reset、单/并行 Profile、Profile 选择、RAM 三角/方波和 DRG 三角波；STM32 HAL GPIO 已替换为 MSPM0 DriverLib GPIO。默认使用 PB13、PB14、PA13、PA14、PA16、PB17、PB18、PB19，未修改 SysConfig 或当前 FFT + DAC 主入口。AD9910 模块接线、逻辑电平、SYSCLK/PLL 和 Vpp 标定仍待实物确认；本次未构建、烧录或硬件验证。

2026-07-27 当前 `hello_world.c` 已切换为 AD9910 正弦输出主任务：`AD9910_output_sine(10000U, 1000U)`。该接口的 1000 mVpp 指继承 H750 参考板十倍模拟后级的目标输出端幅度，不是 AD9910 模块直接输出端标定值；当前修改尚未重新构建、烧录或用示波器确认。

2026-07-27 AD9910 10 kHz / 1000 mVpp 主任务已完成 Debug 构建，生成 `build/Debug/MSPM0G3507.hex`，资源占用为 FLASH 13 KB（10.16%）、SRAM 1312 B（4.00%）。随后通过 Horco CMSIS-DAP v2（VID:PID `faed:4873`，序列号 `403183fe`）执行 `program ... verify reset exit` 失败：OpenOCD 可读取 SWD DPIDR `0x6ba02477`，但目标检查阶段无法读取 `0x00000000`，并报告 `Unable to reset target`。未出现 `Programming Finished`、`Verified` 或 `Resetting Target`，因此不能确认新镜像已写入；未执行解锁、Mass Erase、Factory Reset 或安全配置操作。EIDE 后置 `Copy ELF` 仍因 Windows 缺少 `cp` 失败，但发生在 HEX 生成后，独立于本次烧录失败。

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

### AD9910 软件串行接口

```text
PB13 -> CSB
PB14 -> SCLK
PA13 -> SDIO
PA14 -> IO_UPDATE
PA16 -> MASTER_RESET
PB17 -> PROFILE0
PB18 -> PROFILE1
PB19 -> PROFILE2
GND  -> AD9910 GND
```

这些是迁移驱动的默认 GPIO，当前未由 SysConfig 分配。AD9910 模块实际接线、供电、IO 电平、SYSCLK/PLL 及模拟输出后级尚未核对。

### 用户 LED

```text
PB22 -> 板载 LED，由 SysConfig 初始化；当前 DAC8830 demo 未使用
```

## 模块状态

| 模块 | 状态 | 说明 |
| --- | --- | --- |
| UART0 | 源码已扩展，待构建 | 115200 8N1；RX 环形缓冲和 ASCII 命令，发送仍为主循环阻塞式 |
| THD | 已构建、烧录、单点实测 | 4096 点粗测、2048 点精测、Q15 FFT、1～5 次功率积分；1 kHz 工况返回有效结果 |
| VOFA 文本输出 | 之前已验证 | `WaveDemo_API` 输出数值型正弦数据 |
| AD9833 | 已移植，之前已验证 | 默认 10 MHz 参考时钟，1 kHz 正弦 demo |
| AD9910 | 已迁移，未构建/未硬件验证 | 默认 GPIO 软件串行接口；1 GHz SYSCLK 与 Vpp 标定继承 H750 参考板，必须按实物确认 |
| ADC0 + DMA | 已构建、单点实测 | 最大4096点、运行时采样率；THD精测为2048点 |
| FFT | 已构建、单点实测 | CMSIS-DSP Q15 2048 点 CFFT、谐波功率积分 |
| DAC8830 | 已保留，当前不运行 | 可按需切回 OUTA 正弦 demo |
| ADS8688 | 当前激活，待构建和硬件验证 | 软件 SPI 手动读取 CH1-CH4，`+-10.24 V`，UART0 FireWater 四列输出 |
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
ADS8688 默认引脚为 PA0、PA1、PA8、PA9、PB15、PB16。当前四通道版本仅完成源码迁移，尚未证明外部模块供电、接线、DAISY 接地、数字 IO 电平、量程和读数正确。
历史单通道固件曾只输出 `ads8688 demo boot`，说明异常发生在旧 `ADS8688_Init()` 返回之前。该现象不能视为当前四通道版本的验收结论；新版本先用 `ok` 确认 UART0，再观察是否产生 `samples:` 帧。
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
4. 刷新 EIDE 源文件列表并构建 ADS8688 四通道版本；按实际模块接线核对 PA0、PA1、PA8、PA9、PB15、PB16、DAISY 接地和逻辑电平，再观察 `samples:` 四列是否按 CH1-CH4 顺序随不同直流输入变化。
5. 增加一个集中配置或编译开关，用于选择当前激活 demo。
6. 用已知频率输入重新验证 ADC/FFT 误差。
7. 在单模块都稳定后，再设计最终信号分离 API 状态机。

