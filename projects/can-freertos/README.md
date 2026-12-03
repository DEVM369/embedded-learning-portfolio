# STM32F103ZE 的 CAN 回环和 FreeRTOS 消息队列

两个烧录目标共用一块 STM32F103ZET6 开发板。先用 CAN 实验看到三条报文穿过控制器，再换用 FreeRTOS 实验，比较两种任务延时方式的串口时间戳。[项目原理](../can-freertos.md) · [CAN 笔记](../../docs/04-realtime/can.md) · [FreeRTOS 笔记](../../docs/04-realtime/freertos.md)

## 先在电脑上检查报文

将终端切换到本目录。用桌面 GCC、Clang 或 MinGW-w64 编译以下文件。Windows 在第一行末尾使用 `-o check_frames.exe`，第二行用 `.\check_frames.exe`。

```sh
gcc -std=c11 -Wall -Wextra -Werror -Iinclude src/frame.c host/check_frames.c -o check_frames
./check_frames
```

预期输出是 `PASS 3 frame vectors and mismatch checks`。打开 [frame.c](src/frame.c)，在纸上把第一帧的 `61 62 63 64` 按低位在前组合成 `0x64636261`。测试将这四字节和余下四字节各装成一个 32 位字，又拆回八个字节，并验证单字节变化能够被发现。这一步只需要普通电脑。

## 准备开发板

| 部件或引脚 | 接法及检查 |
| --- | --- |
| STM32F103ZET6 | 512 KiB Flash、64 KiB SRAM、8 MHz 外部高速晶振（HSE）。检查开发板原理图和晶振标识 |
| ST-Link 调试器 | SWDIO → PA13、SWCLK → PA14、GND → GND，按探头要求接目标参考电压；板卡使用一种供电方式 |
| 3.3 V USB 转 TTL 串口 | 板上 PA9（USART1_TX）→ 转换器 RX，再连 GND。只需看输出，可不接转换器 TX |
| CAN | 实验选择 CAN1 静默回环，PB8 为 RX，PB9 为 TX。板内回读可直接进行，无需收发器和第二个节点 |

串口设为 115200 bit/s、8 位数据、无校验、1 个停止位。两份固件都以 Flash 地址 `0x08000000` 为应用起点。将板卡启动模式设为从主 Flash 启动，上传会覆盖此前应用，第二个实验会替换第一个。

## 构建和烧录

安装 Git、Python 3 和 PlatformIO Core 6.1.18。可以在开发环境自带的 PlatformIO 终端运行 `pio --version`，或者在 Python 虚拟环境中执行以下命令：

```sh
python -m pip install platformio==6.1.18
cd projects/can-freertos
```

以下各命令都从含 [platformio.ini](platformio.ini) 的工程目录运行。PlatformIO 首次构建会下载对应工具链、CMSIS 启动文件和芯片头文件。

```sh
pio run -e can_loopback
pio run -e can_loopback -t upload
pio device list
pio device monitor -p COM5 -b 115200
```

将 `COM5` 换为串口转换器的实际端口，Linux 上通常是 `/dev/ttyUSB0` 或 `/dev/ttyACM0`。打开串口后按一下开发板复位键，能看到开机时一次性输出。切换实验时先关闭占用端口的监视器。

FreeRTOS 目标使用官方 V10.5.1 内核，克隆一次即可。构建脚本核对该版本对应的提交，编译任务、队列、链表、GCC Cortex-M3 移植和 `heap_4`。下载的依赖保留其 MIT 许可证。[内核源码与许可证](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V10.5.1)

```sh
git clone --branch V10.5.1 --depth 1 https://github.com/FreeRTOS/FreeRTOS-Kernel.git .deps/FreeRTOS-Kernel
pio run -e rtos_queue
pio run -e rtos_queue -t upload
pio device monitor -p COM5 -b 115200
```

只想检查编译时，执行两个 `pio run -e ...` 构建命令即可。每个构建目录下会生成独立的 `firmware.elf` 和用于烧录的文件。

