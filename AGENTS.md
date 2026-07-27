# Codex 开发提示

本仓库是面向电赛信号题的立创天猛星 MSPM0G3507 基础工程，使用 VSCode Embedded IDE（EIDE）、GNU Arm Embedded Toolchain、TI DriverLib 和 SysConfig。优先服务比赛现场的快速开发、主任务切换和实物调试。

## 先读信息源

不要在本文档重复维护容易变化的工程事实。开始任务前按需读取：

- `STATUS.md`：当前主程序行为、已实现模块、引脚/时钟/外部芯片、资源占用、已知风险、构建和实测结果。以它作为当前状态的首要信息源。
- `README.md`：项目能力概览、目录结构、默认启动流程和 EIDE 构建入口。
- `GUIDE.md`：具体模块的使用方法、接线、测试流程和依赖说明。
- `.agents/skills/`：已固化的 MSPM0 专项工作流。任务命中某个 Skill 时，先完整读取对应 `SKILL.md`。
- `empty_mspm0g3507.syscfg` 与 `source/ti_msp_dl_config.h`：前者是引脚、时钟、外设、中断和 DMA 配置源，后者用于核对当前生成的实例名、引脚宏、IRQ、DMA 通道和 `SYSCFG_DL_init()`。

## 工作流程

1. 先执行 `git status --short`，识别用户、IDE 或旧任务留下的未提交改动；不回退、覆盖或删除来源不明的内容。
2. 使用 `rg --files` 和 `rg -n "keyword" source/API source/BLL source/FML source/HDL` 查找现有分层、同类模块和实际调用链，再修改代码。
3. 只改用户任务相关内容，不顺手重构或格式化无关文件；保留暂时未启用的 demo 和模块。
4. 切换主任务时，只在 `source/hello_world.c` 引入并启动当前任务必需的 API 和外设；根据 `STATUS.md` 检查引脚、DMA、定时器、中断、内存和串口输出冲突。
5. 优先完成最小可测闭环，再增加校准、滤波、超时和诊断。高速采样、中断和定时器关键路径中不要做阻塞 UART 输出。
6. MSPM0G3507 是 Cortex-M0+ 且无硬件 FPU；实时链路优先使用整数或定点算法，使用浮点前评估执行时间和代码体积。

## 分层规则

- `source/HDL/`：外部芯片驱动和专用底层软件总线/时序，例如 AD9833、DAC8830、ADS8688 和软件 SPI。
- `source/FML/`：MSPM0 片上外设与可复用算法封装，例如 UART、ADC、DMA、定时器测频和 FFT。
- `source/BLL/`：数据换算、格式化、算法结果整理和题目业务逻辑。
- `source/API/`：可由主循环调用的 demo、任务入口和模块编排。
- `source/hello_world.c`：当前固件入口；文件名虽保留模板名称，但不要把它当作普通 hello-world 示例。

API/BLL 层避免散落 DriverLib 寄存器操作；片上外设细节集中到 FML，外部芯片与软件总线集中到 HDL。新增 `.c` 文件应放入 `source/` 对应分层，并确认 EIDE 刷新后已进入实际构建源列表；不要手工编辑 `build/Debug/builder.params`。

## SysConfig 与生成文件

- 把根目录 `empty_mspm0g3507.syscfg` 视为 pinmux、时钟树、外设实例、中断、DMA 和生成初始化的唯一配置源。
- 修改外设配置前，先读取 `.syscfg` 和 `source/ti_msp_dl_config.h`，使用项目中实际存在的实例名、引脚宏、IRQ 名、DMA 通道和初始化函数，不凭经验猜测。
- 保留 `.syscfg` 顶部的 CLI 参数、器件、封装、版本和产品元数据；不要从其他 MCU、封装或 SDK 示例照搬字段和值。
- 不要手工修改 SysConfig 生成物 `source/ti_msp_dl_config.c`、`source/ti_msp_dl_config.h`，也不要修改工具管理的 `source/device_linker.lds`、`source/device.opt`、`source/device.lds.genlibs` 来规避配置问题。
- 不要手工编辑目标文件、map、hex、elf、生成 makefile 或 `build/` 下的派生文件。需要变更构建配置时修改 `.eide/eide.yml` 或通过 EIDE 配置界面完成。
- 仅在修改 `.syscfg`、引脚、时钟、中断、DMA 或外设归属时重新运行 SysConfig。生成成功、SysConfig warning、编译成功和上板现象必须分别报告。
- 项目 DriverLib 中存在为当前 SysConfig 兼容性保留的最小补丁；不要通过删除生成代码中的 TI 勘误规避调用来绕过链接问题。

## EIDE 构建与验证

