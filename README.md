# 亲戚称呼计算器

运行在 Seeed Studio reTerminal Sticky 上的离线称呼计算器：依次点按亲属关系，显示该怎么称呼对方，以及对方怎么称呼我。按键排布参考小米计算器的「亲戚称呼计算」。

![初始、输入中、互查、按「=」后的界面](docs/images/screens.png)

- 完全离线，每按一键就更新称谓；内置 5 步以内全部合法关系链的查找表
- 可查「我称呼对方」和「对方称呼我」，可选「我是男 / 我是女」
- 当前版本 v1.0.0，已在一台 SSD1677 屏幕的 reTerminal Sticky 上验收；SSD2677 屏幕未经真机测试

| 文档 | 内容 |
| --- | --- |
| [需求与实施计划](docs/requirements-plan.md) | 功能、界面、技术方案、验收标准 |
| [真机测试记录](docs/device-test.md) | 测试结果、发现的问题与处理 |
| [组件说明](devices/reterminal-sticky/targets/examples/epd_hello/components/README.md) | 各组件来源、许可与本地修改 |

## 使用

| 操作 | 作用 |
| --- | --- |
| 夫 妻 父 母 子 女 兄 弟 姐 妹 | 接在关系链后面，最多 5 步 |
| = | 放大显示称谓；再按关系键重新开始 |
| 互查，或侧面 Up 键 | 切换「我称呼对方」和「对方称呼我」 |
| C，或侧面 Down 键 | 清空 |
| 短按 AI 键 | 全刷，清除残影 |
| 长按 AI 键 2 秒，或 2 分钟无操作 | 休眠，画面保留；按 AI 键唤醒 |

## 开发环境

| 项目 | 版本 |
| --- | --- |
| ESP-IDF | 6.0.2（目标 esp32s3） |
| CodeCraft CLI | 0.5.1 |

```bash
source scripts/idf-env.sh
```

脚本适用于用 Espressif 安装管理器（eim）安装的 ESP-IDF；其他安装方式请自行激活，并确保 `idf.py` 在 `PATH` 中。

构建固件（不会写入设备）。增删或修改文件后，先更新锁文件：

```bash
codecraft lock-project . --toolchain
```

```bash
codecraft build-project .
```

### 烧录

会替换设备上现有的程序；不擦除 NVS 中保存的设置。先确认端口：Sticky 的串口芯片是 CH343，USB ID 为 `1A86:55D3`。

```bash
python -m serial.tools.list_ports -v
```

把 `<端口>` 换成实际端口：

```bash
cd .codecraft/builds/reterminal-sticky/epd_hello && esptool --chip esp32s3 --port <端口> write-flash @flash_args
```

### 测试

主机测试。安装 Node.js 依赖后，会额外抽样与 relationship.js 比较：

```bash
npm ci --prefix tools/kinship
```

```bash
cmake -S tests/host -B build/host -G Ninja && cmake --build build/host && ctest --test-dir build/host --output-on-failure -j8
```

查看页面渲染结果（输出 PBM 图片）：

```bash
mkdir -p build/pages && build/host/ui_render build/pages
```

## 生成的文件

| 文件 | 生成方式 | 何时重新生成 |
| --- | --- | --- |
| `kinship/data/titles.kin` | `node tools/kinship/generate.mjs`，约需几分钟 | 更换 relationship.js 版本或调整最大步数 |
| `ui/src/font_data.cpp` | `python3 scripts/generate_fonts.py <字体目录>`，需要 Pillow | 修改界面文案或称谓表 |

字体目录需包含 `NotoSansSC.ttf` 和 `Inter.ttf`，分别对应 [google/fonts](https://github.com/google/fonts/tree/main/ofl) 中的 `notosanssc/NotoSansSC[wght].ttf` 和 `inter/Inter[opsz,wght].ttf`。

## 目录

| 路径 | 内容 |
| --- | --- |
| `devices/reterminal-sticky/targets/examples/epd_hello/` | 应用。目录名由 CodeCraft 示例决定，固件名为 `kinship_calculator` |
| `…/epd_hello/components/` | 应用组件和移植的驱动，来源见其中的 README |
| `tools/kinship/` | 称谓表的生成与核对 |
| `tests/host/` | 不依赖硬件的测试 |

## 称谓说明

称谓数据来自 [relationship.js](https://github.com/mumuy/relationship) 1.2.9（MIT）。各地叫法不同，结果以该库的默认称谓为准，例如姑姑的儿子显示为「姑表哥 / 姑表弟」。

## 分支流程

采用 GitHub Flow：`main` 始终可构建；每项工作在 `feat/*`、`fix/*`、`docs/*`、`release/*` 分支完成，检查通过后以 `--no-ff` 合并。涉及硬件的改动需真机验收后再合并。提交信息使用英文 Conventional Commits，发布版本打 `v*` 标签。

发布新版本时，同时修改 `epd_hello/CMakeLists.txt` 中的 `PROJECT_VER`。

## 许可

项目由 CodeCraft 导出，采用 [Apache License 2.0](LICENSE)，第三方来源见 [NOTICE](NOTICE)。以下内容沿用各自的许可：

| 内容 | 许可 |
| --- | --- |
| relationship.js 称谓数据 | MIT |
| Seeed 屏幕、触摸驱动 | MIT |
| Noto Sans SC、Inter 字形 | OFL 1.1 |

许可文本在各组件目录中。本项目与小米无关，仅参考其按键排布。
