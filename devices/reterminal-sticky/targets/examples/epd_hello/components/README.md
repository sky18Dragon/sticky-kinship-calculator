# 应用组件

| 组件 | 来源 | 本地修改 |
| --- | --- | --- |
| `kinship` | 本项目；称谓数据来自 relationship.js 1.2.9，MIT | — |
| `app` | 本项目 | — |
| `ui` | 本项目；画布与文字渲染取自 PayWise `86ac49f`；字形来自 Noto Sans SC 和 Inter，OFL | 折行改为按片段进行 |
| `platform` | PayWise `86ac49f` | 去掉时钟、「切换页面」刷新方式和未使用的函数，增加电量读取和输入时刻 |
| `seeed_epaper` | OSHW-reTerminal-Sticky `7b47ebe`，MIT | `CMakeLists.txt`：`driver` 改为 `esp_driver_gpio`、`esp_driver_spi`，适配 ESP-IDF 6 的组件拆分 |
| `gt911` | 同上 | 无 |
| `debug_logging` | 同上 | 无 |

第三方源码保持原样，板级差异放在 `platform` 中处理。
