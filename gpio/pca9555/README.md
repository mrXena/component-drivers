# PCA9555 GPIO 扩展

通过 I2C 总线驱动 16 位 GPIO 扩展芯片 PCA9555，将 P00~P07（引脚 `0`~`7`）与 P10 ~P17（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                        |
|----------|-----------------------------------------------------------------------------------------------------------------------------|
| 包名     | `pca9555`                                                                                                                   |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pca9555"` 或 `"gpio,pca9555"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                         |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/pca9555 --ref main
python scripts package status pca9555 --check
python scripts kconfig
```

### 接线与 HardTree 示例

示例将 A2:A0 接低；P0.2 用作输入，P1.2 用作输出。输入引脚应有确定的外部电平。SDA、SCL 需要上拉，`addr` 填未左移的 7 位地址。

将以下节点加入 `board.hts` 的根节点内，替换 `i2c0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
io16 {
    compatible = "gpio,pca9555";
    i2c = <&i2c0>;
    addr = <0x20>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/pca9555/` 下的 C 文件。属性约束见同目录的 [binding](gpio_pca9555.binding.toml)。

### HardTree 属性

| 属性          | 必需 | 默认值    | 说明                               |
|---------------|------|-----------|------------------------------------|
| `i2c`         | 是   | -         | I2C 总线驱动 phandle               |
| `addr`        | 是   | -         | 7 位 I2C 从机地址（`0x20`~`0x27`） |
| `exist-mask`  | 否   | `0xffffU` | 存在掩码（强制裁剪为 16 位）       |
| `invert-mask` | 否   | `0x0000U` | 低有效反相掩码                     |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pca9555_example(void) {
    mr_uint32_t mask = 0;
    mr_driver_t *drv = mr_driver_find("io16"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    if (mr_gpio_input(drv, 2, MR_GPIO_PULL_NONE) != 0) {
        mr_driver_put(drv);
        return;
    }
    if (mr_gpio_output(drv, 10, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_port_read(drv, &mask);

    mr_driver_put(drv);
}
```

## 运行语义与限制

- **模式与电气能力**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`、`MR_GPIO_PULL_NONE`）。不支持上下拉、开漏输出、复用功能、模拟模式及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`），芯片 `INT` 引脚需由应用在任务上下文自行轮询或通过宿主 GPIO 监控。上游 I2C 总线就绪与地址合法性校验（`-MR_ENODEV` / `-MR_EINVAL`）在 `mr_gpio_configure` 中执行。
- **输出预装与端口写**：配置输出模式时先更新输出锁存寄存器（`0x02`/`0x03`），再切换方向寄存器（`0x06`/`0x07`）。`mr_gpio_port_write` 仅更新当前方向为输出的引脚位，输入引脚锁存位保持不变。
- **读写语义**：`mr_gpio_read` / `mr_gpio_port_read` 读取输入端口寄存器（`0x00`/ `0x01`）反映引脚实际电平；`mr_gpio_configuration` 回读方向与输出锁存寄存器。
- **非原子性与上下文**：两个 8 位端口寄存器分两次独立 I2C 事务读写，不保证 16 位原子更新或同时采样；接口为同步阻塞总线传输，内部无互斥锁，不可在 ISR 中调用。

## 常见问题

检查地址引脚和 I2C 上拉，确认使用未左移的 7 位地址。

## 本地验证与持续集成

分别切换两个端口上的输入，确认低八位和高八位的映射。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/pca9555/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
