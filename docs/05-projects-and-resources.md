# 项目、资源与工具

## 教程入口

完整的可阅读教程位于 [教程目录](tutorial/README.md)，每章都包含速读结论、核心原理、工程实践、常见故障和自测。跨章节复习、参考答案和版本基线见 [综合复习与检查清单](tutorial/13-review-and-checklists.md)。

## 工具顺序

先使用能直接观察结果的工具，再进入源码：

1. `ffprobe`：确认输入媒体实际包含什么。
2. `ffmpeg`：改变一个变量并观察输出。
3. Wireshark 或浏览器开发者工具：观察网络和状态。
4. C/C++ API：把一个命令拆成程序中的步骤。
5. FFplay/FFmpeg 源码：解释工具为什么这样工作。

## 资源选择原则

每个主题最多选一个主教程、一个官方文档和一个实验。遇到多个教程互相矛盾时，以可运行实验和官方文档为准，把差异记录在日志中。版本变化时在日志中写出工具版本，不要只复制没有版本号的命令。

推荐长期参考：

- FFmpeg 官方文档：命令行、filters、libavformat、libavcodec、libavfilter。
- WebRTC 官方文档和示例：API、协议概念和统计信息。
- RFC 3550：RTP/RTCP 基本定义。
- RFC 3984：H.264 over RTP。
- 浏览器 MDN：`RTCPeerConnection`、`getStats`、`RTCDataChannel`。

## 实验记录最小格式

```text
输入：文件/设备/网络条件
变量：只改变一个参数
命令或代码：可复制
预期：为什么这样预期
实际：输出、截图、日志
结论：参数变化影响了什么
下一步：一个可以验证的新问题
```

## 环境建议

Windows 可以使用 PowerShell、Visual Studio 或 MinGW、CMake 和 FFmpeg；Linux/macOS 使用系统包管理器或官方构建。先运行 `scripts/check_environment.ps1`，缺少 FFmpeg 时仍可完成第 1–4 周的基础实验和代码阅读。
