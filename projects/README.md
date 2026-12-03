# 四个代表项目

这四个项目我都已经复现成功。可以从感兴趣的设备开始读，也可以先做表里的小练习，再对照项目中的模块和配置。

| 项目笔记 | 源码与运行 | 第一次可以做什么 |
| --- | --- | --- |
| [ESP32 语音助手](esp32-voice-assistant.md) | [打开工程](esp32-voice-assistant/README.md) | 让 ESP32-S3 采集音频，连上本地服务，再把回复送到扬声器。 |
| [STM32 GPS 自行车码表](stm32-bike-computer.md) | [打开工程](stm32-bike-computer/README.md) | 先在电脑回放 GPS 语句，再上 STM32F405 显示速度和累计里程。 |
| [Linux 网关](linux-gateway.md) | [打开工程](linux-gateway/README.md) | 轮询 Modbus 寄存器，将温度写入 SQLite，配置 MQTT 后观察补发。 |
| [CAN 与 FreeRTOS](can-freertos.md) | [打开工程](can-freertos/README.md) | 从 CAN 控制器回环收发开始，再观测两个实时任务和消息队列。 |

刚接触硬件，可以先在电脑上完成 Linux 网关的消息实验、码表坐标换算和 CAN 位时序推导。有板卡后，再对照各页的启动步骤、接收数据和故障观察点做联调。

[返回仓库首页](../README.md) · [学习地图](../docs/learning-map.md) · [章节索引](../docs/README.md)
