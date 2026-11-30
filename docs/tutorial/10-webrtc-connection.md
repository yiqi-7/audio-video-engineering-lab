# 10 WebRTC 建连与 API：两个端点如何在未知网络中相遇

- 对应周次：第 12–13 周
- 重要性：A 建连深学，B API 常用掌握
- 主问题：两个浏览器如何在不知道对方网络拓扑时建立媒体连接？
- 工程边界：重点是信令、Offer/Answer、SDP、ICE/STUN/TURN、状态和对象边界；不实现完整 SFU 或浏览器底层。

## 速读结论

WebRTC 把问题拆成两半：**信令负责交换“我想怎么连”，ICE 负责找到“实际能走的路”，媒体在 DTLS/SRTP 保护下传输**。信令服务器不是媒体服务器；SDP 不是配置文件；ICE candidate 不是最终地址列表，而是候选路径。

工程判断链：

```text
getUserMedia → RTCPeerConnection → createOffer/Answer → setLocal/RemoteDescription
→ ICE gathering/candidate 交换 → connection state → DTLS → 媒体流动
```

判断原则：

- `signalingState`、`iceConnectionState`、`iceGatheringState`、`connectionState` 代表不同阶段，不能混用。
- 信令失败看 Offer/Answer 交换；ICE 失败看 candidate 和连通性检查；媒体失败看 track/transceiver 和 stats。
- glare（双方同时 offer）不是浏览器 bug，而是信令设计问题。
- TURN 不是“服务器一定转发媒体”，而是在直连/P2P 不可用时提供中继候选。

## 核心原理：建连时序

典型完美协商时序：

1. A 创建 `RTCPeerConnection`，添加本地 track/transceiver。
2. A `createOffer()`，得到 SDP。
3. A `setLocalDescription(offer)`，开始 gathering ICE candidates。
4. 信令服务器把 offer 发给 B。
5. B `setRemoteDescription(offer)`。
6. B `createAnswer()`，`setLocalDescription(answer)`。
7. 信令把 answer 发回 A，A `setRemoteDescription(answer)`。
8. 双方交换 ICE candidate。
9. ICE 连通性检查选择路径。
10. DTLS 握手建立安全上下文，SRTP 传输媒体。

工程要点：

- `setLocalDescription` 后才会开始生成 candidate；过早发送 candidate 会丢失。
- candidate 可以 trickle 逐个发送，也可以等 gathering 完成后统一发送。
- 如果 answer 到达前收到 candidate，需要缓存，等 remote description 设置后再 add。
- `onnegotiationneeded` 表示需要重新协商，常用于添加/移除 track 后再发起 offer。

## 核心原理：SDP 和信令

SDP 描述媒体能力和传输参数。工程上不必背完整格式，但要读懂关键行：

- `m=audio` / `m=video`：媒体类型、端口、协议、payload type。
- `a=rtpmap`：payload type 到 codec/采样率的映射。
- `a=sendrecv` / `sendonly` / `recvonly` / `inactive`：方向。
- `a=group:BUNDLE`：多路媒体复用同一传输通道。
- `a=rtcp-mux`：RTP/RTCP 复用。
- `a=ice-ufrag` / `a=ice-pwd`：ICE 短连接认证信息。
- `a=fingerprint`：DTLS 证书指纹。
- `a=candidate`：ICE 候选地址。

信令服务器负责可靠传递 offer/answer/candidate，并管理房间、成员和权限。它不参与 RTP 媒体转发，除非你额外实现 SFU/MCU。

### glare 与完美协商

双方同时发起 offer 会产生 glare。解决方式：

- 简单方案：约定一方只回答、不主动 offer。
- 健壮方案：实现 perfect negotiation，双方都能处理 collision，通过 polite/impolite 角色回滚本地 offer。

不处理 glare 的典型表现是 `setRemoteDescription` 报状态错误，或者双方都认为自己在等待 answer。

## 核心原理：ICE、STUN、TURN

ICE 目标是找到一条双方都能走通的路径。候选类型：

- **host**：本机局域网地址。
- **srflx**：通过 STUN 发现的公网映射地址。
- **relay**：通过 TURN 服务器中继的地址。

STUN 只告诉端点“你在公网看来是什么地址”，不转发媒体。TURN 提供中继，用于对称 NAT、严格防火墙或 UDP 被封的场景，代价是服务器带宽和延迟。

