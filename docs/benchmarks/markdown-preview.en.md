# Markdown preview benchmark

[简体中文](markdown-preview.md) · English

This benchmark measures when an application window appears, when the first page of **rendered Markdown** becomes visible, and how long a direct jump takes to show the end of the document. It also samples process-tree memory at both positions. Kate runs with Document Preview and MarkdownPart enabled. [Results for all four sizes](render-linux/report.md) · [Raw observations](render-linux/samples.jsonl) · [Environment, versions and input hashes](render-linux/environment.json)

The comparison covers 11 Linux GUI editors that open local Markdown files. In the Kate screenshots the left pane contains source text and the right pane shows the first pink and green image, then the cyan and orange image after dragging the preview scrollbar. [Kate first page](render-linux/kate-small-top.png) · [Kate last page](render-linux/kate-small-bottom.png)

Across increasing sizes, **33/33, 33/33, 29/33 and 17/33** trials reached both markers. Every editor completed all three trials on the 4 KiB and 64 KiB inputs. At 512 KiB, Apostrophe missed the first marker twice and Obsidian reached the first marker but missed the end marker twice.

## Three results on the 2 MiB document

Each editor below completed all three trials. Times and first-page PSS are medians.

| Editor | First window | Launch to preview | Jump to end | First-page PSS |
|---|---:|---:|---:|---:|
| Fastmark | 92 ms | 737 ms | 10.2 ms | 141.6 MiB |
| Kate + MarkdownPart | 199 ms | 1,431 ms | 11.2 ms | 183.1 MiB |
| ghostwriter | 687 ms | 20,657 ms | 50.6 ms | 1,785.2 MiB |

ghostwriter took about another 20 seconds to display the first page after its window opened. Typora displayed a message that the same file was too large to render. [Typora stress-file screenshot](render-linux/typora-stress.png)

## Reproduce the run

On the reference Arch x86-64 environment, prepare the editor cache once and run the following commands from the repository root.

```sh
scripts/benchmarks/prepare-editor-bench.sh
python scripts/benchmarks/bench-editors.py --config docs/benchmarks/editors-linux/launch.json --baseline docs/benchmarks/render-linux
```

Current Fastmark versions open in full-page preview. The published baseline used split view, so the preview width differs between runs.

For a Fastmark optimization, run `python scripts/benchmarks/bench-editors.py --editors fastmark --baseline docs/benchmarks/render-linux`. This builds the current checkout in release mode and compares the four sizes with the saved baseline. Add `--fixtures small --runs 1` for a smoke test. On a system with the editors and i3 already installed, omit `--config` and select the available editors. Kate needs the MarkdownPart renderer.

The harness uses Python, NumPy, Pillow with XCB, psutil, Xvfb, xauth, libXtst, libX11 and D-Bus. The preparation script uses curl, bsdtar, sha256sum and glib-compile-schemas. The reference configuration also requires Fastmark's build dependencies, ghostwriter, Apostrophe, Pandoc, Electron 44 and the desktop runtime libraries used by the Arch packages. The cached ReText package targets Python 3.14. [Pinned archives](editors-linux/archives.sha256)

On an Arch host with the Fastmark build dependencies installed, the following command supplies the desktop programs and runtime libraries for the preparation step. The launch configuration selects the benchmark copies from the verified cache.

```sh
sudo pacman -S --needed ghostwriter apostrophe kate marker retext i3-wm electron44 pandoc-cli \
  python-numpy python-pillow python-psutil xorg-server-xvfb xorg-xauth libxtst dbus \
  curl libarchive glib2
```

Each run writes a fresh directory under `dist/benchmarks/` with a Markdown report, JSONL samples, versions, the generated Markdown and local marker images, application logs, first-run small-file screenshots and screenshots from failed stages. The reported deltas compare medians for identical input hashes and measurement modes.

## Workload and interpretation

All four inputs use the same section structure with bilingual text, emphasis, links, lists, tables, quotes and fenced code. The sizes are 4,201, 65,581, 524,427 and 2,097,351 bytes. Each has a different two-colour PNG at the beginning and end. An image path in a source pane cannot satisfy the pixel check.

- **Window and first preview.** Both start at process launch. The window timer stops when i3 registers an application window. The preview timer stops when the top image appears on screen.
- **Jump to end.** The initial viewport must contain the top marker and exclude the end marker. Timing starts at a single direct navigation input and stops when the end image appears and the top image is off screen. Fastmark, Kate, ReText, Obsidian, Apostrophe and Marker use a preview scrollbar drag. The other editors use Ctrl+End in the rendered surface. VS Code has scrolling past the last line disabled.
- **Memory and CPU.** Initial PSS and RSS are sampled two seconds after the top marker appears. End PSS is sampled one second after the end marker appears. Linux PSS apportions shared pages. RSS can count them multiple times. Startup CPU sums the user and system CPU times of the app and its live descendants at first preview.
- **Display and repetitions.** A private Xvfb display and i3 provide a 1280 × 800 workspace with software OpenGL. Split previews, reading views and inline editors retain their own pane widths and rendering behavior. Fastmark was built from commit `bc0950a` for this reference run. VS Code, Obsidian and ReText were remeasured across all sizes and repetitions after adjusting VS Code’s last-line padding and Obsidian’s navigation, and observing a previous window linger before a ReText trial. The environment file identifies the measurement batches. Each trial uses a fresh process, document copy and profile, with normal OS file caches. Each combination runs three times, rotating the first editor. Each observation stage has a 30-second timeout. Missing stages retain their reason and their prior measurements.

The jump result measures what the user can see at the destination. It includes input handling, layout, animation and screen sampling. The harness waits at least 5 ms between checks. Sub-millisecond differences between results around 10 ms are below the resolution of this method. A timeout means the required marker was not confirmed at that stage. The earlier cross-editor benchmark measured file operations in default views, including source-only views. [Historical default-view benchmark](editor-benchmark.en.md)
