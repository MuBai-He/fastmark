# Linux 桌面 Markdown 编辑器基准

简体中文 · [English](editor-benchmark.en.md)

本报告记录默认编辑视图的文件操作。有关实际排版后的首屏、文末跳转和内存，请见[四档 Markdown 预览实测](markdown-preview.md)。

这次在同一台 Ryzen 9 9950X 上运行了 11 款编辑器。每款分别打开短文、含 1,000 个公式的文档和 6.6 万行长文，每组独立启动三次。99 次中有 87 次完成了打开、编辑、保存和滚动。[全部指标及各组完成次数](editors-linux/report.md) · [逐轮原始数据](editors-linux/samples.jsonl) · [环境、版本与输入哈希](editors-linux/environment.json)

## Fastmark 和 ghostwriter

| 工作负载 | 编辑器 | 启动至正文 | 按键至文字变化 | 滚轮至画面变化 | 进程树 PSS |
|---|---|---:|---:|---:|---:|
| 短文 | Fastmark | 123.8 ms | 8.7 ms | 8.9 ms | 44.5 MiB |
| 短文 | ghostwriter | 933.7 ms | 8.3 ms | 8.7 ms | 427.2 MiB |
| 6.6 万行长文 | Fastmark | 501.2 ms | 8.3 ms | 15.6 ms | 99.3 MiB |
| 6.6 万行长文 | ghostwriter | 2,405.9 ms | 145.3 ms | 8.5 ms | 819.9 MiB |

从短文换成长文，Fastmark 的 PSS 中位数增加了 54.8 MiB，ghostwriter 增加了 392.7 MiB。长文上 Fastmark 更早显示正文和响应按键，ghostwriter 更早显示滚轮引起的画面变化。短文上的按键差距小于一次截图轮询间隔。

**长文的覆盖边界**。Kate 用 204.5 ms 显示正文，PSS 为 61.8 MiB，是这一负载下完成全部操作的编辑器中启动和内存数值最低的。Fastmark 使用默认双栏，Kate 和 VS Code 使用文本编辑视图，各自承担的排版工作有所不同。三轮中，Typora 默认视图提示该文件过大，MarkText 和 Marker 在 60 秒内没有显示可识别的文首标记。Apostrophe 显示了正文，但未能在 60 秒内验证指定删字动作。表中保留已取得的阶段数据。

## 优化后复测

从仓库根目录运行。只复测 Fastmark 会自动构建当前工作树的 release 二进制、运行三种文档，并在新报告中列出相对本次基线的中位数差值。

```sh
python scripts/benchmarks/bench-editors.py --editors fastmark --baseline docs/benchmarks/editors-linux
```

当前版本的 Fastmark 先在整页预览中测量打开时间和空闲内存，随后切换到双栏执行编辑操作。表中的历史基线在双栏中启动。

本次机器已备好全量测试所需的程序，以下命令复跑全部 99 次。本次完整运行约 20 分钟，其中包含长文超时的等待。可用 `--runs 5` 增加样本数，用 `--fixtures short` 或 `--editors fastmark ghostwriter` 缩小复测范围。

```sh
python scripts/benchmarks/bench-editors.py --config docs/benchmarks/editors-linux/launch.json --baseline docs/benchmarks/editors-linux
```

每次运行创建一个新的 `dist/benchmarks/editor-bench-日期时间/` 目录，包含 Markdown 报告、逐轮 JSONL、环境 JSON、应用日志和失败现场截图。`--baseline` 也可指向上一次运行的目录。脚本对输入 SHA-256 一致的组合计算差值。任一轮超时、程序缺失或进程异常退出，都会继续测量其余组合、生成报告，并以非零状态结束。

### 在其他机器上准备

- **已安装编辑器的 Linux 桌面**。准备 Python 3、NumPy、Pillow（含 XCB 支持）、psutil、Xvfb、xauth、libXtst、libX11、D-Bus，以及 README 所列的 Fastmark 构建依赖。从全量命令去掉 `--config` 即可使用 PATH 中的程序。非标准安装或非 Arch 软件包可以用配置文件给出启动命令及版本。[配置示例](editors-linux/launch.json)
- **复用本次 Arch x86-64 软件版本**。在具备上述工具、对应桌面运行库、ghostwriter、Apostrophe、Pandoc、Electron 44 和 Python 3.14 的环境中，运行下面的准备脚本一次。它需要 curl、bsdtar、sha256sum 和 glib-compile-schemas，会下载 8 款编辑器及部分依赖，在 `dist/editor-tools/` 校验并解包。系统提供 Qt、GTK、WebKit、字体等共享依赖。已缓存且校验匹配的包可以离线重用。[归档 SHA-256](editors-linux/archives.sha256)

