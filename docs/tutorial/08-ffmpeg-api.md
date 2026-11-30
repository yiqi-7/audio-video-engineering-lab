# 08 FFmpeg C/C++ API：从命令进入产品代码

- 对应周次：第 8 周
- 重要性：A+ 核心深学
- 主问题：如何把 FFmpeg 的处理步骤写成资源清楚、错误可诊断的 C++ 程序？

## 速读结论

FFmpeg API 的难点不只是函数名，而是对象生命周期、所有权、循环语义、错误码和时间戳。典型读取链路是：打开输入 → 读取流信息 → 找到 decoder → 打开 codec → 读 packet → 发送 packet → 接收 frame → 处理 EOF/flush → 释放资源。

`AVPacket` 通常承载压缩数据，`AVFrame` 承载解码后的音视频数据。发送和接收是有缓冲的：一次 `avcodec_send_packet` 不一定对应一次 `avcodec_receive_frame`。

## 核心原理：典型对象

- `AVFormatContext`：容器和输入输出格式上下文。
- `AVStream`：容器中的一条流及其参数、时间基。
- `AVCodecContext`：编码器/解码器状态和参数。
- `AVPacket`：压缩数据包，带 PTS/DTS、duration 等。
- `AVFrame`：解码/编码前后的帧，带格式、尺寸、采样信息和时间戳。
- `SwsContext`：视频像素格式/尺寸转换。
- `SwrContext`：音频重采样、格式和布局转换。
- `AVFilterGraph` / `AVFilterContext`：滤镜图、节点、输入输出 pad 和格式协商。

API 处理通常还需要 `av_packet_rescale_ts` 或 `av_rescale_q` 在 demux、codec、filter 和 muxer 的 time base 之间转换。视频像素格式或尺寸变化使用 `SwsContext`，音频采样率、样本格式或声道布局变化使用 `SwrContext`；两者不是可互换的“格式转换函数”。

## 核心原理：错误处理模型

FFmpeg 常返回负数错误码。不要只打印整数，使用 `av_strerror` 转换为可读字符串，并把阶段、流索引、文件和关键参数写入日志。

```cpp
char error_buffer[AV_ERROR_MAX_STRING_SIZE]{};
av_strerror(error_code, error_buffer, sizeof(error_buffer));
std::cerr << "open input failed: " << error_buffer << '\n';
```

常见语义：

- `AVERROR(EAGAIN)`：当前还不能取到结果，继续提供输入或稍后重试。
- `AVERROR_EOF`：输入或编码器已经结束；不是普通的瞬时错误。
- 其他负值：参数、I/O、格式、解码或资源问题，需要结合上下文判断。

不要把 `EAGAIN` 当成失败退出，也不要把 EOF 当成崩溃。发送/接收循环必须分别处理。

## 核心原理：读取与解码循环

```cpp
open_input(&format_ctx, path);
find_stream_info(format_ctx);
find_decoder(video_stream);
open_codec(&codec_ctx, codec);

while (read_frame(format_ctx, packet) >= 0) {
    if (packet->stream_index != video_index) {
        unref(packet);
        continue;
    }

    send_packet(codec_ctx, packet);
    while (true) {
        ret = receive_frame(codec_ctx, frame);
        if (ret == EAGAIN || ret == EOF) break;
        if (ret < 0) fail("decode");
        process(frame);
    }
    unref(packet);
}

send_packet(codec_ctx, nullptr); // flush
while (receive_frame(codec_ctx, frame) == 0) process(frame);
free_all();
```

实际代码还要检查每次返回值、处理音频和视频流、转换时间基，并使用项目版本对应的 API。不要把这段伪代码直接当成完整生产实现。

## 工程实践：生命周期表

| 对象 | 创建 | 使用 | 释放 |
| --- | --- | --- | --- |
| format context | `avformat_open_input` | 读包、读流信息 | `avformat_close_input` |
| codec context | `avcodec_alloc_context3` | send/receive | `avcodec_free_context` |
| packet | `av_packet_alloc` | 读包、发送 | `av_packet_unref/free` |
| frame | `av_frame_alloc` | 接收、处理 | `av_frame_unref/free` |
| 转换上下文 | `sws_getContext`/`swr_alloc` | 格式转换 | 对应 free 函数 |

工程上把资源封装进 RAII wrapper，或者至少采用单一 cleanup 路径，避免错误分支泄漏。

## 实验：从打印流信息到解码一帧

先完成仓库中的“打开文件并打印流信息”，再增加一个解码步骤。每次增加一个对象和一个错误分支。用损坏文件、无视频文件和权限错误验证日志。

## 常见故障

- **只收到一个 frame**：错误理解 send/receive 一对一关系。
- **结尾丢帧**：没有 flush decoder。
- **崩溃在 free**：所有权重复释放、未初始化或混用旧 API。
- **时间错乱**：忽略 `AVStream::time_base`，直接比较不同时间基的整数。
- **偶发 EAGAIN 被当成错误**：没有按状态机处理解码器输入输出。

## 自测

1. `AVPacket` 和 `AVFrame` 的边界是什么？
2. 为什么一次 send 不一定对应一次 receive？
3. `EAGAIN` 和 EOF 分别应该怎样处理？
4. 如何设计 FFmpeg 对象的所有权？
5. 为什么日志中要同时记录流索引和 time base？
