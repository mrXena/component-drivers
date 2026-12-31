# PCF8574 / PCF8574A GPIO 扩展

通过 I2C 总线驱动 8 位准双向 I/O 扩展芯片 PCF8574/PCF8574A，将引脚 `0`~`7` 呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

| 项目 | 说明 |
|:---|:---|
| 包名 | `pcf8574` |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pcf8574"` 或 `"gpio,pcf8574"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/gpio/mr_gpio.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/pcf8574 --ref main
python scripts package status pcf8574 --check
python scripts kconfig
```

### 接线与 HardTree 示例

PCF8574 的 A2:A0 为 `001` 时地址为 `0x21`，PCF8574A 同样接线为 `0x39`。读取输入前应先释放相应引脚。SDA、SCL 需要上拉。在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
io8 {
    /* 绑定 PCF8574 驱动 */
    compatible = "gpio,pcf8574";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x21>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/pcf8574/` 下的 `.c` 文件）。属性约束见同目录 [binding](gpio_pcf8574.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 是 | - | I2C 总线驱动 phandle |
| `addr` | 是 | - | 7 位 I2C 地址（PCF8574 为 `0x20`~`0x27`，PCF8574A 为 `0x38`~`0x3f`） |
| `exist-mask` | 否 | `0xffU` | 存在掩码（强制裁剪为 8 位） |
| `invert-mask` | 否 | `0x00U` | 低有效反相掩码 |

## 快速上手

先对底层 I2C 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pcf8574_example(void) {
    mr_uint8_t level = 0;
    /* 1. 按 HardTree 节点名查找扩展端口 */
    mr_driver_t *drv = mr_driver_find("io8");
    if (drv == MR_NULL) {
        return;
    }

    /* 2. 初始化驱动实例 */
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 3. 配置引脚 0 为输入，引脚 1 为开漏输出（准双向高电平释放态） */
    if (mr_gpio_input(drv, 0, MR_GPIO_PULL_NONE) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 1, MR_GPIO_OTYPE_OD, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 4. 拉低引脚 1 并读取引脚 0 的实际电平 */
    if (mr_gpio_write(drv, 1, MR_GPIO_LEVEL_LOW) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_read(drv, 0, &level);

    /* 5. 归还驱动引用 */
    mr_driver_put(drv);
}
```

## 运行语义与限制

- **准双向 I/O 与模式限制**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_OD`、`MR_GPIO_PULL_NONE`）。拒绝推挽输出、上下拉、模拟、复用及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`。
- **输入位锁定与软件缓存**：软件初始状态为全输入（`inputs = 0xff`）、锁存全高（`shadow = 0xff`）。每次写端口时均执行 `shadow | inputs`，保证所有输入引脚维持高电平释放态。
- **读写语义**：芯片无寄存器地址，每次端口读写仅传输 1 字节。`mr_gpio_read` / `mr_gpio_port_read` 直接从 I2C 读取当前真实引脚电平；仅在 I2C 写事务成功后提交软件缓存。
- **上下文限制**：I2C 传输为同步阻塞操作，内部无互斥锁，不可在 ISR 中调用。

## 常见问题

- **输入始终为低**：检查准双向端口是否已写入高电平并释放。
- **验证方式**：释放一个引脚，再用外部信号拉低并检查读取值；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/pcf8574/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 GPIO API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
