# MCP23017 / MCP23S17 GPIO 扩展

通过 I2C（MCP23017）或 SPI（MCP23S17）总线驱动 16 位 GPIO 扩展芯片，将其 GPA0~7（引脚 `0`~`7`）与 GPB0~7（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

| 项目 | 说明 |
|:---|:---|
| 包名 | `mcp23x17` |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与（`MR_USE_DRIVER_I2C` 或 `MR_USE_DRIVER_SPI`）编译，由 HardTree `compatible = "gpio_mcp23x17"` 或 `"gpio,mcp23x17"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/gpio/mr_gpio.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_GPIO` 及对应总线开关（`MR_USE_DRIVER_I2C` 或 `MR_USE_DRIVER_SPI`）。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/mcp23x17 --ref main
python scripts package status mcp23x17 --check
python scripts kconfig
```

### 接线与 HardTree 示例

两种芯片均需保持 RESET 为高：

- **MCP23017（I2C）**：SDA、SCL 需要上拉；`addr` 填未左移的 7 位地址（A2:A0 接低时为 `0x20`）。
- **MCP23S17（SPI）**：将下方 `i2c` 和 `addr` 替换为 `spi = <&spi0 0>;` 和 `addr = <0>;`（按实际控制器标签、片选与 A2:A0 调整）。

在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
io16 {
    /* 绑定 MCP23x17 驱动 */
    compatible = "gpio,mcp23x17";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x20>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/mcp23x17/` 下的 `.c` 文件）。属性约束见同目录 [binding](gpio_mcp23x17.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 二选一 | 无 | I2C 总线驱动 phandle（MCP23017 使用） |
| `spi` | 二选一 | 无 | SPI 规格 `[phandle, cs]`（MCP23S17 使用） |
| `addr` | 是 | - | I2C 7 位地址（`0x20`~`0x27`）或 SPI 硬件地址 `A2:A0`（`0`~`7`） |
| `exist-mask` | 否 | `0xffffU` | 存在掩码（强制裁剪为 16 位） |
| `invert-mask` | 否 | `0x0000U` | 低有效反相掩码 |

每实例必须且只能配置 `i2c` 或 `spi` 其中之一，同时配置或均未配置时配置阶段返回 `-MR_EINVAL`。

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void mcp23x17_example(void) {
    mr_uint8_t level = 0;
    /* 1. 按 HardTree 节点名查找扩展端口 */
    mr_driver_t *drv = mr_driver_find("io16");
    if (drv == MR_NULL) {
        return;
    }

    /* 2. 初始化驱动实例 */
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 3. 配置 GPA0 为上拉输入，GPB0 为推挽输出（初始低电平） */
    if (mr_gpio_input(drv, 0, MR_GPIO_PULL_UP) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 8, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_LOW) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 4. 写入输出并读取输入电平 */
    if (mr_gpio_write(drv, 8, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_read(drv, 0, &level);

    /* 5. 归还驱动引用 */
    mr_driver_put(drv);
}
```

## 运行语义与限制

- **模式与电气能力**：支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE` / `MR_GPIO_PULL_UP`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`）。不支持开漏输出、下拉、复用功能、模拟模式及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`。
- **首次初始化与 SPI 寻址**：上游总线校验与芯片初始化仅在 `mr_gpio_configure` 中执行，读写或回读前须先成功调用至少一次 `mr_gpio_configure`。由于 MCP23S17 复位后 `HAEN=0`，首次写 `IOCON` 固定使用 SPI 地址 `0`，此后事务再使用 HardTree 的 `addr`；多片共用片选时切勿同时接管未启用 `HAEN` 的芯片。
- **输出预装与端口写**：配置输出模式时先写 `OLAT` 再切换 `IODIR`，避免切换瞬间输出旧锁存值。`mr_gpio_port_write` 仅更新输出引脚；两字节端口操作分两次单字节事务完成，不保证 16 位原子性。SPI 模式请求 1 MHz（校验生效速率在 `(0, 1 MHz]`）、Mode 0、8 位、MSB First、Master。
- **并发与上下文**：总线事务为同步阻塞操作，内部无互斥锁，不可在 ISR 中调用。

## 常见问题

- **总线通信异常**：核对芯片型号与总线类型（MCP23017 为 I2C，MCP23S17 为 SPI），并确认 RESET 为高。
- **验证方式**：分别测试 GPA 与 GPB 各一个输入，确认引脚编号与寄存器组对应；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/mcp23x17/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 GPIO API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
