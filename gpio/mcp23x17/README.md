# MCP23017 / MCP23S17 GPIO 扩展

通过 I2C（MCP23017）或 SPI（MCP23S17）总线驱动 16 位 GPIO 扩展芯片，将其 GPA0~7（引脚 `0`~`7`）与 GPB0 ~7（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                                                   |
|----------|--------------------------------------------------------------------------------------------------------------------------------------------------------|
| 包名     | `mcp23x17`                                                                                                                                             |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与（`MR_USE_DRIVER_I2C` 或 `MR_USE_DRIVER_SPI`）编译，由 HardTree `compatible = "gpio_mcp23x17"` 或 `"gpio,mcp23x17"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                                                    |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/mcp23x17 --ref main
python scripts package status mcp23x17 --check
python scripts kconfig
```

### 接线与 HardTree 示例

两种芯片都要保持 RESET 为高。按型号选择一种接法：

- MCP23017：SDA、SCL 需要上拉。`addr` 填未左移的 7 位地址，A2:A0 接低时为 `0x20`。
- MCP23S17：将示例中的 `i2c` 和 `addr` 两行换成 `spi = <&spi0 0>; addr = <0>;`。按实际控制器标签、片选编号和 A2:A0 调整。

将以下节点加入 `board.hts` 的根节点内，替换 `i2c0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
io16 {
    compatible = "gpio,mcp23x17";
    i2c = <&i2c0>;
    addr = <0x20>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/mcp23x17/` 下的 C 文件。属性约束见同目录的 [binding](gpio_mcp23x17.binding.toml)。

### HardTree 属性

| 属性          | 必需   | 默认值    | 说明                                                            |
|---------------|--------|-----------|-----------------------------------------------------------------|
| `i2c`         | 二选一 | 无        | I2C 总线驱动 phandle（MCP23017 使用）                           |
| `spi`         | 二选一 | 无        | SPI 规格 `[phandle, cs]`（MCP23S17 使用）                       |
| `addr`        | 是     | -         | I2C 7 位地址（`0x20`~`0x27`）或 SPI 硬件地址 `A2:A0`（`0`~`7`） |
| `exist-mask`  | 否     | `0xffffU` | 存在掩码（强制裁剪为 16 位）                                    |
| `invert-mask` | 否     | `0x0000U` | 低有效反相掩码                                                  |

每实例必须且只能配置 `i2c` 或 `spi` 其中之一，同时配置或均未配置时配置阶段返回 `-MR_EINVAL`。

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void mcp23x17_example(void) {
    mr_uint8_t level = 0;
    mr_driver_t *drv = mr_driver_find("io16"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    if (mr_gpio_input(drv, 0, MR_GPIO_PULL_UP) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 8, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_LOW) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_write(drv, 8, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_read(drv, 0, &level);

    mr_driver_put(drv);
}
```

## 运行语义与限制

- **模式与电气能力**：支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE` / `MR_GPIO_PULL_UP`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`）。不支持开漏输出、下拉、复用功能、模拟模式及中断模式，传入返回 `-MR_ENOSYS`；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。
- **首次初始化与 SPI 寻址**：上游总线校验（未就绪返回 `-MR_ENODEV`，地址或总线非法返回 `-MR_EINVAL`）与芯片初始化仅在 `mr_gpio_configure` 中执行，读写或回读前须先成功调用至少一次 `mr_gpio_configure`。首次配置时驱动将 `IOCON` 设为 `BANK=0`、`HAEN=1`，并清零 `GPINTEN` 与 `POLARITY` 寄存器（极性反相统一由 GPIO 公共层 `invert_mask` 处理）。由于 MCP23S17 复位后 `HAEN=0`，第一次写 `IOCON` 固定使用 SPI 地址 `0`，此后事务再使用 HardTree 的 `addr`；因此多片共用片选时切勿同时接管未启用 `HAEN` 的芯片，RESET 引脚需由外部保持释放。
- **输出预装与端口写**：配置输出模式时先写 `OLAT` 再切换 `IODIR`，避免切换瞬间输出旧锁存值。`mr_gpio_port_write` 仅更新当前配置为输出的引脚，输入引脚的锁存位保持不变；两字节端口操作分两次单字节总线事务完成，不保证 16 位原子性，且 SPI 模式请求 1 MHz（校验实际生效速率在 `(0, 1 MHz]`）、Mode 0、8 位、MSB First、Master，不匹配时返回 `-MR_ENOSYS`。
- **并发与上下文**：总线事务为同步阻塞操作，内部无互斥锁，多执行流并发访问同一实例需由调用方或总线层序列化，不可在 ISR 中调用。

## 常见问题

核对芯片型号和总线类型：MCP23017 使用 I2C，MCP23S17 使用 SPI。

## 本地验证与持续集成

分别测试 GPA 和 GPB 各一个输入，确认引脚编号与寄存器组对应。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/mcp23x17/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
