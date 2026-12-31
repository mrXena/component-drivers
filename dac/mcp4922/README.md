# MCP4922 DAC

SPI 接口的双通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力。

| 项目 | 说明 |
|:---|:---|
| 包名 | `mcp4922` |
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "dac_mcp4922"` 或 `"dac,mcp4922"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/dac/mr_dac.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_SPI`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path dac/mcp4922 --ref main
python scripts package status mcp4922 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 SDI 接 MOSI，为 A/B 两路接好参考电压；`LDAC` 接低电平、`SHDN` 接高电平。在 `board.hts` 根节点下添加节点（将 `spi0` 替换为板级控制器标签，第二个值为片选编号）：

```dts
dac2 {
    /* 绑定 MCP4922 驱动 */
    compatible = "dac,mcp4922";
    /* SPI 控制器与片选编号 */
    spi = <&spi0 1>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/mcp4922/` 下的 `.c` 文件）。属性约束见同目录 [binding](dac_mcp4922.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `spi` | 是 | - | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否 | `3` | 通道存在掩码（按 2 位裁剪） |

## 快速上手

先对底层 SPI 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/dac/mr_dac.h>

mr_err_t mcp4922_write_ab(mr_uint16_t raw_a, mr_uint16_t raw_b) {
    /* 1. 按 HardTree 节点名查找 DAC 设备 */
    mr_driver_t *drv = mr_driver_find("dac2");
    mr_dac_config_t cfg = {.ref = MR_DAC_REF_EXTERNAL_0};
    mr_uint16_t buf[2] = {raw_a, raw_b};
    /* 同时选择通道 0（DAC A）与通道 1（DAC B） */
    mr_dac_seq_t seq = {
        .channels = (1U << 0) | (1U << 1),
        .resolution = 12U,
        .size = sizeof(buf),
        .buf = buf,
    };
    mr_err_t ret;

    if (drv == MR_NULL) {
        return -MR_ENODEV;
    }

    /* 2. 初始化驱动并配置 A/B 两通道 */
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_dac_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = mr_dac_configure(drv, 1U, &cfg);
    }

    /* 3. 按通道升序写入 12 位原始码值 */
    if (ret == 0) {
        ret = (mr_dac_write(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }

    /* 4. 归还驱动引用 */
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **硬件接线与 SPI 配置**：`LDAC` 须接低、`SHDN` 须接高（驱动不接管这两个引脚）。`mr_dac_configure` 自动配置 SPI 为 1 MHz、Mode 0、8 位、MSB first、Master 模式并回读校验。
- **通道与帧格式**：通道 0 为 DAC A、通道 1 为 DAC B；仅支持 `MR_DAC_REF_EXTERNAL_0`、unbuffered VREF、1x 增益与 `resolution = 12`（范围 `0..4095`）。
- **多通道顺序锁存**：多通道按 A、B 升序逐样本通过独立 CS 事务锁存，不保证双通道严格同时更新；不支持 2x 增益、VREF 缓冲、关断模式、流输出与异步事件。
- **电压换算**：芯片无内部参考（`ref_internal = 0`），按目标通道实际外部基准电压换算。

## 常见问题

- **输出不变**：检查片选、LDAC 与对应通道的参考电压。
- **验证方式**：在安全范围内为两通道设置不同码值并分别测量输出；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/dac/mcp4922/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [DAC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/dac/dac.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 DAC API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
