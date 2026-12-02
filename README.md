# 我的嵌入式学习笔记与项目实践

一条 GPS 语句怎样变成码表上的速度？麦克风采到的声音怎样走到网络，再从扬声器播放？这份笔记记录了我从 C 语言、电路和单片机学到实时系统与 Linux 网关的过程，以及我动手复现成功的四个代表项目。

**第一次接触嵌入式，可以先在电脑上解一条温度消息。** 给定四个字节，先用纸笔算出 25.3 °C，再编译一段 C 程序核对结果。[开始第一课](docs/first-lab.md)

[学习地图](docs/learning-map.md) · [全部章节与练习](docs/README.md) · [代表项目索引](projects/README.md)

## 四个代表项目

| 项目 | 可以跟着追踪的问题 |
| --- | --- |
| [ESP32 语音助手](projects/esp32-voice-assistant.md) | 16 kHz 采样时，一帧 60 ms 的音频有多少个样本？如何分清唤醒、上行和播放分别是否正常？ |
| [STM32 GPS 自行车码表](projects/stm32-bike-computer.md) | 怎样从串口读入定位语句，把速度和位置送到 LVGL 界面？ |
| [Linux 网关](projects/linux-gateway.md) | 同一条消息分几次才收到，怎样组帧、排队，交给业务线程？ |
| [CAN 与 FreeRTOS](projects/can-freertos.md) | 在 CAN 回环练习中核对报文；在另一组 FreeRTOS 实验中比较两种延时产生的唤醒时刻。 |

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
