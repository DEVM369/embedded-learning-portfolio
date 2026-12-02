# 嵌入式学习地图

[第一课](first-lab.md) · [全部章节](README.md) · [四个项目](../projects/README.md)

C 和电路可以并行学习。两条线在第一次操作 GPIO 时汇合。进入项目后，按数据停下来的位置回看对应章节。

```mermaid
flowchart TD
  A["C 与数据结构"] --> M["MCU、外设与 DMA"]
  B["电路、逻辑与 PCB"] --> M
  M --> R["FreeRTOS 与通信"]
  A --> L["Linux 工作站与应用"]
  R --> P["设备项目与联调"]
  L --> P
  B --> D["仪器与调试"]
  D --> P
```

## 1. 编程与数据结构

不用开发板。先完成温度帧和设备记录表，再把四个元素画成数组、链表和环形队列，比较插入或删除时会移动哪些数据。

[第一课：在电脑上解一帧温度数据](first-lab.md) · [C 语言基础与进阶](01-c-language/c-language.md) · [数据结构与算法](01-c-language/data-structures.md) · [C 综合练习：设备记录表](01-c-language/c-records.md)

## 2. 电路、逻辑与制板

用万用表测直流电压前，在纸上标出电源、参考地和回路。先预测某节点电压，再决定探针接在哪里。用真值表检查逻辑，用原理图和封装图检查实物引脚。

[电路与元件](02-foundations/electronics.md) · [从逻辑门到简单计算机](02-foundations/digital-logic.md) · [从原理图到 PCB](02-foundations/pcb-workflow.md)

## 3. 单片机与固件

准备手头板卡的原理图、数据手册和串口工具。一次只接入一个外设，从时钟、引脚、信号到数据，逐个核对。没有板卡时可以先做定时器分频、采样量化和功耗预算题。

[51 单片机与外设](03-mcu/mcs51.md) · [STM32 启动与外设](03-mcu/stm32.md) · [STM32 外设实验](03-mcu/stm32-peripheral-labs.md) · [低功耗、RTC 与看门狗](03-mcu/stm32-low-power.md) · [固件工程与 Bootloader](03-mcu/advanced-firmware.md) · [固件安全基础](03-mcu/security.md) · [音频 SDK 实验](03-mcu/audio-sdk.md)

## 4. 实时系统与通信

先约定消息的含义、长度和单位。随后回答中断写入的数据由哪个任务读、如何叫醒它、缓冲满了怎么处理。用周期和队列深度估算是否来得及处理。

[常用接口与通信协议](04-realtime/connectivity.md) · [CAN 通信](04-realtime/can.md) · [FreeRTOS 任务与通信](04-realtime/freertos.md) · [FreeRTOS 内核机制](04-realtime/rtos-internals.md)

## 5. Linux 与开发工具

在 Linux 工作站生成自己的测试文件。在一条命令或一次函数调用结束后，能解释退出状态、输入输出和日志，再把同一程序移到目标板。

[Linux 工作站、Shell 与版本控制](05-linux/shell-and-vcs.md) · [嵌入式 Linux](05-linux/embedded-linux.md)

## 6. 板级应用实训

从自己最熟悉的模块入手。画出供电和信号连接，再沿输入到输出列出每一处可观察量。进入整机联调前至少能单独证明一个外设和一条消息可用。

[定位器、无线传输与低功耗](07-applications/tracker-low-power.md) · [减速电机与控制网关](07-applications/motor-control-gateway.md) · [智能门锁](07-applications/smart-lock.md) · [可视门铃](07-applications/video-doorbell.md) · [板级综合实训](07-applications/board-practicum.md)

## 7. 测量、交付与复盘

保留一份能复现故障的最小输入。把修改前后的日志、预期现象、测试范围和提交版本写在一起，最后检查另一位读者能否据此重复实验。

[测量与故障定位](06-practice/measurement-debugging.md) · [工程组织与发布](06-practice/engineering-workflow.md) · [项目复盘与技术表达](06-practice/project-review.md)

## 从项目倒查知识点

| 现场问题 | 阅读路径 |
| --- | --- |
| 能唤醒，但听不到语音回复 | [语音助手](../projects/esp32-voice-assistant.md) → [网络与 WebSocket](04-realtime/connectivity.md) → [任务与缓冲](04-realtime/freertos.md) |
| 定位串口有字节，码表读数没有变化 | [码表](../projects/stm32-bike-computer.md) → [UART 与 DMA](03-mcu/stm32.md) → [测量和调试](06-practice/measurement-debugging.md) |
| 数据偶尔缺一半或两条挤在一起 | [Linux 网关拆包实验](../projects/linux-gateway.md) → [Linux 可靠 I/O](05-linux/embedded-linux.md) → [队列与缓冲区](01-c-language/data-structures.md#ds-queue) |
| CAN 回环能收发，上总线却没有应答 | [CAN 项目](../projects/can-freertos.md) → [CAN 物理层](04-realtime/can.md#can-physical) → [示波器与逻辑分析仪](06-practice/measurement-debugging.md) |

[回到首页](../README.md)
