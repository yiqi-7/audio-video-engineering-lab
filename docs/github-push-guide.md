# GitHub 日常上传指南

本仓库已经关联到：

```text
https://github.com/yiqi-7/audio-video-engineering-lab
```

本地分支是 `main`，并已设置上游分支 `origin/main`。

## 日常上传流程

在仓库目录执行：

```powershell
git status
git add .
git commit -m "docs: 记录本周学习"
git push
```

如果只提交部分文件，把 `git add .` 换成具体文件：

```powershell
git add docs/tutorial/05-ffmpeg-cli.md logs/week-05-day-01.md
```

提交信息建议写清楚本次变化：

```text
docs: 新增 FFmpeg 实验记录
feat: 添加 HLS 延迟测试脚本
fix: 修正 packet 生命周期示例
chore: 整理周计划链接
```

## 推送前检查

建议按顺序检查：

```powershell
git status
git diff --check
git add .
git diff --cached --check
git commit -m "你的提交信息"
git push
```

如果有 CMake/C++ 代码改动，再运行：

```powershell
cmake --build build --config Release
```

## 凭据说明

本机已经使用 Git Credential Manager 保存 GitHub 凭据。以后在正常环境中执行 `git push` 时不需要每次输入 Token。

如果换了电脑或凭据失效，GitHub 不再建议使用账号密码，需要生成新的 Personal Access Token：

1. 打开 <https://github.com/settings/personal-access-tokens>
2. 生成 Fine-grained token 或 Classic token。
3. Classic token 至少勾选 `repo`。
4. 推送时用户名填 GitHub 用户名 `yiqi-7`，密码填新 Token。

不要把 Token 写进 README、日志、代码、脚本或提交信息。如果 Token 曾经出现在聊天、截图或公开位置，应立即在 GitHub 设置页撤销并重新生成。

## 常用恢复命令

查看当前远端：

```powershell
git remote -v
```

如果远端地址丢失，重新设置：

```powershell
git remote add origin https://github.com/yiqi-7/audio-video-engineering-lab.git
```

如果已有错误地址，修改：

```powershell
git remote set-url origin https://github.com/yiqi-7/audio-video-engineering-lab.git
```

首次推送或重新设置上游分支：

```powershell
git push -u origin main
```

查看分支状态：

```powershell
git branch -vv
```

正常情况下应看到类似：

```text
main ... origin/main
```

## 仓库内容建议

适合持续提交的内容：

- 每周计划完成记录：`logs/`
- 实验命令、输出摘要和故障复盘：`logs/`、`notes/`
- 可复用脚本：`labs/`
- 教程修正：`docs/tutorial/`
- 只提交生成命令和摘要，不提交大体积媒体文件。

不建议提交：

- Token、密钥、Cookie、登录态。
- 大视频、大音频、摄像头采集原片。
- `build/`、`samples/`、`outputs/` 中的生成产物。
- 包含隐私信息的日志或截图。
