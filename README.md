# 嵌入式学习笔记与项目实践

这是我从编程基础、电子电路和单片机逐步走到嵌入式系统项目的一套学习记录。我把知识按依赖关系整理成章节，并记录了四个已经成功复现的代表项目，方便复习，也希望帮助刚入门的朋友建立完整路线。

> 建议顺序：C 语言 → 数据结构 → 电路与数字逻辑 → 51 单片机 → STM32 → 通信协议与 FreeRTOS → Linux → 测量调试与工程发布 → 代表项目。

## 快速入口

| 主题 | 章节 |
| --- | --- |
| 完整路线和章节跳转 | [学习地图](docs/learning-map.md) |
| C 语言 | [C 语言基础与进阶](docs/01-c-language/c-language.md) |
| 数据结构与算法 | [数据结构与算法](docs/01-c-language/data-structures.md) |
| 电路与元件 | [电子电路基础](docs/02-foundations/electronics.md) |
| 数字逻辑与简单计算机 | [数字电路](docs/02-foundations/digital-logic.md) |
| 原理图与 PCB | [PCB 设计流程](docs/02-foundations/pcb-workflow.md) |
| 51 单片机 | [51 单片机](docs/03-mcu/mcs51.md) |
| STM32 外设 | [STM32 学习笔记](docs/03-mcu/stm32.md) |
| 固件工程与升级 | [固件工程进阶](docs/03-mcu/advanced-firmware.md) |
| MCU 安全设计 | [固件安全基础](docs/03-mcu/security.md) |
| 实时操作系统 | [FreeRTOS](docs/04-realtime/freertos.md) |
| CAN | [CAN 总线](docs/04-realtime/can.md) |
| 串口、总线与网络协议 | [常见通信接口与协议](docs/04-realtime/connectivity.md) |
| Linux | [嵌入式 Linux 入门](docs/05-linux/embedded-linux.md) |
| 仪器与故障定位 | [测量与调试](docs/06-practice/measurement-debugging.md) |
| 工程结构与发布 | [工程实践与公开发布](docs/06-practice/engineering-workflow.md) |
| 项目展示 | [四个代表项目](projects/README.md) |

## 代表项目

- [ESP32 语音助手](projects/esp32-voice-assistant.md) — 音频输入输出、语音处理与网络交互
- [STM32 GPS 码表](projects/stm32-bike-computer.md) — 图形界面、定位数据与触摸交互
- [Linux 网关](projects/linux-gateway.md) — 嵌入式节点、Linux 应用与设备联调
- [CAN 与 FreeRTOS](projects/can-freertos.md) — CAN 报文收发、任务调度与消息协作

## 关于内容

这些页面是结合我的学习和动手复现过程重新组织的笔记。四个代表项目都已成功复现。项目页说明模块组成、数据流、复现步骤和调试思路。板卡版本、接线、截图等以实际使用的设备和可公开材料为准。

代码片段用于讲解通用概念。芯片外设、工具版本和电气参数会因具体设备不同而变化，实践前应核对目标芯片的数据手册和工程配置。请勿提交设备密码、令牌、个人路径或未经确认许可的第三方内容。

## 阅读建议

1. 先看每章的目录和学习目标，再按小节阅读。
2. 用最小例程验证原理，记录实际接线、输入、输出和错误信息。
3. 完成章末练习后再进入下一阶段，遇到问题回看相应基础知识。
4. 看项目页时沿着数据流从输入端逐步追踪到输出端。

## 目录结构

```text
docs/
├── README.md
├── learning-map.md
├── 01-c-language/
│   ├── c-language.md
│   └── data-structures.md
├── 02-foundations/
│   ├── index.md
│   ├── electronics.md
│   ├── digital-logic.md
│   └── pcb-workflow.md
├── 03-mcu/
│   ├── index.md
│   ├── mcs51.md
│   ├── stm32.md
│   ├── advanced-firmware.md
│   └── security.md
├── 04-realtime/
│   ├── freertos.md
│   ├── can.md
│   └── connectivity.md
├── 05-linux/
│   └── embedded-linux.md
└── 06-practice/
    ├── measurement-debugging.md
    └── engineering-workflow.md
projects/
├── README.md
├── esp32-voice-assistant.md
├── stm32-bike-computer.md
├── linux-gateway.md
└── can-freertos.md
```
