# 08 FFmpeg C/C++ API：把命令变成可维护的程序

- 对应周次：第 8 周
- 重要性：A+ 核心深学
- 主问题：如何把 FFmpeg 命令变成可维护、可诊断的 C++ 代码？
- 工程边界：重点是对象职责、生命周期、错误语义、send/receive 状态机和时间基转换；不要求封装完整播放器框架。

## 速读结论

FFmpeg API 的核心不是函数名，而是**对象生命周期 + 数据流状态机 + 错误路径**。命令行的每一步在 API 里都对应明确对象：`AVFormatContext` 打开/解复用，`AVCodecContext` 配置编码/解码，`AVPacket` 存压缩数据，`AVFrame` 存原始数据，`SwsContext`/`SwrContext` 做格式转换。

工程规则：

- 一个对象只有一个清晰的所有者；释放路径要和创建路径对称。
- `EAGAIN` 不是失败，而是“当前状态不能完成，请先消费另一侧或 flush”。
- EOF 不等于错误；flush 是把编解码器内部缓存取干净。
- time base 是整数时间戳的含义，跨模块必须转换。
- 错误信息必须用 `av_strerror` 转成可读文本，并记录阶段。

## 核心原理：典型对象

| 对象 | 数据形态 | 职责 | 失败边界 |
| --- | --- | --- | --- |
| `AVFormatContext` | 容器/流 | 打开输入或输出、解复用/复用 | 协议、头、权限、流信息 |
| `AVStream` | 单路流元数据 | codecpar、time_base、index | 流不存在、参数非法 |
| `AVCodecParameters` | 编码参数 | 描述 codec、宽高、采样率 | 参数集缺失或不兼容 |
| `AVCodecContext` | 编解码器状态 | 实际编解码配置和运行 | 不支持、参数越界、内存错误 |
| `AVPacket` | 压缩数据 | 在解复用和解码之间传递 | 引用计数、时间基、副作用数据 |
| `AVFrame` | 原始数据 | 在解码/滤镜/编码之间传递 | 内存、格式、stride、pts |
| `SwsContext` | 视频转换状态 | 缩放/像素格式转换 | 格式不支持、尺寸非法 |
| `SwrContext` | 音频转换状态 | 采样率/格式/layout 转换 | 参数非法、延迟缓冲 |
| `AVFilterGraph` | 处理图 | 连接多个 filter context | 格式协商失败、图无法配置 |

命令行中的“一步”在 API 中往往包含多次状态转换。比如解码不是“packet → frame”一次调用，而是 send/receive 循环加 flush，且可能一次 send 对应多帧输出。

## 核心原理：错误处理模型

FFmpeg 多数函数返回负值错误码，0 表示成功，正数有特殊含义。`EAGAIN` 在 send/receive API 中表示“现在不能继续”，必须按状态机处理。

常见错误来源：

- 打开失败：路径、协议、权限、网络。
- 查找流失败：stream index 错误或流不存在。
- 查找编码器失败：名称错误或构建未包含。
- 参数非法：分辨率、采样率、profile/level。
- 解码失败：输入损坏、参数集缺失、参考帧丢失。
- 编码失败：格式不兼容、码率/缓冲参数非法。
- 内存失败：frame buffer 不足或分配错误。

错误日志最小格式：

```text
stage | function | av_err2str(ret) | stream_index | pts | time_base | file:line
```

不要把 `av_err2str(ret)` 的结果保存到临时指针长期持有；它在某些实现中可能使用临时缓冲区。必要时使用 `av_strerror` 写入自己的缓冲区。

## 核心原理：读取与解码状态机

典型循环分为四段：

```text
av_read_frame → avcodec_send_packet → avcodec_receive_frame → flush
```

关键语义：

1. `av_read_frame` 从容器读取一个 packet，packet 的 time base 是 stream time base。
2. `avcodec_send_packet` 把 packet 交给解码器。成功后 packet 可以被解除引用；解码器可能复制或引用数据。
3. `avcodec_receive_frame` 可能返回：
   - 0：拿到一帧。
   - `EAGAIN`：需要更多输入。
   - `AVERROR_EOF`：解码器已 flush 完毕。
   - 负值：真实错误。
4. 输入 EOF 后发送 `nullptr` packet 进入 flush 模式，继续 receive 直到 EOF。

伪代码要体现“边读边取”，而不是“读完再解”：

```cpp
while (av_read_frame(fmt, packet) >= 0) {
    if (packet->stream_index != video_index) {
        av_packet_unref(packet);
        continue;
    }

    int ret = avcodec_send_packet(codec, packet);
    av_packet_unref(packet);
    if (ret < 0) { handle_error(ret); break; }

    while (true) {
        ret = avcodec_receive_frame(codec, frame);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
        if (ret < 0) { handle_error(ret); break; }
        process_frame(frame);
        av_frame_unref(frame);
    }
}

// flush
avcodec_send_packet(codec, nullptr);
while (avcodec_receive_frame(codec, frame) == 0) {
    process_frame(frame);
    av_frame_unref(frame);
}
```

