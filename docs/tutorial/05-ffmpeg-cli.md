# 05 FFmpeg 命令行：先把媒体事实看清楚

- 对应周次：第 5 周
- 重要性：A 核心深学
- 主问题：如何用最少的命令确认媒体事实，并安全地改变它？

## 速读结论

`ffprobe` 用来回答“输入是什么”，`ffmpeg` 用来回答“如何转换”，日志用来回答“在哪一步失败”。先探测、再处理、最后验证输出，是比反复试参数更可靠的工程顺序。

FFmpeg 命令的核心对象是：输入、输入流、过滤器、编码器、输出流、复用器和输出。`-map` 明确选择流；`-c copy` 只复制压缩数据；不写 `-c copy` 时，FFmpeg 可能根据输出格式选择编码器并重新编码。

## 核心原理：探测

```bash
ffprobe -v error -show_format -show_streams input.mp4
ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,width,height,r_frame_rate,time_base input.mp4
ffprobe -v error -select_streams a:0 -show_entries stream=codec_name,sample_rate,channels,channel_layout input.mp4
```

重点观察：

- `format_name`、`duration`、`size`、`bit_rate`。
- 每条 stream 的 `codec_name`、`codec_type`、分辨率、帧率、采样率。
- `time_base`、`start_time`、`duration`。
- 是否存在字幕、数据流和多个音轨。

需要机器读取时使用 JSON：

```bash
ffprobe -v error -of json -show_format -show_streams input.mp4
```

## 核心原理：流选择与处理

只保留第一路视频和第二路音频：

```bash
ffmpeg -i input.mkv -map 0:v:0 -map 0:a:1 -c copy output.mp4
```

重新编码为常见兼容组合：

```bash
ffmpeg -i input.mkv -map 0:v:0 -map 0:a:0 \
  -c:v libx264 -preset medium -crf 23 \
  -c:a aac -b:a 128k output.mp4
```

只抽取音频：

```bash
ffmpeg -i input.mp4 -vn -c:a pcm_s16le output.wav
```

只转封装：

```bash
ffmpeg -i input.mp4 -map 0 -c copy output.mkv
```

`-map` 明确了选择，`-vn/-an` 排除了不需要的流。生产脚本中应该尽量避免依赖隐式自动选择。

时间相关选项要用实验验证。输入侧 `-ss` 通常可以快速 seek，输出侧 `-ss` 往往更精确但可能需要先解码；`-copyts` 保留输入时间戳，`-start_at_zero` 可在特定场景把输出起点平移到零。`-avoid_negative_ts`、`-vsync`/帧同步策略和 muxer 行为都可能改变结果，所以必须用 `ffprobe -show_packets -show_frames` 检查，而不是只看播放器画面。

选项有作用域：输入选项放在输入前，输出选项放在对应输出前；多输入、多输出时尤其不能把一个输出的参数误认为全局参数。

## 工程实践：验证输出

输出不是“命令成功返回”就算正确。至少验证：

```bash
ffprobe -v error -show_streams -show_format output.mp4
ffmpeg -v error -i output.mp4 -f null -
```

第二条命令会尝试读取并解码到空输出，适合快速发现损坏、解码失败和时间戳问题。更严格的系统还需要验证播放、时长、音画流数量和关键业务指标。

## 工程实践：日志和错误语义

- `-v error`：只保留错误，适合自动化检查。
- `-v warning`：保留警告，适合人工实验。
- `-loglevel repeat+level+verbose`：观察详细处理流程。
- 退出码非零：命令失败；但有些警告不会让命令失败，所以要结合输出验证。

把 stderr 保存下来，日志中记录输入、命令、版本、退出码和输出路径。不要只把最后一句错误复制到 Issue 中。

## 实验：命令实验册

建立 `labs/02-ffmpeg/commands.md`，每条实验包含：

```text
输入：input.mkv，包含 1 视频、2 音频、1 字幕
命令：...
预期：只保留第二路音频，不重新编码
实际：...
验证：ffprobe 输出和解码检查
结论：...
```

至少完成：流选择、转封装、抽取音频、重新编码、错误输入和输出覆盖保护。

## 常见故障

| 现象 | 可能原因 | 排查 |
| --- | --- | --- |
| 输出没有音频 | 自动流选择或 `-map` 错误 | `ffprobe` 看输入和输出流 |
| `Stream map ... matches no streams` | 指定的流不存在 | 先列出 stream index |
| `Could not find encoder` | 构建未包含编码器或名称错误 | `ffmpeg -encoders` |
| 输出能生成但无法播放 | 封装/编码兼容性或时间戳 | `ffprobe` + 解码检查 |
| 输出被覆盖 | 脚本缺少 `-n` 或 `-y` 策略 | 明确覆盖策略并记录 |

## 自测

1. `ffprobe`、`ffmpeg` 和播放器验证分别负责什么？
2. `-map 0:v:0 -map 0:a:1` 的含义是什么？
3. `-c copy` 为什么快，什么时候会失败？
4. 为什么命令退出码为 0 仍然要验证输出？
5. 生产脚本中应记录哪些版本和输入信息？
