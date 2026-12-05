# CoreInk Solar

English · [简体中文](README.md) · [MIT](LICENSE)

Turn an **M5Stack CoreInk** into a pocket-sized Solar System dial. This **ESP32** firmware shows planetary positions, lunar phases, and moons on a 200 × 200 monochrome e-paper display. All astronomy calculations run offline on the device.

| Solar System dial | Lunar phase | Jupiter's moons |
| --- | --- | --- |
| <img src="docs/images/home-3x.png" alt="Top-down Solar System dial" width="200"> | <img src="docs/images/earth-moon-3x.png" alt="Lunar surface and phase data" width="200"> | <img src="docs/images/jupiter-3x.png" alt="Jupiter and its Galilean moons" width="200"> |

*Firmware-rendered previews with example dates and battery levels.*

## Install

Connect the M5Stack CoreInk with a USB data cable. If [GitHub Releases](https://github.com/YebaiZhao/coreink-solar/releases) provides a `coreink-solar-<version>-full.bin` file, use an ESP32 flashing tool such as esptool to write the merged image at **`0x0`**.

To build and flash from source, install Python 3.9+ and Git, then run these commands from the repository root. If PlatformIO is already installed, you can run `pio run -e coreink -t upload` directly.

```sh
./scripts/setup
./scripts/pio run -e coreink -t upload
```

On first use, open any serial terminal at **115200 baud** (such as a Web Serial terminal in Chrome/Edge, the Arduino IDE or VS Code Serial Monitor, PuTTY, CoolTerm, or `screen <port> 115200` on macOS/Linux) and send one line with your local time and UTC offset followed by a newline. To reopen clock setup later, hold the top **EXT** button while pressing the side power button.

```text
SET 2026-12-03 17:30:00 +08:00
```

After running `./scripts/setup`, you can also sync your computer's local time and UTC offset with `./scripts/serial-clock YOUR_PORT --set-clock`. Close any serial monitor using the same port first.

## Controls

| Button | Action |
| --- | --- |
| Side power | Wake the device or put it to sleep |
| Rocker up / down | Cycle through the 12 main screens |
| Rocker center | Open About on the dial, read the glossary on astronomy screens, or switch between English and Chinese on `SYSTEM` |

The device sleeps after 30 seconds of inactivity, leaving the current page visible. It refreshes the saved page automatically by screen cadence: every 3 hours on Jupiter, every 6 hours on Moon and Neptune, and daily at local midnight on all other pages. While awake, the clock updates once per minute.

`SOLAR` plots heliocentric longitude with compressed distances. `SKY` shows planetary directions relative to the Sun as seen from Earth. `PLANETS` lists all eight planets. Individual views include 3D shaded phase discs for Mercury, Venus, and Mars, the lunar phase, the Galilean moons, Saturn's ring opening, and Triton. `SYSTEM` shows device status and a voltage-based battery estimate.

Common labels include `LON` (heliocentric longitude), `SUN/AU` (distance from the Sun), `GEO` (distance from Earth), `ELONG` (angular separation from the Sun as seen from Earth), `ILLUM` (illuminated fraction), and `SLEEP` (standby).

## Development and license

After `./scripts/setup`, run `./scripts/pio run -e coreink` to build or `./scripts/build-release` to generate the merged image and SHA-256 checksum in `dist/`. Run `./scripts/check-render` to check UI changes with a C++17 compiler. [Design notes (Chinese)](docs/design.md) · [Validation (Chinese)](docs/validation.md)

Planet positions use the [NASA/JPL approximation](https://ssd.jpl.nasa.gov/planets/approx_pos.html). The lunar view uses [NASA LRO data](https://svs.gsfc.nasa.gov/4720/). Project code is [MIT licensed](LICENSE). Third-party font and data notices are in [licenses](licenses/).
