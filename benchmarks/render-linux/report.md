# Markdown 预览性能实测 / Rendered preview benchmark

2026-12-04 · Arch Linux · Linux 7.3.6-zen1-1-zen · AMD Ryzen 9 9950X 16-Core Processor · 30.51 GiB RAM。

共记录 132 轮，其中 112 次完成全部操作。每个组合计划运行 3 次。表中为各指标有效样本的中位数。完整次数表示从启动到滚动全部通过的轮数，逐项缺测见表后记录。

112 of 132 runs completed all steps. Each combination was scheduled for 3 runs. Values are medians of available samples. See missing measurements below the tables.

编辑器版本见 [environment.json](environment.json)，每轮结果见 [samples.jsonl](samples.jsonl)。测量定义和复现步骤见[基准说明](../markdown-preview.md)。

See [versions](environment.json), [raw samples](samples.jsonl), and the [measurement protocol](../markdown-preview.en.md).

仅当预览显示首尾对应的双色 PNG 时确认相应阶段。单阶段超时 30 秒。首屏 PSS 在首屏出现 2 秒后采样，文末 PSS 在文末出现 1 秒后采样。

小档首尾均已验证 / Editors with verified small-file endpoints: 11/11.

## 小文档 / Small（4,201 bytes / 字节）

已显示首尾的轮数 / Trials showing both endpoints: **33/33**.

