# PCA9555 GPIO 扩展

通过 I2C 总线驱动 16 位 GPIO 扩展芯片 PCA9555，将 P00~P07（引脚 `0`~`7`）与 P10~P17（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

| 项目 | 说明 |
|:---|:---|
| 包名 | `pca9555` |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pca9555"` 或 `"gpio,pca9555"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/gpio/mr_gpio.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/pca9555 --ref main
python scripts package status pca9555 --check
python scripts kconfig
```

### 接线与 HardTree 示例

示例将 A2:A0 接低（7 位地址 `0x20`），P0.2 用作输入（需有确定外部电平），P1.2 用作输出。SDA、SCL 需要上拉。在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
io16 {
    /* 绑定 PCA9555 驱动 */
    compatible = "gpio,pca9555";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x20>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/pca9555/` 下的 `.c` 文件）。属性约束见同目录 [binding](gpio_pca9555.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 是 | - | I2C 总线驱动 phandle |
| `addr` | 是 | - | 7 位 I2C 从机地址（`0x20`~`0x27`） |
| `exist-mask` | 否 | `0xffffU` | 存在掩码（强制裁剪为 16 位） |
| `invert-mask` | 否 | `0x0000U` | 低有效反相掩码 |

## 快速上手

先对底层 I2C 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pca9555_example(void) {
    mr_uint32_t mask = 0;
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

    /* 3. 配置 P0.2 为输入，P1.2 为推挽输出（初始高电平） */
    if (mr_gpio_input(drv, 2, MR_GPIO_PULL_NONE) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 10, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 4. 读取整端口实际电平 */
    mr_gpio_port_read(drv, &mask);

    /* 5. 归还驱动引用 */
    mr_driver_put(drv);
}
```

## 运行语义与限制

- **模式与电气能力**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`、`MR_GPIO_PULL_NONE`）。不支持上下拉、开漏输出、复用功能、模拟模式及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`。
- **输出预装与端口写**：配置输出模式时先更新输出锁存寄存器（`0x02`/`0x03`），再切换方向寄存器（`0x06`/`0x07`）。`mr_gpio_port_write` 仅更新方向为输出的引脚位。
- **读写语义**：`mr_gpio_read` / `mr_gpio_port_read` 读取输入端口寄存器（`0x00`/`0x01`）反映引脚实际电平；`mr_gpio_configuration` 回读方向与输出锁存寄存器。
- **非原子性与上下文**：两个 8 位端口寄存器分两次独立 I2C 事务读写，不保证 16 位原子更新或同时采样；接口为同步阻塞总线传输，内部无互斥锁，不可在 ISR 中调用。

## 常见问题

- **I2C 无应答**：检查地址引脚与 I2C 上拉，确认使用未左移的 7 位地址。
- **验证方式**：分别切换两个端口上的输入，确认低八位和高八位映射；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/pca9555/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 GPIO API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
