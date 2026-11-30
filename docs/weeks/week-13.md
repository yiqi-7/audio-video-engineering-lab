# 第 13 周：PeerConnection、DataChannel 与媒体 API

- 对应原表：第 30 周
- 重要性：B 常用掌握
- 主问题：WebRTC API 中的对象如何协作，谁拥有媒体轨道？

## 教程章节

[WebRTC 建连与 API](../tutorial/10-webrtc-connection.md) 的 API 边界、状态机和最小双页面实验部分。

## 任务

练习 `getUserMedia`、`RTCPeerConnection`、track、transceiver、`RTCDataChannel`；记录对象创建和销毁；完成视频轨道与数据通道实验。

## 工程产出

API 关系图、最小浏览器 Demo、对象生命周期表、权限和设备失败复盘。

## 验收

能说明媒体轨道、连接和数据通道的职责边界，能处理权限拒绝、设备不存在和连接关闭等常见路径。
