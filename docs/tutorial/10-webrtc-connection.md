# 10 WebRTC 建连与 API：从信令到媒体轨道

- 对应周次：第 12–13 周
- 重要性：第 12 周 A，第 13 周 B
- 主问题：两个浏览器如何在不知道对方网络拓扑时建立安全媒体连接？

## 速读结论

WebRTC 的连接建立可以拆成三条线：信令交换会话描述，ICE 找到可用网络路径，DTLS/SRTP 建立并保护媒体传输。信令服务器通常只转发 Offer、Answer 和 candidate，不必承载媒体。

`RTCPeerConnection` 管理连接、协商、传输和媒体轨道；`getUserMedia` 获取本地设备轨道；`RTCDataChannel` 传输应用数据。对象边界和状态变化比 API 名称更重要。

## 核心原理：建连时序

```text
呼叫方                         被呼叫方
  | -- createOffer ------------> |
  | -- setLocalDescription ----> |
  | -- signal offer ------------>|
  | <----------- signal answer --|
  | <----------- ICE candidate --|
  | -- ICE candidate -----------> |
  | ===== ICE connectivity ===== |
  | ===== DTLS/SRTP media ====== |
```

实际 candidate 可能在 Offer/Answer 之后异步到达。生产信令要处理 candidate 缓存、连接关闭、重复消息、超时和重连，而不是只处理理想顺序。

## 核心原理：SDP 和信令

SDP 描述媒体方向、编解码、payload type、候选相关信息和协商参数。工程阅读时重点看 `m=` 行、方向属性、codec、BUNDLE、`rtcp-mux` 和媒体 MID。它不是媒体数据，也不是完整的鉴权系统。信令层要定义消息类型、会话 ID、发送方、版本、超时和错误响应。

当两端同时创建 Offer 时会出现 glare；生产实现要使用完美协商模式、回滚或明确的发起方规则。`negotiationneeded` 可能连续触发，不能把每次触发都当成可以立即发送的新 Offer。

工程上不要把任意 SDP 文本无条件信任地拼接到命令或日志中；需要限制大小、校验会话归属和防止注入。

## 核心原理：ICE、STUN、TURN

ICE 收集候选地址并进行连通性检查：

- host：本机地址。
- server reflexive：通过 STUN 发现的公网映射地址。
- relay：TURN 中继地址。

直连失败不一定是代码逻辑错误，可能是 NAT、企业网络或防火墙限制。TURN 能提高可达性，但会增加服务器带宽和成本。

## 工程实践：常用 API 的边界

```javascript
const stream = await navigator.mediaDevices.getUserMedia({video: true, audio: true});
const pc = new RTCPeerConnection({iceServers: [...]});
for (const track of stream.getTracks()) pc.addTrack(track, stream);
pc.onicecandidate = event => signal({type: 'candidate', candidate: event.candidate});
pc.ontrack = event => remoteVideo.srcObject = event.streams[0];
```

这段代码展示关系，不是完整生产信令实现。必须处理权限拒绝、设备不存在、track 结束、连接关闭和远端流替换。

`RTCDataChannel` 有自己的可靠性、顺序和拥塞语义；不要把大文件或高频控制消息无节制地塞入媒体通道。

## 工程实践：状态机

至少观察：`signalingState`、`iceGatheringState`、`iceConnectionState`、`connectionState`。状态机比单个 `ontrack` 回调更能说明连接卡在哪里。

## 实验：最小双页面通话

做一个最小双页面实验：

1. 获取摄像头/麦克风权限。
2. 创建 PeerConnection 并添加 track。
3. 通过手工复制或本地信令交换 Offer/Answer。
4. 保存 ICE candidate 和状态变化。
5. 关闭设备、拒绝权限或使用错误 STUN/TURN，记录失败状态。

## 常见故障

- **没有 candidate**：权限、ICE server、网络或候选收集时机。
- **有 candidate 但 checking 失败**：NAT、防火墙、地址不可达或 TURN 配置。
- **连接 connected 但无远端画面**：track 协商、方向、编码能力或渲染问题。
- **重复触发协商**：同时修改 transceiver/track，没有处理协商队列。

## 自测

1. 信令服务器是否必须转发媒体？为什么？
2. STUN 和 TURN 的职责有什么区别？
3. Offer/Answer 和 ICE candidate 为什么可能异步？
4. `RTCPeerConnection`、track、DataChannel 分别管理什么？
5. 根据连接状态，如何判断问题卡在收集、检查还是媒体建立？