```sh
scripts/benchmarks/prepare-editor-bench.sh
```

## 测量方法

| 指标 | 观测起点与终点 |
|---|---|
| 启动 | 从创建新进程到 Xvfb 截图首次出现文首特定宽度序列的实心字符。它表示首段可见，后台索引或排版可能仍在继续。 |
| 按键延迟 | 聚焦文首，向首行末尾发送一次 Backspace，等待最后一个字形消失，同时确认前一个字形仍在原处。保存后回读文件确认删字有效。 |
| 保存 | 从发送 Ctrl+S 到另一个文件句柄读到预期首行。应用倘若已自动保存，记录自动保存状态。该指标衡量其他进程何时可见此次修改。 |
| 滚动延迟 | 向正文发送一个向下滚轮事件，等待标记所在扫描行出现超过两个字宽的像素变化。 |
| 启动 CPU | 正文标记出现时，对仍存活的编辑器进程及后代进程的用户态、内核态 CPU 时间求和。已退出的短命辅助进程可能漏计。 |
| 首屏后 CPU | 首屏出现 1.2 秒后开始约 2 秒的无输入观察，报告进程树 CPU 增量除以墙钟时间。100% 相当于一个逻辑核，可含启动后的持续工作。 |
| PSS、RSS、进程数 | 在上述观察窗末读取进程树的 Linux `smaps_rollup`。PSS 按比例分摊共享页，RSS 求和会重复计算共享页。两项均为该时刻的快照。 |

每个样本使用新的文档副本、HOME 和 XDG 配置目录。整轮测试使用独立的 D-Bus 会话和 1280 × 800、24 位色深的 Xvfb 显示器，缩放为 1，使用软件 OpenGL。保留系统文件缓存，每轮轮换编辑器起始顺序。Obsidian 使用临时库和编辑模式，VS Code 关闭扩展并跳过欢迎页，Zettlr 跳过首次引导。其他编辑器使用新配置的默认视图。CPU 和内存统计边界为应用进程树，显示服务器及独立会话服务另计。

短文重复四遍仓库示例以便滚动，公式负载生成 1,000 个带不同积分上限的段落，长文使用仓库的《长文综合测试》。三者均在文首附加同一个可编辑标记。像素测量含输入注入、截图和识别耗时，两次检查之间至少间隔 5 ms。每组仅三次，适合观察同机回归及数量级差异。预览重绘是单独的指标，Fastmark 专项脚本及历史数据见[预览性能报告](native-preview.md)。

## 磁盘占用

下表列出本次实际使用的发行文件。Arch 应用取软件包记录的安装大小，独立发行包取归档内普通文件的逻辑字节数，Fastmark 取本次 release 可执行文件。Electron 等系统共享依赖另列，独立发行包自带的运行时已计入。

| 发行文件 | MiB | 口径 |
|---|---:|---|
| Fastmark | 1.25 | release 可执行文件，另需系统 Qt、KDE、JKQTMathText |
| ghostwriter | 2.82 | Arch 应用包，另需系统 Qt 和 Qt WebEngine 等 |
| Apostrophe | 2.17 | Arch 应用包 |
| ReText | 1.42 | Arch 应用包 |
| Marker | 5.50 | Arch 应用包 |
| Obsidian | 23.81 | Arch 应用包，另用 Electron 43（337.98 MiB） |
| Kate | 36.12 | Arch 应用包 |
| Zettlr | 73.43 | Arch 应用包，另用 Electron 44（304.53 MiB） |
| Typora | 386.47 | 官方 Linux x64 归档 |
| MarkText | 446.22 | 官方 Linux x64 归档 |
| VS Code | 1,057.14 | 微软官方 Linux x64 归档 |

可用 `stat -c %s target/release/fastmark` 复核二进制字节数。Arch 包可从归档的 `.PKGINFO` 读取 `size`，系统已安装的包可读 pacman 本地数据库中的 `%SIZE%`。独立 tar 包可用 Python 的 `tarfile` 将所有 `isfile()` 成员的 `size` 求和。1 MiB 为 1,048,576 字节。

## 产品范围

本组覆盖 Linux 上能以图形界面打开同一本地 Markdown 文档的编辑器，包括独立写作工具、知识库和通用代码编辑器。Joplin 的 Markdown 导入涉及笔记库，未纳入这组本地文件操作。Ulysses 的 Apple 客户端、Bear 的 Apple 与 Web 客户端、浏览器中的 StackEdit，以及终端编辑器也未在这台机器上按此协议测量。[Joplin 导入说明](https://joplinapp.org/help/apps/import_export/) · [Ulysses 平台](https://ulysses.app/) · [Bear 平台](https://bear.app/) · [StackEdit](https://stackedit.io/)
