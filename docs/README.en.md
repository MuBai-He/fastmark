# Fastmark

[简体中文](README.md) · English

Fastmark is a Markdown editor for Linux and macOS. Edit source and check the rendered document side by side in one window, with offline math preview. The main branch uses Rust to parse Markdown, Qt 6 to render text, and JKQTMathText to typeset formulas.

## Editing and preview

- **Synchronized scrolling.** Scroll either pane to bring the corresponding paragraph into view in the other. Switch to the editor alone for writing or a full-window preview for proofreading.
- **Markdown.** Fastmark supports CommonMark, tables, task lists, strikethrough, footnotes, and fenced code blocks. Image paths are relative to the document directory. HTTP(S) links open in the default browser. Raw HTML appears as text.
- **Math.** Use `$x^2$` for inline math and `$$…$$` for display math. If a formula fails to parse, the preview shows its source. The [formula layout examples](examples/formula-layout.md) cover common notation.
- **Saving.** Fastmark replaces files atomically and preserves the UTF-8 BOM, LF or CRLF line endings, and the presence or absence of a final newline. If another program changes the file on disk, Fastmark prompts you to save your edits under a different name.

## Install on Arch Linux

On x86_64 Arch Linux, install the [fastmark AUR package](https://aur.archlinux.org/packages/fastmark) with yay.

```sh
yay -S fastmark
```

Launch **Fastmark** from the application menu, or select it under **Open With** in Dolphin.

## Install from source on macOS

Install the Xcode Command Line Tools and Homebrew, then run these commands from the repository root.

```sh
brew install cmake ninja rust qtbase qtsvg extra-cmake-modules gettext xz
make
make install
open -a /Applications/Fastmark.app
```

If you already have stable Rust 1.89 or later, you can omit `rust` from the Homebrew command. The first `make` downloads and builds the required KDE Frameworks 6 libraries and JKQTMathText, then creates `dist/macos/Fastmark.app`, which you can launch from Finder. By default, `make install` installs the app in `/Applications`. To install it for your account only, run `make install APP_DIR="$HOME/Applications"`. After upgrading Qt with Homebrew, run `make clean` to clear the previous build before reinstalling.

Run `make test` for the unit tests. To run the editor regression test on macOS using Qt’s offscreen backend, use the following command.

```sh
QT_QPA_PLATFORM=offscreen make test TEST_ARGS='edit_scroll_and_preview -- --ignored --nocapture'
```

## Usage

Fastmark uses your system’s preferred interface languages to select English or Simplified Chinese. It falls back to English. To override the language for one invocation, run `LANGUAGE=en fastmark` or `LANGUAGE=zh_CN fastmark`. The same setting applies to `--help`.

Run `fastmark` to start a blank document or `fastmark file.md` to open a file. You can also drag a local file into the window. To try the sample from the repository root, run `fastmark docs/examples/example.md`.

| Shortcut | Action |
| --- | --- |
| `Ctrl+1` / `Ctrl+2` / `Ctrl+3` | Switch to editor / split view / preview |
| `Ctrl+N` / `Ctrl+O` | New / Open |
| `Ctrl+S` / `Ctrl+Shift+S` | Save / Save As |

Synchronized scrolling is on by default. Toggle it in the **View** menu.

## Build and test from source on Linux

You need stable Rust 1.89 or later, Cargo, CMake 3.20 or later, a C++20 compiler, and development files for Qt 6.5 or later (Widgets, Concurrent, LinguistTools), KDE Frameworks 6 (XmlGui, SyntaxHighlighting), and JKQTMathText 6. On Arch, `qt6-tools` provides the translation tools and `qt6-translations` supplies translations for standard Qt widgets. From the repository root, run the following commands. Cargo invokes CMake to build the native interface.

```sh
cargo build --release --locked
cargo test --release --locked
./target/release/fastmark docs/examples/example.md
```

The graphical regression test requires a Linux display session. It opens a test window and checks formula layout, scrolling, view switching, and saving.

```sh
cargo test --release --locked edit_scroll_and_preview -- --ignored --nocapture
```

The Rust file I/O and Markdown parser are in [src/](../src/). The Qt/KDE editor and preview are in [native/](../native/). For the test environment, data, and reproduction steps comparing the native preview with the earlier WebEngine version, see the [preview benchmark](benchmarks/native-preview.en.md).

## Editor benchmarks

The [Markdown preview benchmark](benchmarks/markdown-preview.en.md) measures startup, first preview, jump to end and memory across four file sizes and 11 editors. Run the command below to rebuild Fastmark and compare each size with the baseline. Historical keystroke and save measurements are in the [default-view benchmark](benchmarks/editor-benchmark.en.md).

```sh
python scripts/bench-editors.py --editors fastmark --baseline docs/benchmarks/render-linux
```

## Contributing

Report issues on GitHub. For preview discrepancies, include a minimal Markdown example, the Fastmark version (`fastmark --version`), and the expected output. Run the unit tests before opening a pull request. For interface changes, also run the graphical regression test.

## License

Fastmark’s code is distributed under the [MIT License](../LICENSE). The bundled math fonts use the [SIL Open Font License 1.1](../assets/math/OFL.txt).
