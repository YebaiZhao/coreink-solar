# CoreInk Solar

An offline, low-power Solar System dial for M5Stack CoreInk.

当前固件：**1.3.1**。200×200 黑白墨水屏，太阳系日心星盘与行星数据表，上下拨翻页。开机浏览时每秒局部刷新时钟，8 秒无操作后显示 `SLEEP / PRESS PWR TO WAKE`，每天北京时间零点自动更新星盘。

![星盘预览](docs/images/home-3x.png)
![休眠数据页预览](docs/images/data-sleep-3x.png)

预览使用固件共享绘制代码与同一套位图字模；日期和电量是示例。桌面圆形栅格化与实际屏幕边缘可能略有差别。

## 环境准备

需要 Python 3.9 或更新版本、Git；桌面像素检查另外需要支持 C++17 的 `c++` 编译器（macOS 可使用 Xcode Command Line Tools）。USB 刷写需要系统能识别 CoreInk 的串口。

```sh
./scripts/setup
```

这个命令创建项目自己的 `.tools/venv`，安装固定版本的 Python 工具与 PlatformIO 工程依赖。SDK、编译器和 Python 环境均位于本项目的 `.tools/`，不会使用其他仓库的虚拟环境；第一次安装需要联网。所有本机依赖均被 Git 忽略。

若要指定 Python，可运行 `COREINK_PYTHON=/path/to/python3 ./scripts/setup`。

## 构建与检查

```sh
./scripts/pio run -e coreink
./scripts/check-render
./scripts/build-release
```

- `coreink` 是正式环境。PlatformIO 与库版本已在配置中固定。
- `check-render` 运行已有的坐标／文字边界检查，检查秒跳的像素变化范围，以及休眠时正文保留；生成四种状态的预览到 `dist/previews/`。
- `build-release` 将引导、分区、应用合并到 `dist/coreink-solar-<VERSION>-full.bin`，并生成 SHA-256 文件。合并镜像的烧录地址是 **0x0**。
- `coreink-test` 使用 60 秒 RTC 倒计时，仅供开发。正式续航测试必须刷回 `coreink`。

`VERSION` 用于发行包命名；修改固件版本时也要同步 `src/main.cpp` 的启动版本字符串。

## 烧录与校时

先列出实际串口，再将下面的 `YOUR_PORT` 替换为设备端口：

```sh
./scripts/pio device list
./scripts/pio run -e coreink -t upload --upload-port YOUR_PORT
./scripts/serial-clock YOUR_PORT --set-clock
```

首次空白设备需要在开机两分钟内校时。已经校时的设备如需重设时间，按住顶部 EXT 键开机，再运行校时命令。RTC 固定存储 UTC+08:00；校时脚本从电脑获取北京时间，不需要联网。串口脚本的 `--at` 仅用于临时闹钟测试，用后必须恢复实际时间。

命令会替换当前设备固件，但不会自动擦除整片 Flash 或 NVS。普通构建和检查不会访问硬件。

## 使用方式

- 侧面电源键开机：USB 连接时短按可从休眠唤醒；电池关机时按到出现开机画面。
- 上拨／下拨：在浏览窗口内切换星盘和表格；每次操作后重新计时 8 秒。
- 活跃时钟：仅快刷 96×16 时钟区域；秒跳不重算星历、不采样电量、不延长浏览窗口。
- 8 秒无操作：快刷顶栏显示 `SLEEP`，`LAST` 保留最后显示的时钟值，正文保留。
- 每日零点：RTC 自动唤醒，按当前时间更新星盘首页后关机。

电池供电时释放主电源保持，USB 供电时官方库进入 light sleep。上下拨不能给已断电的主板上电，需先按侧面电源键。冷启动的质量清屏仍可能闪；开机内翻页使用快速刷新。

## 天文数据

采用 [NASA/JPL 的近似行星位置模型](https://ssd.jpl.nasa.gov/planets/approx_pos.html) Table 1，在 J2000 黄道坐标下计算日心位置。地球使用地月质心近似。模型区间为 1800–2050，本固件校时入口接受 2026–2050。

- 星盘是太阳系俯视图，不是所在城市抬头看的星空。
- 角位置来自模型；显示半径为小屏可读性作了压缩，不能在图上量距离。
- 数据页给出日心经度（度）和距太阳距离（AU）。
- 开机、翻页和零点自动更新时现场计算，完全离线。

## 续航与已验证范围

CoreInk 没有独立电量计，百分比来自电压估算。已验证 USB 下按键翻页、快速刷新、局部秒跳、8 秒后休眠，以及 RTC 跨午夜更新。**电池路径的真实关机电流与最长续航仍待实测**，不能用 USB 下的结果代表电池续航。

见 [验证范围](docs/validation.md) 和 [界面与行为](docs/design.md)。

## 仓库边界与许可

可分享内容是源码、脚本、文档、像素预览和第三方许可声明。`.tools/`、`.pio/`、`.local/`、`dist/`、日志、二进制固件、ZIP 包和环境文件不会进入 Git；固件计划通过 GitHub Release 分发。

本工程原创代码的开源许可证尚待确定，当前只是本地整理，未创建远程仓库或发布。第三方代码及字模的许可见 [licenses](licenses/)。正式公开前需补齐项目级许可证。
