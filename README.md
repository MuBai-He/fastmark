# Fastmark

[简体中文使用指南](docs/README.md) · [English guide](docs/README.en.md)

Fastmark 是面向 Linux 和 macOS 的 Markdown 编辑器，支持双栏实时预览和离线数学公式排版。

## 性能横评

**按启动到首屏可见的时间，Fastmark 是本次 Linux 横评中最快的 Markdown 编辑器与查看器。** 在 10 款应用中，它在四档文档上都最先显示排版后的预览。下表给出 2026-12-04 在 Arch Linux、Ryzen 9 9950X 上各运行三次的中位数。

| 文档大小 | Fastmark | 第二名及用时 |
| --- | ---: | --- |
| 4 KiB | **156.5 ms** | Marker · 475.7 ms |
| 64 KiB | **174.5 ms** | Marker · 606.5 ms |
| 512 KiB | **292.6 ms** | Obsidian · 920.7 ms |
| 2 MiB | **737.2 ms** | Obsidian · 1,323.5 ms |

默认编辑视图的独立测试也测量了打开 6.6 万行文档到首段可见的时间。Fastmark 用时 **501.2 ms**，其次是 Obsidian 的 **767.2 ms**。

[完整预览横评](docs/benchmarks/render-linux/report.md) · [逐轮预览数据](docs/benchmarks/render-linux/samples.jsonl) · [完整编辑横评](docs/benchmarks/editors-linux/report.md) · [逐轮编辑数据](docs/benchmarks/editors-linux/samples.jsonl)
