# 16 周总路线

这是对原学习表中第 15 周之后内容的重排。原表第 26–28 周 Live555 不纳入本路线；原表第 29–32 周 WebRTC 映射为本路线第 12–15 周。

## 周计划

| 本仓库 | 对应原表 | 重要性 | 主题 | 必须产出 |
| --- | --- | --- | --- | ---
| 第 1 周 | 第 15 周 | B | 声音、图像数字化与采集 | WAV 检查器；采样、帧、像素格式笔记 |
| 第 2 周 | 第 16 周 | A | RTP、RTSP、RTMP、HLS 与网络观察 | 协议对比表；一次抓包或 ffprobe 分析 |
| 第 3 周 | 第 17 周 | A | 编码、封装、转码、滤镜 | 一组输入/输出媒体实验；质量和体积对比 |
| 第 4 周 | 第 18 周 | B | 流媒体系统和客户端流程 | 端到端架构图；故障排查清单 |
| 第 5 周 | 第 19 周 | A | FFmpeg 编译、命令、转封装 | 命令实验册；媒体信息报告 |
| 第 6 周 | 第 20 周 | A | FFmpeg 推流、录制和播放 | 本地推拉流演示；延迟观察记录 |
| 第 7 周 | 第 21 周 | B | 滤镜、字幕、水印、采集设备 | filtergraph 实验；设备采集记录 |
| 第 8 周 | 第 22 周 | A+ | libavformat/libavcodec/libavfilter | C++ API 调用链图；最小 API 程序 |
| 第 9 周 | 第 23 周 | A | FFplay 源码：主循环和线程 | packet/frame/音视频时钟笔记 |
| 第 10 周 | 第 24 周 | A | FFplay 源码：队列、同步和渲染 | 源码阅读报告；同步问题实验 |
| 第 11 周 | 第 25 周 | B | FFmpeg 其他源码模块泛读 | 模块地图；选择一个函数做调用链追踪 |
| 第 12 周 | 第 29 周 | A | WebRTC 原理、信令和连接建立 | Offer/Answer 时序图；信令消息样例 |
| 第 13 周 | 第 30 周 | B | PeerConnection、DataChannel、媒体 API | API 关系图；最小浏览器实验 |
| 第 14 周 | 第 31 周 | A | 媒体传输、编解码、加密和网络优化 | ICE/DTLS/SRTP 说明；网络指标记录 |
| 第 15 周 | 第 32 周 | C | WebRTC 跨平台与设备思路 | 跨平台方案比较；设备适配清单 |
| 第 16 周 | 综合 | A | 综合项目、复盘与作品整理 | 可演示项目；README；面试题和复盘报告 |

## 阶段门槛

### 进入 FFmpeg 前

能够解释 PCM、采样率、位深、帧、I/P/B 帧、时间戳、编码和封装的关系，并能用代码读取 WAV 的基本信息。

### 进入 WebRTC 前

能独立完成一次 FFmpeg 文件处理和本地推拉流，能从日志中判断是输入、编码、封装、传输还是播放环节的问题。

### 进入综合项目前

能画出 WebRTC 从采集到渲染的端到端路径，解释 ICE、DTLS、SRTP 的职责，并能使用浏览器统计信息定位卡顿或丢包的可能原因。

## 教程对应关系

每周先阅读对应的教程章节，再执行周计划中的实验和验收。教程按工程师路径展开：问题与边界 → 数据模型 → 机制原因 → 实现与观测 → 故障证据链 → 方案权衡；章节统一结构见 [教程入口](tutorial/README.md)。

| 周次 | 教程 |
| --- | --- |
| 1 | [学习入口](tutorial/00-getting-started.md)、[音视频数据](tutorial/01-media-data.md) |
| 2 | [协议与网络](tutorial/02-protocols.md) |
| 3 | [编码与封装](tutorial/03-codecs-containers.md) |
| 4 | [流媒体系统](tutorial/04-streaming-architecture.md) |
| 5 | [FFmpeg 命令行](tutorial/05-ffmpeg-cli.md) |
| 6 | [FFmpeg 实时链路](tutorial/06-ffmpeg-streaming.md) |
| 7 | [滤镜与采集](tutorial/07-filters-capture.md) |
| 8 | [FFmpeg C/C++ API](tutorial/08-ffmpeg-api.md) |
| 9–10 | [FFplay 源码模型](tutorial/09-ffplay-model.md) |
| 11 | [FFmpeg 命令行](tutorial/05-ffmpeg-cli.md)、[FFmpeg API](tutorial/08-ffmpeg-api.md)、[FFplay 源码模型](tutorial/09-ffplay-model.md) |
| 12–13 | [WebRTC 建连与 API](tutorial/10-webrtc-connection.md) |
| 14–15 | [WebRTC 质量与安全](tutorial/11-webrtc-quality.md) |
| 16 | [工程交付与排障](tutorial/12-engineering-delivery.md) |

每周只安排一个主问题，例如“为什么同一个视频在不同封装中表现不同？”。所有阅读和实验都围绕主问题服务。周末用 5 分钟录音或文字回答主问题，答案必须引用本周自己的实验结果。
