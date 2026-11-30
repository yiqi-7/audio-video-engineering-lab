# 02 协议与网络：谁负责说话，谁负责搬数据

- 对应周次：第 2 周
- 重要性：A 核心深学
- 主问题：一帧媒体从发送端到播放端，协议分别负责什么？
- 工程边界：重点建立控制面、媒体面、封装层、播放层的边界；不深入实现某个 RTSP 服务器或完整拥塞控制算法。

## 速读结论

协议不是一堆报文格式，而是**责任和失败边界的划分**。工程师先问：谁建立会话、谁描述媒体、谁搬运输包、谁检测丢包、谁决定何时播放、谁负责恢复。

常见分层：

```text
信令/控制：RTSP、HTTP、SDP       → 描述会话、能力、播放控制
媒体传输：RTP / RTCP              → 携带媒体、序列号、时间戳、丢包反馈
容器/封装：TS、MP4/fMP4、FLV      → 组织流、时间戳和随机访问
应用分发：HLS、DASH、RTMP         → 切片、分发、直播推拉
底层网络：TCP / UDP               → 可靠字节流或低延迟数据报
```

判断原则：

- “能连上但没画面”先查控制和能力协商，不先查解码器。
- “有画面但卡顿”先查到达抖动、缓冲和丢包，不先查编码质量。
- “点播正常、直播失败”先查时间戳连续性、关键帧和缓冲策略。
- “同一 URL 手机能播、电视不能播”先查协议能力、封装兼容和 TLS/认证，不先猜网络带宽。

## 核心原理：RTP 与 RTCP

### RTP 解决什么问题

RTP 在 UDP 之上为媒体包增加可观测的序号和媒体时间。它不保证可靠和顺序送达，这是有意为之：实时媒体更看重及时性，迟到的数据常常比丢掉更糟。

RTP 包头关键字段：

- **sequence number**：检测丢包、乱序和重复。
- **timestamp**：媒体采样时刻，单位是采样率相关时钟，不是墙钟毫秒。
- **SSRC**：标识一个同步源，用于区分同一 RTP 会话中的不同发送者。
- **payload type**：标识负载格式，配合 SDP/配置理解编码。
- **marker bit**：常用于标记一帧结束或重要边界，但语义由 profile 决定。

工程含义：

- RTP timestamp 用来重建播放节奏，sequence number 用来发现传输损伤；二者不能互相替代。
- 视频一帧可能拆成多个 RTP 包，marker bit 或负载格式帮助判断帧边界。
- 音频通常每个包承载固定时间片，例如 20 ms，便于抖动缓冲按时间工作。

### RTCP 解决什么问题

RTCP 负责反馈和会话控制。常见反馈包括：

- 丢包率、累计丢包数。
- jitter，即到达间隔抖动估计。
- RTT，通过 sender report / receiver report 相关字段估计。
- 参与者和 SSRC 状态。

RTCP 本身不重传媒体；重传、FEC、PLI/FIR 等属于具体 profile 或扩展机制。工程上要把“反馈通道存在”和“启用了重传策略”分开判断。

### TCP 与 UDP 的边界

TCP 提供可靠有序字节流，但丢包会带来队头阻塞和延迟尖峰；UDP 不保证可靠，但允许应用按实时性决定是否重传、丢弃或纠错。

工程选择：

- 文件传输、控制命令、HLS 切片下载：偏向 TCP/HTTP。
- 实时互动媒体：偏向 UDP/RTP/WebRTC。
- 网络条件不可控时，RTMP over TCP 可能比裸 UDP 更容易穿透和部署，但延迟更高。

## 核心原理：RTSP、RTMP、HLS 与封装

### RTSP

RTSP 是控制协议，负责建立、描述和控制媒体会话；RTP 通常承载真正的媒体。常见方法：

- `OPTIONS`：查询可用方法。
- `DESCRIBE`：获取 SDP 形式的媒体描述。
- `SETUP`：建立某条媒体流，协商传输方式和端口。
- `PLAY`：开始播放。
- `PAUSE` / `TEARDOWN`：暂停和释放。

工程边界：RTSP 控制通道正常，不代表 RTP 媒体通道可达。NAT、防火墙、UDP 端口和传输模式（RTP over UDP 或 interleaved over TCP）都可能造成“有信令、无媒体”。

### RTMP

RTMP 常通过 TCP 建立连接，包含握手、chunk 和 message 三层概念：

1. 握手确认版本和能力。
2. message 表示命令、音频、视频或元数据。
3. chunk 把 message 分片，降低小消息开销并允许复用多个逻辑通道。

RTMP 与 FLV 关系密切：很多直播推流把 FLV tag 封装成 RTMP message。工程排障时要分清是连接/握手失败、流名/权限错误、编码不兼容，还是封装 tag 不支持。

### HLS

HLS 把直播变成“播放列表 + 小分段文件”的 HTTP 下载问题：

- master playlist 描述多个 variant（码率、分辨率）。
- media playlist 描述 segment 列表、时长、序号和离散/连续标识。
- segment 常用 TS 或 fMP4。

延迟来源包括：切片时长、编码缓冲、播放列表更新、客户端缓冲和网络下载。降低延迟要逐项削减，不能只把 segment 改短；过短会增加请求数量和抖动敏感度。

### TS、MP4 和 fMP4

