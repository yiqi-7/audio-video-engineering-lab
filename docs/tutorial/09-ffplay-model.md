# 09 FFplay 源码模型：线程、队列、时钟和同步

- 对应周次：第 9–10 周
- 重要性：A 核心深学
- 主问题：播放器如何让读取、解码和播放并行推进，并决定何时显示哪一帧？
- 工程边界：固定一个 FFmpeg 版本阅读核心路径；目标是建立可验证的源码模型，不要求通读所有模块。

## 速读结论

FFplay 的价值不在于代码短，而在于它把播放器的核心矛盾暴露得很清楚：输入速度、解码速度、音频消费速度和视频显示速度并不一致。它用线程解耦，用队列吸收差异，用时钟决定播放节奏，用 serial 处理 seek 和队列切换。

源码模型：

```text
read_thread（解复用）
   ↓ AVPacketQueue
video/audio decoder thread
   ↓ AVFrameQueue
audio callback / video_refresh
   ↓
设备输出 + 时钟反馈
```

阅读方法：**先追一个对象，再追一条状态变化**。不要一上来逐行读 `ffplay.c`；先问 packet 在哪里入队、谁出队、谁释放，EOF/seek/error 如何传播。

## 工程实践：版本固定

源码阅读必须固定版本，否则函数名、字段和结论会漂移：

```bash
git clone https://git.ffmpeg.org/ffmpeg.git
cd ffmpeg
git rev-parse HEAD
git checkout <commit>
```

实验记录要写：

```text
FFmpeg commit
编译配置
ffplay 版本输出
操作系统和 SDL 版本
使用的测试媒体
```

不要在报告里只写“FFplay 某个版本”；同一个函数名在不同版本可能语义不同。

## 核心原理：建议源码阅读顺序

1. `main` / 初始化：参数、全局状态、窗口和线程创建。
2. `read_thread`：打开输入、查找流、读取 packet、分发到队列、处理 seek/EOF。
3. `PacketQueue`：入队、出队、阻塞、唤醒、serial、abort。
4. decoder thread：从 packet queue 取包，send/receive，写入 frame queue。
5. `FrameQueue`：帧存储、读者/写者索引、引用释放。
6. audio callback：按设备需求消费音频样本，更新音频时钟。
7. `video_refresh`：根据时钟选择显示帧、计算延迟、丢帧或重复帧。
8. `Clock`：主时钟、外部时钟、音视频同步策略。

每读一个函数，记录：

```text
输入对象
输出对象
持有哪些锁
在哪个线程运行
可能阻塞在哪里
失败/EOF/seek 时做什么
```

## 核心原理：队列为什么必要

队列解决速度不匹配：

- 网络/文件读取可能一阵快一阵慢。
- 解码可能耗时波动。
- 音频设备按固定节奏消费，不能等 UI 线程。
- 视频渲染受显示刷新率限制。

但队列也引入：

- 延迟：数据排队等待。
- 内存：无界队列会持续增长。
- 状态：seek/EOF/error 后旧数据必须失效。
- 同步：audio/video 队列长度不同会影响音画关系。

PacketQueue 和 FrameQueue 的边界不同：

| 队列 | 存什么 | 主要风险 |
| --- | --- | --- |
| PacketQueue | 压缩 packet | 时间戳、关键帧、seek 后旧包 |
| FrameQueue | 解码后 frame | 显示顺序、引用生命周期、显示时机 |

serial 是处理 seek/队列切换的重要机制：不同队列或 frame 上的 serial 不一致时，播放器要丢弃旧数据，避免播放 seek 前的内容。

## 核心原理：时钟与同步

### 主时钟选择

FFplay 常见同步模式：

- 以音频时钟为主：最常用，因为音频设备持续消费样本。
- 以视频时钟为主：特殊场景。
- 以外部时钟为主：用于同步到外部主源。

核心问题不是“哪个时钟准”，而是“谁作为播放进度基准”。一旦基准确定，另一路流要追它。

### 视频刷新决策

