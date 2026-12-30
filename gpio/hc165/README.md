# 74HC165 并行输入扩展

基于 3~5 个宿主 GPIO 引脚的 bit-bang 时序驱动 74HC165 并行输入移位寄存器，将级联芯片呈现为只读的 32 位 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) 端口。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                             |
|----------|--------------------------------------------------------------------------------------------------|
| 包名     | `hc165`                                                                                          |
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 编译，由 HardTree `compatible = "gpio_hc165"` 或 `"gpio,hc165"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                              |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/hc165 --ref main
python scripts package status hc165 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 CLK、SH/LD 接输出，QH 接输入。单片使用时将 CLK INH 固定为低电平，SER 接确定电平。

将以下节点加入 `board.hts` 的根节点内，替换 `gpio0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
gpio_hc165 {
    compatible = "gpio,hc165";
    clk = <&gpio0 0>;
    sh = <&gpio0 1>;
    qh = <&gpio0 2>;
    exist-mask = <0xff>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/hc165/` 下的 C 文件。属性约束见同目录的 [binding](gpio_hc165.binding.toml)。

### HardTree 属性

| 属性          | 必需 | 默认值        | 说明                                                 |
|---------------|------|---------------|------------------------------------------------------|
| `clk`         | 是   | -             | 移位时钟引脚 CLK，格式 `[phandle, pin]`              |
| `sh`          | 是   | -             | 锁存/移位控制引脚 SH/!LD，格式 `[phandle, pin]`      |
| `qh`          | 是   | -             | 串行数据输出引脚 QH，格式 `[phandle, pin]`           |
| `clk-inh`     | 否   | 无            | 时钟禁止引脚 CLK-INH，格式 `[phandle, pin]`          |
| `ser`         | 否   | 无            | 串行级联输入引脚 SER，格式 `[phandle, pin]`          |
| `cascade-num` | 否   | `1`           | 级联芯片数（`1`~`4`），对应 `cascade_num * 8` 个输入 |
| `exist-mask`  | 否   | `0xffffffffU` | 存在掩码，建议设为实际级联位宽（如 1 片设为 `0xff`） |
| `invert-mask` | 否   | `0x00000000U` | 低有效反相掩码                                       |

## 快速上手

先对宿主 GPIO 驱动执行 `mr_driver_setup()`，再操作扩展端口。

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc165_example(void) {
    mr_uint32_t mask = 0;
    mr_driver_t *drv = mr_driver_find("gpio_hc165"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    if (mr_driver_setup(drv) != 0) {
        mr_driver_put(drv);
        return;
    }

    /* 首次配置合法引脚时自动初始化 CLK/SH/QH 及可选引脚 */
    if (mr_gpio_input(drv, 0, MR_GPIO_PULL_NONE) != 0) {
        mr_driver_put(drv);
        return;
    }
    mr_gpio_port_read(drv, &mask);

    mr_driver_put(drv);
}
```

## 运行语义与限制

- **只读输入**：`mr_gpio_configure` 仅接受 `MR_GPIO_MODE_INPUT`（且 `pin < cascade_num * 8`），其余返回 `-MR_EINVAL`；`mr_gpio_configuration` 固定回读为 `INPUT`、`PULL_NONE`、`ALT_DISABLE`。`mr_gpio_write` 与 `mr_gpio_port_write` 返回 `-MR_EPERM`。
- **宿主引脚初始化幂等**：首次读取前必须至少调用一次 `mr_gpio_configure` 或 `mr_gpio_input` 以初始化宿主引脚；内部 `configured` 标记保证仅在首次合法配置时设置宿主引脚方向与初始电平，后续合法调用仅校验引脚范围与模式。
- **整链移位读取**：每次 `mr_gpio_read` 或 `mr_gpio_port_read` 都会触发完整锁存与 `cascade_num * 8` 次移位脉冲；同时读取多个引脚时应优先使用 `mr_gpio_port_read`。若 `exist-mask` 保留默认全 1，读取超出 `cascade_num * 8` 的高位会返回 `0`。
- **无中断与并发保护**：未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`），需轮询读取。驱动内部无互斥锁，多执行流并发读取会破坏移位时序，且不适合在中断上下文中调用。

## 常见问题

输入不变时，检查 SH/LD 锁存信号和 CLK INH 电平。

## 本地验证与持续集成

改变一个输入电平，确认读取值中对应的位随之变化。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX GPIO 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/gpio/gpio.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/gpio/hc165/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
