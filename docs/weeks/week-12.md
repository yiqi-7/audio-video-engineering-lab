# 第 12 周：WebRTC 原理、信令与连接建立

- 对应原表：第 29 周
- 重要性：A 核心深学
- 主问题：两个浏览器如何在不知道对方网络拓扑时建立媒体连接？

## 教程章节

[WebRTC 建连与 API](../tutorial/10-webrtc-connection.md) 覆盖 Offer/Answer、SDP、ICE/STUN/TURN、glare 和连接状态机。

## 任务

掌握 Offer/Answer、SDP、信令、ICE candidate、STUN/TURN 和连接状态；完成一个最小浏览器实验，保存时序和状态变化。

## 工程产出

Offer/Answer/ICE 时序图、信令消息样例、连接状态日志、一次连接失败复盘。

## 验收

能区分信令服务器与媒体路径，能解释 ICE 检查和候选地址，能从状态变化判断连接卡在哪一步。
