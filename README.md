# component-drivers

<p align="left">
  <a href="https://github.com/mrXena/component-drivers/stargazers"><img src="https://img.shields.io/github/stars/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Stars" alt="GitHub stars"></a>
  <a href="https://github.com/mrXena/component-drivers/network/members"><img src="https://img.shields.io/github/forks/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Forks" alt="GitHub forks"></a>
  <a href="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml"><img src="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/Language-C99-00599C?style=flat-square" alt="Language">
  <img src="https://img.shields.io/badge/Python-3.11+-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python">
</p>

简体中文 | [English](README_en.md)

[mrX](https://github.com/mrXena/mrX) 可选外扩芯片驱动组件，提供 GPIO 扩展、ADC、DAC、PWM 与 SPI NOR Flash 芯片后端。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [运行语义与限制](#运行语义与限制) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 架构概览

```text
Application -> mrX GPIO / ADC / DAC / PWM / FLASH APIs
                          |
                   components/<name>/   <- HardTree binding
                          |
                Platform GPIO / I2C / SPI -> external chip
```

## 目录结构

```text
component-drivers/
├── gpio/       # hc165, hc595, mcp23x17, pca9555, pcf8574
├── adc/        # ads1x15, mcp3008
├── dac/        # mcp4725, mcp4922
├── pwm/        # pca9685
├── flash/      # spi-nor
├── documents/  # 文档目录
├── tests/      # drivers.hts, test_bindings.py, pca9555.c, serial.c
└── ci/         # run.py, README.md
```

## 功能概览

| 外设  | 包名       | 仓库路径                                 | 芯片 / 功能                         | 依赖外设         |
|-------|------------|------------------------------------------|-------------------------------------|------------------|
| GPIO  | `hc165`    | [gpio/hc165](gpio/hc165/README.md)       | 74HC165 并行输入串行输出扩展        | GPIO             |
| GPIO  | `hc595`    | [gpio/hc595](gpio/hc595/README.md)       | 74HC595 串行输入并行输出扩展        | GPIO             |
| GPIO  | `mcp23x17` | [gpio/mcp23x17](gpio/mcp23x17/README.md) | MCP23017（I2C）/ MCP23S17（SPI）    | GPIO、I2C 或 SPI |
| GPIO  | `pca9555`  | [gpio/pca9555](gpio/pca9555/README.md)   | PCA9555 16 位 I2C GPIO 扩展         | GPIO、I2C        |
| GPIO  | `pcf8574`  | [gpio/pcf8574](gpio/pcf8574/README.md)   | PCF8574/PCF8574A 8 位 I2C GPIO 扩展 | GPIO、I2C        |
| ADC   | `ads1x15`  | [adc/ads1x15](adc/ads1x15/README.md)     | ADS1015/ADS1115 4 通道 I2C ADC      | ADC、I2C         |
| ADC   | `mcp3008`  | [adc/mcp3008](adc/mcp3008/README.md)     | MCP3008 8 通道 SPI ADC              | ADC、SPI         |
| DAC   | `mcp4725`  | [dac/mcp4725](dac/mcp4725/README.md)     | MCP4725 12 位 I2C DAC               | DAC、I2C         |
| DAC   | `mcp4922`  | [dac/mcp4922](dac/mcp4922/README.md)     | MCP4922 双通道 12 位 SPI DAC        | DAC、SPI         |
| PWM   | `pca9685`  | [pwm/pca9685](pwm/pca9685/README.md)     | PCA9685 16 通道 12 位 I2C PWM       | PWM、I2C         |
| FLASH | `spi-nor`  | [flash/spi-nor](flash/spi-nor/README.md) | 通用 JEDEC SPI NOR Flash            | FLASH、SPI       |

## 安装与配置

准备 Python 3.11+ 和 Git，先为工程安装目标平台。在 mrX `develop` 根目录按需安装组件，`--path` 指定包所在子目录，`--ref` 可固定为标签或完整提交 ID。以下以 74HC595 为例。

```bash
python -m pip install -r scripts/requirements.txt
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc595 --ref main
python scripts package status hc595 --check
python scripts kconfig
```

### 配置项

各驱动不新增 Kconfig 开关，启用依赖框架外设开关，如 `MR_USE_DRIVER_GPIO`、`MR_USE_DRIVER_I2C`、`MR_USE_DRIVER_SPI`、`MR_USE_DRIVER_ADC`、`MR_USE_DRIVER_DAC`、`MR_USE_DRIVER_PWM`、`MR_USE_DRIVER_FLASH`。各包所需的开关与依赖见[功能概览](#功能概览)中对应包的 README。以下示例需要在 Kconfig 中启用 `MR_USE_DRIVER_GPIO`。CMake 自动收集 `components/hc595/` 下的源码，HTC 自动加载该目录下的 binding。手动维护工程时，将该目录下的 C 文件加入构建。

也可以在工程的 `packages.toml` 中声明并执行 `python scripts package sync`：

```toml
[packages]
hc595 = { git = "https://github.com/mrXena/component-drivers.git", path = "gpio/hc595", ref = "main" }
```

卸载示例：`python scripts package uninstall hc595`。同时移除板级节点和工程依赖声明，再重新生成配置。

安装后可离线阅读 `components/<包名>/README.md`。早期标签 `v1.0.0` 的文档集中在仓库首页，未随包安装。

## 快速上手

将 SER、SRCLK、RCLK 接输出。不由软件控制时，保持 SRCLR 为高、OE 为低；上电时若需禁止输出，应单独控制 OE。

将以下节点加入 `board.hts` 根节点，按实际接线替换 `gpio0` 和三个引脚编号。

```dts
gpio_hc595 {
    compatible = "gpio,hc595";
    ser = <&gpio0 3>;
    srclk = <&gpio0 4>;
    rclk = <&gpio0 5>;
    exist-mask = <0xff>;
};
```

执行 `python scripts htc -i board.hts` 并重新构建。先初始化宿主 GPIO，再用 `mr_driver_find("gpio_hc595")` 查找扩展端口。完整调用顺序见 [74HC595 示例](gpio/hc595/README.md#快速上手)。

## 运行语义与限制

74HC595 的读操作返回驱动缓存的输出值。要确认引脚的实际电平，请在板上测量。

### I2C 与 SPI 设备

适用于通过 I2C 或 SPI 接入的 PCF8574、MCP23x17、PCA9555、ADS1x15、MCP3008、MCP4725、MCP4922 和 PCA9685 驱动。芯片特有的能力、接线和 HardTree 属性见各包的 `README.md`。

### 生命周期与总线所有权

- 应用必须先 setup 底层 I2C/SPI controller，再 setup 和使用外扩驱动。
- 外扩驱动只保存 HardTree 提供的 controller 指针，不取得 controller 的引用，也不代替应用 setup 或 shutdown controller。外扩驱动存活或正在执行操作时，controller 对象及其 backend 私有数据必须保持有效且处于可用状态。
- shutdown 或删除 controller 前，先停止对其所有外扩设备的访问，并 shutdown 这些外扩驱动。外扩驱动的 shutdown 不会自动关闭底层 controller。

### 并发与调用上下文

- 这些 backend 不提供实例锁或总线锁。调用方必须串行化同一外扩驱动实例的所有 `configure`、`configuration`、`read`、`write`、`start`、`stop`、`update` 和状态查询操作。
- 同一 controller 上不同设备的访问也必须按 controller 契约串行化。若 controller backend 自带总线队列或互斥，仍需保证一个外扩驱动公共调用包含的全部传输不会被另一个调用插入；仅保证单条 I2C/SPI message 原子性并不足够。
- ADS1x15 的启动转换、轮询和读取跨越多个总线事务，并发调用可能覆盖 MUX 配置导致读到其他通道的结果；GPIO 的读改写、PCA9685 的配置和提交也包含多步状态转换，交错执行可能造成丢失更新或软硬件状态失步。
- 不要从中断上下文调用这些 backend。部分操作会轮询、延时或执行多个总线事务，底层 controller 也未必支持中断上下文调用。

### 传输失败与恢复

- backend 只把完整完成预期消息数或字节数视为成功；短传输按 I/O 错误处理，底层 controller 返回的负错误码原样向上传递。
- 总线失败不保证物理芯片没有接收部分数据。带软件 shadow 或缓存状态的驱动只在完整成功后提交软件状态，因此错误后可能出现软硬件失步。恢复总线后，应用应按对应驱动文档重发完整目标配置或输出值；对安全相关输出，还应先通过板级手段进入安全状态。

## 常见问题

- HTC 找不到 binding：检查 `components/hc595/` 下的 `.binding.toml`、`compatible` 和 HTC 的默认扫描选项。
- 找不到 `gpio_hc595`：核对节点名和状态、生成的 `mr_hardgen.h`、驱动开关、参与链接的源码和注册段。
- 74HC595 无输出：检查 SER、SRCLK、RCLK 接线，确认正常工作时 OE 为低、SRCLR 为高。
- I2C 无应答：核对控制器初始化、供电、上拉与 7 位地址，确认没有把读写位算进地址。

## 本地验证与持续集成

使用 Windows 和 MinGW-w64 GCC。Win64 任务逐包检查安装文件并校验 binding，再通过仿真总线验证 PCA9555、MCP3008 和 HC595。其余芯片仍需结合实板验证。

在本仓库根目录执行。假设已将 mrX 的 `develop` 分支检出到相邻的 `../mrX`，并安装所需工具链：

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64
```

## 文档导航

- [包与接入文档](documents/README.md)
- [测试源码](tests/drivers.hts) · [详细说明](#功能概览)
- [mrX · 工程接入](https://github.com/mrXena/mrX/blob/develop/documents/usage.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) · [框架测试](https://github.com/mrXena/mrX/blob/develop/documents/tests/test.md)
- [测试矩阵与工具链](ci/README.md) · [GitHub Actions](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

### 新增驱动

1. 在 `<外设类别>/<包名>/` 下放置源码、binding、`package.toml` 和 `README.md`。将文档与驱动一起映射到 `components/<包名>/`。
2. 在包内说明硬件接线、Kconfig 开关、HardTree 属性、最小节点、C 示例和限制。示例节点名应与 `mr_driver_find()` 一致。
3. 更新上方索引，补充 `tests/` 中的测试，按 [CI 说明](ci/README.md) 验证。公共 API 见 [mrX 驱动文档](https://github.com/mrXena/mrX/blob/develop/documents/drivers/README.md)。

## 许可证

[Apache-2.0](LICENSE)