ICE 连通性检查会按优先级尝试 candidate pair。最终选中的路径可能不是最低延迟路径，而是当前可用的最佳路径；网络变化后 ICE 可能重新选择。

工程配置要点：

- 只配 STUN：多数家庭网络可用，企业网络可能失败。
- 配 TURN：提高成功率，但需要鉴权、带宽、地域和成本规划。
- candidate 交换必须及时；gathering 完成后才发 candidate 会显著增加首帧时间。

## 工程实践：API 边界与状态机

### 对象边界

- `getUserMedia`：获取本地媒体 track，失败常见于权限或设备不存在。
- `RTCPeerConnection`：管理连接、收发 track、统计和状态。
- `MediaStreamTrack`：单路音频/视频轨道，有 enabled、ended、readyState。
- `RTCRtpTransceiver`：描述一路 RTP 收发方向和 codec 能力。
- `RTCDataChannel`：基于 SCTP 的数据通道，常用于信令之外的可控数据。

对象所有权要清楚：

- stop track 不会自动关闭 peer connection。
- close peer connection 不会自动释放所有外部 UI/定时器/信令监听。
- addTrack 后仍要跟踪本地 track 的生命周期。
- transceiver 的 direction 决定能否收/发，不能只看有没有 track。

### 状态机

不同状态回答不同问题：

| 状态 | 回答的问题 |
| --- | --- |
| `signalingState` | Offer/Answer 协商到哪一步 |
| `iceGatheringState` | candidate 收集是否完成 |
| `iceConnectionState` | ICE 路径是否连通/失败/断开 |
| `connectionState` | 整体连接是否可用 |
| `peerConnectionState` | 更新版整体状态（按浏览器支持） |

不要只监听一个状态。连接失败可能是 ICE 没路径、DTLS 没完成、track 方向不对或媒体被浏览器阻止。

## 实验：最小双页面通话

1. 用一个极简信令服务器（WebSocket）连接两个页面。
2. 页面 A/B 各自 `getUserMedia` 并显示本地预览。
3. 实现 Offer/Answer 交换和 trickle ICE candidate。
4. 记录以下日志：

```text
timestamp | role(A/B) | signalingState | iceGatheringState | iceConnectionState
| connectionState | candidate type | selected pair | error
```

5. 验证场景：

- 正常双端连接。
- B 晚加入房间。
- 一方刷新页面。
- 双方同时点击发起（观察 glare）。
- 关闭摄像头权限。

6. 每个场景输出一张时序图，标出失败发生在哪一步。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| 一直 `connecting` | candidate、ICE state、selected pair | ICE | 检查 STUN/TURN、防火墙、candidate 是否送达 |
| `setRemoteDescription` 报状态错 | signalingState、是否双方 offer | 信令/glare | 实现排队或 perfect negotiation |
| 连接成功但无远端画面 | track、transceiver direction、mute 状态 | 媒体协商 | 检查 m 行方向、track 是否添加、stats 是否收到字节 |
| 本地预览正常远端黑屏 | bytesSent/bytesReceived、framesDecoded | 媒体路径 | 判断是没发、没收还是没解码 |
| 刷新后旧连接残留 | close、track stop、房间状态 | 生命周期 | 明确 close、清理监听和 UI 状态 |
| 企业网络失败 | candidate 类型、TURN 是否使用 | NAT/防火墙 | 配置 TURN over TCP/TLS 并记录中继路径 |
| DataChannel 不通 | state、SCTP、 negotiated 标志 | 数据通道 | 确认创建方/接收方与 negotiated 配置一致 |

## 自测

### 复述

1. 信令服务器和媒体路径的职责分别是什么？
2. Offer/Answer 的基本流程是什么？
3. STUN 和 TURN 的区别是什么？

### 解释

4. 为什么 `setLocalDescription` 才开始收集/发送 candidate？
5. 为什么 glare 是信令设计问题？
6. 为什么 SDP 中的 direction 会导致“有连接无画面”？
7. 为什么连接成功不等于媒体成功？

### 诊断

8. 两端一直 `connecting`，按什么顺序收集证据？
9. 远端没有画面但 stats 显示 bytesReceived 增长，下一步查什么？
10. 双方同时发起 offer 后状态异常，如何定位？

### 设计

11. 设计一个最小信令协议：房间、成员、offer/answer、candidate、错误和心跳。
12. 为一个 WebRTC Demo 写生命周期表：track、peer connection、data channel、监听器和定时器。
13. 设计一个 TURN 可用性验证实验，记录候选类型、路径和延迟代价。
