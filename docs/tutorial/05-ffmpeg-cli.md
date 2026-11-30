# 05 FFmpeg 命令行：先把媒体事实看清楚

- 对应周次：第 5 周
- 重要性：A 核心深学
- 主问题：如何用最少的命令确认媒体事实，并安全地改变它？
- 工程边界：重点是流选择、选项作用域、时间戳验证和失败定位；不要求记住所有滤镜和编码器参数。

## 速读结论

`ffprobe` 回答“输入是什么”，`ffmpeg` 回答“如何转换”，日志和验证命令回答“在哪一步失败、输出是否真的正确”。工程顺序必须是：**探测 → 明确选择 → 执行 → 独立验证**。

FFmpeg 命令的核心对象是：

```text
input → input streams → filtergraph → encoders → output streams → muxer → output
```

`-map` 明确选择流；`-c copy` 只复制压缩数据；不写 `-c copy` 时，FFmpeg 会为输出格式选择编码器，可能无意中转码。选项有作用域：输入选项放在输入前，输出选项放在对应输出前。

判断原则：

- 先 `ffprobe`，再写转换命令，不要先猜。
- 生产脚本使用显式 `-map`，不要依赖自动选择。
- 命令退出码为 0 只表示过程完成，不代表业务结果正确。
- 时间戳、时长、流数量、解码错误必须独立验证。

## 核心原理：探测

### ffprobe 回答哪些事实

```bash
ffprobe -v error -show_format -show_streams input.mp4
ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,width,height,r_frame_rate,time_base input.mp4
ffprobe -v error -select_streams a:0 -show_entries stream=codec_name,sample_rate,channels,channel_layout input.mp4
```

重点字段：

- format：`format_name`、`duration`、`size`、`bit_rate`。
- stream：`index`、`codec_type`、`codec_name`、`profile`、`width/height`、`sample_rate`、`channels`。
- time：`time_base`、`start_time`、`duration`、`nb_frames`。
- 边界：字幕、数据流、多音频轨、旋转矩阵、HDR/色彩元数据。

机器读取时使用 JSON：

```bash
ffprobe -v error -of json -show_format -show_streams input.mp4
```

工程要点：`ffprobe` 的输出是“声明的事实”，不是“验证过的事实”。文件头可以撒谎，数据也可能损坏，所以要配合解码检查。

## 核心原理：流选择与处理

### 明确选择，而不是让工具猜

```bash
ffmpeg -i input.mkv -map 0:v:0 -map 0:a:1 -c copy output.mp4
ffmpeg -i input.mkv -map 0:v:0 -map 0:a:0 \
  -c:v libx264 -preset medium -crf 23 \
  -c:a aac -b:a 128k output.mp4
ffmpeg -i input.mp4 -vn -c:a pcm_s16le output.wav
ffmpeg -i input.mp4 -map 0 -c copy output.mkv
```

`-map 0:v:0 -map 0:a:1` 表示取第 0 个输入的第一路视频和第二路音频。`-vn/-an` 是排除，不如显式 `-map` 稳定。多输入、多输出时，自动选择规则很容易产生“我以为它会选这条流”的错误。

### 转封装与转码的边界

`-c copy` 表示复制压缩 packet，不重新编码；速度快、无代际质量损失，但要求目标容器支持当前编码和参数集格式。编码不兼容、像素格式不匹配、time base 不合法时，复制会失败。

重新编码会经历解码 → 可选滤镜 → 编码 → 封装。它可以改变编码、分辨率、码率和像素格式，代价是 CPU 和质量损失。工程上先用复制，只有复制不能满足目标时才转码。

### 时间与选项作用域

时间相关选项必须用实验验证：

- 输入侧 `-ss`：通常先 seek 再解码，快但精度取决于关键帧和容器索引。
- 输出侧 `-ss`：通常解码并丢弃到目标时间，精确但更慢。
- `-copyts`：保留输入时间戳。
- `-start_at_zero`：在特定场景下把起点平移到零。
- `-avoid_negative_ts`、帧同步策略和 muxer 行为都会改变输出时间戳。

选项作用域决定它作用于谁：

```text
ffmpeg [input_options] -i INPUT [output_options] OUTPUT
ffmpeg [input1_options] -i INPUT1 [input2_options] -i INPUT2 [output_options] OUTPUT
```

把输出选项写在输入前，或把某个输出的参数写到另一个输出前，是多输出命令最常见的错误。

