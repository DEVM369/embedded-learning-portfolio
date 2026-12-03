# 章节索引

[按知识点查找实验源码与运行步骤](../examples/README.md)

从 [第一课](first-lab.md) 开始可以一路点击每章底部的“下一章”。已经有开发经验，可以按下表选题，或直接进入 [四个代表项目](../projects/README.md)。

## 编程与数据结构

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [第一课：在电脑上解一帧温度数据](first-lab.md) | 把十六进制字节还原成温度，用错误长度验证边界检查。 |
| [C 语言基础与进阶](01-c-language/c-language.md) | 从编译、控制流和指针读到结构体、内存、文件与调试。 |
| [数据结构与算法](01-c-language/data-structures.md) | 手算入队出队、环形缓冲、链表、树、查找与排序的代价。 |
| [C 综合练习：设备记录表](01-c-language/c-records.md) | 用固定数组、回调和文件读写实现增删改查，验证整表读回。 |

## 电路、逻辑与制板

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [电路与元件](02-foundations/electronics.md) | 计算限流电阻和 RC 时间，选择万用表档位，理解带载误差。 |
| [从逻辑门到简单计算机](02-foundations/digital-logic.md) | 由真值表推到组合逻辑、触发器、寄存器与逐拍状态。 |
| [从原理图到 PCB](02-foundations/pcb-workflow.md) | 核对封装、布局、回流路径、制造文件和首板上电顺序。 |

## 单片机与固件

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [51 单片机与外设](03-mcu/mcs51.md) | 驱动 LED、按键、动态显示、定时器、UART 和 I²C 设备。 |
| [STM32 启动与外设](03-mcu/stm32.md) | 读时钟树，计算定时器周期，串起中断、PWM、DMA 与采样。 |
| [STM32 外设实验](03-mcu/stm32-peripheral-labs.md) | 从定时采样和 DMA，到串行存储与并行 LCD 接口。 |
| [低功耗、RTC 与看门狗](03-mcu/stm32-low-power.md) | 区分睡眠与复位；核对唤醒源、备份域和看门狗窗口。 |
| [固件工程与 Bootloader](03-mcu/advanced-firmware.md) | 划分分区，逐步推演镜像接收、试启动、确认和回滚。 |
| [固件安全基础](03-mcu/security.md) | 区分 CRC、签名和加密，沿启动链检查镜像来源与版本。 |
| [音频 SDK 实验](03-mcu/audio-sdk.md) | 从板级引脚开始，验证 AD 按键、关键词、RGB、红外与串口。 |

## 实时系统与通信

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [常用接口与通信协议](04-realtime/connectivity.md) | 按电气层、帧和应用消息理解 UART、I²C、SPI、RS-485、Modbus 和网络协议。 |
| [CAN 通信](04-realtime/can.md) | 读经典 CAN 帧、算采样点、配置过滤器，区分回环和双节点验证。 |
| [FreeRTOS 任务与通信](04-realtime/freertos.md) | 用任务、队列、通知、互斥量和计时器组织并发程序。 |
| [FreeRTOS 内核机制](04-realtime/rtos-internals.md) | 从任务栈追踪一次上下文切换，理解临界区、队列集和内存策略。 |

## Linux 与开发工具

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [Linux 工作站、Shell 与版本控制](05-linux/shell-and-vcs.md) | 连接开发板，写日志统计脚本，用 Git 分支和 SVN 理解协作。 |
| [嵌入式 Linux](05-linux/embedded-linux.md) | 从交叉编译读到设备接口、可靠 I/O、进程线程、套接字和服务部署。 |

## 板级应用实训

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [定位器、无线传输与低功耗](07-applications/tracker-low-power.md) | 拆分定位、传输和休眠，估算各工作阶段对平均电流的贡献。 |
| [减速电机与控制网关](07-applications/motor-control-gateway.md) | 从编码器脉冲推算转速，追踪控制指令、反馈与网关应答。 |
| [智能门锁](07-applications/smart-lock.md) | 串起输入、身份判定、执行与状态反馈，检查异常和超时。 |
| [可视门铃](07-applications/video-doorbell.md) | 验证音频时钟与摄像头数据，追踪一次呼叫的控制和媒体流。 |
| [板级综合实训](07-applications/board-practicum.md) | 从灯板、四线漏水检测到加湿与红外，写出可检查的验收条件。 |

## 测量、交付与复盘

| 详细笔记 | 读完可以做什么 |
| --- | --- |
| [测量与故障定位](06-practice/measurement-debugging.md) | 用万用表、示波器、逻辑分析仪和 SWD 找到第一个异常点。 |
| [工程组织与发布](06-practice/engineering-workflow.md) | 整理构建输入、版本和测试记录，复查读者能否重建工程。 |
| [项目复盘与技术表达](06-practice/project-review.md) | 用按键时间线复核实现，审查辅助生成的代码，并写出有依据的项目描述。 |

[学习地图](learning-map.md) · [仓库首页](../README.md)
