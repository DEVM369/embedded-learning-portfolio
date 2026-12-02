# 学习地图

这套笔记按知识依赖关系排列。阅读时从程序和电路基础出发，再学习 MCU 外设、通信协议、实时操作系统、Linux 和项目工程实践。每章末尾都有练习或下一步入口。

## 路线总览

```mermaid
flowchart TD
    A[C 语言] --> B[数据结构与算法]
    A --> C[数字逻辑]
    D[电子电路] --> E[51 单片机]
    C --> E
    A --> E
    E --> F[STM32 外设]
    F --> G[UART/I2C/SPI/CAN等接口]
    F --> H[FreeRTOS]
    G --> I[端到端项目]
    H --> I
    A --> J[嵌入式 Linux]
    J --> I
    I --> K[测量调试与工程发布]
```

## 第一阶段：读懂和组织程序

1. [C 语言基础与进阶](01-c-language/c-language.md) — 从构建和类型到指针、内存、模块和文件 I/O。
2. [数据结构与算法](01-c-language/data-structures.md) — 复杂度、数组、链表、栈、队列、哈希、树、查找和排序。

## 第二阶段：理解硬件怎样工作

3. [电子电路基础](02-foundations/electronics.md) — 电压、电流、电阻、功率、元件、供电和测量。
4. [数字电路](02-foundations/digital-logic.md) — 逻辑门、加法器、锁存器、触发器、寄存器、ALU 和简单计算机。
5. [PCB 设计流程](02-foundations/pcb-workflow.md) — 需求、原理图、封装、布局布线、规则检查、制造文件和上电验证。

## 第三阶段：从 GPIO 到 MCU 工程

6. [51 单片机](03-mcu/mcs51.md) — GPIO、数码管、按键消抖、中断、定时器、UART、I²C 和常见显示模块。
7. [STM32](03-mcu/stm32.md) — Cortex-M 启动、时钟、GPIO、定时器、PWM、UART、DMA、ADC、SPI 和 I²C。
8. [固件工程进阶](03-mcu/advanced-firmware.md) — 模块边界、升级流程、镜像校验、看门狗、恢复和发布记录。
9. [MCU 固件安全基础](03-mcu/security.md) — 安全启动、签名、密钥、调试访问和安全升级。

## 第四阶段：通信和并发

10. [FreeRTOS](04-realtime/freertos.md) — 任务状态、调度、周期任务、队列、信号量、互斥、栈和中断配合。
11. [CAN 总线](04-realtime/can.md) — 物理层、帧、仲裁、位时序、过滤器和双节点验证。
12. [常见通信接口与协议](04-realtime/connectivity.md) — UART、I²C、SPI、RS-485、Modbus、Ethernet、Wi-Fi、BLE、LoRa、MQTT、HTTP 和 WebSocket。

## 第五阶段：Linux 设备与网关

13. [嵌入式 Linux](05-linux/embedded-linux.md) — 启动链、设备接口、文件描述符、进程线程、交叉编译、套接字、部署和网关消息流。

## 第六阶段：观测、排错和交付

14. [测量与调试](06-practice/measurement-debugging.md) — 万用表、示波器、逻辑分析仪、串口日志、SWD 和分层排错。
15. [工程实践与公开发布](06-practice/engineering-workflow.md) — 目录结构、Git、复现文档、第三方许可、凭据检查和发布清单。
16. [代表项目](../projects/README.md) — ESP32 语音助手、STM32 GPS 码表、Linux 网关、CAN 与 FreeRTOS。

## 学习时怎样验证自己

- 能用自己的话说明输入、处理和输出，而不是只记 API 名字。
- 能从数据手册和原理图查出引脚、电平、时序和寄存器配置。
- 能用仪器观察硬件现象，并从原始数据一路追到应用状态。
- 能说明正常路径、边界值、失败行为、超时和恢复方式。
- 能从干净的工程按文档重建环境，重复得到相同结果。

如果从零开始，按第一阶段进入。如果已经熟悉 C，可以直接学习电路基础和 MCU。对项目感兴趣，可以从[项目索引](../projects/README.md)开始，再回来补相应章节。