## CAN 实验：沿一帧走一遍

[can_loopback.c](src/can_loopback.c) 按“时钟 → GPIO 复用 → CAN 初始化态 → 位时序 → 过滤器 → 发送邮箱 → FIFO0”配置控制器。板端时钟为 72 MHz，APB1 为 36 MHz。预分频 36，每位由同步段 1 tq、时间段一 3 tq 和时间段二 6 tq 组成，位速率是 100 kbit/s。32 位掩码过滤器接受所有 ID 并送入 FIFO0。

每次发送一帧，程序分别检查邮箱空闲、发送完成、发送成功、FIFO 有数据和帧内容。程序仅按 DLC 打印可用字节。预期串口输出：

```text
RX id=001 dlc=8 61 62 63 64 65 66 67 31
RX id=002 dlc=8 61 62 63 64 65 66 67 32
RX id=003 dlc=8 61 62 63 64 65 66 67 33
PASS 3 frames
```

**动手改一处。** 将 `frame_example()` 中第八字节的计算改为 `'A' + index - 1`。先运行桌面测试，旧的预期字节应触发断言；手算新预期并同步更新测试后，再烧录同一修改，核对串口末尾依次变成 `41 42 43`。

## FreeRTOS 实验：读懂两组时间戳

[rtos_queue.c](src/rtos_queue.c) 创建一个深度为 4 的队列、一个优先级 2 的生产者和一个优先级 1 的消费任务。每项包含样本序号、从本组起点算起的 tick 和延时模式。内核复制整项，生产者的局部变量可以在入队之后重用。消费任务阻塞等待新消息，串口只由这个任务打印样本。

[FreeRTOSConfig.h](include/FreeRTOSConfig.h) 将 tick 设置为 1 kHz，每个 tick 为 1 ms。每次采集都延时 3 ticks，随后用相对延时等待 20 ticks，或根据上次计划时刻等待下一个 20-tick 边界。每组输出五行，理想情况下读数如下。输出为相对该组开始的时间，由实际板上的调度时刻决定。

```text
relative 0 tick=0
relative 1 tick=23
relative 2 tick=46
relative 3 tick=69
relative 4 tick=92
absolute 0 tick=0
absolute 1 tick=20
absolute 2 tick=40
absolute 3 tick=60
absolute 4 tick=80
```

**动手改一处。** 把采集等待从 3 改为 6，预测两组第 3 行分别为多少，再运行观察。第一组按 `(6 + 20) × 2 = 52` 推算，第二组仍以相邻 20 ticks 排期，理想值为 40。用串口中记录的 `tick=` 计算，串口终端本身的显示时间还包含传输和界面刷新耗时。

## 出现不同结果时

| 现象 | 下一步 |
| --- | --- |
| 能构建但 ST-Link 找不到目标 | 核对开发板供电、SWD 引脚、参考地、调试器驱动与板卡型号 |
| 打开串口没有输出 | 检查 PA9 → 适配器 RX、共地、电平和端口，打开串口后复位 |
| `ERROR 8 MHz HSE not ready` 或串口乱码 | 检查外部晶振是否装配、是否为 8 MHz。本工程按 HSE × 9 设定主频 |
| `ERROR TX completion timeout` 或 FIFO0 无帧 | 在调试器查看 CAN1 MCR/MSR 的初始化状态、BTR 的 SILM/LBKM、过滤器使能和 FIFO 选择 |
| `ERROR queue allocation` 或任务创建失败 | 核对内核版本、heap_4 和配置的 12 KiB 内核堆；任务栈深度的单位是 StackType_t 元素 |
| 第一行出现后任务无进展 | 核对 SysTick、SVC、PendSV 的中断向量别名和系统时钟；暂停调试器也会改变时序 |

要验证外部物理层，还需单独搭建两个兼容节点、两只收发器及正确的总线终端，重新计算适合线路的位时序。当前固件始终使用片内静默回环。
