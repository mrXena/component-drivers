# SPI NOR Flash

通过标准 [SPI 总线](https://github.com/mrXena/mrX/blob/develop/documents/drivers/spi/spi.md) 驱动通用 SPI NOR Flash（支持 JEDEC SFDP 参数自动探测与 4-Byte 地址模式），呈现为标准 [FLASH 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/flash/flash.md)。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                           |
|----------|--------------------------------------------------------------------------------------------------------------------------------|
| 包名     | `spi-nor`                                                                                                                      |
| 启用方式 | 随 `MR_USE_DRIVER_FLASH` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "flash_spi_nor"` 或 `"flash,spi-nor"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/flash/mr_flash.h>`                                                                                          |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path flash/spi-nor --ref main
python scripts package status spi-nor --check
python scripts kconfig
```

### 接线与 HardTree 示例

连接 SCK、MOSI、MISO 和独立片选。按器件手册处理 WP、HOLD 或 RESET 引脚。首次接入可先读设备信息和内容，避免擦写已有数据。`spi` 的第二个值是控制器片选编号。

将以下节点加入 `board.hts` 的根节点内，替换 `spi0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
nor0 {
	compatible = "flash,spi-nor";
	spi = <&spi0 2>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/spi-nor/` 下的 C 文件。属性约束见同目录的 [binding](flash_spi_nor.binding.toml)。

### HardTree 属性

| 属性                 | 必需 | 默认值   | 说明                                                                             |
|----------------------|------|----------|----------------------------------------------------------------------------------|
| `spi`                | 是   | —        | 绑定的 SPI 总线与片选节点引用（`MR_HT_SPI_SPEC`）                                |
| `clock-rate`         | 否   | `100000` | SPI 通信时钟频率（Hz，`min = 1`，为 `0` 返回 `-MR_EINVAL`）                      |
| `mode`               | 否   | `0`      | SPI 工作模式（仅支持 `MR_SPI_MODE_0` 或 `MR_SPI_MODE_3`，其余返回 `-MR_EINVAL`） |
| `program-timeout-ms` | 否   | `100`    | 页编程等待就绪超时（ms，`min = 1`，为 `0` 返回 `-MR_EINVAL`）                    |
| `erase-timeout-ms`   | 否   | `10000`  | 扇区/块擦除等待就绪超时（ms，`min = 1`，为 `0` 返回 `-MR_EINVAL`）               |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/flash/mr_flash.h>

mr_err_t spi_nor_demo(void) {
    mr_driver_t *flash = mr_driver_find("nor0");
    mr_flash_info_t info;
    mr_uint8_t buf[16];
    mr_err_t ret;

    if (flash == MR_NULL) {
        return -MR_ENODEV;
    }
    ret = mr_driver_setup(flash);
    if (ret == 0) {
        ret = mr_flash_info(flash, &info);
    }
    if (ret == 0) {
        ret = (mr_flash_read(flash, 0ULL, buf, sizeof(buf)) == (mr_ssize_t)sizeof(buf)) ? 0 : -MR_EIO;
    }
    mr_driver_put(flash);
    return ret;
}
```

## 运行语义与限制

- **总线与探测**：仅支持 8-bit MSB、主模式（`MR_SPI_ROLE_MASTER`）以及 `MR_SPI_MODE_0` / `MR_SPI_MODE_3` SPI 通信；`probe` 时优先解析 SFDP 表获取容量与擦除粒度，若芯片不支持 SFDP（如 ST M25P128）则回退到内置 JEDEC ID 兼容表。容量大于 16 MiB 的器件必须通过 SFDP 4BAIT 或兼容表提供显式 4-Byte 地址指令，否则返回 `-MR_ENOSYS`。
- **编程与擦除语义**：`mr_flash_program` 写入前会预检目标区间可编程位（若存在 `0 -> 1` 翻转直接返回 `-MR_EIO`），并自动按 `page_size` 边界拆分跨页写入；`mr_flash_erase` 要求 `offset` 与 `size` 按 `erase_size` 对齐（否则返回 `-MR_EINVAL`），并自动选择满足对齐的最大擦除指令。每次编程与擦除后都会等待状态寄存器就绪，超时按 `program-timeout-ms` / `erase-timeout-ms` 判定。
- **并发与上下文**：`read` / `program` / `erase` 使用非阻塞自旋锁（`mr_spinlock_try_lock`）保护实例状态，并发访问立即返回 `-MR_EBUSY`；总线传输为同步阻塞操作，不可在中断上下文中调用。

## 常见问题

探测失败时，核对片选、SPI 模式和芯片的 SFDP 支持情况。

## 本地验证与持续集成

先读取已知区域并比对数据。擦写测试仅使用专门预留的空闲扇区。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX FLASH 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/flash/flash.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/flash/spi-nor/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
