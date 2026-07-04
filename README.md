## MSPM0G3507 项目模板

本例程使用 `arm-none-eabi-gcc` 编译器，如果你没有安装编译器，在打开工程后插件会给出提示，按照提示安装编译器即可。

默认例程是 hello world

这个例程将在 UART0 以 9600bps 的波特率持续打印 `hello world` 字符串

> 注意：本例程使用 `WeAct Studio MSPM0G3507 Core Board` 进行测试

![](./docs/board.png)

### 文档下载

> MCU文档较大因此不随模板附带，请自行下载

数据手册：[https://www.ti.com.cn/cn/lit/ds/symlink/mspm0g3507.pdf?ts=1754261459667](https://www.ti.com.cn/cn/lit/ds/symlink/mspm0g3507.pdf?ts=1754261459667)

参考手册：[https://www.ti.com.cn/cn/lit/ug/slau846b/slau846b.pdf?ts=1754316524554&ref_url=https%253A%252F%252Fwww.ti.com.cn%252Fproduct%252Fcn%252FMSPM0G3507](https://www.ti.com.cn/cn/lit/ug/slau846b/slau846b.pdf?ts=1754316524554&ref_url=https%253A%252F%252Fwww.ti.com.cn%252Fproduct%252Fcn%252FMSPM0G3507)

### 调试

> 需安装 cortex-debug 插件，无需做任何设置

#### 使用 JLink

安装 JLink v8.xx 版本，可以使用插件的安装实用工具功能直接安装。（也可自行下载安装最新JLink，然后修改插件设置：`EIDE.JLink.InstallDirectory`）

使用 JLink 连接 `GND, SWCLK, SWDIO` 引脚，然后使用 typec 线连接板子的usb口，板子自带 usb 转串口，连好后会出现一个串口设备

一切就绪后，将调试配置更改到 `Debug: JLink` （调试配置本模板中已经自带，无需自行编写），按下 F5 启动调试

下载安装 `ms-vscode.vscode-serial-monitor` 串口插件，可以查看 hello world 打印

![](./docs/debug.png)

### 使用其他例程

`examples` 目录下存放的有外设例程，需要使用 `LaunchPad` 开发板

打开 `Eide Msys Bash` 终端，如下：

![](./docs/eidemsysbash.png)

执行 `./usedemo.sh <例程文件夹名字>` 这会覆盖 source 目录下的内容，切换到例程源码

执行 `./usedemo.sh list` 列出所有可用的例程切换命令

然后执行编译即可生成二进制程序文件

比如，执行 `./usedemo.sh adc12_single_conversion` 即可切换到 ADC单次转换 例程

### 使用自己的开发板

你可能需要使用 ti 的 syscfgtools 工具来生成 `.syscfg` 文件，请下载并安装 [syscfg tools](https://www.ti.com.cn/tool/cn/SYSCONFIG#downloads) 并安装到默认位置：c 盘根目录

如果你有现成的 `.syscfg`，请放置到项目根目录下，

然后打开 `Eide Msys Bash` 终端，在其中执行 `./syscfg <你的.syscfg的路径>`，比如：

`./syscfg.sh ./empty_mspm0g3507.syscfg` 这将调用你刚刚安装的 syscfg 工具并完成配置代码的生成，外设初始化代码将被生成到 source 目录下
