# 数据结构与算法入门

数据结构回答“数据怎样放”，算法回答“问题怎样解”。在嵌入式程序中，执行时间、RAM、栈和最坏情况都受限制，所以要同时考虑速度、内存和错误处理。

本篇由简单到复杂介绍常见结构。每种结构都应结合数据规模和操作频率选择，没有一种结构适合所有场景。

<a id="data-structures-start"></a>
## 目录

- [1. 数据结构与算法的基本概念](#ds-intro)
- [2. 时间、空间复杂度与操作成本](#ds-complexity)
- [3. 数组和动态数组](#ds-array)
- [4. 链表](#ds-list)
- [5. 栈](#ds-stack)
- [6. 队列与环形缓冲区](#ds-queue)
- [7. 哈希表](#ds-hash)
- [8. 树、二叉搜索树与堆](#ds-tree)
- [9. 图与遍历](#ds-graph)
- [10. 查找算法](#ds-search)
- [11. 排序算法](#ds-sort)
- [12. 嵌入式场景的选择方法](#ds-embedded)
- [13. 练习路线](#ds-exercises)

先阅读 [C 语言中的数组、指针、结构体与动态内存](c-language.md#c-toc)。

<a id="ds-intro"></a>
## 1. 数据结构与算法的基本概念

**数据元素**是要处理的信息，例如传感器读数、报文或设备状态。**数据结构**组织这些元素以及元素之间的关系。**算法**是完成一项操作的有限步骤，例如在一组数据中找到指定编号。

分析一个方案时至少要回答：

1. 输入规模是多少，是否有硬上限？
2. 常见操作是查询、追加、删除还是排序？
3. 是否要求固定时延？
4. RAM、栈和 Flash 有多少？
5. 数据是否会被中断、任务或多个线程同时访问？
6. 溢出、内存不足或输入错误时如何报告？

<a id="ds-complexity"></a>
## 2. 时间、空间复杂度与操作成本

复杂度描述输入规模 `n` 增加时，运行操作次数或额外内存如何增长。大 O 表示增长上界的主要趋势，省略常数和较低阶项。它不能直接告诉我们实际耗时，因此嵌入式系统还要结合测量和硬件时钟。

| 复杂度 | 增长直觉 | 常见操作 |
| --- | --- | --- |
| `O(1)` | 操作次数不随 `n` 增长 | 数组按下标读取、栈顶访问 |
| `O(log n)` | 每次缩小问题规模 | 二分查找、平衡树查找 |
| `O(n)` | 每个元素检查常数次 | 顺序查找、遍历链表 |
| `O(n log n)` | 分治并处理所有数据 | 归并排序、堆排序 |
| `O(n²)` | 每个元素与很多其他元素比较 | 简单排序、两层全扫描 |

空间复杂度关注额外存储。数组本体不一定算作额外空间，而临时缓冲区、递归栈和节点指针需要计入。

### 最好、平均和最坏情况

顺序查找在第一个位置命中时最好为 `O(1)`，最后才命中或完全未命中时最坏为 `O(n)`。实时系统通常关注最坏执行时间，因为任务错过截止时间的代价由最坏路径决定。

### 操作成本比较

| 结构 | 按位置访问 | 查找 | 头部插入 | 删除已定位元素 | 额外存储 |
| --- | --- | --- | --- | --- | --- |
| 定长数组 | `O(1)` | `O(n)`，有序时可二分 | `O(n)` | `O(n)`，需移动元素 | 容量固定，无节点指针 |
| 动态数组 | `O(1)` | `O(n)` | `O(n)` | `O(n)` | 可能扩容并复制 |
| 单链表 | `O(n)` | `O(n)` | `O(1)` | 已知前驱时 `O(1)` | 每个节点有指针 |
| 平衡搜索树 | `O(log n)` | `O(log n)` | `O(log n)` | `O(log n)` | 节点指针和管理成本 |
| 哈希表 | 不适用 | 平均 `O(1)` | 平均 `O(1)` | 平均 `O(1)` | 桶和冲突处理空间 |

表中的平均复杂度依赖实现、负载和输入分布。资源受限产品还应测量实际 RAM、CPU 使用和最坏操作延迟。

本章的独立 C 程序可以直接编译。以下命令从仓库根目录运行，后面各小节更换源码名和输出名即可，Windows PowerShell 的运行命令写作 `.\\vector.exe`。

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -g examples/c/vector.c -o vector
./vector
```

<a id="ds-array"></a>
## 3. 数组和动态数组

数组把相同类型的数据连续存放。地址可由基地址和下标计算，因此按下标访问为 `O(1)`，并且连续遍历有较好的缓存局部性。

```c
#include <stddef.h>

int readings[] = {12, 18, 15, 20};
size_t length = sizeof readings / sizeof readings[0];

for (size_t i = 0; i < length; ++i) {
    /* 下标始终满足 i < length */
}
```

中间插入或删除需要移动后续元素，成本为 `O(n)`。若容量和最大输入量已知，定长数组便于预先计算 RAM；要明确区分“容量”和“当前有效长度”。

### 动态数组

动态数组用一段连续内存保存元素。长度达到容量时申请更大空间并复制已有内容。追加操作的平均成本可接近 `O(1)`，但发生扩容的单次追加为 `O(n)`，且扩容会暂时需要新旧两块内存。

示意实现中应检查容量乘法溢出，并用临时指针接收 `realloc` 结果，避免失败时丢失原地址：

```c
#include <stdint.h>
#include <stdlib.h>

int grow_array(int **items, size_t new_capacity)
{
    if (items == NULL || new_capacity > SIZE_MAX / sizeof **items) {
        return 0;
    }

    int *new_items = realloc(*items, new_capacity * sizeof **items);
    if (new_items == NULL) {
        return 0; /* 原缓冲区仍然有效 */
    }

    *items = new_items;
    return 1;
}
```

实际容器还要维护当前长度、容量、扩容策略和析构函数。MCU 上若要求分配时间可预测，固定容量数组或对象池常比运行时扩容更容易分析。

**运行扩容和删除。** 观察 `append` 的 `realloc` 返回值和 `erase` 的 `memmove`。输入 10、20、30、40、50 时，先在纸上写下五次容量。运行后应该是 2、2、4、4、8；删除下标 1 后得到 `10 30 40 50`。在最后一次扩容前后观察新缓冲区的地址。分配器可以原地扩展，也可能移动内存，所以调用方必须使用新返回的指针。[动态数组完整程序](../../examples/c/vector.c)

<a id="ds-list"></a>
## 4. 链表

链表的每个节点保存数据和链接指针。节点不要求连续存储，因此插入时通常不搬移一整段数组，但访问第 `i` 个节点仍要从头遍历。

### 单链表

```c
typedef struct Node {
    int value;
    struct Node *next;
} Node;

Node *push_front(Node *head, Node *node)
{
    if (node == NULL) {
        return head;
    }
    node->next = head;
    return node;
}
```

这里让调用者提供节点，便于接入静态节点池，也避免函数内部隐藏内存分配策略。若节点由 `malloc` 创建，必须有明确的释放责任。

删除节点时需要维护前驱和后继。删除头结点要更新链表头；删除尾结点要让前驱的 `next` 设为 `NULL`。遍历时若要释放当前节点，先保存其 `next`，否则释放后无法安全访问链接。

### 双向和循环链表

双向链表的节点还保存 `prev`，适合需要从某节点向两个方向遍历的场景，但每次插入和删除要维护更多指针，出错面更大。循环链表把尾节点连接回头节点，适合循环调度或轮转结构，但遍历终止条件不能简单依赖空指针。

### 链表与静态节点池

动态分配链表节点可能产生碎片。已知最大节点数时，可预分配节点池并维护空闲链表。这样分配和回收时间更稳定，但要处理池耗尽，并防止同一节点重复放回空闲链表。

**运行有序链表。** 执行 `gcc -std=c11 -Wall -Wextra -g examples/c/linked_list.c -o linked_list`，再运行程序。输入顺序是 7、2、9、5，插入后应看到 `2 -> 5 -> 7 -> 9 -> end`。删除表头 2，再删除中间的 7，结果是 `5 -> 9 -> end`。在 `remove_id` 的 `*link = victim->next` 处设断点：删除 2 时，`link` 指向调用者的表头变量；删除 7 时，它指向 5 号节点的 `next`。再尝试删除 42，检查遍历结束时的空指针及链表内容。[链表插入、删除和释放](../../examples/c/linked_list.c)

<a id="ds-stack"></a>
## 5. 栈

栈遵循后进先出（LIFO），像一叠盘子。压入 `push`、弹出 `pop` 和查看栈顶 `peek` 通常为 `O(1)`。函数调用、表达式括号检查和撤销历史都能用栈建模。

```c
#include <stddef.h>

#define STACK_CAPACITY 8

typedef struct {
    int items[STACK_CAPACITY];
    size_t size;
} Stack;

int stack_push(Stack *stack, int value)
{
    if (stack == NULL || stack->size >= STACK_CAPACITY) {
        return 0;
    }
    stack->items[stack->size++] = value;
    return 1;
}

int stack_pop(Stack *stack, int *value)
{
    if (stack == NULL || value == NULL || stack->size == 0) {
        return 0;
    }
    *value = stack->items[--stack->size];
    return 1;
}
```

这里 `size` 同时表示下一个可写位置和元素数量。容量不足与空栈都通过失败返回值报告。调用者要检查返回值，不能假设操作一定成功。

**运行括号匹配。** 编译 `gcc -std=c11 -Wall -Wextra examples/c/bracket_stack.c -o bracket_stack`，分别运行 `./bracket_stack "([])"`、`./bracket_stack "([)]"` 和 `./bracket_stack "([a]"`（PowerShell 用 `.\\bracket_stack.exe`）。预期分别是 `balanced`、`mismatch at 2` 和 `missing )`。逐字符画出“还欠哪些右括号”，每次只检查栈顶。这个栈容量为 8，输入九个左括号会在下标 8 返回 `full at 8`，原有八个元素不会被覆盖。[固定容量括号栈](../../examples/c/bracket_stack.c)

<a id="ds-queue"></a>
## 6. 队列与环形缓冲区

队列遵循先进先出（FIFO）。写入 `enqueue` 将元素放到尾部，读取 `dequeue` 从头部取出。它适合任务消息、输入事件和采样数据。

环形队列把数组首尾相接。`head` 指向下一次读取位置，`tail` 指向下一次写入位置。下面使用 `size` 区分空和满，因此数组的全部容量都可使用：

```c
#include <stddef.h>

#define QUEUE_CAPACITY 8

typedef struct {
    int items[QUEUE_CAPACITY];
    size_t head;
    size_t tail;
    size_t size;
} IntQueue;

int queue_push(IntQueue *queue, int value)
{
    if (queue == NULL || queue->size == QUEUE_CAPACITY) {
        return 0;
    }

    queue->items[queue->tail] = value;
    queue->tail = (queue->tail + 1) % QUEUE_CAPACITY;
    ++queue->size;
    return 1;
}

int queue_pop(IntQueue *queue, int *value)
{
    if (queue == NULL || value == NULL || queue->size == 0) {
        return 0;
    }

    *value = queue->items[queue->head];
    queue->head = (queue->head + 1) % QUEUE_CAPACITY;
    --queue->size;
    return 1;
}
```

另一种实现不保存 `size`，而是保留一个空槽区分空和满，此时有效容量会比数组长度少一个。两种方法都可用，关键是把规则说清楚。

单线程队列不自动具有线程安全性。若中断和任务共享队列，需保证更新下标和元素的过程正确同步。单生产者单消费者环形缓冲区可以采用特定原子策略，但要依据处理器原子能力和编译器内存模型设计，不能仅凭 `volatile` 判断安全。

**运行环形队列。** 在容量为 4 的数组中写满四次，先读一项再写一项。用不同颜色标出下一个读位置与写位置，判断为什么写指针可以重新回到下标 0。[环形队列与可核对输出](#lab)

<a id="ds-hash"></a>
## 7. 哈希表

哈希表用哈希函数把键映射到桶下标。理想情况下，查询、插入和删除平均为 `O(1)`。哈希表通常不按键顺序存储数据。

不同键映射到同一桶称为冲突。常见处理方式如下：

- **链地址法**：每个桶保存一个链表或节点集合。实现直观，但每个节点有指针开销。
- **开放寻址法**：冲突时按探测规则寻找其他空桶。数组连续、空间局部性较好，但删除和表满处理更复杂。

下面的函数演示如何把整数键映射到桶下标。它展示哈希表需要把结果限制在桶数范围内，实际哈希函数还要结合键分布与冲突策略设计。

```c
#include <stddef.h>

size_t hash_integer(int key, size_t bucket_count)
{
    if (bucket_count == 0) {
        return 0;
    }
    return (unsigned int)key % bucket_count;
}
```

这个示例不负责解决冲突。若两个键得到同一下标，查询时仍需沿链表比较键，或按开放寻址规则继续探测。不要把哈希值本身当成键，也不要省略完整键比较。
负载因子可写作 `元素数量 / 桶数量`。负载因子上升时冲突通常增多。开放寻址表需要保留一定空位，链地址法则需要关注平均链长度。

哈希表性能取决于键分布、哈希函数和冲突策略。攻击者可控的输入可能导致恶意冲突。MCU 上通常知道最大键数，可使用固定桶数，避免运行期扩容导致不可预测的内存占用。

选择哈希表前先问：键是否唯一？是否需要有序遍历？表的最大规模是多少？冲突时能否接受退化到线性查找？

**运行碰撞实验。** 编译 `gcc -std=c11 -Wall -Wextra examples/c/hash_probe.c -o hash_probe`，运行 `./hash_probe`。键 4、9、14 对 5 取余都是 4，线性探测从 4 回绕到 0 再到 1；三次探测次数应为 1、2、3。第二次记录 9 时，找到已有键后只增加计数，因此输出 `id=9 slot=0 probes=2 count=2`。填满五格再插入 99，程序检查五次后报告 `id=99 full`。思考：若允许删除，直接把第 4 桶标为空会让查找 9 的过程在哪里提前停止？可以采用“已删除”的独立状态，让搜索继续探测。[哈希冲突和重复记录](../../examples/c/hash_probe.c)

<a id="ds-tree"></a>
## 8. 树、二叉搜索树与堆

树由节点和边组成，用于表示层级关系。根节点没有父节点，叶节点没有子节点。树高与查找、遍历的成本有关。

### 二叉搜索树

二叉搜索树（BST）对每个节点通常满足：左子树键值小于节点，右子树键值大于节点。查找从根开始，根据目标与当前键值的关系决定向左或向右。树平衡时查找接近 `O(log n)`，若按有序顺序插入并退化成链，最坏为 `O(n)`。

BST 查找可以沿着比较结果向下走，不需要遍历无关分支：

```c
#include <stddef.h>
typedef struct BstNode {
    int key;
    struct BstNode *left;
    struct BstNode *right;
} BstNode;

const BstNode *bst_find(const BstNode *root, int key)
{
    const BstNode *current = root;
    while (current != NULL) {
        if (key == current->key) {
            return current;
        }
        current = key < current->key ? current->left : current->right;
    }
    return NULL;
}
```

该函数假设整棵树满足二叉搜索树的排序规则。树退化时，循环仍可能检查接近所有节点。
常见遍历方法：

- **前序**：根、左、右，适合复制树或输出层级结构。
- **中序**：左、根、右，对 BST 会按键值排序输出。
- **后序**：左、右、根，适合释放树节点。
- **层序**：一层一层访问，通常需要队列。

删除 BST 节点要分别处理叶节点、只有一个孩子和有两个孩子三类情况。两个孩子时常用右子树最小节点或左子树最大节点替换。

### 平衡树

AVL 树和红黑树通过旋转保持树高受控。AVL 对平衡要求更严格，查找高度较小。红黑树允许一定程度的不平衡，插入和删除需要维护颜色性质。两者的典型查找、插入和删除复杂度为 `O(log n)`，实现和验证都比普通 BST 复杂。

### 堆与优先队列

二叉堆是满足堆序性质的完全二叉树，通常用数组保存。最大堆的父节点不小于子节点，最小堆则相反。数组中若下标从 0 开始，节点 `i` 的父节点为 `(i - 1) / 2`，左右孩子为 `2i + 1` 和 `2i + 2`。

堆顶读取为 `O(1)`，插入和删除堆顶为 `O(log n)`。堆适合优先级队列、定时事件和堆排序。堆不支持像有序数组那样直接按键高效查找任意元素。

**沿树走一次。** 编译并运行 `examples/c/tree_walk.c`。插入 8、3、10、1、6、14、4 时，先自己画树，再与中序输出 `1 3 4 6 8 10 14` 对照。查 4 的输出路径是 `8 3 6 4 found`；查 7 会在 `8 3 6` 后遇到空右子树。改成递增的输入，再数一次从最小键查到最大键访问了几个节点。示例用固定节点数组，整段遍历都在数组的生命周期内。[二叉树插入、中序遍历和查找](../../examples/c/tree_walk.c)

<a id="ds-graph"></a>
## 9. 图与遍历

图由顶点和边组成，可表示设备连接、路径、依赖或网络拓扑。边可以有方向，也可以有权重。

- **邻接矩阵**用 `V × V` 矩阵表示连接。查边为 `O(1)`，空间为 `O(V²)`，适合顶点少且连接密集的图。
- **邻接表**为每个顶点保存相邻顶点集合。空间约为 `O(V + E)`，适合连接稀疏的图。

### 深度优先搜索

DFS 先沿一条路深入，再回退尝试其他分支。可用递归或显式栈实现。递归版本简洁，但深图可能耗尽调用栈，MCU 上应考虑栈上限。

### 广度优先搜索

BFS 使用队列按层访问顶点。在无权图中，从起点出发，BFS 可找到边数最少的路径。必须记录顶点是否已访问，避免重复入队和循环。

下面是使用邻接矩阵和固定队列进行广度优先搜索的简化示例。它按访问顺序把顶点编号写入输出数组：

```c
#include <stddef.h>

#define GRAPH_MAX_VERTICES 8

typedef struct {
    size_t vertex_count;
    unsigned char edge[GRAPH_MAX_VERTICES][GRAPH_MAX_VERTICES];
} Graph;

int graph_bfs(const Graph *graph, size_t start,
              size_t order[GRAPH_MAX_VERTICES], size_t *order_count)
{
    if (graph == NULL || order == NULL || order_count == NULL ||
        graph->vertex_count > GRAPH_MAX_VERTICES || start >= graph->vertex_count) {
        return 0;
    }

    unsigned char visited[GRAPH_MAX_VERTICES] = {0};
    size_t queue[GRAPH_MAX_VERTICES];
    size_t head = 0;
    size_t tail = 0;
    *order_count = 0;

    visited[start] = 1;
    queue[tail++] = start;
    while (head < tail) {
        size_t vertex = queue[head++];
        order[(*order_count)++] = vertex;

        for (size_t next = 0; next < graph->vertex_count; ++next) {
            if (graph->edge[vertex][next] != 0 && visited[next] == 0) {
                visited[next] = 1;
                queue[tail++] = next;
            }
        }
    }
    return 1;
}
```

本例只遍历从 `start` 可到达的连通部分。`visited` 在入队时立即置位，因此每个顶点最多入队一次，队列不会超过顶点数。邻接矩阵的空间复杂度是 `O(V²)`，遍历时间为 `O(V²)`。邻接表实现可以减少稀疏图的扫描量。
图算法前要明确顶点编号范围、重复边、自环、断开子图和最大顶点数。实时或安全相关系统还要为图遍历设置规模上限。

**运行有环的网络。** 编译并运行 `examples/c/graph_walk.c`。A 连 B 和 C，B、C 都连 D，D 再连 E，F 独立。按字母顺序选邻居，深度优先应输出 `A B D C E`。从 A 做广度优先，跳数为 `A=0 B=1 C=1 D=2 E=3 F=-1`。将矩阵中 D→E 和 E→D 两格同时清零，预测 E 是否仍可达；恢复后把队列入队处设断点，观察 D 如何避免被 B、C 重复入队。[DFS 与 BFS](../../examples/c/graph_walk.c)

<a id="ds-search"></a>
## 10. 查找算法

### 顺序查找

从头到尾逐项比较，适用于小数组、未排序数据和链表，最坏 `n` 次比较，复杂度 `O(n)`。

### 二分查找

二分查找要求输入已经按相同比较规则排序。每次查看中间元素并丢弃不可能包含目标的一半。使用左闭右开区间 `[left, right)` 可以减少边界分支：

```c
#include <stddef.h>

int binary_search(const int *values, size_t length, int target,
                  size_t *found_index)
{
    if ((values == NULL && length > 0) || found_index == NULL) {
        return 0;
    }

    size_t left = 0;
    size_t right = length;
    while (left < right) {
        size_t middle = left + (right - left) / 2;
        if (values[middle] == target) {
            *found_index = middle;
            return 1;
        }
        if (values[middle] < target) {
            left = middle + 1;
        } else {
            right = middle;
        }
    }
    return 0;
}
```

时间复杂度为 `O(log n)`。中点使用 `left + (right - left) / 2` 可避免 `left + right` 溢出。若目标可能重复，普通二分只保证找到一个匹配项。要找第一个或最后一个匹配项，需改变边界更新规则。

<a id="ds-sort"></a>
## 11. 排序算法

排序把数据按给定比较规则排列。**稳定性**表示相等键元素排序后仍保持原始相对顺序。**原地**表示主要在输入数组中交换，只使用少量额外空间。

| 算法 | 最好 | 平均 | 最坏 | 额外空间 | 特点 |
| --- | --- | --- | --- | --- | --- |
| 冒泡 | `O(n)`，需提前退出优化 | `O(n²)` | `O(n²)` | `O(1)` | 稳定但一般只用于教学 |
| 选择 | `O(n²)` | `O(n²)` | `O(n²)` | `O(1)` | 交换较少，通常不稳定 |
| 插入 | `O(n)` | `O(n²)` | `O(n²)` | `O(1)` | 小数组或近乎有序数据合适，稳定 |
| 归并 | `O(n log n)` | `O(n log n)` | `O(n log n)` | `O(n)` | 稳定，需辅助空间 |
| 快速 | `O(n log n)` | `O(n log n)` | `O(n²)` | 递归栈 | 平均较快，需选择枢轴并控制递归 |
| 堆排序 | `O(n log n)` | `O(n log n)` | `O(n log n)` | `O(1)` | 原地，通常不稳定 |

插入排序示意：

```c
#include <stddef.h>
void insertion_sort(int *values, size_t length)
{
    for (size_t i = 1; i < length; ++i) {
        int value = values[i];
        size_t position = i;

        while (position > 0 && values[position - 1] > value) {
            values[position] = values[position - 1];
            --position;
        }
        values[position] = value;
    }
}
```

对 `length == 0` 或 `values == NULL` 的接口行为应由函数契约定义，生产代码需要做参数验证。标准库 `qsort` 可以排序通用数组，但比较函数应返回正、零或负值；不要通过 `return left - right` 比较整数，因为减法可能溢出。

**验证排序后的查找。** 用 `7, 2, 5, 2, 9` 推演插入排序的四次后移，再追踪第一个大于等于 8 的下标。把程序中的目标换成 10，注意返回的末尾下标可以作为插入位置，不能用来解引用元素。[排序与二分查找源文件](../../examples/c/search_sort.c)

<a id="ds-embedded"></a>
## 12. 嵌入式场景的选择方法

- 最大数据量已知且要快速下标访问：定长数组。
- 需要按到达顺序缓冲串口或传感器字节：环形缓冲区。
- 需要任务之间传递完整消息：RTOS 队列或固定大小消息池。
- 需要快速按 ID 查询且可接受散列表空间：固定容量哈希表。
- 需要按优先级取下一事件：堆或优先队列。
- 对每次操作时延要求严格：评估最坏情况，避免可能扩容或退化的实现。

使用任何容器都要说明容量、满时策略、空时策略、并发访问方式和错误报告。不要把动态内存申请失败当成不可能事件。

<a id="ds-exercises"></a>
## 13. 练习路线

1. 统计数组最大值和比较次数，并解释复杂度。
2. 用数组和链表分别实现队列，比较内存和访问方式。
3. 用栈检查括号序列是否配对。
4. 写固定容量环形队列，测试空、满和多次回绕。
5. 为整数键实现简单哈希函数，统计冲突并比较不同桶数。
6. 建立 BST，分别实现插入、查找和中序遍历。
7. 用队列实现无权图 BFS，并保存每个节点的前驱以还原路径。
8. 实现插入排序和归并排序，统计比较次数与额外内存。
9. 对所有算法测试空数据、单个元素、重复元素、逆序和最大容量。
10. 为一个 MCU 消息缓冲场景选择结构，写出容量估算和满队列策略。

接下来可把环形缓冲区、队列和状态结构体应用到 [STM32 外设](../03-mcu/stm32.md)与[FreeRTOS 任务通信](../04-realtime/freertos.md)。

<a name="lab"></a>

## 动手实验 · 把环形队列画成四格再运行

四格依次写入 1 到 4，此时第五次写入失败。先读出 1，再写入 5；最后依次读出 2、3、4、5，检查 `read_index` 何时回到 0。队列满与空都可能出现下标相同，因此这里单独保存 `count`。再运行 [查找与排序](../../examples/c/search_sort.c)，观察插入排序的四次后移、重复元素和二分查找的半开区间。

[打开源文件](../../examples/c/ring.c)。从仓库根目录执行以下命令，Windows PowerShell 的运行命令为 `.\ring.exe`。

```sh
gcc -std=c11 -Wall -Wextra examples/c/ring.c -o ring
./ring
```

---

[上一章 · C 语言基础与进阶](c-language.md) · [章节索引](../README.md) · [下一章 · C 综合练习：设备记录表](c-records.md)
