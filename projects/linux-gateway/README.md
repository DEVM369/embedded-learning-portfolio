# Linux 温度采集网关

网关主动读取 Modbus 温度寄存器，把记录写入 SQLite，并可将待发数据送到 MQTT。在电脑上运行随附的模拟传感器，就可以观察从设备输入到订阅端收到消息的全过程。[网关笔记](../linux-gateway.md)

## 先在电脑上看到三条读数

需要 Python 3.8 或更高版本。下载仓库后，在两个终端分别进入 `projects/linux-gateway`。Windows 有些安装使用 `py -3`，Linux 通常使用 `python3`。

1. 终端 A 运行 `python sensor.py`。模拟设备在 `127.0.0.1:15020` 等待轮询。每收到一条有效读取请求，它返回下一个数值。
2. 终端 B 运行 `python gateway.py`。约两秒内出现三行 JSON，依次包含 `"temp_c": 23.5`、`-5.0`、`26.1`。本目录同时生成 `telemetry.sqlite3`。再次运行时序号接着增长。
3. 在终端 B 运行 `python -m unittest -v test_gateway`。回归用例在临时端口、临时数据库里启动模拟设备，检查真的能从 TCP 拿到温度，并测试 RTU 的 CRC 与上报失败后的补发。
4. 用 Ctrl+C 停止模拟设备，再运行 `python gateway.py --count 1`。观察连接失败提示；采集失败时不会插入假读数。

## 从请求字节追到数据库

读取 1 号从站、起始地址 0 的一个保持寄存器。Modbus 文档中的 40001 常对应线上的零基地址 0，要以设备手册为准。教学寄存器用有符号 16 位整数表示 0.1 °C。请求头含事务号、协议号、后续长度和单元地址。正文的 03 是功能码，00 00 是寄存器地址，00 01 是数量。

| 边界 | 观察点 | 对应源码 |
| --- | --- | --- |
| 设备寄存器 | 模拟值 235 的字节序为 00 EB，−50 为 FF CE | [模拟传感器](sensor.py) |
| TCP 或 RTU | TCP 先读 7 字节头再按长度补齐；RTU 读取响应并核对 CRC 低字节在前 | [协议读取](modbus.py) |
| 物理量 | 将寄存器解释为有符号数，除以 10，同时保留原始整数 | [采集与入库](gateway.py) |
| 持久化 | `samples.id` 是本数据库内的顺序号；每条记录含采集时间及发送状态 | [端到端验收](test_gateway.py) |

想观察异常响应，可以保持模拟设备运行，再执行 `python gateway.py --count 1 --register 99`。模拟器会返回 83 02，表示功能 03 遇到非法地址。实际应用据此检查寄存器表。

## 换成实际设备

已有支持 Modbus/TCP 的设备时，把主机、端口、地址和寄存器替换成实物配置，例如 `python gateway.py --host 192.0.2.10 --port 502 --unit 1 --register 0 --count 3`。文档中的 IP 仅作书写示例。先检查该寄存器的类型、符号和比例系数。

对于支持 Modbus/RTU 的 RS-485 传感器，接好 USB 转 RS-485、参考地和总线终端，核对 A/B 标识。设备需使用 9600 bit/s、8N1、功能 03。安装 `python -m pip install pyserial`，执行 `python gateway.py --serial /dev/ttyUSB0 --unit 1 --count 3`。Windows 可把设备名换成 `COM3`。串口权限不足时检查设备组。原案例的蓝牙节点另有自己的指令协议，接它时要按节点固件编写适配层。

## 在本机看 MQTT 补发

装有 Mosquitto 服务和客户端时，在本机启动 broker，并在一个终端运行 `mosquitto_sub -h 127.0.0.1 -t lab/gateway/temperature -v`。保持模拟传感器运行，在另一个终端执行 `python gateway.py --broker 127.0.0.1 --count 3`。订阅窗口将收到本数据库中所有待发的 JSON，已经发送成功的记录会标记为 1。

停止 broker 后采集一次，再恢复 broker 并执行 `python gateway.py --flush-only --broker 127.0.0.1`。这个命令只补发积压记录。一次运行只开一个发布进程。网关崩溃在 broker 确认和写入本地发送状态之间时，重启后同一序号可能再发一次，订阅端可按设备来源和序号去重。教学配置用于本机实验，数据库保留历史记录；长期部署时要设定清理期限、磁盘上限和连接认证。
