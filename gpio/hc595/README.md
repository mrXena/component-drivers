# 74HC595 并行输出扩展

基于 3~5 个宿主 GPIO 引脚的 bit-bang 时序驱动 74HC595 串入并出移位寄存器，将级联芯片呈现为可写的 32 位 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                             |
|----------|--------------------------------------------------------------------------------------------------|
| 包名     | `hc595`                                                                                          |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 编译，由 HardTree `compatible = "gpio_hc595"` 或 `"gpio,hc595"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                              |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc595 --ref main
python scripts package status hc595 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 SER、SRCLK、RCLK 接输出。不由软件控制时，保持 SRCLR 为高、OE 为低；上电时若需禁止输出，应单独控制 OE。

将以下节点加入 `board.hts` 的根节点内，替换 `gpio0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
gpio_hc595 {
    compatible = "gpio,hc595";
    ser = <&gpio0 3>;
    srclk = <&gpio0 4>;
    rclk = <&gpio0 5>;
    exist-mask = <0xff>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/hc595/` 下的 C 文件。属性约束见同目录的 [binding](gpio_hc595.binding.toml)。

### HardTree 属性

| 属性          | 必需 | 默认值        | 说明                                                  |
|---------------|------|---------------|-------------------------------------------------------|
| `ser`         | 是   | -             | 串行数据输入引脚 SER，格式 `[phandle, pin]`           |
| `srclk`       | 是   | -             | 移位时钟引脚 SRCLK，格式 `[phandle, pin]`             |
| `rclk`        | 是   | -             | 锁存时钟引脚 RCLK，格式 `[phandle, pin]`              |
| `oe`          | 否   | 无            | 输出使能引脚 OE（低有效），格式 `[phandle, pin]`      |
| `srclr`       | 否   | 无            | 寄存器清零引脚 SRCLR（低有效），格式 `[phandle, pin]` |
| `cascade-num` | 否   | `1`           | 级联芯片数（`1`~`4`），对应 `cascade_num * 8` 个输出  |
| `exist-mask`  | 否   | `0xffffffffU` | 存在掩码，建议设为实际级联位宽（如 1 片设为 `0xff`）  |
| `invert-mask` | 否   | `0x00000000U` | 低有效反相掩码                                        |

## 快速上手

先对宿主 GPIO 驱动执行 `mr_driver_setup()`，再操作扩展端口。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc595_example(void) {
    mr_driver_t *drv = mr_driver_find("gpio_hc595"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 首次配置初始化宿主引脚并移入全 0；若声明了 OE，驱动还会使能输出 */
    if (mr_gpio_output(drv, 5, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_port_write(drv, 0x000000a5U);

    mr_driver_put(drv);
}
```

## 运行语义与限制

- **只写输出与影子寄存器**：`mr_gpio_configure` 仅校验 `pin < cascade_num * 8` 与 `MR_GPIO_MODE_OUTPUT`（其余返回 `-MR_EINVAL`，忽略 `otype`/`pull`/`alt`）；`mr_gpio_configuration` 固定回读为 `OUTPUT`、`PP`、`PULL_NONE` 及影子位电平。`mr_gpio_read` 与 `mr_gpio_port_read` 直接返回内部 `shadow` 缓存值，不回读硬件引脚。
- **按需移位优化**：`mr_gpio_write` 若检测到目标位与 `shadow` 一致，会跳过移位时序直接返回成功；`mr_gpio_port_write` 则始终执行整链移位锁存，可用于强制刷新硬件输出（如外部清零 `SRCLR` 后恢复同步）。
- **首次上电清零**：首次写入前必须至少调用一次 `mr_gpio_configure` 或 `mr_gpio_output` 以初始化宿主引脚；首次合法配置时，驱动会先置无效电平（`OE`/ `SRCLR` 拉高），初始化时钟与数据线，移入全 `0` 并锁存后再拉低 `OE` 使能输出，避免上电毛刺；此后再次调用 `mr_gpio_configure` 仅更新对应引脚输出。
- **无中断与并发保护**：未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。驱动内部无互斥锁，多执行流并发写入会破坏移位时序并导致 `shadow` 失步，且不适合在中断上下文中调用。

## 常见问题

移位后输出不变时，检查 RCLK、OE 和 SRCLR 电平。

## 本地验证与持续集成

在负载安全的条件下写入测试值，测量输出引脚。读接口只返回缓存值。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/hc595/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
