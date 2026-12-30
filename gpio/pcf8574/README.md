# PCF8574 / PCF8574A GPIO 扩展

通过 I2C 总线驱动 8 位准双向 I/O 扩展芯片 PCF8574/PCF8574A，将引脚 `0`~`7` 呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                        |
|----------|-----------------------------------------------------------------------------------------------------------------------------|
| 包名     | `pcf8574`                                                                                                                   |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pcf8574"` 或 `"gpio,pcf8574"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                         |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/pcf8574 --ref main
python scripts package status pcf8574 --check
python scripts kconfig
```

### 接线与 HardTree 示例

PCF8574 的 A2:A0 为 `001` 时地址为 `0x21`，PCF8574A 同样接线为 `0x39`。读取输入前应先释放相应引脚。SDA、SCL 需要上拉，`addr` 填未左移的 7 位地址。

将以下节点加入 `board.hts` 的根节点内，替换 `i2c0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
io8 {
    compatible = "gpio,pcf8574";
    i2c = <&i2c0>;
    addr = <0x21>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/pcf8574/` 下的 C 文件。属性约束见同目录的 [binding](gpio_pcf8574.binding.toml)。

### HardTree 属性

| 属性          | 必需 | 默认值  | 说明                                                                 |
|---------------|------|---------|----------------------------------------------------------------------|
| `i2c`         | 是   | -       | I2C 总线驱动 phandle                                                 |
| `addr`        | 是   | -       | 7 位 I2C 地址（PCF8574 为 `0x20`~`0x27`，PCF8574A 为 `0x38`~`0x3f`） |
| `exist-mask`  | 否   | `0xffU` | 存在掩码（强制裁剪为 8 位）                                          |
| `invert-mask` | 否   | `0x00U` | 低有效反相掩码                                                       |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pcf8574_example(void) {
    mr_uint8_t level = 0;
    mr_driver_t *drv = mr_driver_find("io8"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    if (mr_gpio_input(drv, 0, MR_GPIO_PULL_NONE) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 1, MR_GPIO_OTYPE_OD, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_write(drv, 1, MR_GPIO_LEVEL_LOW) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_read(drv, 0, &level);

    mr_driver_put(drv);
}
```

## 运行语义与限制

- **准双向 I/O 与模式限制**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_OD`、`MR_GPIO_PULL_NONE`）。拒绝推挽输出、上下拉、模拟、复用及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。芯片内部高电平带有弱上拉电流，此处用 `MR_GPIO_OTYPE_OD` 表达“低电平强下拉、高电平释放”的准双向语义。上游 I2C 总线就绪（`-MR_ENODEV`）与地址合法性（`-MR_EINVAL`）校验在 `mr_gpio_configure` 中执行。
- **输入位锁定与软件缓存**：软件初始状态为全输入（`inputs = 0xff`）、锁存全高（`shadow = 0xff`）。每次写端口时均执行 `shadow | inputs`，保证所有输入引脚在总线上维持高电平释放态；`mr_gpio_configuration` 直接读取软件缓存的 `inputs` 与 `shadow`。
- **读写语义**：芯片无寄存器地址，每次端口读写仅传输 1 字节。`mr_gpio_read` / `mr_gpio_port_read` 直接从 I2C 读取当前真实引脚电平；仅当 I2C 写事务成功时才提交更新 `inputs` 与 `shadow`，总线出错后可通过重新写入恢复同步。
- **上下文限制**：I2C 传输为同步阻塞操作，内部无互斥锁，不可在 ISR 中调用。

## 常见问题

输入始终为低时，检查准双向端口是否已写入高电平并释放。

## 本地验证与持续集成

释放一个引脚，再用外部信号拉低，检查读取值。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/pcf8574/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
