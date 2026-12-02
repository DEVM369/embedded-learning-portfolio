# 代表项目案例

以下四个项目都已完成复现。项目页围绕工程目标、模块边界、数据流、分阶段验证和故障定位展开，帮助读者把基础章节中的概念连接起来。

| 案例 | 主要知识点 | 详细页面 |
| --- | --- | --- |
| ESP32 语音助手 | 音频采集、唤醒/VAD、I²S/I²C、编解码、Wi-Fi 与 WebSocket | [阅读案例](esp32-voice-assistant.md) |
| STM32 GPS 码表 | STM32F405 工程配置、GPS 数据、LVGL、触摸和 GPX 模块 | [阅读案例](stm32-bike-computer.md) |
| Linux 网关 | Linux 构建、并发消息处理、网络服务、部署与升级主题 | [阅读案例](linux-gateway.md) |
| CAN 与 FreeRTOS | STM32F1 HAL CAN 收发，以及独立的实时系统基础实验 | [阅读案例](can-freertos.md) |

## 如何阅读这些案例

每个案例先解释系统要完成的事情，再从输入到输出梳理模块关系。建议边读边画出自己复现时的实物连接和软件数据流，再对照对应章节复习接口、调度、协议和测量方法。

工程目录里可确认的文件结构不等于所有功能都已端到端验证。页面把实际可见的模块和仍待补充的设备信息分开说明。用户已经确认四个项目均成功复现。板卡精确型号、工具版本、具体测试结果与照片应使用真实环境补全。

## 相关学习章节

- [STM32](../docs/03-mcu/stm32.md)
- [FreeRTOS](../docs/04-realtime/freertos.md)
- [CAN 总线](../docs/04-realtime/can.md)
- [常见通信接口](../docs/04-realtime/connectivity.md)
- [嵌入式 Linux](../docs/05-linux/embedded-linux.md)
- [测量与调试](../docs/06-practice/measurement-debugging.md)
- [工程实践与发布](../docs/06-practice/engineering-workflow.md)
- [学习地图](../docs/learning-map.md)
