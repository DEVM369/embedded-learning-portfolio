# C 语言与嵌入式编程基础

这篇笔记按“写出程序、理解数据、组织代码、管理内存、连接硬件”的顺序介绍 C 语言。建议先在电脑上编译短程序，再把相同的类型、数组、函数和指针概念带到单片机工程中。

C 不会替程序员自动检查数组边界、指针有效性和内存释放责任。写得正确的关键，是同时说明数据的类型、范围、生命周期和所有权。

<a id="c-toc"></a>
## 目录

- [1. 学习路线与工具](#c-roadmap)
- [2. 源码如何变成程序](#c-build)
- [3. 类型、变量、常量与进制](#c-types)
- [4. 运算、表达式与流程控制](#c-control)
- [5. 数组与字符串](#c-arrays)
- [6. 函数、作用域与模块](#c-functions)
- [7. 指针与地址](#c-pointers)
- [8. 结构体、枚举与联合体](#c-aggregate)
- [9. 存储期、内存布局与动态分配](#c-memory)
- [10. 预处理、头文件与多文件工程](#c-preprocessor)
- [11. 标准输入输出与文件](#c-file-io)
- [12. 把 C 用到嵌入式设备](#c-embedded)
- [13. 调试方法与问题定位](#c-debug)
- [14. 练习路线](#c-exercises)

学习完本篇后，继续阅读[数据结构与算法](data-structures.md#data-structures-start)，再学习[电子基础与数字逻辑](../02-foundations/index.md)和[单片机开发](../03-mcu/index.md)。

<a id="c-roadmap"></a>
## 1. 学习路线与工具

建议先掌握程序执行顺序，再学习类型和流程控制。之后学习数组、函数、指针和结构体，最后整理成多个源文件并进行调试。

### 安装和确认编译器

桌面练习可使用 GCC 或 Clang。终端中运行 `gcc --version` 或 `clang --version`，确认命令可用。开发环境中的编译器是把 C 源码转换为目标程序的工具，编辑器只是编写和查看源码的工具。

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -g main.c -o main
```

- `-std=c11` 选择 C11 语言标准。
- `-Wall -Wextra -Wpedantic` 打开常用警告。
- `-Wconversion` 提示可能丢失数据的隐式转换，初学时可帮助理解类型。
- `-g` 生成调试信息，方便使用调试器。
- `-o main` 指定输出文件名。

警告是编译器发现的可疑代码。不要为了让编译器安静就随意关闭警告，应理解提示并修正真正的问题。

<a id="c-build"></a>
## 2. 源码如何变成程序

C 程序从 `main` 函数开始执行。程序返回 `0` 通常表示正常结束，非零值通常用于表示失败或特定状态。

```c
#include <stdio.h>

int main(void)
{
    puts("Hello, C!");
    return 0;
}
```

`#include <stdio.h>` 让编译器知道 `puts` 等标准输入输出函数的声明。`main(void)` 表示该函数不接收参数。语句以分号结束，花括号组成代码块。

### 构建的几个阶段

1. **预处理**：展开头文件、宏和条件编译指令。
2. **编译**：检查 C 语法和类型，将源代码转换成汇编或中间表示。
3. **汇编**：生成目标文件，通常包含机器指令和符号信息。
4. **链接**：把多个目标文件和库组合，解决函数与变量的引用。
5. **装载与运行**：操作系统或芯片启动过程把程序放到相应存储区域并开始执行。

可用多个源文件练习编译和链接：

```sh
gcc -std=c11 -Wall -Wextra -c main.c -o main.o
gcc -std=c11 -Wall -Wextra -c math_util.c -o math_util.o
gcc main.o math_util.o -o app
```

第一、二行分别编译源文件。第三行负责链接。若链接器提示 `undefined reference`，通常表示声明存在但找不到对应的函数定义，或实现文件没有参与链接。

嵌入式程序还需要链接脚本或芯片工程配置来安排 Flash、SRAM、栈和中断向量表中的内容。生成的 ELF 文件通常用于调试，HEX 或 BIN 文件常用于烧录。芯片启动文件和链接地址必须与目标 MCU 一致。

<a id="c-types"></a>
## 3. 类型、变量、常量与进制

类型描述一段数据如何解释以及允许哪些操作。变量是有名称、类型和值的对象。

```c
#include <stdint.h>

uint8_t retry_count = 3;
int temperature_c = 24;
float battery_voltage = 3.7f;
char initial = 'A';
```

### 整数、字符和浮点数

常见基本类型有 `char`、`short`、`int`、`long`、`long long`、`float`、`double`。这些类型的精确宽度可能随平台和实现而变化。需要明确位宽时使用 `<stdint.h>` 中的 `uint8_t`、`int16_t`、`uint32_t`、`int64_t` 等类型，并检查目标编译器是否提供。

`char` 用来存储字符编码对应的整数值。普通 `char` 是有符号还是无符号由实现决定。需要明确范围时应使用 `signed char`、`unsigned char` 或定宽整数。

浮点类型适合表达近似实数。二进制浮点无法精确表示许多十进制小数，例如 `0.1`。比较两个浮点结果时，不要总是直接使用 `==`，应按问题允许的误差选择容差。

### 声明、初始化和作用域

```c
int count;       /* 自动局部变量尚未初始化，不能读取 */
int limit = 10;  /* 定义并初始化 */
const int max_items = 32;
```

未初始化的自动变量具有不确定值。读取它会导致错误，某些情况下属于未定义行为。养成定义时初始化的习惯。`const` 表示不能通过该名字修改对象，并不意味着变量一定在编译期成为整数常量表达式。

### 有符号数、无符号数与转换

无符号整数按模 (2^N) 回绕。例如 8 位无符号值 `255 + 1` 得到 `0`。有符号整数超出可表示范围时属于未定义行为，不能依赖某个编译器出现回绕。

有符号和无符号整数混合比较时，常用算术转换可能让负数被转成很大的无符号值。先把两侧转换到同一个、足够宽且符合语义的类型，再比较。

```c
#include <stdint.h>

uint32_t packet_length = 12;
int capacity = -1;
/* 直接比较时，capacity 可能转换为无符号数，结果容易违背直觉。 */
```

精确宽度整数与格式化输入输出也需匹配。可以使用 `<inttypes.h>` 中的 `PRIu32`、`PRId32` 等宏打印定宽整数，或先转换成正确的标准类型。

### 二进制、十六进制和位运算

十进制使用 0 到 9，二进制使用 0 和 1，十六进制使用 0 到 9 与 A 到 F。一个十六进制数字恰好表示四个二进制位，因此它常用来书写寄存器和协议字段。

位运算在单片机寄存器、标志位和数据打包中很常见：

```c
#include <stdint.h>

#define FLAG_READY (UINT32_C(1) << 2)

uint32_t status = 0;
status |= FLAG_READY;                   /* 置位 */
int ready = (status & FLAG_READY) != 0; /* 检查 */
status &= ~FLAG_READY;                  /* 清零 */
status ^= FLAG_READY;                   /* 翻转 */
```

左移位数必须小于左侧类型的位宽。优先使用无符号值构造掩码。负数移位和有符号移位到不可表示范围可能有未定义或实现相关行为。

逻辑运算符 `&&`、`||`、`!` 处理真假条件。按位运算符 `&`、`|`、`^` 操作整数位。`&&` 与 `||` 会短路，例如 `ptr != NULL && *ptr > 0` 在空指针时不会解引用。

<a id="c-control"></a>
## 4. 运算、表达式与流程控制

### 算术、比较和逻辑

算术运算符有 `+ - * / %`。整数相除会向零截断，因此 `7 / 2` 得 `3`。想得到小数，应让至少一个操作数为浮点数，例如 `7.0 / 2.0`。

比较运算符有 `== != < <= > >=`。`=` 用于赋值，`==` 用于比较。表达式优先级复杂时使用括号，让意图清楚。不要依靠背诵很长的优先级表来解释复杂表达式。

`++` 和 `--` 修改变量。复杂表达式中同时多次修改同一变量容易产生难以理解甚至未定义的行为，应拆成多条语句。

### 分支

```c
if (temperature_c > 80) {
    puts("too hot");
} else if (temperature_c > 60) {
    puts("warm");
} else {
    puts("normal");
}
```

`switch` 适合根据一个整数或枚举值选择多个分支。通常每个 `case` 末尾写 `break`，否则执行会继续落入下一个标签。确实需要贯穿时应写注释说明原因。对枚举状态，保留 `default` 可以处理意料之外的数值。

### 循环

- `for` 常用于次数或下标明确的循环。
- `while` 在条件为真时反复执行。
- `do ... while` 至少执行一次，循环条件写在末尾。

```c
int sum = 0;
for (int i = 1; i <= 5; ++i) {
    sum += i;
}
```

检查循环的初值、条件和更新表达式。数组循环常使用 `i < length`，避免写成 `i <= length`。循环中使用 `break` 退出当前循环，`continue` 跳过本次循环的剩余部分。

### 输入校验

外部输入、文件内容和串口数据都不应被假设为有效值。先检查长度、范围和格式，再参与计算。对整数范围判断时，避免先执行可能溢出的运算。

<a id="c-arrays"></a>
## 5. 数组与字符串

数组是在内存中连续存放的一组同类型元素。下标从 0 开始。长度为 `n` 的数组只允许访问 `0` 到 `n - 1`。

```c
#include <stddef.h>

int samples[] = {12, 18, 15, 20};
size_t count = sizeof samples / sizeof samples[0];

for (size_t i = 0; i < count; ++i) {
    /* 使用 samples[i] */
}
```

`sizeof array / sizeof array[0]` 只在编译器仍知道对象是完整数组的作用域中有效。函数形参中的 `int values[]` 会调整为 `int *values`，不会保留长度，所以接口应同时接收指针和长度。

### 多维数组

二维数组按行连续存储。`int matrix[2][3]` 有两行三列。函数参数中要保留除首维以外的维度，才能正确计算行跨度。

```c
void clear_matrix(size_t rows, int matrix[][3])
{
    for (size_t row = 0; row < rows; ++row) {
        for (size_t column = 0; column < 3; ++column) {
            matrix[row][column] = 0;
        }
    }
}
```

### C 字符串

C 字符串是以 `\0` 结束的 `char` 数组。保存 5 个可见字符至少需要 6 个字节。

```c
#include <stdio.h>
#include <string.h>

char name[] = "sensor";
printf("%s, length=%zu\n", name, strlen(name));
```

`strlen` 不包含结尾空字符。`sizeof name` 返回整个数组容量，此例为 7。若变量是 `char *name`，`sizeof name` 返回指针大小，不是字符串长度。

向字符串写入前先检查目标容量，并预留结尾空字符。`snprintf` 的返回值表示本应生成的字符数，不包括结尾空字符。返回值大于等于缓冲区容量时表示内容被截断。

读取一行可使用 `fgets`，但要处理换行符和被截断的长行。处理数字文本时可使用 `strtol` 并检查转换结束位置、溢出标志和允许范围。

常见坑包括缓冲区越界、字符串缺少 `\0`、把多个字符的字符串常量误当成单个字符常量，以及误用不带长度限制的输入方式。

**做一次“半行合法”的反例。** 打开 [日志输入](../../examples/c/log_reader/input.txt)，比较 `temp,23` 和 `temp,12x`。在 [parse 函数](../../examples/c/log_reader/reader.c) 中，找到逗号后把它改写为 `'\0'`，此时一块字符数组里有两个字符串。再观察 `strtol` 的结束指针：后一行仍指向 `x`，整行要计入拒绝数。用本章的[编译与回放步骤](#c-file-io)验证预测。

<a id="c-functions"></a>
## 6. 函数、作用域与模块

函数把任务封装成可重用接口。声明说明函数名、参数类型和返回类型，定义包含实现。

```c
int max_value(int left, int right)
{
    return left > right ? left : right;
}
```

### 参数传递与返回值

C 按值传递参数，函数获得参数值的副本。传入指针后，函数获得的是地址值的副本，但可以通过该地址修改原对象。

```c
void swap_int(int *left, int *right)
{
    if (left == NULL || right == NULL) {
        return;
    }

    int temporary = *left;
    *left = *right;
    *right = temporary;
}
```

函数应明确成功和失败如何表达。返回值可用于结果或错误码。若函数同时需要返回多项数据，可以传入结果结构体指针，或返回包含状态和结果的结构体。

### 作用域和生命周期

作用域决定名字在哪里可见，生命周期决定对象何时存在。

- 块作用域局部变量通常在进入代码块时创建，离开时生命周期结束。
- 文件作用域名字从声明点起在整个源文件中可见。
- `static` 局部变量保留值直到程序结束，但只在该函数内可见。
- 文件作用域的 `static` 限制名字只能由当前源文件访问。
- `extern` 声明在其他位置定义的外部对象或函数。

不要返回局部自动变量的地址。对象离开作用域后，指针可能变成悬空指针。

### 递归

递归函数会调用自身。必须有能到达的基准条件，并确保每次递归都让问题变小。递归深度过大可能耗尽栈空间。对 MCU 的深度未知递归要格外谨慎。

<a id="c-pointers"></a>
## 7. 指针与地址

指针保存某个对象的地址。`&object` 取地址，`*pointer` 解引用访问对象。

```c
int value = 10;
int *pointer = &value;
*pointer = 25; /* value 现在是 25 */
```

指针类型决定解引用的对象类型以及 `pointer + 1` 前进的元素大小。`int *p;` 声明一个指向 `int` 的指针。声明中的 `*` 表示类型，表达式中的 `*` 表示解引用。

### 数组与指针

数组名在多数表达式中转换为指向首元素的指针，但数组本身不是指针。指针不包含数组长度。

```c
void set_first(int *values, size_t length)
{
    if (values != NULL && length > 0) {
        values[0] = 0;
    }
}
```

数组尾后位置可以用于比较，但不能解引用。指针运算只允许在同一个数组对象及其尾后位置范围内进行。

### `const` 与指针

| 声明 | 含义 |
| --- | --- |
| `const int *p` | 不能通过 `p` 修改所指整数 |
| `int *const p` | `p` 不能改为指向别处 |
| `const int *const p` | 指针和所指对象都不能通过 `p` 修改 |

`const` 是接口文档的一部分。只读数组形参通常声明为 `const int *values`。

### 指针的常见类别

- **空指针**：不指向有效对象，用 `NULL` 或 C23 的 `nullptr` 表达。C11 项目通常使用 `NULL`。
- **野指针**：未初始化或已失效的指针，不能解引用。
- **悬空指针**：对象生命周期结束或内存已释放后留下的地址。
- **二级指针**：指向指针的指针，常用于让函数修改调用者保存的指针，或表示二维指针表。
- **函数指针**：保存函数入口地址，用于回调和策略选择。

函数指针示例：

```c
typedef int (*CompareFn)(int left, int right);

int ascending(int left, int right)
{
    return (left > right) - (left < right);
}

int compare_values(int left, int right, CompareFn compare)
{
    return compare(left, right);
}
```

指针安全检查包括初始化、有效生命周期、边界、对齐和所有权。不要把地址强制转换为整数后随意操作。寄存器访问、DMA 缓冲区和外设地址要遵循芯片文档和编译器约定。

**追一次函数指针调用。** 在 [main.c](../../examples/c/log_reader/main.c) 观察 `show_sample` 和 `&count` 怎样传给 `read_samples`。在 [reader.c](../../examples/c/log_reader/reader.c) 的 `handler(line, (int)value, context)` 处设断点。每一条合法样本都会回到 `show_sample`；`context` 指向调用者的计数变量，`name` 则指向解析器下次读行就会复用的数组。若要在回调返回后长期保留名称，要另行复制字符。

<a id="c-aggregate"></a>
## 8. 结构体、枚举与联合体

### 结构体

结构体把相关字段组织成一个值。

```c
typedef struct {
    int x;
    int y;
    unsigned char pressed;
} ButtonEvent;

ButtonEvent event = {.x = 10, .y = 20, .pressed = 1};
```

对象成员用 `.` 访问，结构体指针成员用 `->` 访问。结构体可能含有对齐填充，`sizeof` 不一定等于各字段大小之和。两个结构体即使字段相同，也不一定适合直接跨网络或跨编译器发送。协议应逐字段序列化，并明确字节序和字段宽度。

### 枚举

枚举给一组整数状态取可读名称，适合描述状态机和命令类型。

```c
typedef enum {
    DEVICE_IDLE,
    DEVICE_RUNNING,
    DEVICE_ERROR
} DeviceState;
```

在 `switch` 中处理枚举时包含所有已知状态，并考虑 `default` 中的异常值。

### 联合体

联合体的所有成员共享同一片存储空间。它可用于不同格式的数据复用内存，但不会自动记住最后写入的成员。通常使用“标签枚举 + 联合体”共同表达当前有效数据类型。

```c
typedef enum { VALUE_INT, VALUE_FLOAT } ValueKind;
typedef struct {
    ValueKind kind;
    union { int integer; float real; } data;
} Value;
```

<a id="c-memory"></a>
## 9. 存储期、内存布局与动态分配

### 常见内存区域

- **代码与只读数据**：程序指令和常量可能存放在 Flash 或只读段。
- **静态/全局数据**：全局变量和静态变量，生命周期覆盖整个程序运行期。
- **栈**：函数参数、自动局部变量和返回现场等。栈空间通常有限。
- **堆**：运行期动态申请的内存，由程序管理分配和释放。

具体布局由平台、编译器、链接脚本和启动代码决定。不要依据桌面系统推断 MCU 的内存容量。

### 动态内存

```c
#include <stdint.h>
#include <stdlib.h>

int allocate_values(size_t count, int **result)
{
    if (result == NULL || count == 0 || count > SIZE_MAX / sizeof(int)) {
        return 0;
    }

    int *values = malloc(count * sizeof *values);
    if (values == NULL) {
        return 0;
    }

    *result = values;
    return 1;
}
```

每次成功申请都要明确谁负责释放。`free(NULL)` 安全，但重复释放同一个非空地址、释放非动态内存或释放后继续访问都是错误。将指针在释放后设为 `NULL` 有助于避免通过同一变量再次访问，但不能修复其他副本仍指向已释放区域的问题。

嵌入式系统可能没有足够堆空间，或要求内存分配具有确定时延。可根据系统设计使用静态数组、固定大小对象池或启动阶段一次性分配。

**沿两种所有权读源码。** [链表](../../examples/c/linked_list.c)的每个节点独立分配，删除时先把上一个链接指向后继，再释放被删节点。[动态数组](../../examples/c/vector.c)整体扩容，插入前取出的元素指针可能失效。给两个 `free` 位置打断点，比较释放一个链表节点和释放整个数组时仍可使用的数据。

<a id="c-preprocessor"></a>
## 10. 预处理、头文件与多文件工程

头文件通常声明模块对外接口，`.c` 文件提供实现。头文件保护避免同一声明被重复展开。

```c
#ifndef SENSOR_H
#define SENSOR_H

int sensor_read(void);

#endif
```

`#define` 是文本替换，不执行类型检查。宏的参数和整体表达式都应加括号。多次使用参数的宏可能多次求值，参数有副作用时要改成函数或 `static inline`。

```c
#define SQUARE(x) ((x) * (x)) /* 若传入 i++，i 会被修改两次 */
```

条件编译可用于平台差异，但应集中管理配置宏，避免同一配置在多处定义产生冲突。

链接器通过外部符号把模块连接起来。公共接口放头文件，模块私有函数可声明为 `static`。避免在头文件中定义普通全局变量，否则多个源文件包含后容易产生重复定义。

**把编译和链接分两次做。** [reader.h](../../examples/c/log_reader/reader.h) 声明接口和回调类型，[reader.c](../../examples/c/log_reader/reader.c) 实现解析，[main.c](../../examples/c/log_reader/main.c) 决定输出。进入 `examples/c/log_reader` 后执行以下命令。仅把 `main.o` 交给链接器会缺少 `read_samples` 定义，同时交入两个目标文件后才有可执行程序。

```sh
gcc -std=c11 -Wall -Wextra -g -c reader.c -o reader.o
gcc -std=c11 -Wall -Wextra -g -c main.c -o main.o
gcc main.o reader.o -o log_reader
```

<a id="c-file-io"></a>
## 11. 标准输入输出与文件

格式化输入输出必须匹配参数类型。`printf` 中 `size_t` 使用 `%zu`。可变参数函数不会自动检查格式字符串类型，因此格式说明符错误可能破坏结果。

文件操作通常遵循“打开—检查—读写—检查—关闭”。

```c
#include <stdio.h>

int write_message(const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        return 0;
    }

    int write_result = fputs("hello\n", file);
    int close_result = fclose(file);
    return write_result != EOF && close_result == 0;
}
```

`"r"` 读取已有文件，`"w"` 创建或清空后写入，`"a"` 追加写入。二进制内容使用带 `b` 的模式。读取时要区分“正常读到 EOF”和“发生错误”，可以用 `ferror` 检查。

桌面 C 库提供标准文件流。很多裸机 MCU 没有文件系统，`printf` 也可能需要由板级代码重定向到串口或调试接口。

**带文件输入跑通。** 完成上一节的构建后，在同一目录运行 `./log_reader input.txt`（PowerShell 用 `.\\log_reader.exe input.txt`）。应得到四行：

```text
temp=23
led=1
temp=-5
accepted=3 rejected=2
```

两条错误分别是数值含尾字符和 LED 不在 0、1 范围内。再给 [input.txt](../../examples/c/log_reader/input.txt) 添加超过 31 字节的一行，其后加入 `led,0`。解析器会将整条超长行标记为错误，一直读到行尾才恢复；下一条有效数据仍能触发回调。去掉最后一行末尾的换行，最后一条有效记录仍会处理。用不存在的文件名运行，观察文件打开失败的错误输出和退出状态。

<a id="c-embedded"></a>
## 12. 把 C 用到嵌入式设备

### 定宽类型和寄存器

硬件寄存器通常具有固定宽度，使用 `uint32_t` 等类型可以表达意图。仅在芯片手册和驱动接口要求时使用 `volatile` 访问内存映射寄存器。`volatile` 只限制编译器对该对象访问的部分优化，不保证原子性，也不提供任务同步。

对寄存器做 `|=` 等读—改—写操作可能与中断或其他执行上下文竞争。查目标芯片是否提供专门的置位/清零寄存器或原子操作接口。

### 轮询、中断和 DMA

- **轮询**：程序主动检查状态，简单但可能浪费 CPU 或错过短事件。
- **中断**：硬件事件发生时通知 CPU。中断服务函数应短小，避免阻塞和复杂业务处理。
- **DMA**：外设与内存间自动搬运数据，降低 CPU 搬运负担。应用仍要处理缓存一致性、缓冲区生命周期和数据边界。

### 字节序与协议解析

多字节整数在内存中的字节排列可能是小端或大端。通信协议应逐字节组装字段，不要直接把接收缓冲区强制转换成结构体指针，因为可能存在对齐、填充、字节序和未对齐访问问题。

<a id="c-debug"></a>
## 13. 调试方法与问题定位

使用“能复现问题—缩小范围—观察证据—只改一个因素—重复验证”的步骤。不要同时大改多个模块，否则难以判断哪个变化影响结果。

### 桌面端

- 编译时打开警告，读完整条诊断信息。
- 使用断点、单步、调用栈和变量观察。
- 在边界条件下验证，例如空数组、最大长度和错误输入。
- 可使用 AddressSanitizer 或 UndefinedBehaviorSanitizer 检查部分内存与未定义行为。

### MCU 端

- 先确认电源、复位、时钟、芯片型号和引脚复用。
- 用 GPIO 翻转观察代码是否执行到目标位置。
- 用串口日志记录状态和错误码，但不要在高频中断中阻塞打印。
- 用示波器观察模拟电压、时钟质量和边沿，用逻辑分析仪观察数字协议。
- 查看链接映射和栈余量，确认代码和数据没有超出芯片内存。

### 常见问题

- `=` 与 `==` 混淆。
- 数组越界、字符串没有终止符。
- 格式化输入输出说明符与类型不匹配。
- 有符号和无符号数混算。
- 指针未初始化、悬空或越界。
- 忘记检查内存、文件和驱动接口的错误返回。
- 把 `volatile` 误当作互斥锁或原子操作。
- 在中断中执行耗时工作，导致数据丢失。

<a id="c-exercises"></a>
## 14. 练习路线

1. 写温度单位转换程序，测试负数、边界和非法输入。
2. 读取一组整数，计算最大、最小、平均值，明确数组长度上限。
3. 将统计逻辑拆成多个函数，头文件声明接口，源文件实现。
4. 编写交换函数并用指针交换两个整数，解释传值与传地址。
5. 定义设备状态枚举和传感器数据结构，实现状态转换。
6. 写有容量检查的环形缓冲区，并验证写满、读空和下标回绕。
7. 将动态数组封装为初始化、追加、读取和释放接口，处理分配失败。
8. 写文件并检查写入、关闭和读取错误。
9. 设计一个串口帧格式，逐字段解析长度、命令和校验值。
10. 用调试器定位一个故意引入的数组越界或空指针问题。

下一步可学习[数组、链表、栈、队列、哈希表与查找算法](data-structures.md#data-structures-start)。

<a name="lab"></a>

## 动手实验 · 用 C 的类型和表达式读字节

先找数组声明，再跟进函数参数。`sizeof sample` 在数组所在作用域取得整个数组的字节数；传入函数后需要显式长度。尝试把第二次调用的长度从 3 改成 4，预测错误行会怎样变化。然后调换两个数据字节，观察整数运算中哪个字节决定高位。

[打开源文件](../../examples/c/sample.c)。从仓库根目录执行以下命令，Windows PowerShell 的运行命令为 `.\sample.exe`。

```sh
gcc -std=c11 -Wall -Wextra examples/c/sample.c -o sample
./sample
```

---

[上一章 · 第一课：在电脑上解一帧温度数据](../first-lab.md) · [章节索引](../README.md) · [下一章 · 数据结构与算法](data-structures.md)
