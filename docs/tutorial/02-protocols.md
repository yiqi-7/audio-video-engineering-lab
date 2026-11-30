# 02 协议与网络：媒体如何到达另一端

- 对应周次：第 2 周
- 重要性：A 核心深学
- 主问题：控制连接、媒体传输和播放分发分别由谁负责？

## 速读结论

不要把 RTP、RTSP、RTMP、HLS 当成同一层的竞争协议：它们解决的问题不同。RTSP 常承担会话控制，RTP/RTCP 承载实时媒体和反馈；RTMP 是较早的长连接流媒体协议；HLS 把媒体切成 HTTP 可获取的片段和播放列表；WebRTC 则把实时媒体、穿透、安全和反馈组合成低延迟通信系统。

TCP 提供可靠有序字节流，UDP 提供无连接数据报。实时媒体通常更关心时间和延迟，是否重传取决于协议和业务，而不是“可靠一定更好”。

## 核心原理：RTP 与 RTCP

RTP 包通常包含 payload type、sequence number、timestamp 和 SSRC 等信息：

- sequence number：检测丢包和乱序。
- timestamp：表达媒体采样时间，不等于墙上时钟。
- payload type：告诉接收端如何解释 payload。
- SSRC：区分同步源。

RTCP 不承载主要媒体内容，而是提供接收报告、发送报告、往返时间和丢包等反馈。工程排障时，RTP 告诉你“包到了什么样”，RTCP 帮助判断“传输质量如何”。

## 核心原理：RTSP、RTMP、HLS 与封装

| 技术 | 主要职责 | 常见优点 | 常见代价 |
| --- | --- | --- | --- |
| RTSP | 会话控制、播放/暂停/定位 | 摄像头和专业设备常见 | 部署、防火墙和客户端兼容性要处理 |
| RTP | 实时媒体包 | 延迟低、可表达序列和时间 | 需要处理丢包、乱序和同步 |
| RTMP | 长连接流媒体传输 | 直播推流生态成熟 | 低延迟和浏览器原生支持有限 |
| HLS | HTTP 分发媒体片段 | CDN、缓存和穿透能力好 | 切片带来延迟，实时性弱于专用实时链路 |

SDP 描述会话中的媒体、编码、地址和参数；它是协商信息，不是媒体本身。RTSP 常见方法包括 `OPTIONS`、`DESCRIBE`、`SETUP`、`PLAY`、`PAUSE` 和 `TEARDOWN`：`DESCRIBE` 成功只说明服务端返回了会话描述，`SETUP` 还可能在 RTP 端口、传输方式和防火墙处失败。

RTMP 通常经历握手，再传输 chunk 和 message；发布时还要匹配应用名、stream key、编码和 FLV 封装。HLS 由 playlist、segment 和可选的多码率 variant 组成，播放器可能因为 playlist 更新、segment 下载、缓存和目标延迟而落后。

MPEG-TS 中 PAT 指向 PMT，PMT 描述音视频 PID，PES 携带编码数据，PCR 帮助恢复节目时钟。MP4 使用 box/atom 组织元数据和媒体，`moov` 的位置会影响启动和渐进播放，fragmented MP4 则把媒体拆成片段。TS、MP4、FLV 是封装或容器概念，也不是“网络协议”的同义词。

## 工程实践：分层排障顺序

遇到“连接成功但无画面”，按层排查：

1. 控制面：会话是否建立，地址和鉴权是否正确？
2. 媒体面：RTP/媒体包是否到达，序列号是否连续？
3. 协商：payload type、编码参数、时钟频率是否一致？
4. 解码：收到的码流能否被独立解码？关键帧是否存在？
5. 渲染：帧是否出队，像素格式和窗口是否正确？

不要一开始就改十个参数。先使用日志、抓包和 `ffprobe` 把故障定位到一层。

## 实验：协议与封装观察

对同一段测试媒体执行：

```bash
ffprobe -v error -show_streams -show_format input.mp4
ffmpeg -i input.mp4 -c copy output.ts
ffprobe -v error -show_streams -show_format output.ts
```

比较流信息、时间基、时长和容器字段。再用 FFmpeg 日志或 Wireshark 观察一条本地可控流，记录：连接建立、媒体包、关键帧、结束和重连。

## 常见故障

- **RTSP 能连但不出帧**：SDP/编码协商、RTP 地址、鉴权或关键帧问题。
- **HLS 播放但延迟很大**：切片时长、播放器缓冲和 CDN 缓存。
- **UDP 花屏**：丢包、乱序、关键帧间隔过长或包大小分片问题。
- **TCP 播放卡顿**：可靠传输的队头阻塞、服务端发送或播放器缓冲。

## 自测

1. RTSP 与 RTP 的关系是什么？
2. 为什么 HLS 更容易接入 HTTP/CDN？代价是什么？
3. sequence number 与 timestamp 分别解决什么问题？
4. SDP 描述什么，不描述什么？
5. 连接成功但无画面时，按什么顺序排查？
