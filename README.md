# component-drivers

<p align="left">
  <a href="https://github.com/mrXena/component-drivers/stargazers"><img src="https://img.shields.io/github/stars/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Stars" alt="GitHub stars"></a>
  <a href="https://github.com/mrXena/component-drivers/network/members"><img src="https://img.shields.io/github/forks/mrXena/component-drivers?style=flat-square&logo=github&label=GitHub%20Forks" alt="GitHub forks"></a>
  <a href="https://github.com/mrXena/component-drivers/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/mrXena/component-drivers/ci.yml?branch=main&style=flat-square&label=CI" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-Apache--2.0-blue?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/Language-C99-00599C?style=flat-square" alt="Language">
  <img src="https://img.shields.io/badge/Python-3.11+-3776AB?style=flat-square&logo=python&logoColor=white" alt="Python">
</p>

简体中文 | [English](README_en.md)

**component-drivers** 是 [mrX](https://github.com/mrXena/mrX) 的可选外扩芯片驱动集合，通过标准驱动模型接入外部 GPIO 扩展、ADC、DAC、PWM 与 SPI NOR Flash 芯片。

## 架构概览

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

## 支持的驱动

每个芯片驱动均为独立包，可按需单独安装。

| 外设 | 包名 | 芯片 / 功能 | 依赖开关 | 文档 |
|:---|:---|:---|:---|:---|
| GPIO | `hc165` | 74HC165 并入串出 8 位输入扩展 | GPIO | [README](gpio/hc165/README.md) |
| GPIO | `hc595` | 74HC595 串入并出 8 位输出扩展 | GPIO | [README](gpio/hc595/README.md) |
| GPIO | `mcp23x17` | MCP23017（I2C）/ MCP23S17（SPI）16 位扩展 | GPIO、I2C 或 SPI | [README](gpio/mcp23x17/README.md) |
| GPIO | `pca9555` | PCA9555 16 位 I2C GPIO 扩展 | GPIO、I2C | [README](gpio/pca9555/README.md) |
| GPIO | `pcf8574` | PCF8574 / PCF8574A 8 位 I2C GPIO 扩展 | GPIO、I2C | [README](gpio/pcf8574/README.md) |
| ADC | `ads1x15` | ADS1015 / ADS1115 4 通道 I2C ADC | ADC、I2C | [README](adc/ads1x15/README.md) |
| ADC | `mcp3008` | MCP3008 8 通道 10 位 SPI ADC | ADC、SPI | [README](adc/mcp3008/README.md) |
| DAC | `mcp4725` | MCP4725 单通道 12 位 I2C DAC | DAC、I2C | [README](dac/mcp4725/README.md) |
| DAC | `mcp4922` | MCP4922 双通道 12 位 SPI DAC | DAC、SPI | [README](dac/mcp4922/README.md) |
| PWM | `pca9685` | PCA9685 16 通道 12 位 I2C PWM | PWM、I2C | [README](pwm/pca9685/README.md) |
| FLASH | `spi-nor` | 通用 JEDEC SPI NOR Flash | FLASH、SPI | [README](flash/spi-nor/README.md) |

## 目录结构

```text
component-drivers/
├── gpio/       # hc165, hc595, mcp23x17, pca9555, pcf8574
├── adc/        # ads1x15, mcp3008
├── dac/        # mcp4725, mcp4922
├── pwm/        # pca9685
├── flash/      # spi-nor
├── documents/  # 仓库文档入口
├── tests/      # drivers.hts、test_bindings.py 与仿真回归测试
└── ci/         # 本地验证入口 run.py 与 CI 说明
```

## 快速开始

- **前置条件**：Python 3.11+、Git，以及已安装目标平台的 `mrX` 工程。
- **执行位置**：第 1～4 步在 **`mrX/` 根目录**执行。以下以 **`74HC595`（`gpio/hc595`）** 为例演示完整接入流程。

### 1. 安装主机工具依赖

```bash
python -m pip install -r scripts/requirements.txt
```

### 2. 安装所需驱动包

使用 `--path` 指定驱动所在子目录：

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc595 --ref main
```

> 团队或正式工程可将依赖写入 `packages.toml`（建议将 `main` 替换为已验证的提交 SHA），后续只需执行 `python scripts package sync`：
>
> ```toml
> [packages]
> hc595 = { git = "https://github.com/mrXena/component-drivers.git", path = "gpio/hc595", ref = "main" }
> ```

### 3. 在 Kconfig 中启用依赖的外设开关

各外扩驱动不新增独立 Kconfig 开关，只需启用对应的框架外设开关（本例为 `MR_USE_DRIVER_GPIO`）：

```bash
python scripts kconfig
```

### 4. 在 HardTree 中添加节点并生成头文件

将 SER、SRCLK、RCLK 接宿主输出引脚（不由软件控制时保持 SRCLR 高、OE 低）。在 `board.hts` 根节点下添加节点，按实际接线替换 `gpio0` 与引脚号：

```dts
gpio_hc595 {
    /* 绑定 74HC595 驱动 */
    compatible = "gpio,hc595";
    /* 串行数据输入 SER、移位时钟 SRCLK 与锁存时钟 RCLK */
    ser = <&gpio0 3>;
    srclk = <&gpio0 4>;
    rclk = <&gpio0 5>;
    /* 单片 8 位输出掩码 */
    exist-mask = <0xff>;
};
```

编译硬件树并生成 `mr_hardgen.h`（HTC 会自动加载 `components/hc595/` 下的 binding）：

```bash
python scripts htc -i board.hts
```

### 5. 纳入应用构建

- **CMake**：`mrX::mrx` 自动收集 `components/hc595/` 下的源码。
- **手工 / IDE**：将 `components/hc595/` 下的 `.c` 文件加入工程参与编译链接。

### 6. 在应用中使用

**先对宿主控制器（如 `gpio0`）执行 `mr_driver_setup()`**，再查找并操作扩展端口：

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc595_example(void) {
    /* 1. 按 HardTree 节点名查找扩展 GPIO 设备 */
    mr_driver_t *drv = mr_driver_find("gpio_hc595");
    if (drv == MR_NULL) {
        return;
    }

    /* 2. 初始化驱动实例（调用前须已 setup 宿主 gpio0） */
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 3. 首次配置初始化宿主引脚并清零输出，随后整端口写入 */
    if (mr_gpio_output(drv, 5, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH) == 0) {
        mr_gpio_port_write(drv, 0x000000a5U);
    }

    /* 4. 归还驱动引用 */
    mr_driver_put(drv);
}
```

其他芯片的接线、属性表与完整示例请直接查阅上表对应包的 `README.md`。

## 运行语义与限制

适用于 I2C / SPI 外扩驱动（PCF8574、MCP23x17、PCA9555、ADS1x15、MCP3008、MCP4725、MCP4922、PCA9685）：

- **生命周期与总线所有权**：必须先 `setup` 底层 I2C/SPI controller 再使用外扩驱动；外扩驱动不持有 controller 引用，关闭 controller 前须先停止访问并 `shutdown` 外扩驱动。
- **并发与调用上下文**：backend 不提供实例锁或总线锁，调用方需串行化同一实例及同一总线上涉及多步事务的调用；请勿在中断上下文调用。
- **传输失败与恢复**：短传输按 I/O 错误处理，底层负错误码原样透传；带软件 shadow 的驱动仅在完整成功后提交状态，总线恢复后建议重发完整目标配置。

## 常见问题

- **HTC 找不到 binding**：检查 `components/<包名>/` 下的 `.binding.toml` 与节点 `compatible` 字段。
- **找不到设备节点**：核对节点名与状态、生成的 `mr_hardgen.h`、驱动开关、参与链接的源码与注册段。
- **I2C 无应答**：确认控制器已初始化、上拉电阻与供电正常，且地址为 7 位地址（不含读写位）。
- **卸载驱动**：执行 `python scripts package uninstall <包名>`，同步移除板级节点与 `packages.toml` 条目并重新运行 `kconfig`。

## 本地验证与 CI

在本仓库根目录执行（需已将 `mrX` 检出到相邻的 `../mrX` 并安装 MinGW-w64 GCC）。Win64 任务会校验全部包的安装文件与 binding，并在仿真总线上回归测试 PCA9555、MCP3008 与 HC595。

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64
```

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件文档** | [包文档入口](documents/README.md) · [驱动列表](#支持的驱动) · [运行语义与限制](#运行语义与限制) | 全部驱动包索引与通用总线契约 |
| **测试参考** | [drivers.hts](tests/drivers.hts) | 驱动 binding 与仿真测试硬件树样例 |
| **mrX 框架** | [驱动框架](https://github.com/mrXena/mrX/blob/develop/documents/drivers/README.md) · [工程接入](https://github.com/mrXena/mrX/blob/develop/documents/usage.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共外设 API、接入流程与包命令 |
| **验证与 CI** | [测试矩阵与工具链](ci/README.md) · [GitHub Actions](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml) | 验证任务、本地复现与 CI 状态 |

## 新增驱动

1. 在 `<外设类别>/<包名>/` 下放置源码、binding、`package.toml` 和 `README.md`，并将文档一并映射到 `components/<包名>/`。
2. 在包内 `README.md` 说明硬件接线、依赖开关、HardTree 属性、示例与限制（确保节点名与 `mr_driver_find()` 一致）。
3. 更新上方驱动表、补充 `tests/` 测试并按 [CI 说明](ci/README.md) 验证。

## 许可证

本项目基于 [Apache-2.0](LICENSE) 许可证开源。
