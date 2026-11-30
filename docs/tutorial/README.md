# 音视频教程

这套教程面向已经具备 C++ 和 Linux/Windows 基础、希望快速进入音视频工程的人。它不是术语清单，而是一条从数据到系统、从命令行到代码、从正常路径到故障定位的学习路径。

## 怎么读

每章都按下面的顺序组织：

1. **速读结论**：先拿到可以用于判断的模型。
2. **核心原理**：理解数据、时序、边界和代价。
3. **工程实践**：工具、代码和模块边界。
4. **实验**：一个可重复、可验证的最小实验。
5. **常见故障**：用现象反推可能的模块。
6. **自测**：合上文档回答，确认不是只看懂了文字。

A 级章节必须完成实验、故障定位和权衡说明；B 级章节完成经典用法和边界；C 级章节只完成系统定位和方案判断。完整分层见 [重要性分层](../00-priority-and-engineering.md)。每章的交付证据、四档自测答案和综合题见 [综合复习与检查清单](13-review-and-checklists.md)。

## 章节地图

| 章节 | 重点 | 深度 |
| --- | --- | --- |
| [00 学习入口](00-getting-started.md) | 环境、工具、数据形态、学习闭环 | B |
| [01 音视频数据基础](01-media-data.md) | 采样、帧、像素、时间戳、格式 | B/A |
| [02 协议与网络](02-protocols.md) | RTP、RTCP、RTSP、RTMP、HLS、TCP/UDP | A |
| [03 编码与封装](03-codecs-containers.md) | H.264/H.265、AAC、GOP、码率、转码 | A |
| [04 流媒体系统](04-streaming-architecture.md) | 管线、线程、队列、时钟、故障树 | B |
| [05 FFmpeg 命令行](05-ffmpeg-cli.md) | ffprobe、映射、转码、转封装、日志 | A |
| [06 FFmpeg 实时链路](06-ffmpeg-streaming.md) | 推流、录制、播放、延迟、重连 | A |
| [07 滤镜与采集](07-filters-capture.md) | filtergraph、设备、格式协商 | B |
| [08 FFmpeg C++ API](08-ffmpeg-api.md) | context、packet、frame、生命周期 | A+ |
| [09 FFplay 源码模型](09-ffplay-model.md) | 线程、队列、时钟、同步、渲染 | A |
| [10 WebRTC 建连与 API](10-webrtc-connection.md) | SDP、Offer/Answer、ICE、PeerConnection | A/B |
| [11 WebRTC 质量与安全](11-webrtc-quality.md) | RTP/RTCP、DTLS、SRTP、统计和优化 | A |
| [12 工程交付与排障](12-engineering-delivery.md) | 日志、指标、测试、复盘、项目交付 | A |

## 16 周对应关系

- 第 1 周：00、01
- 第 2 周：02
- 第 3 周：03
- 第 4 周：04
- 第 5 周：05
- 第 6 周：06
- 第 7 周：07
- 第 8 周：08
- 第 9–10 周：09
- 第 11 周：05、08、09 中的源码导航部分
- 第 12–13 周：10
- 第 14 周：11
- 第 15 周：10、11 的平台判断部分
- 第 16 周：12 和 [综合项目](../weeks/week-16.md)

## 一张总图

```text
现实信号/设备
    ↓ 采样、采集
PCM / 原始视频帧
    ↓ 编码
压缩码流（H.264/H.265/AAC...）
    ↓ 复用/封装
MP4 / TS / FLV 等容器
    ↓ 传输
RTP/RTSP、RTMP、HLS、WebRTC
    ↓ 接收、解复用、解码
音频帧 / 视频帧
    ↓ 时钟与队列协调
播放、渲染、监控
```

每遇到一个问题，先判断数据位于哪一层，再决定使用 `ffprobe`、`ffmpeg`、抓包、日志还是源码。