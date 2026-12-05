# Fastmark

简体中文 · [English](README.en.md)

Fastmark 是面向 Linux 和 macOS 桌面的 Markdown 编辑器。你可以在同一个窗口中编辑源码、对照排版，并离线预览数学公式。主分支使用 Rust 解析 Markdown，由 Qt 6 绘制正文、JKQTMathText 排版公式。

## 编辑与预览

- **双栏同步滚动**。在源码区或预览区滚动，另一侧会跟随到对应段落。专注写作时可切换到单栏编辑，校对排版时可切换到整页预览。
- **Markdown 排版**。支持 CommonMark、表格、任务列表、删除线、脚注和围栏代码块。图片路径相对于文档目录解析，HTTP(S) 链接由默认浏览器打开，原始 HTML 按文本显示。
- **数学公式**。用 `$x^2$` 写行内公式，用 `$$…$$` 写独立公式。解析失败时预览会显示公式源码。可用[公式排版对照](examples/公式排版对照.md)检查文档中常用的写法。
- **文件保存**。以原子替换方式保存文档，保留 UTF-8 BOM、LF 或 CRLF 以及文末换行状态。保存前若发现文件已被其他程序修改，会提示另存。

## 在 Arch Linux 上安装

在 x86_64 Arch Linux 上，可使用 yay 安装 [AUR 软件包 fastmark](https://aur.archlinux.org/packages/fastmark)。

```sh
yay -S fastmark
```

安装后可从应用菜单启动 **Fastmark**，也可在 Dolphin 的“打开方式”中选择它。

## 在 macOS 上从源码安装

安装 Xcode 命令行工具和 Homebrew 后，在仓库根目录运行：

```sh
brew install cmake ninja rust qtbase qtsvg extra-cmake-modules gettext xz
make
make install
open -a /Applications/Fastmark.app
```

已有 Rust stable（1.89 或更新版本）时，可以省略 Homebrew 命令中的 `rust`。首次 `make` 会下载并编译所需的 KDE Frameworks 6 和 JKQTMathText，在 `dist/macos/Fastmark.app` 生成可从 Finder 启动的应用。`make install` 默认安装到 `/Applications`，也可用 `make install APP_DIR="$HOME/Applications"` 安装给当前用户。更新 Homebrew 的 Qt 后，可用 `make clean` 清除旧构建再重新安装。

运行 `make test` 执行单元测试。在 macOS 上可使用 Qt 的离屏后端运行编辑器回归测试：

```sh
QT_QPA_PLATFORM=offscreen make test TEST_ARGS='edit_scroll_and_preview -- --ignored --nocapture'
```

## 使用

Fastmark 按系统界面语言偏好使用简体中文或英语，其他语言默认使用英语。可用 `LANGUAGE=en fastmark` 或 `LANGUAGE=zh_CN fastmark` 临时切换，`--help` 也遵循同一设置。

运行 `fastmark` 新建空白文档，或用 `fastmark 文件.md` 打开已有文件。也可以直接将本地文件拖入窗口。在源码目录运行 `fastmark docs/examples/示例.md` 即可试用示例。

| 快捷键 | 操作 |
| --- | --- |
| `Ctrl+1` / `Ctrl+2` / `Ctrl+3` | 切换到编辑 / 双栏 / 预览 |
| `Ctrl+N` / `Ctrl+O` | 新建 / 打开 |
| `Ctrl+S` / `Ctrl+Shift+S` | 保存 / 另存为 |

双栏同步滚动默认开启，可在“视图”菜单切换。

## 在 Linux 上从源码构建与测试

需要 Rust stable（1.89 或更新版本）、Cargo、CMake 3.20 或更新版本、C++20 编译器，以及 Qt 6.5 或更新版本（Widgets、Concurrent、LinguistTools，Arch 上由 `qt6-tools` 提供翻译工具，`qt6-translations` 提供标准控件译文）、KDE Frameworks 6（XmlGui、SyntaxHighlighting）和 JKQTMathText 6 的开发文件。在仓库根目录运行以下命令，Cargo 会调用 CMake 构建原生界面。

```sh
cargo build --release --locked
cargo test --release --locked
./target/release/fastmark docs/examples/示例.md
```

图形回归测试需要 Linux 图形会话，会打开测试窗口，检查公式排版、滚动、视图切换及文件保存。

```sh
cargo test --release --locked edit_scroll_and_preview -- --ignored --nocapture
```

Rust 的文件读写与 Markdown 解析位于 [src/](../src/)，Qt/KDE 编辑器与预览位于 [native/](../native/)。原生预览与早期 WebEngine 版本的测试环境、数据和复现步骤见[预览性能报告](benchmarks/native-preview.md)。

## 编辑器性能基准

[11 款编辑器的 Markdown 预览实测](benchmarks/markdown-preview.md)比较四种文件大小下的启动、首屏预览、跳至文末和内存占用。优化后用以下命令重新构建 Fastmark，查看各档相对基线的变化。历史的按键与保存数据见[默认视图基准](benchmarks/editor-benchmark.md)。

```sh
python scripts/bench-editors.py --editors fastmark --baseline docs/benchmarks/render-linux
```

## 参与贡献

欢迎通过 GitHub Issues 报告问题。涉及预览差异时，请附上能复现问题的最小 Markdown 示例、Fastmark 版本（`fastmark --version`）和预期显示效果。提交 Pull Request 前请运行单元测试，涉及界面交互的修改也请运行图形回归测试。

## 许可证

Fastmark 的项目代码采用 [MIT 许可证](../LICENSE)。随程序分发的数学字体采用 [SIL Open Font License 1.1](../assets/math/OFL.txt)。