优先使用 EIDE 的 `Debug` Build/Rebuild。命令行构建应复用现有 `build/Debug/builder.params` 中记录的工具链和参数，不猜测或替换编译器、SDK、链接脚本、上传器与调试器配置。当前命令入口也记录在 `README.md`。

按改动风险执行：

```powershell
& "c:\Users\DavidBlackCN\.vscode\extensions\cl.eide-3.27.2\res\tools\win32\unify_builder\unify_builder.exe" -p build\Debug\builder.params --no-color
git diff --check
git status --short
```

- 代码改动尽量完成 Debug 构建，并确认 `build/Debug/MSPM0G3507.hex` 已重新生成；若环境缺失或用户要求不构建，明确说明未验证项。
- 检查编译、链接和镜像生成结果，并留意 FLASH/RAM 占用；不要只以某个源文件编译成功作为交付依据。
- EIDE 后置 `Copy ELF` 任务在 Windows 下可能因 `cp` 不可用而失败。必须先确认 hex 已生成且主构建成功，再把它作为独立的后置任务问题报告。
- 不要随意更换设备、SDK、GNU Arm 工具链、EIDE、OpenOCD 目标或探针配置。

## 自动编译与烧录

本节仅在用户明确要求“编译”“构建”“烧录”“上板测试”或“自动化实物验证”时适用；不能因为代码改动而自行执行。所有命令均从仓库根目录调用。

`Tools/build.ps1` 复用 EIDE 的 `build/Debug/builder.params` 和已验证的 `unify_builder`，产物必须是 `build/Debug/MSPM0G3507.hex`。本机工具路径只允许放在 Git 忽略的 `Tools/config/local.ps1`，不得写进本文件、README 或脚本。首次使用时复制模板并填写实际路径：

```powershell
Copy-Item .\Tools\config\local.ps1.example .\Tools\config\local.ps1
```

用户明确要求编译时执行：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\build.ps1
```

只有用户明确要求烧录，且已确认当前连接的是目标板的 CMSIS-DAP/DAPLink 探针后，才执行：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Tools\flash.ps1
```

`flash.ps1` 会先重新构建，再使用 EIDE 已配置的 CMSIS-DAP 接口、仓库内 `mspm0l.cfg` 和生成的 HEX 执行 `program ... verify reset exit`。必须检查 OpenOCD 的 `Programming Finished`、`Verified` 和 `Resetting Target` 文本；仅有 OpenOCD 的零退出码或 ELF/HEX 文件存在，都不能视为已成功烧录。

UART0 观察和手动命令发送使用 USB 串口脚本；先列举端口，再显式指定端口，不能猜测 COM 号：

```powershell
python .\Tools\serial_tool.py --list
python .\Tools\serial_tool.py --port COM6
python .\Tools\serial_tool.py --port COM6 --command "status"
```

该脚本默认匹配本项目 UART0 的 115200 8N1（PA10/PA11）。当前 DAC demo 没有命令协议，`--command` 仅供后续带串口控制的 demo 使用。

## 烧录、调试与硬件边界

- 禁止修改、擦除或写入 MSPM0 NONMAIN 区域。
- 禁止关闭 SWD、Mass Erase、Factory Reset 或 Debug Access。
- 除非用户明确要求，否则不得操作芯片安全配置。
- 烧录或侵入式调试前，先识别实际连接的探针，并核对 EIDE/OpenOCD 配置；探针未知、存在多个候选或配置冲突时先询问用户。
- 未经用户明确要求，不主动烧录、复位目标板或启动侵入式调试。
- 新增外部模块驱动前，先确认数据手册、接线、供电、逻辑电平、协议模式、地址/复位脚和时序要求。
- GPIO/模拟输入、DAC/ADC 量程、高压或负压信号必须按 `README.md`、`GUIDE.md` 和器件规格检查，不能直接假设与 3.3 V MSPM0 IO 兼容。
- 硬件、频率、幅度、精度和时序相关结论必须区分“已生成”“已编译”“已烧录”“已观察”“已校准”和“已验收”；仿真或单点数据不能代替实物验收。

## 文档维护与交付

- 新增或删除项目能力时更新 `README.md`。
- 使用方法、接线、量程、依赖或测试流程变化时更新 `GUIDE.md`。
- 当前主任务、工程事实、引脚/时钟/外部芯片、资源占用、已知风险、构建状态或实测结果变化时更新 `STATUS.md`。
- 专项实现流程经过实物验收且具有复用价值后，再更新 `.agents/skills/` 中的对应 Skill。
- 交付时说明实际修改文件、SysConfig/构建/烧录/实测各层验证结果，以及仍需用户在硬件上复测的内容。
