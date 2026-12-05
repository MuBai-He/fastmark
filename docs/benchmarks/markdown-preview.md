# Markdown 预览基准

从启动程序开始，分别计时到窗口出现和首屏 Markdown 预览可见。随后测量首屏内存、从文首直接跳到文末的可见延迟，以及文末内存。参测的 11 款编辑器都在最小档实际显示过文首和文末的图片。Kate 启用了 **Document Preview + MarkdownPart**，观测点在排版后的预览面板。[四档完整结果](render-linux/report.md) · [逐轮原始数据](render-linux/samples.jsonl) · [硬件、软件版本及输入哈希](render-linux/environment.json)

本组覆盖 Linux 上能直接打开本地 Markdown 文件的 11 款图形编辑器。Kate 的两张截图来自同一轮小档测试。左栏始终显示源码，右栏先显示粉绿文首图，拖动右栏滚动条后显示青橙文末图。[Kate 首屏截图](render-linux/kate-small-top.png) · [Kate 文末截图](render-linux/kate-small-bottom.png)

四档分别完成了 **33/33、33/33、29/33 和 17/33** 轮首尾验证。4 KiB 和 64 KiB 档的每款编辑器三轮均成功。512 KiB 档中，Apostrophe 有两轮未显示首屏，Obsidian 有两轮显示了首屏但未确认文末。

## 2 MiB 文档上的三个结果

下列三款都完成了三轮。时间和内存取中位数，首屏 PSS 包括程序及其当时存活的子进程。

| 编辑器 | 首个窗口 | 启动至预览 | 跳至文末 | 首屏 PSS |
|---|---:|---:|---:|---:|
| Fastmark | 92 ms | 737 ms | 10.2 ms | 141.6 MiB |
| Kate + MarkdownPart | 199 ms | 1,431 ms | 11.2 ms | 183.1 MiB |
| ghostwriter | 687 ms | 20,657 ms | 50.6 ms | 1,785.2 MiB |

ghostwriter 在窗口出现后还用了约 20 秒才显示首屏。Typora 在同一份文件上显示“该文件过大，因此无法在 Typora 中呈现”。[Typora 压力档截图](render-linux/typora-stress.png)

## 复跑

首次运行先按下方“首次准备”安装依赖并解包编辑器，再在仓库根目录执行。常规复测会重新构建当前工作树的 Fastmark，每款编辑器、每种文档独立启动三次，并生成与仓库基线的中位数差值。

```sh
python scripts/benchmarks/bench-editors.py --config docs/benchmarks/editors-linux/launch.json --baseline docs/benchmarks/render-linux
```

当前版本的 Fastmark 默认打开整页预览，表中的历史基线使用双栏。复测时两者的预览宽度不同。

优化 Fastmark 后，用以下命令只复测它的四个档位。

```sh
python scripts/benchmarks/bench-editors.py --editors fastmark --baseline docs/benchmarks/render-linux
```

首次验证本机全部编辑器的预览配置，用 `--fixtures small --runs 1`。正式对比可用 `--runs 5` 增加重复次数。输出位于新的 `dist/benchmarks/editor-bench-*/` 目录，包含报告、每轮样本、环境、四份可直接打开的 Markdown 及本地 PNG、各程序日志、小档首轮的首尾截图，以及失败时的截图。`--baseline` 也可指向前一次输出目录；仅同协议、同输入哈希的交集计算差值。

### 首次准备

- **Arch x86-64 基线环境**。需要仓库 README 中的构建依赖，以及 Python 3.14、NumPy、Pillow（XCB 支持）、psutil、Xvfb、xauth、D-Bus、libXtst、curl、bsdtar、glib-compile-schemas。ghostwriter、Apostrophe、Pandoc、Electron 44 及各程序的系统共享库由本机提供。准备脚本按 SHA-256 校验并将指定版本的其余编辑器、Kate 的 MarkdownPart 和 i3 解包到 `dist/editor-tools/`。只需准备一次。[程序启动配置](editors-linux/launch.json) · [归档校验值](editors-linux/archives.sha256)
- **已安装编辑器的其他 Linux 环境**。安装 i3 和上述测量工具，用 `--editors` 选择本机程序，省略 `--config`。Kate 需要文档预览插件和 MarkdownPart。脚本自动创建独立 Xvfb 和 D-Bus 会话，i3 会把应用窗口铺满 1280 × 800 屏幕。窗口内仍保留各应用的工具栏和侧栏。不同软件版本或主题可能改变滚动条位置，小档截图可帮助核验导航适配。

