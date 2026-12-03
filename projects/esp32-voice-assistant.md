# ESP32 语音助手

对着麦克风说一句话，停顿后从扬声器听到回复。ESP32-S3 负责录音、发送和播放，电脑负责处理这一轮音频。先让电脑返回原声，接着让指定口令播出录好的回答；接入普通话识别、语言模型与语音合成后，同一套板端代码可以完成单轮自由问答。

[源码、接线与模型安装](esp32-voice-assistant/README.md) · [四个代表项目](README.md) · [学习地图](../docs/learning-map.md)

## 先在电脑跑通一次

从仓库根目录进入 `projects/esp32-voice-assistant`，准备 Python 3.10 或更新版本。在两个终端分别运行下面两条命令。第一条命令保持服务运行；第二条命令生成测试音，代替开发板发送一次真实的网络请求。

```sh
python voice.py serve
```

```sh
python voice.py probe --output first-reply.wav
```

探针默认生成 0.25 秒、550 Hz 的单声道测试音。16 kHz 代表每秒 16,000 个样本，16 位意味着每个样本占 2 字节，所以请求正文应有 `0.25 × 16,000 × 2 = 8,000` 字节。预期终端显示 `sent=8000 received=8000 identical=True`。打开生成的 WAV 应能听到短音。HTTP 正文只含样本；探针保存文件时才加 WAV 文件头。[服务与探针](esp32-voice-assistant/voice.py)

## 一句话在系统中怎样移动

```mermaid
flowchart LR
    Mic["麦克风与 ES8311"] --> ADC["I²S 输入"]
    ADC --> Detect["每 20 ms 判断音量"]
    Detect --> Buffer["保存一轮 PCM"]
    Buffer --> Post["HTTP POST /turn"]
    Post --> Service["电脑处理音频"]
    Service --> Reply["HTTP 回复 PCM"]
    Reply --> Output["I²S 输出"]
    Output --> Speaker["ES8311 与扬声器"]
```

| 从哪里读起 | 在源码里跟踪什么 | 阅读入口 |
| --- | --- | --- |
| 板卡上电 | `board_audio_open` 建立 I²C 控制总线和 I²S 收发通道，打开 ES8311，设置采样格式、输入增益和输出音量 | [板级音频初始化](esp32-voice-assistant/main/board_audio.c) |
| 连上 Wi-Fi | `link_event` 在拿到 IP 地址后置位 `ONLINE`；断线时清位并请求重连 | [网络与板端主循环](esp32-voice-assistant/main/main.c) |
| 检测和录制 | `mean_level` 计算音量，`capture` 决定何时开始、何时交出缓冲区 | [采集逻辑](esp32-voice-assistant/main/main.c) · [采样率与帧长](esp32-voice-assistant/main/board_audio.h) |
| 发送与播放 | `exchange` 尝试写完全部字节，`play_response` 按偶数个字节向编解码器写样本 | [板端 HTTP 处理](esp32-voice-assistant/main/main.c) |
| 电脑回复 | `Handler.do_POST` 校验帧长与类型；`Assistant.turn` 决定返回原声或口令对应的音频 | [本地音频服务](esp32-voice-assistant/voice.py) |
| 普通话问答 | `Dialogue.turn` 将声音转成文字，向本机模型提问，再把回答转回声音 | [识别、推理与合成](esp32-voice-assistant/dialogue.py) |

## 第一次上板：时钟、引脚与状态

ES8311 使用两条总线。I²C 写寄存器，用来控制输入增益、音量等参数；I²S 按时钟搬运音频样本。默认 S3 使用 GPIO0/1 作为 SDA/SCL，GPIO3/2/5 输出 MCLK/BCLK/WS；GPIO6 将数据送进 ES8311，GPIO4 从 ES8311 读入音频，GPIO46 高电平使能功放。核对板上 ES8311 的七位地址 0x18、共地、供电和实际接线，再烧录。[接线表和构建步骤](esp32-voice-assistant/README.md)

在 ESP-IDF 5.3.1 终端中运行以下命令。在 `Voice station` 菜单填写 2.4 GHz Wi-Fi 配置及电脑的局域网服务地址。提前在电脑执行 `python voice.py serve --bind 0.0.0.0`。板端访问电脑时填写电脑的实际局域网 IPv4 和路径 `/turn`；`127.0.0.1` 在板子上表示板子本身。把 `PORT` 换为系统中显示的板卡串口。[配置项](esp32-voice-assistant/main/Kconfig.projbuild) · [驱动依赖版本](esp32-voice-assistant/main/idf_component.yml)

