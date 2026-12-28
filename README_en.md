# component-drivers

<p align="left">
  <a href="https://github.com/mrXena/component-drivers/stargazers"><img src="https://img.shields.io/github/stars/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Stars" alt="GitHub stars"></a>
  <a href="https://github.com/mrXena/component-drivers/network/members"><img src="https://img.shields.io/github/forks/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Forks" alt="GitHub forks"></a>
  <a href="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml"><img src="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/Language-C11-00599C?style=flat-square" alt="C11">
  <img src="https://img.shields.io/badge/Python-3.11+-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python 3.11+">
</p>

[简体中文](README.md) | English

[mrX](https://github.com/mrXena/mrX) drivers for external GPIO expanders, ADCs, DACs, PWM controllers and SPI NOR flash. Install only the chips on your board. Multiple packages can share the same platform.

[Quick start](#quick-start) · [Local checks](#local-checks-and-ci) · [Documentation](#documentation)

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
├── gpio/      hc165, hc595, mcp23x17, pca9555, pcf8574
├── adc/       ads1x15, mcp3008
├── dac/       mcp4725, mcp4922
├── pwm/       pca9685
├── flash/     spi-nor
├── tests/     drivers.hts, test_bindings.py, pca9555.c, serial.c
└── ci/        run.py, README.md
```

## Driver packages

Each link opens the package guide (Chinese) with pin assignments, HardTree properties and C examples.

| Package | Device | Connection |
|---|---|---|
| [adc/ads1x15](adc/ads1x15/README.md) | TI ADS1015/ADS1115 I2C 4-channel ADC | I2C |
| [adc/mcp3008](adc/mcp3008/README.md) | Microchip MCP3008 8-channel SPI ADC | SPI |
| [dac/mcp4725](dac/mcp4725/README.md) | Microchip MCP4725 12-bit I2C DAC | I2C |
| [dac/mcp4922](dac/mcp4922/README.md) | Microchip MCP4922 dual 12-bit SPI DAC | SPI |
| [flash/spi-nor](flash/spi-nor/README.md) | Generic JEDEC SPI NOR flash | SPI |
| [gpio/hc165](gpio/hc165/README.md) | 74HC165 parallel-in serial-out GPIO expander | GPIO |
| [gpio/hc595](gpio/hc595/README.md) | 74HC595 serial-in parallel-out GPIO expander | GPIO |
| [gpio/mcp23x17](gpio/mcp23x17/README.md) | Microchip MCP23017/MCP23S17 16-bit GPIO expander | I2C / SPI |
| [gpio/pca9555](gpio/pca9555/README.md) | NXP PCA9555 16-bit I2C GPIO expander | I2C |
| [gpio/pcf8574](gpio/pcf8574/README.md) | NXP PCF8574/PCF8574A 8-bit I2C GPIO expander | I2C |
| [pwm/pca9685](pwm/pca9685/README.md) | NXP PCA9685 16-channel I2C PWM controller | I2C |

## Quick start

Use Git and Python 3.11+ in the mrX `develop` root. Replace `main` with a tested commit ID for reproducible builds.

```bash
python -m pip install -r scripts/requirements.txt
python scripts package install https://github.com/mrXena/component-drivers.git --ref main --path gpio/pca9555
python scripts package status pca9555 --check
python scripts kconfig
```

Install a platform, then enable `MR_USE_DRIVER_GPIO` and `MR_USE_DRIVER_I2C` for the PCA9555. Add this node inside the board root. Replace `i2c0` with your controller label and set the 7-bit address according to the address pins:

```dts
io16 {
    compatible = "gpio,pca9555";
    i2c = <&i2c0>;
    addr = <0x20>;
};
```

Run `python scripts htc -i board.hts` from the framework root and rebuild. CMake collects the installed sources; for an IDE project, include the C files under `components/pca9555/`. The offline guide is `components/pca9555/README.md`.

## Bus ownership and troubleshooting

- Set up the controller before the external device. Keep it alive until all dependent devices have shut down. Release each reference obtained with `mr_driver_find()` using `mr_driver_put()`.
- Serialize multi-message operations on shared buses. Use task context. A short transfer can leave the physical outputs different from the cached state; verify the device before retrying.
- If `mr_driver_find("io16")` fails, check the node name, generated header, Kconfig flags and linker registration sections. If the device does not acknowledge, check pull-ups, power and address pins.

To add a driver, place its manifest, code, binding and guide together under `<class>/<name>/`. Update the index and tests. See [PCA9555](gpio/pca9555/README.md) for a complete example.

## Local checks and CI

Use Windows and MinGW-w64 GCC. The Win64 job checks each installation and its bindings. Simulated transactions cover PCA9555, MCP3008 and HC595; validate electrical behavior on the board.

Run from this repository with the mrX `develop` checkout at `../mrX` and the required toolchain on PATH:

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64
```

## Documentation

- [Test sources](tests/drivers.hts) · [Package guide (Chinese)](README.md)
- [mrX · Integration](https://github.com/mrXena/mrX/blob/develop/document/usage.md) · [Packages](https://github.com/mrXena/mrX/blob/develop/document/scripts/package/package.md) · [Framework tests](https://github.com/mrXena/mrX/blob/develop/document/test/test.md)
- [Test matrix and tools](ci/README.md) · [GitHub Actions](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

## License

[Apache-2.0](LICENSE)
