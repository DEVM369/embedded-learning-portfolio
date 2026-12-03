# Ubuntu 工作站、Shell 与版本控制

[学习地图](../learning-map.md) · [嵌入式 Linux](embedded-linux.md) · [工程实践](../06-practice/engineering-workflow.md)

做网关的第一项练习，可以是从开发板取回一份日志，在工作站统计告警，并让另一位同学用同一条命令得到同一结果。以下命令在 Ubuntu 的终端中执行，示例数据可直接在本地生成。

<details>
<summary>本章目录</summary>

- [建好工作站并确认网络](#section-1)
- [找到输入、输出和错误](#section-2)
- [动手实验：统计一份网关日志](#section-3)
- [用 Git 交付练习](#section-4)
- [在 SVN 项目中做同一件事](#section-5)

</details>

<a name="section-1"></a>

## 建好工作站并确认网络

使用 Ubuntu 虚拟机时先装好系统，创建普通用户，开机后执行 `uname -m`、`ip -br address` 和 `ip route`。三者分别回答当前 CPU 架构、哪些网卡有地址，以及默认流量从哪个网关出去。虚拟机用 NAT 时通常可以主动访问外网，宿主机从外部连入可能需要端口转发；桥接时虚拟机作为局域网里独立的一台机器分配地址。能访问外网与开发板能连回虚拟机是两项不同的验证。

软件包先用 `apt search` 查名称，再用 `apt show` 看用途和依赖。需要安装开发工具的工作站可以执行以下命令：

```sh
sudo apt update
sudo apt install git subversion openssh-client
git --version
svn --version --quiet
```

要让另一台电脑登录 Ubuntu，接收连接的一端还需要 SSH 服务。在该机安装 `openssh-server` 后用 `systemctl status ssh` 和 `ss -ltn` 检查服务与监听端口。第一次连接时，将客户端显示的主机公钥指纹与目标控制台上通过 `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub` 查到的对应 ED25519 指纹核对。下例把 `board-user`、`board-address` 换成自己的系统用户名和可达地址。

```sh
ssh board-user@board-address
```

在远端运行 `pwd`、`ls -lh` 看日志文件的位置，`exit` 返回本机。若远端家目录已有 `logs/gateway.log`，可在工作站用 SFTP 下载。在提示符中运行 `pwd` 看远端路径，`lpwd` 看本地接收路径。

```text
sftp board-user@board-address
sftp> pwd
sftp> lpwd
sftp> get logs/gateway.log
sftp> bye
```

连接超时时先看目标地址、网段、端口转发和监听状态；连接成功却提示权限不足时再看账号、认证方式和目标文件权限。使用 SSH 密钥时在本机生成密钥对，将公钥登记到预定服务，私钥留在本机。

<a name="section-2"></a>

## 找到输入、输出和错误

Linux 的 `/etc` 存系统配置，`/var/log` 常用于服务日志，`/dev` 提供设备节点，`/proc` 暴露内核和进程的运行信息。用户自己的实验可以放在家目录。用 `pwd` 确认当前位置，`ls -ld .` 查看目录权限，`head -n 5 文件名` 看内容开头，`wc -l 文件名` 数换行符。串口设备文件等特殊节点的内容和普通文本文件有不同语义。

Shell 把命令的标准输入、标准输出、标准错误分别看作文件描述符 0、1、2。`>` 创建或截断输出文件，`>>` 追加，`2>` 单独重定向错误；`A | B` 把 A 的标准输出交给 B。路径变量通常写作 `"$path"`，可保留文件名中的空格。验证上一条命令是否成功可在紧接着的一行执行 `echo "$?"`，0 代表该命令报告成功。

<a name="section-3"></a>

## 动手实验：统计一份网关日志

示例约定每行恰好三个非空字段，以竖线分隔：秒数、级别、消息。秒数为非负十进制整数，级别取 INFO 或 WARN，消息本身不含竖线。先用 `mktemp -d` 建一个新的实验目录，再进入其中生成输入。

```sh
lab_dir=$(mktemp -d)
cd "$lab_dir" || exit 1
printf '%s\n' '0|INFO|boot' '1|WARN|queue full' '2|INFO|sent' '3|WARN|retry' > sample.log
cut -d '|' -f 2 sample.log
```

`cut` 会逐行输出 INFO、WARN、INFO、WARN。它只做字段投影。要判断格式、统计异常并给上层脚本一个退出码，可以用编辑器新建 `count-events.sh`，内容如下。

```sh
#!/bin/sh

if [ "$#" -ne 1 ] || [ ! -f "$1" ] || [ ! -r "$1" ]; then
    printf 'usage: sh count-events.sh LOG_FILE\n' >&2
    exit 2
fi

info=0
warn=0
invalid=0

count_line() {
    case "$1" in
        *'|'*'|'*) ;;
        *) return 1 ;;
    esac
    seconds=${1%%|*}
    rest=${1#*|}
    level=${rest%%|*}
    message=${rest#*|}
    case "$seconds" in
        ''|*[!0-9]*) return 1 ;;
    esac
    case "$message" in
        ''|*'|'*) return 1 ;;
    esac
    case "$level" in
        INFO) info=$((info + 1)) ;;
        WARN) warn=$((warn + 1)) ;;
        *) return 1 ;;
    esac
    return 0
}

while IFS= read -r line || [ -n "$line" ]; do
    if ! count_line "$line"; then
        invalid=$((invalid + 1))
    fi
done < "$1"

printf 'INFO=%d WARN=%d INVALID=%d\n' "$info" "$warn" "$invalid"
[ "$invalid" -eq 0 ]
```

`read -r` 逐行读取并保留反斜杠，`IFS=` 保留首尾空格。重定向放在循环的末尾，让循环中的计数留在当前 Shell。`${1%%|*}` 从右去掉与“竖线加任意后缀”匹配的最长部分，得到第一个字段；`${1#*|}` 从左去掉到第一个竖线为止的最短前缀。`$((...))` 做整数运算。`count_line` 用函数返回状态表明一行能否分类，最后一条测试决定脚本的退出状态。

| 操作 | 预期输出与状态 |
| --- | --- |
| `sh count-events.sh sample.log` | `INFO=2 WARN=2 INVALID=0`，状态 0 |
| 追加一行 `printf '%s\n' '4\|DEBUG\|trace' >> sample.log` 后再运行 | `INFO=2 WARN=2 INVALID=1`，状态 1 |
| `sh count-events.sh missing.log`（文件不存在） | 用法提示写入标准错误，状态 2 |
| 创建空文件并将其作为输入 | `INFO=0 WARN=0 INVALID=0`，状态 0 |

再试一次结尾没有换行的文件：执行 `printf '%s' '7|WARN|timeout' > last.log` 后运行脚本，WARN 应为 1。删去 `|| [ -n "$line" ]` 再观察差别，便可验证这段判断解决的问题。

<a name="section-4"></a>

## 用 Git 交付练习

在刚创建的实验目录运行 `git init -b main`。用 `git status --short` 区分未跟踪文件和已暂存改动。按你希望展示的身份在本仓库配置 `user.name` 和 `user.email`，再提交脚本；实验日志仍可另行保留。

```sh
git add count-events.sh
git diff --cached
git commit -m "统计网关日志级别"
git switch -c support-error-level
```

在这个分支给脚本增加 ERROR 分类，先准备一条 ERROR 输入核对结果。用 `git diff` 读改动，`git add count-events.sh` 并提交。通过 `git log --oneline --graph --all` 可看两条分支的指向。本地练习可切回 main 再 `git merge --ff-only support-error-level` 快进到已完成的版本；有独立提交的协作分支需要按团队约定合并，并重新验证。

远端协作时先用 `git remote -v` 核对目标，再用 `git fetch origin` 更新远端分支引用。向自己有写权限的仓库推送功能分支，用 `git push -u origin support-error-level` 建立跟踪关系。发生冲突时分别看双方提交的目的，修好同一文件后用包含 INFO、WARN、ERROR 的输入检查，再完成合并。在共享分支撤销一笔错误提交可用 `git revert 提交号` 创建逆向提交，其他协作者仍能看到完整历史。

<a name="section-5"></a>

## 在 SVN 项目中做同一件事

SVN 服务端保存中央仓库与全局修订号，客户端检出工作副本。团队给出项目 URL 后，用 `svn checkout 仓库URL 工作副本目录` 首次检出，进入工作副本用 `svn info` 确认地址与修订。新增脚本先 `svn add count-events.sh`；改已有文件则用 `svn status` 看状态、`svn diff` 看修改。提交前 `svn update` 并解决冲突，验证脚本后执行 `svn commit -m "统计网关日志级别"`，用 `svn log -l 3` 检查新修订。SVN 的提交将修改交给中央仓库，Git 的本地提交要在推送后才出现在目标远端。

**自测**：日志字段正确却被算作非法，先用 `od -c sample.log` 查看是否多了分隔符、空级别或其他不可见字符。Git 中的同学还看不到刚修的脚本，先确认修复属于哪个本地提交、对应分支是否推到期望的远端。SVN 同学读到旧版，则看其工作副本 URL、修订和更新结果。

<a name="lab"></a>

## 动手实验 · 用退出状态区分告警与格式错误

输入文件含两条 INFO 和两条 WARN。脚本读到末行后输出 `INFO=2 WARN=2 INVALID=0`。复制数据到新文件，追加 `4|DEBUG|trace` 再运行，INVALID 应增加到 1，退出状态变为 1。用 `git diff` 对照你改动的输入，记录哪一行导致结果变化。

[打开源文件](../../examples/linux/count-log.sh)。从仓库根目录执行以下命令。

```sh
sh examples/linux/count-log.sh examples/linux/sample.txt
```

---

[上一章 · FreeRTOS 内核机制](../04-realtime/rtos-internals.md) · [章节索引](../README.md) · [下一章 · 嵌入式 Linux](embedded-linux.md)
