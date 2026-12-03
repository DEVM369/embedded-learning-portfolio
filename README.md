# 嵌入式学习笔记与项目实践

一条 GPS 语句怎样变成码表上的速度？麦克风采到的声音怎样走到网络，再从扬声器播放？这份笔记记录了我从 C 语言、电路和单片机学到实时系统与 Linux 网关的过程，以及我动手复现成功的四个代表项目。

**第一次接触嵌入式，可以先在电脑上解一条温度消息。** 给定四个字节，先用纸笔算出 25.3 °C，再编译一段 C 程序核对结果。[开始第一课](docs/first-lab.md)

[学习地图](docs/learning-map.md) · [全部章节](docs/README.md) · [动手实验与源码](examples/README.md) · [四个项目工程](projects/README.md)

第一次动手，只需要 Git 和 Python 3。从终端运行下面三行，程序会读取一段 PWM 边沿记录，输出两行 `1000 us  1000 Hz  25%`。它们对应两个相邻的完整周期。Windows 也可以用 `py -3` 运行最后一行，Linux 和 macOS 通常用 `python3`。

```sh
git clone https://github.com/DEVM369/embedded-learning-portfolio.git
cd embedded-learning-portfolio
python examples/hardware/measure.py
```

## 四个代表项目

| 项目笔记 | 源码与运行 | 第一次可以做什么 |
| --- | --- | --- |
| [ESP32 语音助手](projects/esp32-voice-assistant.md) | [打开工程](projects/esp32-voice-assistant/README.md) | 让 ESP32-S3 采集音频，连上本地服务，再把回复送到扬声器。 |
| [STM32 GPS 自行车码表](projects/stm32-bike-computer.md) | [打开工程](projects/stm32-bike-computer/README.md) | 先在电脑回放 GPS 语句，再上 STM32F405 显示速度和累计里程。 |
| [Linux 网关](projects/linux-gateway.md) | [打开工程](projects/linux-gateway/README.md) | 轮询 Modbus 寄存器，将温度写入 SQLite，配置 MQTT 后观察补发。 |
| [CAN 与 FreeRTOS](projects/can-freertos.md) | [打开工程](projects/can-freertos/README.md) | 从 CAN 控制器回环收发开始，再观测两个实时任务和消息队列。 |

## 按主题查阅

| 阶段 | 详细章节 |
| --- | --- |
| 编程与数据结构 | [第一课：在电脑上解一帧温度数据](docs/first-lab.md) · [C 语言基础与进阶](docs/01-c-language/c-language.md) · [数据结构与算法](docs/01-c-language/data-structures.md) · [C 综合练习：设备记录表](docs/01-c-language/c-records.md) |
| 电路、逻辑与制板 | [电路与元件](docs/02-foundations/electronics.md) · [从逻辑门到简单计算机](docs/02-foundations/digital-logic.md) · [从原理图到 PCB](docs/02-foundations/pcb-workflow.md) |
| 单片机与固件 | [51 单片机与外设](docs/03-mcu/mcs51.md) · [STM32 启动与外设](docs/03-mcu/stm32.md) · [STM32 外设实验](docs/03-mcu/stm32-peripheral-labs.md) · [低功耗、RTC 与看门狗](docs/03-mcu/stm32-low-power.md) · [固件工程与 Bootloader](docs/03-mcu/advanced-firmware.md) · [固件安全基础](docs/03-mcu/security.md) · [音频 SDK 实验](docs/03-mcu/audio-sdk.md) |
| 实时系统与通信 | [常用接口与通信协议](docs/04-realtime/connectivity.md) · [CAN 通信](docs/04-realtime/can.md) · [FreeRTOS 任务与通信](docs/04-realtime/freertos.md) · [FreeRTOS 内核机制](docs/04-realtime/rtos-internals.md) |
| Linux 与开发工具 | [Linux 工作站、Shell 与版本控制](docs/05-linux/shell-and-vcs.md) · [嵌入式 Linux](docs/05-linux/embedded-linux.md) |
| 板级应用实训 | [定位器、无线传输与低功耗](docs/07-applications/tracker-low-power.md) · [减速电机与控制网关](docs/07-applications/motor-control-gateway.md) · [智能门锁](docs/07-applications/smart-lock.md) · [可视门铃](docs/07-applications/video-doorbell.md) · [板级综合实训](docs/07-applications/board-practicum.md) |
| 测量、交付与复盘 | [测量与故障定位](docs/06-practice/measurement-debugging.md) · [工程组织与发布](docs/06-practice/engineering-workflow.md) · [项目复盘与技术表达](docs/06-practice/project-review.md) |

每个项目都标出了工程中的具体配置与数据路径。文中的教学输入、手算结果和预期输出可以用来练习；涉及上板的部分，请按手头板卡的型号、时钟、引脚和接线核对。
