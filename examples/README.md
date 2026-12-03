# 动手实验索引

从仓库根目录运行命令。Python 练习使用标准库，首次可用 `python --version` 确认 Python 3.8 以上；Linux/macOS 可把命令中的 `python` 换为 `python3`，Windows 也可用 `py -3`。C 练习需要支持 C11 的 GCC 或 Clang。Shell 练习使用 Linux 终端或 Git Bash。

第一次可以直接运行 `python examples/hardware/measure.py`。它会读取一段随仓库提供的 PWM 边沿记录，显示两行 `1000 us  1000 Hz  25%`。先找到两段高电平，再把一个下降沿改晚，观察占空比会怎样变化。[测量笔记](../docs/06-practice/measurement-debugging.md#lab)

| 打开实验步骤、输入和核对方法 | 对应源码 |
| --- | --- |
| [把四个字节变成温度](../docs/first-lab.md#lab) | [sample.c](c/sample.c) |
| [用 C 的类型和表达式读字节](../docs/01-c-language/c-language.md#lab) | [sample.c](c/sample.c) |
| [检查设备记录能否保存、重读和更新](../docs/01-c-language/c-records.md#lab) | [records.c](c/records.c) |
| [把环形队列画成四格再运行](../docs/01-c-language/data-structures.md#lab) | [ring.c](c/ring.c) |
| [分压器一接负载，电压为什么下降](../docs/02-foundations/electronics.md#lab) | [bench.py](hardware/bench.py) |
| [从三个输入列出全加器的八种状态](../docs/02-foundations/digital-logic.md#lab) | [bench.py](hardware/bench.py) |
| [逐个焊盘对照网络](../docs/02-foundations/pcb-workflow.md#lab) | [bench.py](hardware/bench.py) |
| [定时器重装值和按键消抖](../docs/03-mcu/mcs51.md#lab) | [peripherals.py](mcu/peripherals.py) |
| [从时钟树推到示波器读数](../docs/03-mcu/stm32.md#lab) | [bench.py](hardware/bench.py) |
| [EEPROM 跨页写入与 DMA 半缓冲](../docs/03-mcu/stm32-peripheral-labs.md#lab) | [peripherals.py](mcu/peripherals.py) |
| [从工作占空比算平均电流](../docs/03-mcu/stm32-low-power.md#lab) | [peripherals.py](mcu/peripherals.py) |
| [把掉电和试启动当成状态事件](../docs/03-mcu/advanced-firmware.md#lab) | [update.py](mcu/update.py) |
| [验证镜像元数据和版本](../docs/03-mcu/security.md#lab) | [update.py](mcu/update.py) |
| [估算音频缓冲和响应时间](../docs/03-mcu/audio-sdk.md#lab) | [peripherals.py](mcu/peripherals.py) |
| [从波形读 UART、I²C 和 SPI](../docs/04-realtime/connectivity.md#lab) | [bus.py](realtime/bus.py) |
| [逐位找出仲裁失败的位置](../docs/04-realtime/can.md#lab) | [bus.py](realtime/bus.py) |
| [在纸上排出五次采样的任务时间线](../docs/04-realtime/freertos.md#lab) | [schedule.py](realtime/schedule.py) |
| [用队列积压解释抢占与优先级](../docs/04-realtime/rtos-internals.md#lab) | [schedule.py](realtime/schedule.py) |
| [用退出状态区分告警与格式错误](../docs/05-linux/shell-and-vcs.md#lab) | [count-log.sh](linux/count-log.sh) |
| [从套接字读到持久化记录](../docs/05-linux/embedded-linux.md#lab) | [gateway.py](../projects/linux-gateway/gateway.py) |
| [从逻辑分析仪时间戳还原 PWM](../docs/06-practice/measurement-debugging.md#lab) | [measure.py](hardware/measure.py) |
| [先运行一条可重复的端到端验收](../docs/06-practice/engineering-workflow.md#lab) | [test_gateway.py](../projects/linux-gateway/test_gateway.py) |
| [给按键复盘提供原始输入与预期输出](../docs/06-practice/project-review.md#lab) | [peripherals.py](mcu/peripherals.py) |
| [筛掉过期坐标，再做电量预算](../docs/07-applications/tracker-low-power.md#lab) | [device_events.py](applications/device_events.py) |
| [把编码器计数换成输出轴转速](../docs/07-applications/motor-control-gateway.md#lab) | [device_events.py](applications/device_events.py) |
| [检查一次验证只产生一次动作](../docs/07-applications/smart-lock.md#lab) | [device_events.py](applications/device_events.py) |
| [在图像队列满时挂断](../docs/07-applications/video-doorbell.md#lab) | [device_events.py](applications/device_events.py) |
| [遍历漏水检测 ADC 分区的两个边界](../docs/07-applications/board-practicum.md#lab) | [device_events.py](applications/device_events.py) |

[打开章节索引](../docs/README.md) · [四个项目的工程入口](../projects/README.md)

## 按源码找专题

| 想练什么 | 可直接编译的文件 |
| --- | --- |
| 空间不够时怎样扩容，如何删除头节点 | [动态数组](c/vector.c) · [链表](c/linked_list.c) |
| 怎样找出不匹配的括号、处理两个键落在同一槽位 | [栈](c/bracket_stack.c) · [哈希表](c/hash_probe.c) |
| 从根查到叶子，从起点求最少跳数 | [树的遍历与查找](c/tree_walk.c) · [图的遍历](c/graph_walk.c) |
| 一行字符串怎样变成有效采样，解析器怎样调用业务函数 | [多文件日志解析程序](c/log_reader/main.c) · [输入样本](c/log_reader/input.txt) |
| 在 51 板上看见稳定节拍和按钮响应 | [8051 定时闪灯与按键消抖](mcu/8051-blink/README.md) |
