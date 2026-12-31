# component-drivers

<p align="left">
  <a href="https://github.com/mrXena/component-drivers/stargazers"><img src="https://img.shields.io/github/stars/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Stars" alt="GitHub stars"></a>
  <a href="https://github.com/mrXena/component-drivers/network/members"><img src="https://img.shields.io/github/forks/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Forks" alt="GitHub forks"></a>
  <a href="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/mrXena/component-drivers/ci.yml?branch=main&style=flat-square&label=CI" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/Language-C99-00599C?style=flat-square" alt="Language">
  <img src="https://img.shields.io/badge/Python-3.11+-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python">
</p>

[简体中文](README.md) | English

**component-drivers** is a collection of optional external expansion chip drivers for [mrX](https://github.com/mrXena/mrX), exposing GPIO expanders, ADCs, DACs, PWM controllers, and SPI NOR Flash through the standard mrX driver model.

## Architecture Overview

```text
  +-------------------------------------------------------------------+
  |      Your Application (mrX GPIO / ADC / DAC / PWM / FLASH API)    |
  +---------------------------------+---------------------------------+
                                    | Standard driver ops
                                    v
  +-------------------------------------------------------------------+
  |         component-drivers (installed to components/<name>/)       |
  |             HardTree compatible binding -> chip backend           |
  +---------------------------------+---------------------------------+
                                    | Host bus / pin calls
                                    v
  +-------------------------------------------------------------------+
  |            Platform GPIO / I2C / SPI -> External Chip             |
  +-------------------------------------------------------------------+
```

## Supported Drivers

Each chip driver is packaged independently and can be installed on demand.

| Peripheral | Package | Chip / Function | Required Switches | Docs |
|:---|:---|:---|:---|:---|
| GPIO | `hc165` | 74HC165 8-bit parallel-in serial-out expander | GPIO | [README](gpio/hc165/README.md) |
| GPIO | `hc595` | 74HC595 8-bit serial-in parallel-out expander | GPIO | [README](gpio/hc595/README.md) |
| GPIO | `mcp23x17` | MCP23017 (I2C) / MCP23S17 (SPI) 16-bit expander | GPIO, I2C or SPI | [README](gpio/mcp23x17/README.md) |
| GPIO | `pca9555` | PCA9555 16-bit I2C GPIO expander | GPIO, I2C | [README](gpio/pca9555/README.md) |
| GPIO | `pcf8574` | PCF8574 / PCF8574A 8-bit I2C GPIO expander | GPIO, I2C | [README](gpio/pcf8574/README.md) |
| ADC | `ads1x15` | ADS1015 / ADS1115 4-channel I2C ADC | ADC, I2C | [README](adc/ads1x15/README.md) |
| ADC | `mcp3008` | MCP3008 8-channel 10-bit SPI ADC | ADC, SPI | [README](adc/mcp3008/README.md) |
| DAC | `mcp4725` | MCP4725 single-channel 12-bit I2C DAC | DAC, I2C | [README](dac/mcp4725/README.md) |
| DAC | `mcp4922` | MCP4922 dual-channel 12-bit SPI DAC | DAC, SPI | [README](dac/mcp4922/README.md) |
| PWM | `pca9685` | PCA9685 16-channel 12-bit I2C PWM | PWM, I2C | [README](pwm/pca9685/README.md) |
| FLASH | `spi-nor` | Generic JEDEC SPI NOR Flash | FLASH, SPI | [README](flash/spi-nor/README.md) |

## Directory Structure

```text
component-drivers/
├── gpio/       # hc165, hc595, mcp23x17, pca9555, pcf8574
├── adc/        # ads1x15, mcp3008
├── dac/        # mcp4725, mcp4922
├── pwm/        # pca9685
├── flash/      # spi-nor
├── documents/  # Documentation index
├── tests/      # drivers.hts, test_bindings.py, and sim tests
└── ci/         # Local verification runner run.py and CI notes
```

## Quick Start

- **Prerequisites**: Python 3.11+, Git, and an `mrX` workspace with a target platform installed.
- **Working directory**: Run steps 1–4 from the **`mrX/` root directory**. Below is a complete walkthrough using **`74HC595` (`gpio/hc595`)**.

### 1. Install Host Tool Dependencies

```bash
python -m pip install -r scripts/requirements.txt
```

### 2. Install the Driver Package

Pass the package subdirectory with `--path`:

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc595 --ref main
```

> For reproducible team projects, declare it in `packages.toml` (replace `main` with a verified commit SHA) and run `python scripts package sync`:
>
> ```toml
> [packages]
> hc595 = { git = "https://github.com/mrXena/component-drivers.git", path = "gpio/hc595", ref = "main" }
> ```

### 3. Enable Required Peripheral Switches in Kconfig

External chip drivers do not add their own Kconfig switches; simply enable the corresponding framework peripheral switch (`MR_USE_DRIVER_GPIO` for this example):

```bash
python scripts kconfig
```

### 4. Add a HardTree Node and Generate Headers

Connect SER, SRCLK, and RCLK to host outputs (keep SRCLR high and OE low if not software-controlled). Add the node under the root of `board.hts`, replacing `gpio0` and pin numbers with your wiring:

```dts
gpio_hc595 {
    /* Bind 74HC595 driver */
    compatible = "gpio,hc595";
    /* Serial data input SER, shift clock SRCLK, and latch clock RCLK */
    ser = <&gpio0 3>;
    srclk = <&gpio0 4>;
    rclk = <&gpio0 5>;
    /* 8-bit output mask (1 chip) */
    exist-mask = <0xff>;
};
```

Compile the hardware tree to generate `mr_hardgen.h` (HTC automatically discovers bindings under `components/hc595/`):

```bash
python scripts htc -i board.hts
```

### 5. Add to Your Build

- **CMake**: `mrX::mrx` automatically collects sources under `components/hc595/`.
- **Manual / IDE**: Add `.c` files under `components/hc595/` to your project.

### 6. Use the Driver in C

**Call `mr_driver_setup()` on the host controller (e.g., `gpio0`) first**, then look up and use the expander:

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc595_example(void) {
    /* 1. Find the expanded GPIO device by its HardTree node name */
    mr_driver_t *drv = mr_driver_find("gpio_hc595");
    if (drv == MR_NULL) {
        return;
    }

    /* 2. Set up the expander (host gpio0 must already be set up) */
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 3. First config initializes host pins and clears outputs before writing */
    if (mr_gpio_output(drv, 5, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH) == 0) {
        mr_gpio_port_write(drv, 0x000000a5U);
    }

    /* 4. Release the driver reference */
    mr_driver_put(drv);
}
```

See each package's `README.md` in the table above for chip-specific wiring, properties, and full examples.

## Semantics & Limitations

Applies to I2C / SPI expansion drivers (PCF8574, MCP23x17, PCA9555, ADS1x15, MCP3008, MCP4725, MCP4922, PCA9685):

- **Lifecycle & bus ownership**: Set up the underlying I2C/SPI controller before using the expander. Expansion drivers do not take a reference to the controller; stop access and shut down expanders before shutting down the controller.
- **Concurrency & context**: Backends provide no instance or bus locking. Serialize multi-step operations on the same instance and shared bus, and do not call these backends from interrupt context.
- **Error handling & recovery**: Short transfers fail as I/O errors and negative controller codes propagate verbatim. Drivers with software shadow state commit only after full success; resend the full target configuration after bus recovery.

## Troubleshooting

- **HTC cannot find binding**: Check `.binding.toml` under `components/<pkg>/` and your node's `compatible` string.
- **Device not found**: Verify node name, status, generated `mr_hardgen.h`, driver switch, linked sources, and linker sections.
- **I2C NACK**: Check controller setup, power, pull-ups, and that you passed a 7-bit address without the R/W bit.
- **Uninstall**: Run `python scripts package uninstall <pkg>`, remove the board node and `packages.toml` entry, then rerun `kconfig`.

## Local Verification & CI

Run from this repository root with `mrX` checked out at `../mrX` and MinGW-w64 GCC installed. The Win64 job checks package manifests and bindings and runs simulation tests for PCA9555, MCP3008, and HC595.

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64
```

## Documentation Navigation

| Category | Documents | Description |
|:---|:---|:---|
| **Component Docs** | [Docs Index](documents/README.md) · [Supported Drivers](#supported-drivers) · [Semantics & Limitations](#semantics--limitations) | Driver catalog and shared bus contracts |
| **Test Reference** | [drivers.hts](tests/drivers.hts) | Hardware tree sample for binding and sim tests |
| **mrX Framework** | [Driver Framework](https://github.com/mrXena/mrX/blob/develop/documents/drivers/README.md) · [Usage Guide](https://github.com/mrXena/mrX/blob/develop/documents/usage.md) · [Package Management](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | Standard peripheral APIs, integration, and package commands |
| **Verification & CI** | [CI Matrix & Toolchains](ci/README.md) · [GitHub Actions](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml) | Verification jobs, local reproduction, and CI status |

## Adding a Driver

1. Place sources, binding, `package.toml`, and `README.md` under `<category>/<pkg>/` and map the README to `components/<pkg>/`.
2. Document wiring, required switches, HardTree properties, minimal example, and limits (keeping the node name consistent with `mr_driver_find()`).
3. Update the table above, add tests under `tests/`, and verify per [CI notes](ci/README.md).

## License

This project is licensed under the [Apache-2.0](LICENSE) License.
