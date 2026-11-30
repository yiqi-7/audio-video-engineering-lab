# 第 8 周：FFmpeg C/C++ API

- 对应原表：第 22 周
- 重要性：A+ 核心深学
- 主问题：如何把 FFmpeg 命令变成可维护、可诊断的 C++ 代码？

## 教程章节

[FFmpeg C/C++ API](../tutorial/08-ffmpeg-api.md) 覆盖对象生命周期、send/receive 状态机、`EAGAIN`/EOF/flush 语义和 time base 转换。

## 必须掌握

`AVFormatContext`、`AVCodecContext`、`AVPacket`、`AVFrame`、`SwsContext`、`SwrContext` 的职责、所有权、生命周期和错误路径。

## 任务

1. 写程序打开媒体并打印流信息。
2. 读取 packet，解码出 frame，并正确处理 flush 和 EOF。
3. 为每个资源写清楚创建者、释放者和失败清理路径。
4. 对非法输入、缺失流和内存错误做可读的错误处理。

## 工程产出

C++ API 最小程序、调用链图、资源生命周期表、错误处理说明。

## 验收

能在没有复制完整框架的情况下写出最小 API 程序，能解释 packet/frame 的边界，能证明资源不会泄漏，能用日志定位失败阶段。
