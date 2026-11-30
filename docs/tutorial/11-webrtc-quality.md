# 11 WebRTC 质量与安全：用指标而不是感觉定位问题

- 对应周次：第 14 周
- 重要性：A 核心深学
- 主问题：WebRTC 卡顿或画质下降时，如何用指标定位原因？
- 工程边界：重点是 RTP/RTCP、DTLS/SRTP、getStats 关联方法、因果链和权衡；不推导拥塞控制算法细节。

## 速读结论

WebRTC 的“质量差”不是一个指标。它可能是网络丢包、抖动、RTT、拥塞控制降码率、编码器负载、设备性能、浏览器策略或统计误读。工程师要用**指标组合 + 时间序列 + 因果链**判断，而不是看单一数值。

基本链路：

```text
网络损伤（丢包/抖动/RTT）
  → 抖动缓冲与重传/FEC
  → 接收帧率/分辨率/丢帧
  → 编码器调整码率
  → 用户感知质量
```

安全链路：

```text
信令交换 SDP 指纹和 ICE 信息
ICE 选择路径
DTLS 握手建立密钥
SRTP 加密媒体
```

判断原则：

- 累计计数器要取差分，不能直接当瞬时值。
- 一个 outbound 指标要结合对应 inbound 指标看。
- 画质下降可能是拥塞控制的正确行为，不一定是 bug。
- DTLS/SRTP 成功不等于媒体质量好；它们只保证安全传输。

## 核心原理：传输和安全

### RTP/RTCP 在 WebRTC 中的角色

RTP 承载音频/视频媒体，带有序号、时间戳、SSRC 和 payload 类型。RTCP 负责反馈：丢包、jitter、RTT、拥塞相关信息和关键帧请求。

工程上要分清：

- RTP 包到达：媒体数据到达。
- RTCP 反馈：接收端把网络状况告诉发送端。
- 重传/FEC/PLI/FIR：基于反馈的恢复或关键帧机制，是否启用取决于实现和策略。

### DTLS 与 SRTP

DTLS 在 WebRTC 中用于端点认证和密钥协商，SDP 中的 certificate fingerprint 用来校验证书。SRTP 用协商出的密钥加密 RTP/RTCP 媒体。

它们解决的问题是“媒体不能被中间人窃听或篡改”，不解决“网络不丢包”或“画质一定好”。排障时：

- DTLS 失败通常连接无法建立。
- SRTP 层错误通常表现为媒体无法解密。
- 有画面但质量差，重点看 RTP/RTCP 和编码器 stats。

## 核心原理：`getStats()` 观察模型

### 先关联对象，再看字段

`getStats()` 返回的是一组统计对象。不要看到字段名就取值；先确认它属于哪条 track、哪个 SSRC、哪个 outbound/inbound-rtp。

关联方法：

1. 从 `RTCRtpSender` / `RTCRtpReceiver` 找到对应 stats。
2. 通过 `trackIdentifier`、`mid`、`ssrc`、`kind` 确认是音频还是视频、发送还是接收。
3. 记录时间戳，后续取差分。
4. 同时看 local 和 remote 两侧统计，避免单端误判。

### 常用字段与含义

| 字段 | 含义 | 用法 |
| --- | --- | --- |
| `packetsSent` / `packetsReceived` | 累计包数 | 取差分算速率，判断媒体是否流动 |
| `packetsLost` | 累计丢包数 | 结合总包数算丢包率 |
| `jitter` | 到达抖动估计 | 判断网络抖动和缓冲压力 |
| `roundTripTime` | RTT | 判断网络时延和拥塞 |
| `bytesSent` / `bytesReceived` | 累计字节 | 判断码率和是否被限流 |
| `framesPerSecond` | 编码/解码帧率 | 判断采集、编码或解码瓶颈 |
| `framesDropped` | 丢帧累计 | 判断设备或解码压力 |
| `framesDecoded` | 解码帧累计 | 判断接收端是否真正解码 |
| `freezeCount` / `totalFreezeTime` | 冻结次数/时长 | 判断用户感知卡顿 |
| `codecName` / `mimeType` | 实际 codec | 确认是否使用了预期 codec |

### 累计值与差分

`packetsLost`、`bytesSent` 等通常是累计计数器。直接读取一次无法知道“现在是否丢包严重”。正确做法是固定间隔采样：

```text
deltaLost = lost(t2) - lost(t1)
deltaPackets = packets(t2) - packets(t1)
lossRate = deltaLost / (deltaLost + deltaPackets)
bitrate = (bytes(t2) - bytes(t1)) * 8 / (t2 - t1)
```

时间戳必须使用 stats 对象中提供的时间或一致的单调时钟，避免浏览器节流导致采样间隔不准。

## 核心原理：因果链与权衡

### 卡顿的因果链