## 工程实践：验证输出

输出不是“命令成功返回”就算正确。至少做两类验证：

```bash
ffprobe -v error -show_streams -show_format output.mp4
ffmpeg -v error -i output.mp4 -f null -
```

第二条命令会读取并解码到空输出，适合发现损坏、解码失败和时间戳问题。更严格的验证还包括：

- 对比输入/输出的 stream 数量和类型。
- 对比 duration、帧数和首帧类型。
- 检查音画同步和播放端行为。
- 为自动化脚本记录退出码和 stderr。

### 日志和错误语义

- `-v error`：只保留错误，适合自动化检查。
- `-v warning`：保留警告，适合人工实验。
- `-loglevel repeat+level+verbose`：观察详细处理流程。
- 退出码非零：命令失败；警告不一定导致非零退出，所以仍要验证输出。

实验记录至少保存：

```text
ffmpeg 版本
完整命令
输入来源/哈希
退出码
stderr 日志
输出 ffprobe 摘要
验证结论
```

不要把最后一句错误复制到 Issue 里；同一句错误可能来自输入、映射、编码器、封装器或输出权限。

## 实验：命令实验册

建立 `labs/02-ffmpeg/commands.md`。每条实验按固定格式记录：

```text
输入：input.mkv，包含 1 视频、2 音频、1 字幕
假设：-map 只选择指定流，-c copy 不重新编码
命令：...
预期：输出只保留第二路音频，编码名不变
实际：ffprobe / 解码验证输出
结论：假设成立或不成立，证据是什么
```

至少完成六类实验：

1. 流选择：`-map 0:v:0 -map 0:a:1`。
2. 转封装：`.mp4 → .mkv -c copy`。
3. 抽取音频：`-vn -c:a pcm_s16le output.wav`。
4. 重新编码：`libx264 + aac`，对比体积和耗时。
5. 时间选项：输入侧 `-ss` 与输出侧 `-ss` 对比首帧和时长。
6. 错误输入：损坏文件或错误 map，记录错误阶段。

故障注入要求：

- 指定不存在的 stream index。
- 输出到无权限目录。
- 把不兼容编码复制到容器。
- 故意覆盖已有文件，验证 `-n` / `-y` 策略。

## 常见故障

| 现象 | 先看的证据 | 可能模块 | 定位动作 |
| --- | --- | --- | --- |
| 输出没有音频 | 输入/输出 stream 列表、map 参数 | 流选择 | 用 ffprobe 确认 index，显式 map |
| `Stream map ... matches no streams` | stream index、输入编号 | 选择错误 | 检查 `0:a:1` 是否真实存在 |
| `Could not find encoder` | ffmpeg -encoders、构建版本 | 编码器 | 确认构建包含该编码器或用替代编码 |
| 输出能生成但无法播放 | codec、container、profile、时间戳 | 封装/时间 | ffprobe + 解码检查，定位不兼容字段 |
| 转封装后时间戳错误 | start_time、DTS、time base | 时间基转换 | 检查 B 帧和 muxer 行为 |
| 输出被覆盖 | 命令中 `-y`/`-n`、脚本默认值 | 执行策略 | 在脚本中固定覆盖策略并写日志 |
| 退出码 0 但内容不对 | 输出 ffprobe、帧数、时长 | 验证缺失 | 增加业务断言，不只看退出码 |

## 自测

### 复述

1. `ffprobe`、`ffmpeg` 和解码验证分别负责什么？
2. `-map 0:v:0 -map 0:a:1` 的含义是什么？
3. `-c copy` 为什么快，什么时候会失败？

### 解释

4. 为什么命令退出码为 0 仍然要验证输出？
5. 为什么多输入、多输出时显式 `-map` 很重要？
6. 为什么输入侧 `-ss` 和输出侧 `-ss` 的精度可能不同？
7. 为什么选项位置会改变命令含义？

### 诊断

8. 一个命令生成了文件但没有音频，按什么顺序定位？
9. 转封装后播放器报时间戳错误，应该记录哪些字段？
10. 自动化脚本退出码为 0，但用户说视频时长不对，如何补充验证？

### 设计

11. 设计一个安全的转码脚本模板：输入验证、显式 map、覆盖策略、日志、退出码、输出断言。
12. 为一个批量任务定义最小实验记录格式，要求能复现失败。
13. 设计一个“只改变 time base，不改变实际时间”的验证实验，说明预期字段如何变化。
