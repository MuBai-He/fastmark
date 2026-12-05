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

**Fastmark was the fastest Markdown editor and viewer in this Linux comparison by time to first visible content.** Among the 10 apps below, it displayed the rendered preview first at every file size. The benchmark timed each launch until the image at the start of the document appeared in the preview.

| Launch to first preview (ms) | 4 KiB | 64 KiB | 512 KiB | 2 MiB |
| --- | ---: | ---: | ---: | ---: |
| Fastmark | **156.5** | **174.5** | **292.6** | **737.2** |
| Marker | 475.7 | 606.5 | 5,459.3 | — |
| Obsidian | 689.6 | 769.7 | 920.7 | 1,323.5 |
| Typora | 800.4 | 802.7 | 1,776.2 | — |
| ReText | 810.8 | 978.0 | 2,255.3 | 7,186.0 |
| MarkText | 816.1 | 1,791.4 | 9,455.3 | — |
| ghostwriter | 1,236.6 | 1,079.7 | 4,284.2 | 20,656.7 |
| Apostrophe | 1,719.7 | 1,894.8 | 4,656.2 (1/3) | — |
| VS Code | 1,812.0 | 2,028.4 | 2,564.2 | 4,792.1 |
| Zettlr | 1,866.7 | 1,748.7 | 2,956.8 | 4,927.7 (2/3) |

Each app ran three times per file size on Arch Linux with a Ryzen 9 9950X on 2026-12-04. Values are medians of observed times. Parentheses give the sample count when fewer than three previews appeared. A dash means no preview was observed within the 30-second stage timeout. [Full preview results](benchmarks/render-linux/report.md) · [Raw runs](benchmarks/render-linux/samples.jsonl) · [Test method and reproduction steps](benchmarks/markdown-preview.en.md)

Fastmark also opened all three workloads fastest in the separate default-view editing test. The first paragraph appeared in **123.8 ms** for the short document, **121.3 ms** for the 1,000-formula document, and **501.2 ms** for the 66,000-line document. Obsidian was second on the long document at **767.2 ms**. The report also covers keystroke, scroll, and save latency. [Full editing results](benchmarks/editors-linux/report.md) · [Raw runs](benchmarks/editors-linux/samples.jsonl) · [Editing test method](benchmarks/editor-benchmark.en.md)

To rebuild Fastmark and compare its preview times with the recorded baseline, run the following command.

```sh
python scripts/bench-editors.py --editors fastmark --baseline docs/benchmarks/render-linux
```

## Contributing

Report issues on GitHub. For preview discrepancies, include a minimal Markdown example, the Fastmark version (`fastmark --version`), and the expected output. Run the unit tests before opening a pull request. For interface changes, also run the graphical regression test.

## License

Fastmark’s code is distributed under the [MIT License](../LICENSE). The bundled math fonts use the [SIL Open Font License 1.1](../assets/math/OFL.txt).