`video_refresh` 要回答：

1. 当前帧的 PTS 转成秒是多少？
2. 当前时钟是多少？
3. 下一帧是否该显示？
4. 若视频超前，是等待还是重复上一帧？
5. 若视频落后，是立即显示还是丢帧？
6. 帧的 serial 是否与当前播放序列一致？

工程含义：

- “丢帧”是同步策略的正常结果，不是异常。
- 时间戳异常会导致错误丢帧或长时间等待。
- 队列长度影响同步恢复速度；缓冲太小易卡顿，太大易延迟。

### 如何判断问题位置

| 观察 | 更可能的位置 |
| --- | --- |
| packet queue 空、decode 等待 | 读取/网络 |
| packet queue 满、frame queue 空 | 解码慢 |
| frame queue 增长、视频落后 | 渲染慢或同步策略等待 |
| 音频正常、视频频繁丢帧 | 视频 PTS 或时钟差 |
| seek 后短暂播放旧画面 | serial/队列清理问题 |

## 实验：可验证的同步行为

1. 固定 FFmpeg commit，编译并运行 ffplay。

```bash
ffplay -sync audio sample.mp4
ffplay -sync video sample.mp4
ffplay -sync ext sample.mp4
```

2. 生成不同帧率和时间戳媒体：

```bash
ffmpeg -f lavfi -i testsrc2=size=640x360:rate=5 -t 10 lowfps.mp4
ffmpeg -f lavfi -i testsrc2=size=640x360:rate=30 -t 10 highfps.mp4
```

3. 观察并记录：

- 启动时首帧等待。
- seek 后是否播放旧帧。
- 不同 `-sync` 模式下丢帧和延迟表现。
- 暂停/恢复后时钟是否继续正确推进。

4. 源码对照实验：

- 在 `read_thread` 找到 seek 请求处理，记录它如何清空/标记队列。
- 在 `video_refresh` 找到丢帧条件，解释哪几个变量共同决定丢帧。
- 在 audio callback 找到更新音频时钟的位置，说明音频设备实际采样数如何影响时钟。

5. 输出报告必须包含 commit、函数路径、观测日志和结论，而不是只贴代码。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| 播放一直卡在首帧 | packet/frame queue、首帧类型、时钟初值 | 队列/时间戳 | 确认首帧是否可显示，clock 是否启动 |
| seek 后播放旧画面 | serial、队列清理、PTS 范围 | 状态管理 | 检查旧 packet/frame 是否被标记为过期 |
| 音画逐渐不同步 | audio clock、video diff、队列深度 | 时钟 | 记录时间序列，判断跳变还是累积漂移 |
| 视频频繁丢帧 | PTS、frame rate、sync 模式、渲染耗时 | 同步/渲染 | 对比显示间隔和实际帧率 |
| 退出卡死 | abort、条件变量、等待点 | 控制流 | 检查每个阻塞线程是否能被唤醒 |
| 不同版本源码结论不一致 | commit、函数签名、字段 | 版本漂移 | 回到固定 commit 重新验证 |

## 自测

### 复述

1. read_thread、packet queue、decoder、frame queue 和渲染线程分别做什么？
2. PacketQueue 和 FrameQueue 存的对象的什么不同？
3. serial 在播放器里解决什么问题？

### 解释

4. 为什么播放器需要队列，而不是边读边播？
5. 为什么音频常作为主时钟？
6. 为什么丢帧不是异常？
7. 为什么源码报告必须写 commit？

### 诊断

8. 播放 5 分钟后音画漂移，列出三个证据和定位顺序。
9. seek 后短暂出现旧画面，如何判断是队列还是 serial 问题？
10. 退出时线程卡住，如何按等待点排查？

### 设计

11. 设计一个实验证明“队列越大延迟越高但卡顿更少”。
12. 为一个播放器画时钟关系图，标出音频时钟、视频时钟、外部时钟和同步调整方向。
13. 写一份源码阅读模板，要求每个函数都记录线程、锁、阻塞点和失败路径。
