# 第 11 周：FFmpeg 模块泛读

- 对应原表：第 25 周
- 重要性：B 常用掌握
- 主问题：遇到一个陌生 FFmpeg 行为时，如何快速找到代码入口？

## 教程章节

复习 [FFmpeg 命令行](../tutorial/05-ffmpeg-cli.md)、[FFmpeg API](../tutorial/08-ffmpeg-api.md) 和 [FFplay 源码模型](../tutorial/09-ffplay-model.md) 的模块边界与入口，再选一个函数做调用链追踪。

## 任务

建立 `ffmpeg`、`ffprobe`、`ffplay`、`libavformat`、`libavcodec`、`libavfilter` 的模块地图；选择一个具体函数做调用链追踪；记录版本差异和查资料路径。

## 工程产出

模块地图、一条函数调用链、源码阅读方法笔记、阶段复盘。

## 验收

能根据问题类型选择模块和入口，能用源码、日志和实验互相验证，不要求通读所有模块。
