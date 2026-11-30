# 第 14 周：媒体传输、编解码、加密与质量优化

- 对应原表：第 31 周
- 重要性：A 核心深学
- 主问题：WebRTC 卡顿或画质下降时，如何用指标而不是感觉定位原因？

## 教程章节

[WebRTC 质量与安全](../tutorial/11-webrtc-quality.md) 讲解 DTLS/SRTP 职责、`getStats()` 关联方法和受限网络实验。

## 必须掌握

RTP/RTCP、SRTP、DTLS、抖动缓冲、丢包、RTT、码率、帧率、分辨率和拥塞控制的关系。

## 任务

使用 `getStats()` 记录 RTT、jitter、packetsLost、framesPerSecond、framesDropped、bytesSent/Received；人为改变网络或分辨率，比较指标。

## 工程产出

指标字典、正常/受限网络对比、一次卡顿定位、ICE/DTLS/SRTP 说明。

## 验收

能用至少两个指标支持故障假设，能解释加密和媒体传输的关系，能提出质量、带宽、CPU 和延迟的权衡方案。