```sh
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

| 串口或电脑端的观察 | 板端目前走到哪里 |
| --- | --- |
| `Ready` | 编解码器初始化完成、已拿到 IP，正在读取输入帧 |
| `Listening` | 第一帧平均绝对幅度达到触发阈值，开始累计样本 |
| `Sending N bytes` | 连续安静约 400 ms，或已经录满 2.5 秒，准备写出请求 |
| 电脑端 `POST /turn` 返回 200 | 服务已接受请求并开始回复；可以分别检查回复长度和扬声器输出 |
| 下一次出现 `Ready` | 本轮交换已返回，板端已尝试丢弃短时间的播放残留，再次等待输入 |

## 为什么是 20 ms 一帧

每帧含 320 个样本，占 640 字节。固件求这一帧所有样本绝对值的平均数。默认阈值是 450，第一帧达到阈值即开始录音；其后安静帧连续达到 20 个，就结束本轮。一旦重新检测到有声帧，安静计数归零。这样能容许词与词之间短暂停顿，也会把风噪或拍手当作开始信号。[录音判断逻辑](esp32-voice-assistant/main/main.c)

试着预测：先有 10 帧连续讲话，接着 20 帧安静，设备会发送多少字节？录音包括触发帧和最后的安静区间，因此是 `(10 + 20) × 640 = 19,200` 字节。最长录制 125 帧，需要 `125 × 640 = 80,000` 字节缓冲。触发前的安静帧会反复写入同一位置。静音时频繁出现 `Listening`，可先测量环境底噪，再适当提高阈值或降低输入增益。

## 一个 HTTP 请求的边界

板端使用 `POST /turn`，媒体类型为 `application/octet-stream`。正文是小端、有符号、单声道的 16 位 PCM，采样率固定为 16 kHz。服务器先检查声明长度是否大于 0、是否为偶数、是否超过 80,000 字节，再按长度读取完整正文。丢失最后一个字节时，服务端不能把残留字节解释成样本。[服务端输入检查](esp32-voice-assistant/voice.py)

回复上限为 160,000 字节，即五秒。即使完整回复总字节数为偶数，一次网络读取也可能只得到 3 字节。前两个字节组成一个样本，第三个要保留下来，与下次读取的第一个字节组成下一个样本。遗漏这个细节会错开其后的高、低字节，听起来可能像持续的噪声。[播放代码](esp32-voice-assistant/main/main.c)

## 三种回复从哪里来

**原声回放。** 服务直接把录音原样发回。电脑探针能证明传输字节一致。板端仍需通过麦克风录制、扬声器试听，或用仪器看 I²S 信号确认硬件链路。

**短口令匹配。** 用 `--capture` 录入口令音频和回复音频，再用 `--command hello.wav answer.wav` 登记一对文件。识别时按 20 ms 切帧，删除前后的低能量区间，并计算每帧 16 个频段的幅度。动态时间规整允许相邻帧按不同语速对齐。距离越小，声音越接近。低于或等于设定阈值时服务播放登记的回答，超出阈值时返回原声。可用一次轻声、一次快速发音和一次不相干的词测试同一套模板。[登记与匹配操作](esp32-voice-assistant/README.md) · [特征和距离计算](esp32-voice-assistant/voice.py)

**普通话自由问答。** 使用 `--dialogue` 后，Vosk 把 PCM 转成问题文本，Ollama 本地服务生成一句短回答，Piper 把文本读成 WAV。合成音频可能使用其他采样率，`mono_16k` 在相邻样本之间插值，重采样后再送板端。第一次可先将已录好的 WAV 用 `probe --input` 送到服务，并用 `--output` 保存回答试听，再接入板子。[模型配置和运行命令](esp32-voice-assistant/README.md) · [对话实现](esp32-voice-assistant/dialogue.py)

## 验证与排错

运行 `python -m unittest -v test_voice`。三项测试覆盖回环和坏请求、口令选择和静音、采样率换算。空房间的底噪、实物麦克风的增益和模型的回答内容还需要在相应环境下观察。[可运行测试](esp32-voice-assistant/test_voice.py)

| 遇到的现象 | 下一步观察 |
| --- | --- |
| 电脑探针正常，板子发送后超时 | 在电脑确认监听地址、局域网服务地址、端口访问以及无线客户端隔离设置 |
| 服务返回 400 / 415 | 检查请求长度是否为有效的整样本数，查看 HTTP 的 Content-Type |
| 说话后总是录到 2.5 秒才停止 | 记录安静区间的平均幅度，检查是否连续 20 帧都低于阈值 |
| 短口令时常识别成另一个词 | 用不同测试录音观察最近模板的距离，先选发音差异明显的口令，再调距离阈值 |
| 问答模式响应慢或只有原声模式能工作 | 先在电脑独立验证识别模型、Ollama 推理和 Piper 发音模型，再用同一 WAV 请求整条链路 |
| 收到回复但扬声器安静 | 先把相同回复保存成 WAV 试听，再检查 DOUT、WS、功放使能和输出音量 |

## 延伸：唤醒词、Opus 与 WebSocket

唤醒词检测回答“刚才说的是指定词吗”，语音活动检测回答“这一段是否有人声”。两者常串联使用，先由唤醒词决定何时开始会话，再用语音活动判断何时结束一句话。部署到房间里，可以把无声、其他谈话、电视背景声和指定唤醒词作为四组输入，分别计算误触发与漏触发次数。

Opus 能按一定的帧长压缩音频。若选 16 kHz 单声道、每帧 60 ms，则输入有 960 个样本、1,920 字节 PCM。使用 20 ms 的采集周期时，需攒齐三块输入才能送一次编码器。压缩后的字节数取决于码率和编码配置。测量传输带宽时，分别统计一秒内的 PCM 字节数、编码数据量和包头开销。

WebSocket 可在同一长连接中交替传输控制消息和二进制音频帧。流式播放需要处理接收抖动、结束事件和服务器断开后的缓冲清理。若采集端持续产出 32,000 字节 PCM/秒，而发送端停顿了 180 ms，恢复前要容纳约 5,760 字节积压。实际使用压缩帧时应按观测到的帧长与队列水位计算。[采用唤醒、Opus 和 WebSocket 的公开固件](https://github.com/78/xiaozhi-esp32/tree/3ced7709c65a39494f5684e99111854a5bcbd8c7)

[通信与协议](../docs/04-realtime/connectivity.md) · [FreeRTOS](../docs/04-realtime/freertos.md) · [测量与调试](../docs/06-practice/measurement-debugging.md)
