# 第 9 周：FFplay 源码——入口、线程与 Packet Queue

- 对应原表：第 23 周
- 重要性：A 核心深学
- 主问题：播放器如何让读取、解码和播放并行推进？

## 教程章节

[FFplay 源码模型](../tutorial/09-ffplay-model.md) 给出线程、PacketQueue/FrameQueue、serial 和源码阅读顺序，并说明如何固定 FFmpeg commit。

## 任务

沿着入口、事件循环、读取线程、packet queue 和 decoder 路径阅读。每次只追一个对象，记录创建、写入、读取、阻塞、唤醒和释放位置。

## 工程产出

线程关系图、Packet Queue 状态图、一条从输入到 decoder 的调用链、一次源码问题复述。

## 验收

能解释为什么需要队列和条件变量，能指出关闭和 EOF 的处理，能从源码路径推断某类卡顿可能发生在哪里。
