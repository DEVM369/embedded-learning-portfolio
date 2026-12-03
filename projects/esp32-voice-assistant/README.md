# ESP32-S3 语音助手源码与实操

说一句话，听设备把这句话复述出来。接着登记一句口令和一条语音回复，观察相同硬件如何从回声机变成语音控制器。需要自由问答时，电脑负责普通话识别、语言模型推理和语音合成，板端继续执行相同的采集和播放程序。[项目笔记](../esp32-voice-assistant.md)

## 先在电脑运行一次

使用 Python 3.10+，在仓库根目录执行 `cd projects/esp32-voice-assistant`。开两个终端并进入同一目录。第一个终端保持运行：

```sh
python voice.py serve
```

第二个终端运行：

```sh
python voice.py probe --output first-reply.wav
```

应看到 `sent=8000 received=8000 identical=True`。探针生成 0.25 秒、550 Hz 的声音，经真实 HTTP 连接发送。返回的 8000 字节相同，保存为可播放的 WAV。已存在的文件会保留，重复实验时换一个文件名。经过这一步，服务器、协议和播放文件的格式都可以独立检查。[服务端与探针代码](voice.py)

运行 `python -m unittest -v test_voice`，可以继续验证短口令匹配、陌生声音、静音、无效请求以及播放采样率换算。三个测试都应返回 `ok`。[自检代码](test_voice.py)

## 接线与固件构建

需要 ESP32-S3、4 MB 以上 Flash（含 4 MB）、ES8311 编解码器、模拟麦克风和适配功放的扬声器。检查电源、参考地、I²C 上拉、ES8311 地址和功放使能极性。使用独立模块时，以所选模块原理图确定供电和麦克风偏置。以下是默认连接，数据线方向按 ESP32-S3 视角标注。[板级音频代码](main/board_audio.c)

| 信号 | S3 GPIO | 用途 |
| --- | --- | --- |
| SDA / SCL | 0 / 1 | ES8311 寄存器设置；七位地址 0x18 |
| MCLK / BCLK / WS | 3 / 2 / 5 | 主时钟、位时钟、左右声道时隙 |
| DOUT / DIN | 6 / 4 | 6 接 ES8311 的输入；4 接 ES8311 的输出 |
| 功放使能 | 46 | 高电平开启；按功放电路确认 |

