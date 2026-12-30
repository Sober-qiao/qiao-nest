# 侨の小窝 · 考研学习助手

一款本地运行、纯 C++ 编写的考研刷题与复习桌面软件：**刷题练习 · 错题本 · 笔记本 · 学习统计** 四合一。
内置考研数学（一 / 二 / 三）与 408 计算机学科专业基础综合近三年（2023–2025）仿真题共 **358 道**。

[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-0078D4)](#下载即用)
[![Language](https://img.shields.io/badge/language-C%2B%2B14-00599C)](#从源码构建)
[![Dependencies](https://img.shields.io/badge/third--party%20dependencies-none-brightgreen)](#从源码构建)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

---

## 下载即用

前往 **[Releases](../../releases/latest)** 下载 `qiao-nest-windows-x64.zip`，解压后双击 `侨の小窝.exe` 即可运行，无需安装、无需联网。

```
侨の小窝/
├─ 侨の小窝.exe        主程序
└─ data/
   └─ bank.json       内置题库（358 题）
```

- 要求：Windows 10 / 11 64 位（Release 压缩包由 GitHub Actions 使用 MSYS2 MinGW-w64 构建）
- 首次启动可设置私人访问口令（至少 4 位），也可以点「暂不设置，直接进入」
- 所有数据（题库、笔记、错题、进度、口令哈希）都以明文 JSON 保存在程序同目录的 `data\` 文件夹里，**不联网、不上传**；拷贝整个文件夹即可迁移或备份

## 功能

| 页面 | 能做什么 |
| --- | --- |
| 学习总览 | 今日刷题进度、连续打卡、累计答题与正确率、待巩固错题、各科目掌握度、最近错题，以及刷题 / 写笔记快捷入口 |
| 刷题练习 | 按科目（数学一 / 二 / 三 + 408 四门）、年份（2025 / 2024 / 2023）、题型（单选 / 多选 / 判断 / 填空 / 解答）组合筛选；提交后即时判对错并显示答案与解析；答错自动进入错题本；填空题与解答题先看参考答案再自评 |
| 错题本 | 自动收录答错的题，支持搜索、展开原题与解析、标记「已掌握」或移除、一键回刷原题 |
| 笔记本 | 新建 / 删除 / 搜索笔记，标题 + 多行正文，自动保存 |
| 学习统计 | 近 7 天刷题量柱状图、各科目正确率、错题分布、最近答题记录 |
| 设置 | 4 档墨色主题（墨黑 / 炭灰 / 铅灰 / 银灰）、访问口令开关与修改、打开数据目录、重新加载题库 |

**其他特性**

- **黑白极简界面**：Win32 + GDI+ 全自绘卡片式界面，无任何第三方库、无外部运行时依赖，单个 exe 仅约 2 MB
- **高分屏与缩放**：跟随系统 DPI（100%–200%）；拉大 / 最大化窗口时文字、图标、间距整体等比放大
- **快捷键**：`A–D` / `1–4` 选项，`Enter` 提交 / 下一题，`←` `→` 翻题，`PageUp / PageDown` 滚动
- **手写图标**：黑底圆角 + 白色手写「侨」字，9 种尺寸内置在 exe 中，标题栏、任务栏、资源管理器与侧栏 Logo 统一使用
- **专注离线**：没有任何网络代码，启动后不访问网络、不写注册表

## 题库说明

- 共 **358 题**：
  - 数学一 / 二 / 三 各 3 套（2023、2024、2025），每套 22 题 = 10 单选 + 6 填空 + 6 解答，另附少量多选、判断加练题
  - 408 每年一套，每年 48 题 = 40 单选 + 8 综合（数据结构、计算机组成原理、操作系统、计算机网络各 10 单选 + 2 综合）
- 题目是依据 2023–2025 年考试大纲、题型结构与公开考点**原创编写的仿真题**，**并非官方真题原文**，仅供学习练习使用
- 想换成自己的题目：按 `data/bank.json` 现有字段结构编辑（`id` / `group` / `subject` / `year` / `type` / `tag` / `stem` / `options` / `answer` / `analysis` / `source`），保存后在软件「设置」页点击「重新加载数据」即可生效

## 从源码构建

依赖只有 MinGW-w64 工具链（任选其一）：

- **TDM-GCC 4.9.2**（Dev-Cpp 自带，产物可兼容 Windows 7+）或
- **MSYS2** 的 `mingw-w64-ucrt-x86_64-gcc`（GitHub Actions 使用的就是它）

构建方式：

```bat
:: Windows cmd / PowerShell：工具链在 PATH 中（或装在 D:\development\Dev-Cpp\MinGW64\bin）
build.bat
```

```bash
# MSYS2 / Git Bash
bash build.sh
```

脚本会自动：编译 `tools/mkicon.cpp` 生成图标资源（`src/app.ico`、`src/logo.png`）→ 用 `windres` 编译资源脚本 → 用 `g++` 编译并链接主程序，产物为 `侨の小窝.exe`（`build.sh` 为 `build/app.exe`）。

仓库只跟踪源码，图标资源（`*.ico` / `logo.png` / 预览图）与编译产物都已在 `.gitignore` 中忽略，由构建脚本按需生成。

## 项目结构

```
qiao-nest/
├─ build.bat / build.sh     一键构建脚本（Windows / bash）
├─ src/
│  ├─ main.cpp              窗口创建与消息分发
│  ├─ app.h / app.cpp       应用状态、业务逻辑、输入与交互
│  ├─ pages.cpp             各页面绘制（总览 / 刷题 / 错题 / 笔记 / 统计 / 设置 / 锁屏 / 引导）
│  ├─ theme.h               配色、字体、圆角与绘图工具
│  ├─ store.h / store.cpp   数据结构与 JSON 读写（原子写入）
│  ├─ util.h                UTF-8/UTF-16 转换、时间、口令哈希、文件工具
│  ├─ json.hpp              自写 JSON 解析与序列化
│  ├─ app.rc / resource.h   资源脚本（图标 + 版本信息 + 侧栏 Logo）
│  └─ app.ico / logo.png    由 tools/mkicon.cpp 生成（不提交）
├─ tools/
│  ├─ mkicon.cpp            图标生成器（手写「侨」矢量笔画 → 多尺寸 .ico / 侧栏 Logo / 预览图）
│  └─ mklnk.cpp             桌面快捷方式生成小工具
├─ data/bank.json           内置题库（358 题）
├─ docs/README.md           详细使用说明（功能、题库格式、缩放、编译、常见问题）
├─ .github/workflows/       打 tag 时自动构建并发布 Release 压缩包
└─ LICENSE                  MIT
```

## 自定义

- **改题目**：直接编辑 `data/bank.json`，详见 [docs/README.md](docs/README.md) 第四节
- **改图标 / 调笔画**：`tools/mkicon.cpp` 中的 `kS1`–`kS8` 为各笔画坐标与笔锋粗细，`StrokeRadiusPx` 控制整体粗细，`RotateTransform(-90.0f)` 控制字形旋转角度；重新运行构建脚本即可生成新的图标与侧栏 Logo
- **改配色**：`src/theme.h` 的 `COL_*` 基础色与 `AccentAt()` 里的 4 档主题色

## 数据与隐私

- 程序不包含任何联网代码，所有数据都在本地 `data/` 目录
- 访问口令仅以加盐 FNV-1a 哈希保存在本地 `data/settings.json`，忘记口令时删除该文件即可重置
- 仓库中**不包含**任何个人使用数据（笔记、错题、进度、口令均在 `.gitignore` 中）

## 许可证

本项目以 [MIT License](LICENSE) 开源，欢迎学习、修改与二次分发。

> 题库内容为根据公开考试大纲原创编写的仿真练习题，仅供学习交流，与任何官方考试机构无关；如需真题原文请购买正版资料。
