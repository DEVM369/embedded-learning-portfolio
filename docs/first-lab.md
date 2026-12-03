# 第一课 · 在电脑上读懂一条传感器消息

[学习地图](learning-map.md) · [全部章节](README.md) · [回到首页](../README.md)

当屏幕显示 25.3 °C 时，串口或总线传来的可能只是几个数字。这个练习从四个字节开始，把它们变成一条读数，然后试一条残缺的消息。只需电脑和桌面 C 编译器。这里用的帧格式专为练习设计。

<details>
<summary>本章目录</summary>

- [先拿纸算一遍](#section-1)
- [新建并运行程序](#section-2)
- [改一个值，再预测输出](#section-3)
- [接下来沿哪条线学习](#section-4)

</details>

<a name="section-1"></a>

## 先拿纸算一遍

假定一条消息固定为四字节。字节可以表示 0 到 255。下面用十六进制写字节，`0x` 是十六进制的前缀。

| 位置 | 内容 | 怎么读 |
| --- | --- | --- |
| 0 | 消息类型 | `0x01` 表示温度 |
| 1 | 原始值的低八位 | 权重为 1 |
| 2 | 原始值的高八位 | 权重为 256 |
| 3 | 校验字节 | 前三字节相加，保留低八位 |

原始值是无符号数，每个单位代表 0.1 °C。给定 `01 FD 00 FE`，先算校验：1 + 253 + 0 = 254，即 `FE`。再算读数：(253 + 0 × 256) ÷ 10 = 25.3 °C。若把两个数据字节对调，会得到 6476.8 °C。两个方向都能做出算术结果，协议约定决定哪一个有意义。

<a name="section-2"></a>

## 新建并运行程序

在空文件夹中将下面内容保存为 `sample.c`。已经装好 GCC 的 Windows 用户可在该文件夹打开 PowerShell。Linux 使用 GCC，macOS 也可以将命令里的 `gcc` 换为 `clang`。

```c
#include <stddef.h>
#include <stdio.h>

static void show_sample(const unsigned char *frame, size_t length)
{
    if (length != 4) {
        puts("length error");
        return;
    }
    if (frame[0] != 1) {
        puts("type error");
        return;
    }
    unsigned int sum = ((unsigned int)frame[0] + frame[1] + frame[2]) & 0xffu;
    if (sum != frame[3]) {
        puts("checksum error");
        return;
    }
    unsigned int tenths = frame[1] + 256u * frame[2];
    printf("%u.%u C\n", tenths / 10u, tenths % 10u);
}

int main(void)
{
    const unsigned char sample[] = {0x01, 0xfd, 0x00, 0xfe};
    show_sample(sample, sizeof sample);
    show_sample(sample, 3);
    return 0;
}
```

| 环境 | 编译 | 运行 |
| --- | --- | --- |
| Windows（已安装 GCC 的 MinGW-w64 环境） | `gcc -std=c11 -Wall -Wextra sample.c -o sample.exe` | `.\sample.exe` |
| Linux / macOS | `gcc -std=c11 -Wall -Wextra sample.c -o sample` | `./sample` |

如果第一条命令提示找不到编译器，先在所用工具链的终端运行 `gcc --version` 或 `clang --version`。编译成功后，运行结果应为：

```text
25.3 C
length error
```

第一行用整数除法拿到整度，用余数拿到小数位。第二次调用特意告诉函数只有三个字节，函数会在读取第四个字节前返回。这里的长度由调用者提供，真实串口中要从实际收到的字节数计算。

<a name="section-3"></a>

## 改一个值，再预测输出

| 替换后的四字节 | 先猜第一行 | 对照解释 |
| --- | --- | --- |
| `01 2C 01 2E` | `30.0 C` | 低位 44 加上高位 1 × 256，得到 300 |
| `01 FD 00 FF` | `checksum error` | 计算出的校验是 FE |
| `02 FD 00 FF` | `type error` | 校验算术上成立，类型检查先返回 |
| `01 FF 00 00` | `25.5 C` | 校验和 256 的低八位为 0 |

读者可以用这些输入检查解析器，但这个简单的校验和无法发现交换两个字节，也不能验证消息来源。传感器若支持负温，还需要和发送端约定有符号编码。真实字节流可能把一帧分两次送达，应由接收层收齐再交给解析函数。

<a name="section-4"></a>

## 接下来沿哪条线学习

- 想看懂 `frame[2]`、`sizeof` 和函数形参，读 [C 语言的数组与字符串](01-c-language/c-language.md#c-arrays)。
- 想把两次收到的半帧存起来，读 [队列与环形缓冲区](01-c-language/data-structures.md#ds-queue)。
- 想接上硬件观察字节，读 [通信接口](04-realtime/connectivity.md) 和 [测量与调试](06-practice/measurement-debugging.md)。
- 想追一条真实的设备数据链，读 [STM32 GPS 码表](../projects/stm32-bike-computer.md)，从串口语句看到屏幕上的读数。

<a name="lab"></a>

## 动手实验 · 把四个字节变成温度

先把 `01 FD 00 FE` 分成类型、低位、高位与校验，得到 25.3 °C，再看程序输出的两行。将最后一个数组元素改为 `0xff` 重新编译，第一行应报告 `checksum error`。恢复后把数据填为 `01 2C 01 2E`，用第二个字节权重为 1、第三个权重为 256 解释 30.0 °C。

[打开源文件](../examples/c/sample.c)。从仓库根目录执行以下命令，Windows PowerShell 的运行命令为 `.\sample.exe`。

```sh
gcc -std=c11 -Wall -Wextra examples/c/sample.c -o sample
./sample
```

---

[学习地图](learning-map.md) · [章节索引](README.md) · [下一章 · C 语言基础与进阶](01-c-language/c-language.md)
