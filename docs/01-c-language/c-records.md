# C 综合练习：管理一张设备记录表

[学习地图](../learning-map.md) · [C 语言基础](c-language.md) · [数据结构与算法](data-structures.md)

为一个有四路指示灯的小装置记录设备编号和亮度。程序需要添加记录、按编号查询、更改亮度、删除设备，并在文件与内存之间往返一次。这里用固定数组模拟设备上的有限 RAM；在电脑上只需要 C11 编译器和标准库。

<details>
<summary>本章目录</summary>

- [第一步：先定接口和数据规则](#section-1)
- [第二步：编译并运行完整示例](#section-2)
- [第三步：跟踪数组、指针和生命周期](#section-3)
- [第四步：把字节与内存布局区分开](#section-4)
- [第五步：逐个检查边界条件](#section-5)

</details>

<a name="section-1"></a>

## 第一步：先定接口和数据规则

| 数据 | 约定 | 如何处理错误 |
| --- | --- | --- |
| 编号 | 1 到 255，唯一；0 留作无效值 | 重复或越界的新增请求返回失败 |
| 亮度 | 0 到 100，单位为百分比 | 超范围输入保持原值 |
| 容量 | 最多四条；有效区间为下标 0 到 `count - 1` | 表满后拒绝新增；删除后让后一段向前移动 |
| 文件 | 每条记录按“一个编号字节，一个亮度字节”排列 | 编号无效、亮度无效、重复、超容量或末尾缺字节时，整次加载失败 |

学习时先手算一个例子。存入 `(7, 40)` 和 `(9, 80)`，将 7 号改成 65，只保留亮度至少 70 的条目时，应匹配 9 号。把整张表写入文件、重新读取并删除 7 号后，9 号应移动到下标 0。这个顺序就是下面主程序使用的输入。

<a name="section-2"></a>

## 第二步：编译并运行完整示例

将以下 C 代码保存为 `records.c`，用 GCC 或 Clang 编译。Linux、macOS 或兼容终端可执行以下命令；Windows PowerShell 中将第二行换为 `.\records.exe`。

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion records.c -o records
./records
```

```c
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { CAPACITY = 4 };

typedef struct {
    unsigned id;
    unsigned level;
} Record;

typedef struct {
    Record items[CAPACITY];
    size_t count;
} Store;

static size_t index_of(const Store *store, unsigned id)
{
    for (size_t i = 0; i < store->count; ++i) {
        if (store->items[i].id == id) {
            return i;
        }
    }
    return store->count;
}

static bool add(Store *store, unsigned id, unsigned level)
{
    if (id == 0 || id > 255 || level > 100 ||
        store->count == CAPACITY || index_of(store, id) != store->count) {
        return false;
    }
    store->items[store->count++] = (Record){id, level};
    return true;
}

static bool update(Store *store, unsigned id, unsigned level)
{
    size_t i = index_of(store, id);
    if (i == store->count || level > 100) {
        return false;
    }
    store->items[i].level = level;
    return true;
}

static bool erase(Store *store, unsigned id)
{
    size_t i = index_of(store, id);
    if (i == store->count) {
        return false;
    }
    size_t tail = store->count - i - 1;
    if (tail > 0) {
        memmove(&store->items[i], &store->items[i + 1],
                tail * sizeof store->items[0]);
    }
    --store->count;
    return true;
}

typedef bool (*Predicate)(const Record *, unsigned);

static bool at_least(const Record *item, unsigned threshold)
{
    return item->level >= threshold;
}

static void print_matches(const Store *store, Predicate matches, unsigned criterion)
{
    for (size_t i = 0; i < store->count; ++i) {
        const Record *item = &store->items[i];
        if (matches(item, criterion)) {
            printf("match id=%u level=%u\n", item->id, item->level);
        }
    }
}

static bool save(FILE *stream, const Store *store)
{
    for (size_t i = 0; i < store->count; ++i) {
        if (fputc((int)store->items[i].id, stream) == EOF ||
            fputc((int)store->items[i].level, stream) == EOF) {
            return false;
        }
    }
    return fflush(stream) == 0;
}

static bool load(FILE *stream, Store *out)
{
    Store parsed = {0};
    int id;
    while ((id = fgetc(stream)) != EOF) {
        int level = fgetc(stream);
        if (level == EOF || !add(&parsed, (unsigned)id, (unsigned)level)) {
            return false;
        }
    }
    if (ferror(stream)) {
        return false;
    }
    *out = parsed;
    return true;
}

int main(void)
{
    Store current = {0};
    if (!add(&current, 7, 40) || !add(&current, 9, 80) ||
        !update(&current, 7, 65)) {
        return 1;
    }
    size_t i = index_of(&current, 7);
    if (i == current.count) {
        return 1;
    }
    printf("updated id=7 level=%u\n", current.items[i].level);
    print_matches(&current, at_least, 70);

    FILE *stream = tmpfile();
    if (stream == NULL) {
        perror("tmpfile");
        return 1;
    }
    Store restored = {0};
    bool ok = save(stream, &current) && fseek(stream, 0, SEEK_SET) == 0 &&
              load(stream, &restored) && erase(&restored, 7);
    if (fclose(stream) != 0 || !ok) {
        fputs("file or record operation failed\n", stderr);
        return 1;
    }
    if (restored.count != 1 || restored.items[0].id != 9) {
        return 1;
    }
    printf("remaining=%zu first=%u\n", restored.count, restored.items[0].id);
    return 0;
}
```

预期输出如下。

```text
updated id=7 level=65
match id=9 level=80
remaining=1 first=9
```

<a name="section-3"></a>

## 第三步：跟踪数组、指针和生命周期

`count` 同时充当查找失败的返回值，它总在有效下标范围之外。调用方必须先比较返回的下标和当前的 `count`，再读取元素。删除中间元素时源与目标范围可能重叠，使用支持重叠复制的 `memmove`。删除尾元素时只需要减少 `count`。顺序表按编号查询和删除的最坏时间都是 O(n)。

`print_matches` 遍历数组，把当前元素的只读地址传给谓词函数。`Predicate` 中的括号说明它是“指向一个函数的指针”。这里传入 `at_least`，若换成判断 `item->id == criterion` 的函数，筛选条件就变为设备编号，遍历逻辑保持一致。回调只在这一次调用里使用元素地址。假如长期保存某条记录的地址，前面的记录被删除时，该地址可能已经指向另一条记录；跨修改操作应保存编号并重新查找。

<a name="section-4"></a>

## 第四步：把字节与内存布局区分开

在常见的八位字节平台上，示例的两条记录写入后依次为十六进制 `07 41 09 50`。程序逐字段写文件，避免结构体大小、填充和整数端序影响交换格式。`fgetc` 返回 `int`，因为要同时表示所有有效字节和特殊的 `EOF`；先用 `int` 检查，再转成无符号字段。

加载先向局部的 `parsed` 添加记录，只有整份输入合法，才用 `*out = parsed` 替换输出表。这样第四个字节丢失时，调用方原来的表仍可用。写入后 `fflush` 检查缓冲写出的错误，`fseek` 回到开头，同一临时文件才能从头读取；`tmpfile` 在关闭时自动清理，示例不会覆盖现有数据。若扩展成持久保存的工具，可用二进制模式打开指定文件，并另外设计临时文件替换和异常退出后的恢复策略。

<a name="section-5"></a>

## 第五步：逐个检查边界条件

| 验收练习 | 输入与预期 |
| --- | --- |
| 重复编号 | 已有 7 号时再次调用 `add(&current, 7, 90)`，应返回假，亮度和条数保持原样 |
| 容量和非法值 | 存满四条后增加第五条应失败；亮度 100 可接受，101 应拒绝；编号 0 应拒绝 |
| 找不到设备 | 对空表查询任意编号应得到 0，等于 `count`；删除不存在的编号应返回假 |
| 删除位置 | 试着删除第一条、中间一条、最后一条；遍历后仍有序，且只减少一个元素 |
| 文件截断 | 向空临时文件只写一个编号字节，定位到开头，再对已有记录的表调用 `load`；应返回假并保留旧表 |
| 更换查询 | 增加一个按编号匹配的谓词传给 `print_matches`，7 号应只匹配一次，找不到的编号不打印记录 |

完成基础版本后，可把 `CAPACITY` 提高到 1000，估计一次查找最多比较多少次，再与排序后用二分查找的读写成本比较。[数据结构与算法](data-structures.md)

<a name="lab"></a>

## 动手实验 · 检查设备记录能否保存、重读和更新

跟踪编号 7 从亮度 40 更新到 65，再看删除后数组下标 0 的内容。把新增编号 9 的调用改成再次添加编号 7，观察程序在文件写入前怎样报告失败。恢复输入后再调整筛选阈值，区分数据的修改与只读遍历。

[打开源文件](../../examples/c/records.c)。从仓库根目录执行以下命令，Windows PowerShell 的运行命令为 `.\records.exe`。

```sh
gcc -std=c11 -Wall -Wextra examples/c/records.c -o records
./records
```

---

[上一章 · 数据结构与算法](data-structures.md) · [章节索引](../README.md) · [下一章 · 电路与元件](../02-foundations/electronics.md)