| 编辑器 / Editor | 完整次数 / Completed | 首个窗口 ms / Window (ms) | 启动至预览 ms / Preview (ms) | 跳至文末 ms / Jump (ms) | 首屏 PSS MiB / Initial PSS (MiB) | 文末 PSS MiB / End PSS (MiB) | 首屏 RSS MiB / Initial RSS (MiB) | 启动 CPU ms / Startup CPU (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 91.8 | 156.5 | 9.9 | 42.6 | 42.6 | 99.8 | 120.0 |
| ghostwriter | 3/3 | 946.5 | 1236.6 | 23.3 | 477.9 | 478.8 | 750.9 | 1280.0 |
| Apostrophe | 3/3 | 650.7 | 1719.7 | 59.0 | 601.1 | 598.7 | 937.7 | 1820.0 |
| Typora | 3/3 | 305.4 | 800.4 | 367.7 | 596.1 | 618.8 | 1002.4 | 1200.0 |
| MarkText | 3/3 | 576.0 | 816.1 | 19.2 | 425.6 | 429.1 | 800.5 | 1030.0 |
| Obsidian | 3/3 | 260.0 | 689.6 | 43.8 | 462.8 | 463.8 | 820.1 | 1250.0 |
| Zettlr | 3/3 | 1429.9 | 1866.7 | 48.1 | 616.2 | 624.7 | 1114.2 | 2270.0 |
| VS Code | 3/3 | 183.8 | 1812.0 | 180.5 | 1483.8 | 1625.9 | 2432.6 | 4700.0 |
| ReText | 3/3 | 193.6 | 810.8 | 9.9 | 142.6 | 142.6 | 241.9 | 420.0 |
| Kate | 3/3 | 102.0 | 389.1 | 11.3 | 74.8 | 74.8 | 136.2 | 200.0 |
| Marker | 3/3 | 203.8 | 475.7 | 26.6 | 373.1 | 372.8 | 593.6 | 550.0 |

## 中型文档 / Medium（65,581 bytes / 字节）

已显示首尾的轮数 / Trials showing both endpoints: **33/33**.

| 编辑器 / Editor | 完整次数 / Completed | 首个窗口 ms / Window (ms) | 启动至预览 ms / Preview (ms) | 跳至文末 ms / Jump (ms) | 首屏 PSS MiB / Initial PSS (MiB) | 文末 PSS MiB / End PSS (MiB) | 首屏 RSS MiB / Initial RSS (MiB) | 启动 CPU ms / Startup CPU (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 91.8 | 174.5 | 9.9 | 46.0 | 46.0 | 103.1 | 140.0 |
| ghostwriter | 3/3 | 671.4 | 1079.7 | 18.8 | 547.9 | 550.5 | 816.9 | 1420.0 |
| Apostrophe | 3/3 | 473.2 | 1894.8 | 66.0 | 619.0 | 618.8 | 957.6 | 2330.0 |
| Typora | 3/3 | 214.0 | 802.7 | 419.1 | 667.7 | 737.2 | 1075.0 | 1370.0 |
| MarkText | 3/3 | 481.0 | 1791.4 | 50.1 | 685.3 | 689.0 | 1066.8 | 2740.0 |
| Obsidian | 3/3 | 270.0 | 769.7 | 37.2 | 531.8 | 533.1 | 889.6 | 1470.0 |
| Zettlr | 3/3 | 1226.5 | 1748.7 | 58.5 | 731.2 | 737.0 | 1232.0 | 2580.0 |
| VS Code | 3/3 | 183.5 | 2028.4 | 172.8 | 1506.0 | 1670.2 | 2463.4 | 5440.0 |
| ReText | 3/3 | 193.4 | 978.0 | 10.0 | 157.4 | 157.4 | 256.7 | 600.0 |
| Kate | 3/3 | 122.4 | 433.5 | 11.0 | 78.3 | 78.3 | 139.8 | 240.0 |
| Marker | 3/3 | 300.1 | 606.5 | 26.0 | 386.4 | 386.4 | 607.9 | 700.0 |

## 大文档 / Large（524,427 bytes / 字节）

已显示首尾的轮数 / Trials showing both endpoints: **29/33**.

| 编辑器 / Editor | 完整次数 / Completed | 首个窗口 ms / Window (ms) | 启动至预览 ms / Preview (ms) | 跳至文末 ms / Jump (ms) | 首屏 PSS MiB / Initial PSS (MiB) | 文末 PSS MiB / End PSS (MiB) | 首屏 RSS MiB / Initial RSS (MiB) | 启动 CPU ms / Startup CPU (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 91.7 | 292.6 | 9.9 | 69.7 | 69.7 | 127.0 | 260.0 |
| ghostwriter | 3/3 | 652.2 | 4284.2 | 26.4 | 961.9 | 965.5 | 1233.2 | 5180.0 |
| Apostrophe | 1/3 | 514.5 | 4656.2 (1) | 74.1 (1) | 787.3 (1) | 785.7 (1) | 1130.2 (1) | 7370.0 (1) |
| Typora | 3/3 | 224.0 | 1776.2 | 439.5 | 1082.1 | 1104.3 | 1490.7 | 2490.0 |
| MarkText | 3/3 | 480.4 | 9455.3 | 302.7 | 1941.3 | 1949.2 | 2324.8 | 12790.0 |
| Obsidian | 1/3 | 270.0 | 920.7 | 3232.7 (1) | 731.9 | 775.3 (1) | 1091.0 | 1970.0 |
| Zettlr | 3/3 | 1739.7 | 2956.8 | 1464.9 | 935.8 | 976.3 | 1427.5 | 4350.0 |
| VS Code | 3/3 | 183.5 | 2564.2 | 218.1 | 2075.2 | 2141.3 | 3037.3 | 6550.0 |
| ReText | 3/3 | 193.4 | 2255.3 | 9.8 | 275.7 | 275.7 | 375.2 | 1970.0 |
| Kate | 3/3 | 102.0 | 621.3 | 11.2 | 99.6 | 99.6 | 165.1 | 430.0 |
| Marker | 3/3 | 4660.0 | 5459.3 | 26.5 | 489.9 | 490.0 | 710.1 | 5740.0 |

## 压力文档 / Stress（2,097,351 bytes / 字节）

已显示首尾的轮数 / Trials showing both endpoints: **17/33**.

| 编辑器 / Editor | 完整次数 / Completed | 首个窗口 ms / Window (ms) | 启动至预览 ms / Preview (ms) | 跳至文末 ms / Jump (ms) | 首屏 PSS MiB / Initial PSS (MiB) | 文末 PSS MiB / End PSS (MiB) | 首屏 RSS MiB / Initial RSS (MiB) | 启动 CPU ms / Startup CPU (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Fastmark | 3/3 | 91.7 | 737.2 | 10.2 | 141.6 | 141.6 | 198.6 | 710.0 |
| ghostwriter | 3/3 | 687.3 | 20656.7 | 50.6 | 1785.2 | 1788.7 | 2053.1 | 21920.0 |
| Apostrophe | 0/3 | 483.6 | — | — | — | — | — | — |
| Typora | 0/3 | 255.1 | — | — | — | — | — | — |
| MarkText | 0/3 | 670.0 | — | — | — | — | — | — |
| Obsidian | 0/3 | 270.2 | 1323.5 | — | 982.7 | — | 1334.1 | 3120.0 |
| Zettlr | 2/3 | 1775.0 (2) | 4927.7 (2) | 15689.8 (2) | 1348.9 (2) | 1992.3 (2) | 1846.7 (2) | 6690.0 (2) |
| VS Code | 3/3 | 183.6 | 4792.1 | 514.9 | 3426.3 | 3420.7 | 4388.9 | 10550.0 |
| ReText | 3/3 | 188.1 | 7186.0 | 9.8 | 669.3 | 669.3 | 768.7 | 7210.0 |
| Kate | 3/3 | 198.7 | 1430.9 | 11.2 | 183.1 | 183.1 | 240.4 | 1130.0 |
| Marker | 0/3 | — | — | — | — | — | — | — |

## 缺测记录 / Missing measurements

- apostrophe / large — rendered first page: timeout (30s)
- apostrophe / stress — rendered first page: timeout (30s)
- marker / stress — window: timeout (30s)
- marktext / stress — rendered first page: timeout (30s)
- obsidian / large — rendered last page: timeout (30s)
- obsidian / stress — rendered last page: timeout (30s)
- typora / stress — rendered first page: timeout (30s)
- zettlr / stress — window: timeout (30s)
