# CoreInk Solar

[English](README.en.md) · 简体中文 · [MIT](LICENSE)

把 **M5Stack CoreInk** 变成一块口袋大小的太阳系星盘。固件运行在 **ESP32** 上，用 200 × 200 黑白电子纸显示行星位置、月相和卫星方位。天文数据在设备上离线计算。

| 太阳系星盘 | 月相 | 土星环 |
| --- | --- | --- |
| <img src="docs/images/zh-home-3x.png" alt="太阳系俯视星盘" width="200"> | <img src="docs/images/zh-earth-moon-3x.png" alt="月面与月相数据" width="200"> | <img src="docs/images/zh-saturn-3x.png" alt="土星与土星环" width="200"> |

*固件绘制预览，日期和电量为示例。*

## 安装

使用 USB 数据线连接 M5Stack CoreInk。如果 [GitHub Releases](https://github.com/YebaiZhao/coreink-solar/releases) 提供 `coreink-solar-<版本>-full.bin`，用 ESP32 烧录工具（如 esptool）将该合并镜像写入 **`0x0`**。

从源码烧录需要 Python 3.9+ 和 Git。在仓库根目录运行以下命令。已安装 PlatformIO 的话，可直接运行 `pio run -e coreink -t upload`。

```sh
./scripts/setup
./scripts/pio run -e coreink -t upload
```

首次使用时，在设备的校时界面用任意串口工具（如浏览器 Web Serial 串口终端、Arduino IDE / VS Code 串口监视器、PuTTY、CoolTerm，或 macOS/Linux 的 `screen <串口> 115200`）以 **115200 波特率**发送一行本地时间与 UTC 偏移并回车。以后可按住顶部 **EXT** 键，再按侧边电源键进入校时界面。

```text
SET 2026-12-03 17:30:00 +08:00
```

运行过 `./scripts/setup` 后，也可以用 `./scripts/serial-clock YOUR_PORT --set-clock` 同步电脑的本地时间与时区。使用前关闭占用同一串口的监视器。

## 操作

| 按键 | 操作 |
| --- | --- |
| 侧边电源键 | 唤醒，或在浏览时立即休眠 |
| 拨轮上 / 下 | 在 12 个主页间翻页 |
| 拨轮中键 | 在星盘页打开关于，在天文数据页查看术语，在 `SYSTEM` 页切换中文 / 英文 |

30 秒无操作后自动休眠，电子纸保留当前页面。设备会按页面自动刷新记住的画面：木星每 3 小时、月球与海王星每 6 小时、其余页面每天本地零点。浏览时以分钟为单位更新时钟。

`SOLAR` 展示日心黄经，绘图半径经过压缩。`SKY` 展示从地球看行星相对太阳的方位。`PLANETS` 汇总八大行星，后续各页展示单颗天体，包括水/金/火实时 3D 盈缺质感盘面、月相、伽利略卫星、土星环开口和海卫一。`SYSTEM` 显示设备状态与电压估算的电量。

常见标记包括 `LON`（日心黄经）、`SUN/AU`（到太阳的距离）、`GEO`（到地球的距离）、`ELONG`（从地球看天体与太阳的夹角）、`ILLUM`（被照亮的比例）和 `SLEEP`（休眠）。

## 开发与许可

在完成 `./scripts/setup` 后，运行 `./scripts/pio run -e coreink` 构建，或运行 `./scripts/build-release` 在 `dist/` 生成合并镜像和 SHA-256 校验文件。界面改动可用 `./scripts/check-render` 检查，需要 C++17 编译器。[设计说明](docs/design.md) · [验证范围](docs/validation.md)

行星位置采用 [NASA/JPL 近似模型](https://ssd.jpl.nasa.gov/planets/approx_pos.html)，月面图使用 [NASA LRO 数据](https://svs.gsfc.nasa.gov/4720/)。原创代码采用 [MIT](LICENSE)，第三方字体与数据声明见 [licenses](licenses/)。