- **TS**：固定 188 字节包，适合容错和连续流；PAT/PMT 描述流，PES 承载音视频，PCR 提供时钟参考。
- **MP4**：基于 box 的容器，`moov` 保存索引和元数据；适合点播，但如果 `moov` 在文件尾，直播或流式打开需要等待完整下载。
- **fMP4**：把 MP4 拆成可独立追加的片段，结合 playlist 做低延迟 HTTP 流。

封装层决定随机访问、时间戳表达和流式播放能力。转封装可以不重新编码，但必须确认编码器格式和容器兼容；例如 H.264 Annex-B 与 AVCC 的表达不同，裸流转换需要正确附加或解析 SPS/PPS。

## 工程实践：分层排障顺序

协议问题按层缩小范围：

1. **可达性**：DNS、TCP 连接、TLS、认证、端口是否通。
2. **控制面**：方法是否被允许、SDP/描述是否返回、流名和权限是否正确。
3. **媒体面**：RTP/RTMP chunk/HLS segment 是否到达，序号和时间戳是否连续。
4. **封装层**：容器是否被客户端支持，关键帧和参数集是否可获取。
5. **播放层**：缓冲、解码、同步和渲染是否正常。

每层都要有证据：

| 层 | 证据工具 | 关键字段 |
| --- | --- | --- |
| 网络 | ping / curl / ss / Wireshark | DNS、RTT、连接状态、端口 |
| 控制 | ffprobe / 播放器日志 / 抓包 | 方法、状态码、SDP、流名 |
| 媒体 | Wireshark / RTP 分析 / ffmpeg 日志 | sequence、timestamp、SSRC、丢包 |
| 封装 | ffprobe / hex 检查 | container、codec、profile、keyframe、PCR/PTS |
| 播放 | ffplay / getStats / 播放器日志 | buffer、drop、decode error、clock drift |

## 实验：协议与封装观察

1. 生成测试媒体：

```bash
ffmpeg -f lavfi -i testsrc2=size=640x360:rate=30 -f lavfi -i sine=frequency=1000:sample_rate=48000 -t 10 -c:v libx264 -g 60 -c:a aac -f mp4 sample.mp4
```

2. 转封装为 TS 和 HLS：

```bash
ffmpeg -i sample.mp4 -c copy sample.ts
ffmpeg -i sample.mp4 -c copy -f hls -hls_time 2 -hls_list_size 0 index.m3u8
```

3. 用 ffprobe 对比：

```bash
ffprobe -v error -show_streams -show_format sample.mp4
ffprobe -v error -show_streams -show_format sample.ts
```

记录：

- 编码是否未变（确认 `-c copy` 没有触发转码）。
- time base、start_time、duration 是否保持一致。
- TS 是否出现 PCR/PES 相关信息。
- HLS playlist 中 segment 时长、序号和列表长度。

4. 故障注入：

- 删除一个 HLS segment，记录客户端是等待、跳过还是报错。
- 截断 TS 文件，观察播放器是否能从后续包恢复。
- 把 `-c copy` 改成不兼容封装组合，记录错误发生在 muxer 还是 decoder。

5. 输出一篇排障记录：现象、层、证据、根因、修复、代价。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| RTSP 能 DESCRIBE 但 PLAY 无画面 | SDP、SETUP 传输模式、RTP 到达 | 控制/媒体边界 | 切换 UDP/TCP interleaved，抓包确认 RTP 是否到达 |
| HLS 一直加载不播放 | playlist、segment 可访问性、关键帧 | 分发/封装 | curl 下载 playlist 和首个 segment，ffprobe 检查首帧是否关键帧 |
| 直播延迟持续偏高 | 切片时长、编码缓冲、客户端缓冲 | 缓冲链路 | 逐段计时，不要只改 hls_time |
| TS 播放花屏但音频正常 | PAT/PMT、PCR、PES、关键帧 | 封装/时钟 | ffprobe 检查流信息，抓包检查 PCR 连续性 |
| 同码率切换分辨率后卡顿 | variant 切换、segment 边界、关键帧 | ABR 策略 | 对齐关键帧，检查 playlist 的带宽和分辨率声明 |
| TCP 推流偶发大幅延迟 | RTT、重传、发送缓冲 | 传输 | 对比 UDP 方案，确认是否队头阻塞 |

## 自测

### 复述

1. RTSP 和 RTP 的职责分别是什么？
2. RTP sequence number 和 timestamp 分别解决什么问题？
3. HLS 的延迟由哪些部分组成？

### 解释

4. 为什么实时媒体常选 UDP，而不是无条件使用 TCP 的可靠性？
5. 为什么 RTCP 反馈不等于已经启用重传？
6. 为什么 `moov` 在文件尾会影响流式打开？
7. 为什么 TS 更适合连续流，而 MP4 更适合点播？

### 诊断

8. 用户说“URL 能打开但没画面”，如何按层收集证据？
9. HLS 切换码率后立即花屏，最可能是哪一层的问题？如何验证？
10. RTP 抓包显示 sequence 连续但播放卡顿，下一步看什么？

### 设计

11. 为一个低延迟直播系统设计协议组合，说明控制面、媒体面、封装和缓冲策略的取舍。
12. 设计一个“有连接无媒体”的故障演练：注入点、证据、预期日志和恢复路径。
13. 为一个点多路 HLS 服务定义最小指标集：延迟、丢片、缓冲、码率切换分别如何度量？
