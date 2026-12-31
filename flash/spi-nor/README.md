# SPI NOR Flash

通过标准 [SPI 总线](https://github.com/mrXena/mrX/blob/develop/documents/drivers/spi/spi.md) 驱动通用 SPI NOR Flash（支持 JEDEC SFDP 参数自动探测与 4-Byte 地址模式），呈现为标准 [FLASH 驱动](https://github.com/mrXena/mrX/blob/develop/documents/drivers/flash/flash.md)。

| 项目 | 说明 |
|:---|:---|
| 包名 | `spi-nor` |
| 启用方式 | 随 `MR_USE_DRIVER_FLASH` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "flash_spi_nor"` 或 `"flash,spi-nor"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/flash/mr_flash.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_FLASH` 与 `MR_USE_DRIVER_SPI`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path flash/spi-nor --ref main
python scripts package status spi-nor --check
python scripts kconfig
```

### 接线与 HardTree 示例

连接 SCK、MOSI、MISO 与独立片选，并按器件手册处理 WP、HOLD 或 RESET 引脚。首次接入建议先读取设备信息与数据，避免擦写已有内容。在 `board.hts` 根节点下添加节点（将 `spi0` 替换为板级控制器标签，第二个值为片选编号）：

```dts
nor0 {
    /* 绑定通用 SPI NOR Flash 驱动 */
    compatible = "flash,spi-nor";
    /* SPI 控制器与片选编号 */
    spi = <&spi0 2>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/spi-nor/` 下的 `.c` 文件）。属性约束见同目录 [binding](flash_spi_nor.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `spi` | 是 | — | 绑定的 SPI 总线与片选节点引用（`MR_HT_SPI_SPEC`） |
| `clock-rate` | 否 | `100000` | SPI 通信时钟频率（Hz，`min = 1`） |
| `mode` | 否 | `0` | SPI 工作模式（仅支持 `MR_SPI_MODE_0` 或 `MR_SPI_MODE_3`） |
| `program-timeout-ms` | 否 | `100` | 页编程等待就绪超时（ms，`min = 1`） |
| `erase-timeout-ms` | 否 | `10000` | 扇区/块擦除等待就绪超时（ms，`min = 1`） |

## 快速上手

先对底层 SPI 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/flash/mr_flash.h>

mr_err_t spi_nor_demo(void) {
    /* 1. 按 HardTree 节点名查找 Flash 设备 */
    mr_driver_t *flash = mr_driver_find("nor0");
    mr_flash_info_t info;
    mr_uint8_t buf[16];
    mr_err_t ret;

    if (flash == MR_NULL) {
        return -MR_ENODEV;
    }

    /* 2. 初始化驱动并探测容量/擦除粒度 */
    ret = mr_driver_setup(flash);
    if (ret == 0) {
        ret = mr_flash_info(flash, &info);
    }

    /* 3. 从起始地址读取 16 字节 */
    if (ret == 0) {
        ret = (mr_flash_read(flash, 0ULL, buf, sizeof(buf)) == (mr_ssize_t)sizeof(buf)) ? 0 : -MR_EIO;
    }

    /* 4. 归还驱动引用 */
    mr_driver_put(flash);
    return ret;
}
```

## 运行语义与限制

- **总线与探测**：仅支持 8-bit MSB、主模式及 `MR_SPI_MODE_0` / `MR_SPI_MODE_3`；`probe` 优先解析 SFDP 表，不支持 SFDP 时回退到内置 JEDEC ID 兼容表。大于 16 MiB 的器件须提供显式 4-Byte 地址指令。
- **编程与擦除语义**：`mr_flash_program` 写入前预检可编程位（存在 `0 -> 1` 翻转返回 `-MR_EIO`）并按 `page_size` 自动拆页；`mr_flash_erase` 要求 `offset` 与 `size` 按 `erase_size` 对齐。
- **并发与上下文**：`read` / `program` / `erase` 使用 `mr_spinlock_try_lock` 保护，并发访问立即返回 `-MR_EBUSY`；总线传输为同步阻塞操作，不可在中断上下文调用。

## 常见问题

- **探测失败**：核对片选、SPI 模式与芯片的 SFDP 支持情况。
- **验证方式**：先读取已知区域并比对数据，擦写测试仅使用预留的空闲扇区；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/flash/spi-nor/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [FLASH 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/flash/flash.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 FLASH API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
