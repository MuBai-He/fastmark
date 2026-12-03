# Fastmark

Linux 上的 KDE Markdown 编辑器。窗口和工具栏采用 KDE Frameworks 6，源码区使用 Qt 原生文本框及 KDE Markdown 语法高亮，主分支 `main` 使用 Qt 原生排版显示 Markdown，并用 JKQTMathText 离线绘制数学公式。

兼容性分支 `compatibility/webengine` 保留 Qt WebEngine 和 KaTeX 预览，适合依赖 KaTeX 语法或浏览器预览行为的文档。

## Arch Linux 安装与分发

在已完整更新的 **x86_64 Arch Linux** 上，下载发行包后安装：

```sh
sudo pacman -U ./fastmark-0.1.0-1-x86_64.pkg.tar.zst
fastmark
```

本地构建的安装包位于 `dist/arch/`。可以直接把这个 `.pkg.tar.zst` 文件发给其他 Arch 用户；安装时 pacman 会从配置的仓库补齐 Qt/KDE 等依赖，不需要 Rust、Cargo 或源码。包本身体积不包含这些共享依赖。此包针对当前 Arch 滚动发行版，不保证在旧系统或其他发行版上运行。

安装后应用菜单中会出现 **Fastmark**，Dolphin 的 Markdown 文件“打开方式”中也可选择它。安装不会改动用户的默认编辑器。卸载用 `sudo pacman -R fastmark`。

从本仓库生成二进制安装包、源码包和 SHA-256 校验文件：

```sh
sudo pacman -S --needed base-devel rust cmake python desktop-file-utils \
    qt6-base jkqtplotter qt6-svg kxmlgui syntax-highlighting hicolor-icon-theme
./scripts/package-arch.sh
```

已使用 rustup 的开发环境保留 rustup 和可用的 stable 工具链即可，不必替换为 rust 包。打包脚本由普通用户运行，不自动安装软件；它读取当前工作目录中的源码，生成带真实源码校验和的 `dist/arch/PKGBUILD` 和 `.SRCINFO`，使用 makepkg 构建并运行单元测试。`prepare()` 下载 Cargo.lock 锁定的依赖，后续编译与测试离线运行。缓存和所有发行产物都留在已忽略的 `dist/` 中。

发布时同时提供 `fastmark-0.1.0-1.src.tar.gz`，收件人可以自行重建：

```sh
tar -xf fastmark-0.1.0-1.src.tar.gz
cd fastmark
makepkg -si
```

`SHA256SUMS` 可用于 `sha256sum -c SHA256SUMS` 检查传输完整性，不代替发布者签名。当前提供的是本地构建包，尚未发布到 Arch 官方仓库或 AUR。源码包包含应用源码和 PKGBUILD，首次构建仍需联网获取 Rust 依赖。

## 运行

在项目目录打开示例：

```sh
fastmark examples/示例.md
```

不带文件名会打开空白文档。也可以从文件管理器把一个本地 Markdown 文件拖到窗口中打开。工具栏可以切换编辑、双栏和预览，快捷键依次为 Ctrl+1、Ctrl+2、Ctrl+3。双栏模式下滚动任一侧，另一侧会跟随到对应的 Markdown 段落。可在“视图”菜单切换“双栏同步滚动”。

Ctrl+N 新建，Ctrl+O 打开，Ctrl+S 保存，Ctrl+Shift+S 另存为，Ctrl+Z 撤销，Ctrl+W 关闭。切换或关闭有修改的文档时，会提示保存、放弃或取消。

## 编辑与预览

- 支持 CommonMark、表格、任务列表、删除线、脚注、引用、围栏代码块、链接和文档目录内的相对图片。HTTP(S) 链接点击后交给默认浏览器。原始 HTML 以文本显示。
- 行内公式写作 `$x^2$`，块级公式使用 `$$…$$`。JKQTMathText 支持常用 TeX 数学语法，解析报错时显示公式源码。它与 KaTeX 的命令覆盖范围有差异。代码块和反引号内的美元符号按原文显示。
- Rust 在后台将完整编辑快照解析为紧凑的二进制块，保留源码行范围。预览按视口构建 Qt 富文本布局，编辑后复用两端相同的块，最多缓存 96 个块的布局。单栏编辑时暂停预览更新。
- 保存使用同目录临时文件和原子替换，保留 UTF-8 BOM、LF 或 CRLF 以及文末换行状态。发现已打开文件被外部修改时，可另存当前内容。

## 构建

需要 Rust stable（1.89 或更新版本）、Cargo、CMake、C++20 编译器、Qt 6（Widgets、Concurrent）、JKQTMathText 6（Arch 软件包 jkqtplotter）及 KDE Frameworks 6（XmlGui、SyntaxHighlighting）的开发文件。本仓库的发行版在 x86-64 Arch Linux 上构建，动态链接系统 Qt、KF6 和数学排版库。其他发行版可用本机开发包重新编译。

```sh
cargo build --release --locked
./target/release/fastmark examples/示例.md
cargo test --release --locked
```

未安装时使用 `./target/release/fastmark` 运行。`fastmark --version` 查看版本，`fastmark --help` 查看命令行用法。`packaging/arch/PKGBUILD.in` 是打包模板，应通过打包脚本生成实际 PKGBUILD。

Rust 入口、文件读写和 Markdown 解析在 `src/`。Qt/KDE 控件与预览适配在 `native/`，由 Cargo 自动调用 CMake 构建。界面配色跟随系统调色板。

## 图形验证

在可用的 Linux 图形会话中运行：

```sh
cargo test --release --locked edit_scroll_and_preview -- --ignored --nocapture
FASTMARK_TEST_SOFTWARE=1 cargo test --release --locked edit_scroll_and_preview -- --ignored --nocapture
```

测试会打开含 1,001 个公式的文档，检查本地图片、表格、可视区公式、文末编辑后的布局复用、连续滚动、双栏联动、视图切换、保存以及重新打开文档。设置 `FASTMARK_TEST_SNAPSHOTS` 为目录可保存滚动截图。
