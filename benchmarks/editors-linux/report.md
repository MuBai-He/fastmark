# Markdown 桌面编辑器性能实测 / Desktop Markdown editor benchmark

2026-12-03 · Arch Linux · Linux 7.3.6-zen1-1-zen · AMD Ryzen 9 9950X 16-Core Processor · 30.51 GiB RAM。

共记录 99 轮，其中 87 次完成全部操作。每个组合计划运行 3 次。表中为各指标有效样本的中位数。完整次数表示从启动到滚动全部通过的轮数，逐项缺测见表后记录。

87 of 99 runs completed all steps. Each combination was scheduled for 3 runs. Values are medians of available samples. See missing measurements below the tables.

编辑器版本见 [environment.json](environment.json)，每轮结果见 [samples.jsonl](samples.jsonl)。测量定义和复现步骤见[基准说明](../editor-benchmark.md)。

See [versions](environment.json), [raw samples](samples.jsonl), and the [measurement protocol](../editor-benchmark.en.md).

## 短文 / Short document（2,670 bytes / 字节）

| 编辑器 / Editor | 完整次数 / Completed | 启动 ms / Open (ms) | 按键 ms / Edit (ms) | 滚动 ms / Scroll (ms) | 保存 ms / Save (ms) | 启动 CPU ms / Startup CPU (ms) | 首屏后 CPU % / CPU after first paint (%) | PSS MiB | RSS MiB | 进程数 / Processes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 123.8 | 8.7 | 8.9 | 5.1 | 100.0 | 0.0 | 44.5 | 113.0 | 1 |
| ghostwriter | 3/3 | 933.7 | 8.3 | 8.7 | 5.1 | 900.0 | 1.5 | 427.2 | 719.1 | 5 |
| Apostrophe | 3/3 | 925.8 | 28.1 | 15.5 | 10.2 | 890.0 | 25.4 | 351.9 | 524.3 | 6 |
| Typora | 3/3 | 702.5 | 8.4 | 75.0 | 10.2 | 1190.0 | 0.5 | 592.6 | 991.2 | 7 |
| MarkText | 3/3 | 814.3 | 23.0 | 95.8 | 5.1 | 1110.0 | 0.0 | 441.0 | 806.6 | 7 |
| Obsidian | 3/3 | 697.0 | 16.1 | 70.4 | 5.2 | 1240.0 | 0.5 | 450.8 | 818.4 | 7 |
| Zettlr | 3/3 | 2191.0 | 22.9 | 69.1 | 20.5 | 2290.0 | 4.0 | 620.0 | 1126.5 | 12 |
| VS Code | 3/3 | 1155.2 | 15.3 | 15.8 | 15.3 | 2140.0 | 32.2 | 1700.8 | 2541.7 | 13 |
| ReText | 3/3 | 265.4 | 8.3 | 8.6 | 5.1 | 320.0 | 0.0 | 124.7 | 239.8 | 3 |
| Kate | 3/3 | 166.6 | 8.1 | 8.7 | 5.1 | 150.0 | 0.5 | 53.3 | 121.7 | 1 |
| Marker | 3/3 | 219.1 | 8.6 | 8.5 | 5.1 | 300.0 | 3.5 | 371.1 | 585.8 | 6 |

## 1,000 个公式 / 1,000 formulas（47,844 bytes / 字节）

| 编辑器 / Editor | 完整次数 / Completed | 启动 ms / Open (ms) | 按键 ms / Edit (ms) | 滚动 ms / Scroll (ms) | 保存 ms / Save (ms) | 启动 CPU ms / Startup CPU (ms) | 首屏后 CPU % / CPU after first paint (%) | PSS MiB | RSS MiB | 进程数 / Processes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 121.3 | 8.3 | 8.7 | 5.1 | 110.0 | 0.0 | 42.4 | 102.5 | 1 |
| ghostwriter | 3/3 | 737.3 | 8.2 | 8.7 | 5.1 | 860.0 | 1.0 | 446.9 | 731.9 | 5 |
| Apostrophe | 3/3 | 853.1 | 28.3 | 22.2 | 5.1 | 870.0 | 25.4 | 352.4 | 520.1 | 6 |
| Typora | 3/3 | 641.9 | 15.3 | 62.4 | 10.2 | 1140.0 | 0.5 | 597.5 | 996.3 | 7 |
| MarkText | 3/3 | 2433.2 | 42.8 | 129.4 | 10.2 | 3350.0 | 0.5 | 1138.8 | 1503.1 | 7 |
| Obsidian | 3/3 | 582.3 | 15.0 | 94.5 | 5.1 | 1150.0 | 0.0 | 454.8 | 818.5 | 7 |
| Zettlr | 3/3 | 2213.3 | 22.4 | 64.1 | 25.6 | 2460.0 | 11.4 | 666.9 | 1165.3 | 12 |
| VS Code | 3/3 | 1168.9 | 15.3 | 16.2 | 15.3 | 2190.0 | 32.6 | 1758.6 | 2608.4 | 13 |
| ReText | 3/3 | 302.0 | 8.3 | 8.5 | 5.1 | 390.0 | 0.0 | 122.7 | 233.4 | 3 |
| Kate | 3/3 | 167.7 | 8.7 | 8.6 | 5.1 | 150.0 | 0.5 | 50.9 | 114.8 | 1 |
| Marker | 3/3 | 242.5 | 15.1 | 8.5 | 25.4 | 340.0 | 3.5 | 372.0 | 584.0 | 6 |

## 6.6 万行长文 / 66k lines（2,003,303 bytes / 字节）

| 编辑器 / Editor | 完整次数 / Completed | 启动 ms / Open (ms) | 按键 ms / Edit (ms) | 滚动 ms / Scroll (ms) | 保存 ms / Save (ms) | 启动 CPU ms / Startup CPU (ms) | 首屏后 CPU % / CPU after first paint (%) | PSS MiB | RSS MiB | 进程数 / Processes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 501.2 | 8.3 | 15.6 | 5.1 | 480.0 | 0.0 | 99.3 | 171.9 | 1 |
| ghostwriter | 3/3 | 2405.9 | 145.3 | 8.5 | 5.2 | 2460.0 | 109.6 | 819.9 | 1105.7 | 5 |
| Apostrophe | 0/3 | 912.1 | — | — | — | 1010.0 | 0.5 | 392.8 | 562.9 | 6 |
| Typora | 0/3 | — | — | — | — | — | — | — | — | — |
| MarkText | 0/3 | — | — | — | — | — | — | — | — | — |
| Obsidian | 3/3 | 767.2 | 29.9 | 69.7 | 5.2 | 1600.0 | 0.5 | 595.3 | 965.3 | 7 |
| Zettlr | 3/3 | 4661.5 | 2389.2 | 925.6 | 523.7 | 6470.0 | 166.5 | 1272.4 | 1776.7 | 12 |
| VS Code | 3/3 | 1215.0 | 22.4 | 17.2 | 15.4 | 2420.0 | 207.4 | 2923.2 | 3778.8 | 13 |
| ReText | 3/3 | 1790.7 | 28.8 | 8.4 | 15.3 | 1800.0 | 0.0 | 167.9 | 287.0 | 3 |
| Kate | 3/3 | 204.5 | 8.8 | 8.7 | 5.1 | 170.0 | 0.5 | 61.8 | 131.4 | 1 |
| Marker | 0/3 | — | — | — | — | — | — | — | — | — |

## 缺测记录 / Missing measurements

- apostrophe / long — visible deletion: timeout (60s)
- marker / long — document marker: timeout (60s)
- marktext / long — document marker: timeout (60s)
- typora / long — document marker: timeout (60s)