已具备 Fastmark 构建依赖的 Arch 主机，可以用以下命令补齐桌面程序及其运行库。脚本随后从校验过的缓存启动指定版本。

```sh
sudo pacman -S --needed ghostwriter apostrophe kate marker retext i3-wm electron44 pandoc-cli \
  python-numpy python-pillow python-psutil xorg-server-xvfb xorg-xauth libxtst dbus \
  curl libarchive glib2
```

```sh
scripts/benchmarks/prepare-editor-bench.sh
```

本次 Fastmark 基线使用提交 `bc0950a` 的 release 构建。日常复测命令会构建当前工作树，二进制 SHA-256 随结果记录。VS Code 调整了末行留白，Obsidian 改用预览滚动条，ReText 的前序窗口曾延迟退出。这三款的四档三轮均已重新测量。各批次的时间和编辑器清单见[环境记录](render-linux/environment.json)。

## 输入文件

四档共用一种文档结构，含中英文标题、正文、行内样式、引用、列表、表格及围栏代码。按目标大小增加完整段落，所以实际字节数略高于目标。文件首尾各引用一张 64 × 24 的本地双色 PNG。每轮使用新的文档副本和用户配置，无需联网加载图片。

| 参数 | 目标大小 | Markdown 实际字节数 | 行数 |
|---|---:|---:|---:|
| `small` | 4 KiB | 4,201 | 267 |
| `medium` | 64 KiB | 65,581 | 4,058 |
| `large` | 512 KiB | 524,427 | 32,210 |
| `stress` | 2 MiB | 2,097,351 | 128,396 |

## 各指标如何读

| 指标 | 从哪里开始，到哪里结束 |
|---|---|
| 首个窗口 | 从创建程序进程到 i3 首次报告受管理的应用窗口。此时应用可能还在加载。 |
| 启动至预览 | 从同一启动时刻到屏幕上出现文首 PNG 的两色交界，在相隔三行的两条扫描线上均核对像素。源码中的图片路径无法触发此判据。 |
| 跳至文末 | 首先确认文首图片可见、文末图片在屏外。从一次直接跳转输入开始，直到文末 PNG 出现且文首 PNG 离开视口。包含应用处理输入、定位、绘制和截图观测耗时。 |
| 首屏及文末 PSS | 首屏出现 2 秒后、文末出现 1 秒后，读取存活的应用进程及子进程的 `/proc/*/smaps_rollup`。PSS 按比例分摊共享页，两次采样可以看出访问远端位置前后的内存变化。 |
| 首屏 RSS、启动 CPU | RSS 是首屏快照的驻留字节总和，跨进程共享页可重复计数。CPU 是首屏出现时存活进程累计的用户态和内核态 CPU 时间，已退出的辅助进程可能漏计。 |

**预览模式和跳转方式**。Fastmark、ghostwriter、Kate、Apostrophe 和 Marker 打开双栏；ReText、VS Code 和 Obsidian 使用各自的预览或阅读视图；Typora、MarkText 和 Zettlr 使用行内渲染。Fastmark、Kate、ReText、Obsidian、Apostrophe、Marker 将预览滚动条一次拖到底，其余应用在预览获得焦点后使用 Ctrl+End。VS Code 关闭“滚动到最后一行之后”，避免末行下面的留白把文末图片推出屏幕。不同应用的窗格宽度、动画、排版能力和跳转实现都会影响结果。表中时间衡量用户能看到目标位置的时刻；全文所有块的渲染完成时间、持续滚动帧率和峰值内存需要其他观测点。

每轮依次运行各应用，轮换起始顺序，保留操作系统文件缓存。每一阶段默认最多等待 30 秒。超时在原始数据中标出具体阶段，已观测到的启动和内存指标保留，未到达的指标显示为“—”。结果按每项有效样本取中位数；部分样本缺失时，表格在数值后标明有效次数。屏幕检查之间至少间隔 5 ms，接近 10 ms 的测量值包含截图与像素识别时间。在这个区间，零点几毫秒的差值不足以说明哪款更快。运行结束会先生成完整报告，再通过退出码提示是否有缺测。

## 与旧报告的关系

旧的 11 款编辑器横评记录的是默认视图的文件操作。比如 Kate 的 204.5 ms 表示长文**源码首段可见**；新表只有确认 Kate 的 MarkdownPart 显示出图片后才记为首屏预览。两次实验的文档和观察终点不同，脚本会检查基线模式。[历史编辑操作记录](editor-benchmark.md)
