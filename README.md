# Audio Video Learning Lab

这是一个以 C++、FFmpeg 和 WebRTC 为主线的音视频学习仓库。路线从原学习表的“音视频知识速成”开始，跳过 Live555，目标是用 16 周完成从基础概念到可解释、可调试、可展示的音视频项目。

仓库的学习方式是：每周一个主题，每天一次可验证的动手实验，每周留下代码、命令输出、问题复盘和一张架构图。学习记录应当和代码一起提交到 GitHub。

## 路线

| 阶段 | 周次 | 结果 |
| --- | --- | --- |
| 音视频基础 | 1–4 | 能解释采样、帧、时间戳、编码、封装、RTP/RTSP/RTMP/HLS，并完成基础媒体数据实验 |
| FFmpeg 实战 | 5–11 | 能用命令行和 C/C++ API 完成转码、转封装、滤镜、采集、推拉流，并读懂 FFplay 主循环 |
| WebRTC 实战 | 12–15 | 能解释信令、ICE、DTLS、SRTP、PeerConnection，并完成一个最小点对点通话实验 |
| 综合项目 | 16 | 完成“采集/处理/推流/播放/诊断”闭环，整理作品说明和面试复盘 |

## 从今天开始

1. 阅读 [教程入口](docs/tutorial/README.md)、[重要性分层与工程师视角](docs/00-priority-and-engineering.md)、[总路线图](docs/01-roadmap.md) 和 [学习方法](docs/00-study-method.md)。
2. 按 [第 1 周计划](docs/weeks/week-01.md) 学习 [教程第 1 章](docs/tutorial/01-media-data.md)，完成第一个 WAV 检查器实验。
3. 使用 [每日记录模板](logs/template.md) 写学习日志，每天提交一次小变更。
4. 每周结束后按照每周的“完成标准”验收，未通过的内容进入下一周的补强清单。

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\labs\01-av-foundation\Release\wav_inspector.exe path\to\sample.wav
```

Linux/macOS 的可执行文件通常位于 `build/labs/01-av-foundation/wav_inspector`。

## 仓库结构

```text
.
├── docs/                  # 总路线、阶段学习文档和每周计划
│   └── tutorial/          # 可直接阅读的 14 章教程正文
├── labs/                  # 可编译实验和后续 FFmpeg/WebRTC 实验
├── notes/                 # 概念卡片、源码阅读和故障复盘模板
├── projects/              # 阶段项目说明与验收清单
├── logs/                  # 每日、每周学习记录
├── scripts/               # 环境检查和辅助脚本
└── CMakeLists.txt
```

## 教程正文

[docs/tutorial/](docs/tutorial/README.md) 是可以直接阅读的教程，不再只是任务清单。每章统一包含速读结论、核心原理、工程实践、实验、常见故障和自测六部分，并按工程师路径展开：问题与边界 → 数据模型 → 机制原因 → 实现与观测 → 故障证据链 → 方案权衡。

| 章节 | 内容 | 重要性 |
| --- | --- | --- |
| [00 学习入口](docs/tutorial/00-getting-started.md) | 环境、工具顺序、实验记录模板 | B |
| [01 音视频数据基础](docs/tutorial/01-media-data.md) | 采样、PCM、像素格式、时间戳 | B/A |
| [02 协议与网络](docs/tutorial/02-protocols.md) | RTP/RTCP、RTSP、RTMP、HLS、TS/MP4 | A |
| [03 编码与封装](docs/tutorial/03-codecs-containers.md) | I/P/B 帧、GOP、PTS/DTS、转码 | A |
| [04 流媒体系统](docs/tutorial/04-streaming-architecture.md) | 管线、线程、队列、时钟、故障树 | B |
| [05 FFmpeg 命令行](docs/tutorial/05-ffmpeg-cli.md) | ffprobe、流映射、转封装、验证 | A |
| [06 FFmpeg 实时链路](docs/tutorial/06-ffmpeg-streaming.md) | 推流、录制、延迟、重连 | A |
| [07 滤镜与采集](docs/tutorial/07-filters-capture.md) | filtergraph、设备、格式协商 | B |
| [08 FFmpeg C/C++ API](docs/tutorial/08-ffmpeg-api.md) | 对象生命周期、错误码、flush | A+ |
| [09 FFplay 源码模型](docs/tutorial/09-ffplay-model.md) | 线程、队列、时钟、同步 | A |
| [10 WebRTC 建连与 API](docs/tutorial/10-webrtc-connection.md) | SDP、ICE、状态机、PeerConnection | A/B |
| [11 WebRTC 质量与安全](docs/tutorial/11-webrtc-quality.md) | DTLS/SRTP、getStats、网络优化 | A |
| [12 工程交付与排障](docs/tutorial/12-engineering-delivery.md) | 日志、测试、复现、交付 | A |
| [13 综合复习与检查清单](docs/tutorial/13-review-and-checklists.md) | 章节模板、参考答案、综合题 | A |

16 周与章节的对应关系见 [总路线图](docs/01-roadmap.md)。

## 记录规则

提交信息采用 `类型(周次): 内容` 格式，例如：

```text
study(week-01): parse RIFF and WAV fmt chunks
note(week-02): explain PTS and DTS with an example
fix(week-05): correct ffmpeg pixel format command
review(week-11): summarize ffplay packet queue
```

每条学习记录至少写清楚：做了什么、产出了什么、遇到了什么、下一步是什么。完整规范见 [GitHub 工作流](docs/06-github-workflow.md)。

仓库已关联 <https://github.com/yiqi-7/audio-video-engineering-lab>；日常提交、推送和安全保存 Token 的方法见 [GitHub 上传指南](docs/github-push-guide.md)。

## 范围说明

Live555 原计划第 26–28 周已从路线中移除。RTSP、RTP、流媒体服务器和传输问题仍会通过 FFmpeg、协议分析和 WebRTC 学习覆盖。未来如果工作目标明确需要 Live555，再单独开一个专题分支。
