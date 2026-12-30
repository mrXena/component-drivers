# component-drivers

<p align="left">
  <a href="https://github.com/mrXena/component-drivers/stargazers"><img src="https://img.shields.io/github/stars/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Stars" alt="GitHub stars"></a>
  <a href="https://github.com/mrXena/component-drivers/network/members"><img src="https://img.shields.io/github/forks/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Forks" alt="GitHub forks"></a>
  <a href="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml"><img src="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/Language-C99-00599C?style=flat-square" alt="Language">
  <img src="https://img.shields.io/badge/Python-3.11+-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python">
</p>

[简体中文](README.md) | English

[mrX](https://github.com/mrXena/mrX) drivers for external GPIO expanders, ADCs,
DACs, PWM controllers and SPI NOR flash. Install only the chips on your board.
Multiple packages can share the same platform.

[Features](#features) · [Installation and configuration](#installation-and-configuration) · [Quick start](#quick-start) · [Behavior and limitations](#behavior-and-limitations) · [Troubleshooting](#troubleshooting) · [Local checks and CI](#local-checks-and-ci)

## Architecture

```text
Application -> mrX GPIO / ADC / DAC / PWM / FLASH APIs
                          |
                   components/<name>/   <- HardTree binding
                          |
                Platform GPIO / I2C / SPI -> external chip
```

## Repository layout

```text
component-drivers/
├── gpio/       # hc165, hc595, mcp23x17, pca9555, pcf8574
├── adc/        # ads1x15, mcp3008
├── dac/        # mcp4725, mcp4922
├── pwm/        # pca9685
├── flash/      # spi-nor
├── documents/  # Documentation index
├── tests/      # drivers.hts, test_bindings.py, pca9555.c, serial.c
└── ci/         # run.py, README.md
```

## Features

| Package                                  | Device                                           | Connection |
|------------------------------------------|--------------------------------------------------|------------|
| [gpio/hc165](gpio/hc165/README.md)       | 74HC165 parallel-in serial-out GPIO expander     | GPIO       |
| [gpio/hc595](gpio/hc595/README.md)       | 74HC595 serial-in parallel-out GPIO expander     | GPIO       |
| [gpio/mcp23x17](gpio/mcp23x17/README.md) | Microchip MCP23017/MCP23S17 16-bit GPIO expander | I2C / SPI  |
| [gpio/pca9555](gpio/pca9555/README.md)   | NXP PCA9555 16-bit I2C GPIO expander             | I2C        |
| [gpio/pcf8574](gpio/pcf8574/README.md)   | NXP PCF8574/PCF8574A 8-bit I2C GPIO expander     | I2C        |
| [adc/ads1x15](adc/ads1x15/README.md)     | TI ADS1015/ADS1115 I2C 4-channel ADC             | I2C        |
| [adc/mcp3008](adc/mcp3008/README.md)     | Microchip MCP3008 8-channel SPI ADC              | SPI        |
| [dac/mcp4725](dac/mcp4725/README.md)     | Microchip MCP4725 12-bit I2C DAC                 | I2C        |
| [dac/mcp4922](dac/mcp4922/README.md)     | Microchip MCP4922 dual 12-bit SPI DAC            | SPI        |
| [pwm/pca9685](pwm/pca9685/README.md)     | NXP PCA9685 16-channel I2C PWM controller        | I2C        |
| [flash/spi-nor](flash/spi-nor/README.md) | Generic JEDEC SPI NOR flash                      | SPI        |

Each link opens the package guide (Chinese) with pin assignments, HardTree
properties and C examples.

## Installation and configuration

Prepare Python 3.11+ and Git and install your platform first. Install the
required packages in the mrX `develop` root; `--path` selects the package
subdirectory and `--ref` can pin a tag or full commit ID. The example uses a
74HC595 output expander.

```bash
python -m pip install -r scripts/requirements.txt
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc595 --ref main
python scripts package status hc595 --check
python scripts kconfig
```

### Configuration options

Drivers add no Kconfig switches of their own; enabling relies on the framework
peripheral switches each driver depends on, such as `MR_USE_DRIVER_GPIO`,
`MR_USE_DRIVER_I2C`, `MR_USE_DRIVER_SPI`, `MR_USE_DRIVER_ADC`, `MR_USE_DRIVER_DAC`,
`MR_USE_DRIVER_PWM` and `MR_USE_DRIVER_FLASH`. The switches and dependencies
required by each package are documented in the package README linked
in [Features](#features). The example enables `MR_USE_DRIVER_GPIO` in Kconfig.
CMake collects the installed sources automatically and HTC loads the binding
from the same directory. When maintaining the project manually, add the C files
under `components/hc595/` to the build.

Alternatively declare the package in the project `packages.toml` and run
`python scripts package sync`:

```toml
[packages]
hc595 = { git = "https://github.com/mrXena/component-drivers.git", path = "gpio/hc595", ref = "main" }
```

To uninstall, run `python scripts package uninstall hc595`. Remove the board
node and the project dependency entry, then regenerate the configuration.

The offline guide is `components/<package>/README.md`. In the early tag
`v1.0.0`, the docs live only on the repository front page and are not installed
with the package.

## Quick start

Add this node inside the root of `board.hts`. Replace `gpio0` and the three pin
numbers with your wiring.

```dts
gpio_hc595 {
	compatible = "gpio,hc595";
	ser = <&gpio0 3>;
	srclk = <&gpio0 4>;
	rclk = <&gpio0 5>;
	exist-mask = <0xff>;
};
```

Run `python scripts htc -i board.hts` from the framework root and rebuild. CMake
collects the installed sources; for an IDE project, include the C files under
`components/hc595/`. The offline guide is `components/hc595/README.md`.

Set up the host GPIO controller before calling `mr_driver_find("gpio_hc595")`.
See the [74HC595 C example](gpio/hc595/README.md#快速上手).

## Behavior and limitations

- Set up the controller before the external device. Keep it alive until all
  dependent devices have shut down. Release each reference obtained with
  `mr_driver_find()` using `mr_driver_put()`.
- Serialize multi-message operations on shared buses. Use task context. A short
  transfer can leave the physical outputs different from the cached state;
  verify the device before retrying.

## Troubleshooting

- If `mr_driver_find("gpio_hc595")` fails, check the node name, generated
  header, driver flags and linker registration sections.
- If the outputs stay low, check SER, SRCLK and RCLK. Keep OE low and SRCLR high
  during normal operation.
- For I2C devices that do not acknowledge, check pull-ups, power and address
  pins.

## Local checks and CI

Use Windows and MinGW-w64 GCC. The Win64 job checks each installation and its
bindings. Simulated transactions cover PCA9555, MCP3008 and HC595; validate
electrical behavior on the board.

Run from this repository with the mrX `develop` checkout at `../mrX` and the
required toolchain on PATH:

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64
```

## Documentation

- [Package and documentation index](documents/README.md)
- [Test sources](tests/drivers.hts) · [Details](#features)
- [mrX · Integration](https://github.com/mrXena/mrX/blob/develop/documents/usage.md) · [Packages](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) · [Framework tests](https://github.com/mrXena/mrX/blob/develop/documents/tests/test.md)
- [Test matrix and tools](ci/README.md) · [GitHub Actions](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

### Adding a driver

1. Put the source, binding, `package.toml` and `README.md` under `<class>/<name>/`. Install the guide alongside the driver in `components/<name>/`.
2. Document the wiring, Kconfig options, HardTree properties, a minimal node, a C example and limitations. Use the same node name in the example and in `mr_driver_find()`.
3. Update the index and `tests/`, then run the [CI checks](ci/README.md). See the [mrX driver guide](https://github.com/mrXena/mrX/blob/develop/documents/drivers/README.md) for the public API.

## License

[Apache-2.0](LICENSE)