```text
rtt↑ / jitter↑ / packetsLost↑
  → 接收缓冲等待或重传增加
  → framesDecoded↓ / freezeCount↑
  → 用户看到卡顿
```

但也可能：

```text
CPU 高 / 编码耗时↑
  → framesPerSecond↓
  → 发送帧减少
  → 远端看到低帧率但不一定丢包高
```

或：

```text
采集设备/权限问题
  → track muted / black frame
  → bytesSent 很低
  → 这不是网络问题
```

### 常见优化权衡

| 手段 | 优点 | 代价 |
| --- | --- | --- |
| 降低码率/分辨率 | 降低带宽和丢包 | 画质下降 |
| 降低帧率 | 降低 CPU 和带宽 | 运动流畅度下降 |
| 增大抖动缓冲 | 抗抖动、少卡顿 | 延迟上升 |
| 启用重传/FEC | 改善丢包 | 带宽和延迟增加 |
| 请求关键帧 | 快速恢复画面 | 短时码率突增 |
| 使用 TURN | 提高连通率 | 延迟和服务器成本增加 |

工程结论必须说明“牺牲了什么换取了什么”。只写“优化后不卡了”不可验收。

## 工程实践：跨平台只做判断

本章不深入 Native/移动端源码。跨平台时只回答：

- 采集接口是否不同？权限模型是否不同？
- 硬件编解码能力是否不同？
- 网络接口和 TURN 配置是否可复用？
- 统计字段是否同名同义？不同浏览器/平台是否缺失？
- 调试工具从哪里拿日志？

把平台差异列成风险表，而不是试图一次学完所有平台实现。

## 实验：受限网络下的 stats 时间序列

1. 建立最小 WebRTC 双端通话，确认正常连接。

2. 每 1 秒采样一次 `getStats()`，记录：

```text
timestamp, selectedCandidatePair, rtt, jitter, packetsLost, packetsReceived,
bytesReceived, framesPerSecond, framesDecoded, framesDropped, freezeCount
```

3. 固定浏览器版本、分辨率和码率配置，做三组：

- 正常网络 30 秒。
- 人为限速/延迟/丢包 30 秒（使用系统工具或网络模拟）。
- 恢复网络 30 秒。

4. 画图或表格对比：

- 丢包率何时开始上升？
- RTT/jitter 是否同步上升？
- 接收帧率和解码帧率谁先下降？
- 码率是否被拥塞控制下调？
- 恢复后多久回到稳定状态？

5. 故障注入：

- 一方关闭摄像头权限。
- 强制使用 TURN。
- 降低目标码率观察画质和丢包变化。
- 暂停一方的 track，观察 bytes 和 frame 统计。

6. 输出结论要包含：指标证据、因果链、采取的动作、代价和回归验证。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| 用户说卡但没有丢包 | RTT、jitter、freezeCount、framesDropped | 缓冲/设备 | 看冻结和解码，不只盯丢包 |
| 丢包高但画面尚可 | 实际播放帧率、恢复机制、丢包分布 | 恢复策略 | 确认重传/FEC 与抖动缓冲效果 |
| 码率很低、画质差 | bytesSent、RTT、丢包、拥塞信号 | 拥塞控制 | 判断是网络限制还是配置上限 |
| 远端黑屏但连接正常 | track muted、bytesSent、framesEncoded | 采集/发送 | 先确认源端是否真的产生媒体 |
| 有 stats 但字段对不上 | mid、ssrc、kind、sender/receiver 关联 | 指标误读 | 重新建立对象关联，不用裸字段名 |
| 换浏览器后结论不同 | 版本、字段定义、实现差异 | 平台差异 | 记录版本，按支持字段重新验证 |
| DTLS 失败 | ICE 状态、fingerprint、浏览器控制台 | 安全协商 | 检查 SDP 指纹、证书和时间同步 |

## 自测

### 复述

1. RTP、RTCP、DTLS、SRTP 各自负责什么？
2. `getStats()` 为什么必须先做对象关联？
3. 累计计数器为什么要取差分？

### 解释

4. 为什么画质下降不一定是 bug？
5. 为什么增大抖动缓冲同时改善卡顿和增加延迟？
6. 为什么“bytesReceived 增长”不等于“用户看到画面”？
7. 为什么 DTLS/SRTP 正常不能证明媒体质量好？

### 诊断

8. 用户反馈卡顿但丢包率为 0，下一步看什么？
9. 发送端码率持续下降，如何判断是拥塞控制还是编码配置？
10. 远端黑屏但 RTP bytes 增长，如何定位？

### 设计

11. 设计一个 WebRTC 质量指标字典：字段、单位、累计/瞬时、关联方式、误读风险。
12. 为限速/丢包实验写一份可复现模板，要求包含版本、采样间隔和回归标准。
13. 写一个质量优化方案，明确提升目标、牺牲项、验证指标和回滚条件。
