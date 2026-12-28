# mrX-component-drivers

[mrX](https://github.com/Mac-Rsh/mrX) 可选外扩芯片驱动组件，提供 GPIO 扩展、ADC、DAC、PWM 与 SPI NOR Flash 芯片后端。
各后端依赖 mrX 核心的外设类驱动框架；安装后由 CMake 自动收集 `components/` 下的源码，并由 HTC 自动加载
`components/` 下的 HardTree binding。驱动仍由对应的 `MR_USE_DRIVER_*` 与总线驱动开关控制编译。

## 包列表

| 外设  | 包名       | 仓库路径        | 芯片 / 功能                         | 依赖外设         |
|-------|------------|-----------------|-------------------------------------|------------------|
| GPIO  | `hc165`    | `gpio/hc165`    | 74HC165 并行输入串行输出扩展        | GPIO             |
| GPIO  | `hc595`    | `gpio/hc595`    | 74HC595 串行输入并行输出扩展        | GPIO             |
| GPIO  | `mcp23x17` | `gpio/mcp23x17` | MCP23017（I2C）/ MCP23S17（SPI）    | GPIO、I2C 或 SPI |
| GPIO  | `pca9555`  | `gpio/pca9555`  | PCA9555 16 位 I2C GPIO 扩展         | GPIO、I2C        |
| GPIO  | `pcf8574`  | `gpio/pcf8574`  | PCF8574/PCF8574A 8 位 I2C GPIO 扩展 | GPIO、I2C        |
| ADC   | `ads1x15`  | `adc/ads1x15`   | ADS1015/ADS1115 4 通道 I2C ADC      | ADC、I2C         |
| ADC   | `mcp3008`  | `adc/mcp3008`   | MCP3008 8 通道 SPI ADC              | ADC、SPI         |
| DAC   | `mcp4725`  | `dac/mcp4725`   | MCP4725 12 位 I2C DAC               | DAC、I2C         |
| DAC   | `mcp4922`  | `dac/mcp4922`   | MCP4922 双通道 12 位 SPI DAC        | DAC、SPI         |
| PWM   | `pca9685`  | `pwm/pca9685`   | PCA9685 16 通道 12 位 I2C PWM       | PWM、I2C         |
| FLASH | `spi-nor`  | `flash/spi-nor` | 通用 JEDEC SPI NOR Flash            | FLASH、SPI       |

## 安装

在支持 `package` 命令的 mrX 根目录按需安装，`--path` 指定包所在子目录，`--ref` 可固定为标签或完整提交 ID：

```bash
python scripts package install https://github.com/Mac-Rsh/mrX-component-drivers.git --path gpio/pca9555 --ref v1.0.0
python scripts package status pca9555 --check
python scripts package uninstall pca9555
```

安装后源码和 binding 位于 `components/<包名>/`（例如 `components/pca9555/`）。在 Kconfig 中启用对应外设类与
总线驱动后，即可在 HardTree 中使用该芯片的 `compatible`（如 `"gpio,pca9555"`）。芯片属性、运行语义与示例见主仓库
[设备驱动文档](https://github.com/Mac-Rsh/mrX/blob/develop/document/drivers/README.md)。

也可以在工程的 `packages.toml` 中声明并执行 `python scripts package sync`：

```toml
[packages]
pca9555 = { git = "https://github.com/Mac-Rsh/mrX-component-drivers.git", path = "gpio/pca9555", ref = "v1.0.0" }
```