在 ESP-IDF **5.3.1** 的终端进入本目录，执行以下命令。组件管理器会按清单下载 `esp_codec_dev` 1.3.4。首次构建需要联网，生成的 `sdkconfig` 仅保留在本地。[ESP-IDF 安装说明](https://docs.espressif.com/projects/esp-idf/en/v5.3.1/esp32s3/get-started/index.html) · [编解码器驱动与许可证](https://components.espressif.com/components/espressif/esp_codec_dev/versions/1.3.4)

```sh
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

在 `Voice station` 菜单填写 2.4 GHz Wi-Fi 名称、密码和服务地址，例如 `http://192.0.2.10:8765/turn`；把示例地址换为电脑在同一局域网内的实际 IPv4。将 `PORT` 换为系统显示的 USB 串口。电脑端按 Ctrl+C 退出前一步的服务，执行 `python voice.py serve --bind 0.0.0.0`。这会在本机各网卡监听未加密的音频请求，适用于自己的局域网，系统防火墙需允许板卡访问该端口。

串口出现 `Ready` 后说一句短话。音量超过阈值会出现 `Listening`，安静约 400 ms 或录满 2.5 秒后出现 `Sending N bytes`。设备把录音发到电脑，再从扬声器播放返回的数据。观察电脑终端的 `POST /turn` 记录，听一听自己的尾音是否保留。想延长一句话时，要一起调整 [固件的采集帧数](main/main.c) 和 [服务端的输入长度上限](voice.py)。

## 登记口令和回复

1. 用 `python voice.py serve --bind 0.0.0.0 --capture hello.wav` 启动服务。向板子说“你好”。第一段录音会作为口令模板保存在当前目录。
2. 按 Ctrl+C 退出。把参数改为 `--capture answer.wav`，说“你好，我在这里”，登记回复。也可以自行准备 16 kHz、16 位、有符号、单声道 PCM WAV 文件。
3. 重启服务：`python voice.py serve --bind 0.0.0.0 --command hello.wav answer.wav`。再次说“你好”。匹配成功后应听到回复，距离高于阈值则听到刚才的原声。
4. 先用 `python voice.py probe --input hello.wav --output matched.wav` 检查模板匹配，再换不同语速、距离和背景声。登记多组时重复添加 `--command 口令.wav 回复.wav`。观察终端的 `distance`；调小 `--threshold` 会减少误触发，也可能漏掉说得稍有差异的口令。

算法把每 20 ms 的声音投影到 16 个频段，归一化后比较频谱形状。动态时间规整允许某些帧一对多对齐，因此语速有轻微变化时仍可匹配。单个模板主要适合同一个人的少量短口令。测一次正确口令和一次容易混淆的词，记录两组距离，再选择阈值。

## 普通话自由问答

本模式依赖三种本地模型。先完成原声回放。另建 Python 3.11 虚拟环境，激活后安装依赖：

```sh
python -m pip install vosk==0.3.45 piper-tts==1.3.0
```

1. 下载普通话识别模型 `vosk-model-small-cn-0.22`，解压到本目录的 `models/vosk-model-small-cn-0.22/`。[识别模型下载](https://alphacephei.com/vosk/models)
2. 从发音模型目录下载 `zh_CN-huayan-medium.onnx` 和同名 `.onnx.json`，并排放入 `models/`。发音模型单独提供模型卡和许可。[语音模型文件](https://huggingface.co/rhasspy/piper-voices/tree/main/zh/zh_CN/huayan/medium)
3. 在电脑安装并运行 Ollama，执行 `ollama pull qwen2.5:0.5b` 和 `ollama run qwen2.5:0.5b`，输入一句问题检查本机推理；用 `/bye` 退出交互并保持服务运行。[Ollama 下载](https://ollama.com/download) · [模型说明](https://ollama.com/library/qwen2.5:0.5b)
4. 关闭回声服务，执行下面这行。先把 `hello.wav` 发送到服务端并试听输出，再对着板卡提问。模型推理较慢时，先让模型在电脑上预热。

```sh
python voice.py serve --bind 0.0.0.0 --dialogue models/vosk-model-small-cn-0.22 models/zh_CN-huayan-medium.onnx qwen2.5:0.5b
```

```sh
python voice.py probe --input hello.wav --output spoken-answer.wav
```

每轮由声量触发、在静音后结束，按单轮文本向本机模型提问。听不清时系统合成“请再说一遍”。回复按短句生成，重采样为 16 kHz，播放上限为五秒；截尾时可缩短回复或调整两端上限。模型目录和录音只存放在运行它们的电脑。[识别、推理与合成代码](dialogue.py)

## 从抓包和日志排查

| 观察 | 应先核对的边界 |
| --- | --- |
| 没有 `Ready` | Wi-Fi 网络、固件填写的 SSID、I²C 芯片地址、codec 初始化错误日志 |
| 安静时一直 `Listening`，说话时却听不清 | 降低输入增益或提高触发阈值。也可在 `mean_level` 返回处观察静音和说话时的值 |
| 有 `Sending`，服务端没日志 | 板卡服务地址、相同局域网、无线客户端隔离、端口的防火墙权限 |
| 状态码 400 或 415 | `/turn` 要求 POST、偶数个字节、正确 Content-Length 及 application/octet-stream |
| 收到字节但扬声器安静 | 先用探针生成 WAV 试听；再量 MCLK、BCLK、WS、DOUT、功放使能，检查样本格式 |
| 对话模式独有的故障 | 分别确认识别模型已解压、Ollama 已加载同名模型、发音模型和 JSON 文件成对存在 |

20 ms 含 320 个样本，即 640 字节；2.5 秒为 125 帧，占 80,000 字节。局域网协议以一次请求对应一轮音频，头部给出字节数，正文只放小端有符号 16 位 PCM，回复沿用相同格式。网络读取可能在半个样本处结束，播放代码保留末尾单字节，与下一次读取拼成完整样本。

想继续阅读基于唤醒词、Opus 和 WebSocket 的设备实现，可以对照固定版本的公开固件，按上游的板卡清单选型并遵循其构建说明及 MIT 许可。[完整固件源码 v1.9.4](https://github.com/78/xiaozhi-esp32/tree/3ced7709c65a39494f5684e99111854a5bcbd8c7)