工程陷阱：

- `send` 返回 `EAGAIN`：应先 receive，再重试 send。
- receive 循环内部没有 unref：下一帧可能复用引用，造成数据覆盖或内存增长。
- 忘记 flush：尾部帧丢失，帧数比 ffprobe 少。
- 把 packet pts 直接当 frame pts：time base 和 reorder 可能不同。

## 核心原理：time base 转换

`pts` 是整数，只有配合 `time_base` 才有意义。跨模块时必须转换：

```cpp
int64_t out_pts = av_rescale_q(in_pts, in_tb, out_tb);
```

需要舍入时使用 `av_rescale_q_rnd` 并明确舍入模式。手写乘法可能溢出，尤其在处理 90 kHz 时间基和长视频时。

还要区分：

- packet 的 time base：通常来自 `AVStream::time_base`。
- codec 内部 time base：部分解码器输出帧可能使用 `1/framerate` 或不同定义。
- muxer time base：写入输出前必须匹配目标 stream。

## 工程实践：生命周期表

| 资源 | 创建 | 释放 | 常见错误 |
| --- | --- | --- | --- |
| `AVFormatContext` | `avformat_open_input` | `avformat_close_input` / `avformat_free_context` | 只 close 不 free 或重复 free |
| codec context | `avcodec_alloc_context3` | `avcodec_free_context` | 打开失败未释放 |
| packet | `av_packet_alloc` | `av_packet_free` | 循环中不 unref |
| frame | `av_frame_alloc` | `av_frame_free` | 处理时不 unref |
| SwsContext | `sws_getContext` | `sws_freeContext` | 参数变化后未重建 |
| SwrContext | `swr_alloc_set_opts2` | `swr_free` | 未 flush 音频尾部 |
| filter graph | `avfilter_graph_alloc` | `avfilter_graph_free` | 图配置失败后未释放 |

建议使用 RAII 包装，但包装器必须明确：

- 谁拥有裸指针。
- 是否允许移动。
- unref 与 free 的区别。
- 失败路径是否自动释放。
- 析构顺序是否安全。

不要为了“现代 C++”把所有权关系藏起来；底层 C API 的生命周期仍然可见，才能排障。

## 实验：从打印流信息到解码一帧

分四个里程碑：

1. 打开输入并打印 stream index、codec、time base、宽高/采样率。
2. 读取前 10 个 packet，打印 pts、dts、flags、size。
3. 解码并打印前 3 帧的 pts、格式、宽高。
4. 处理 EOF 和 flush，统计输入 packet 数、输出 frame 数和错误数。

验证要求：

```text
ffprobe 帧数 vs 程序输出帧数
输入 duration vs 最后一帧 pts
packet 数和 frame 数是否符合预期关系
非法输入是否给出阶段化错误
```

故障注入：

- 空文件。
- 不存在 stream index。
- 关闭一个编码器的支持（或用不支持的 codec 名称）。
- 在 receive 返回 `EAGAIN` 时故意继续 receive，记录错误行为。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| 打开输入失败 | 路径、协议、错误码 | format | 用 av_strerror 打印阶段错误，核对权限和协议 |
| 解码无输出 | packet 数、stream index、send/receive 返回 | 状态机 | 确认 send 后 receive 循环和 flush |
| 尾部帧丢失 | frame 数、flush 日志 | flush | EOF 后 send nullptr 并 receive 到 EOF |
| 内存持续增长 | frame/packet unref、队列深度 | 引用管理 | 每轮处理后 unref，检查 RAII 所有权 |
| pts 错乱 | time base、pts、dts | 时间基 | 使用 av_rescale_q，日志打印源/目标 time base |
| 转换后花屏/杂音 | 格式、stride、layout | Sws/Swr | 核对输入输出格式、plane 和声道布局 |
| 程序退出崩溃 | 释放顺序、重复释放 | 生命周期 | 画资源生命周期表，逐个检查 owner |

## 自测

### 复述

1. `AVFormatContext`、`AVCodecContext`、`AVPacket`、`AVFrame` 分别负责什么？
2. `EAGAIN` 在 send/receive API 中表示什么？
3. 为什么 flush 是必需的？

### 解释

4. 为什么 `av_read_frame` 后仍要 receive 循环？
5. 为什么 packet pts 不能直接当 frame pts？
6. 为什么 `av_err2str` 不适合长期保存？
7. 为什么 RAII 不能掩盖底层所有权？

### 诊断

8. 程序帧数比 ffprobe 少 3 帧，如何定位？
9. decode 循环内存持续增加，列出三个检查点。
10. 编码输出 DTS 报错，如何判断是 time base 还是 B 帧问题？

### 设计

11. 设计一个安全的 `PacketOwner` / `FrameOwner` RAII 类型，说明移动语义和 unref 时机。
12. 为一个解码器类写错误处理规范：阶段、字段、日志格式和失败传播。
13. 设计一个单元测试，验证 `av_rescale_q` 在不同 time base 下的输出不溢出。
