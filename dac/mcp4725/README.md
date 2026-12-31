# MCP4725 DAC

I2C 接口的单通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力。

| 项目 | 说明 |
|:---|:---|
| 包名 | `mcp4725` |
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "dac_mcp4725"` 或 `"dac,mcp4725"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/dac/mr_dac.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_I2C`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path dac/mcp4725 --ref main
python scripts package status mcp4725 --check
python scripts kconfig
```

### 接线与 HardTree 示例

根据器件地址版本与 A0 电平确认 7 位地址；SDA、SCL 需要上拉。在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
dac1 {
    /* 绑定 MCP4725 驱动 */
    compatible = "dac,mcp4725";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x60>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/mcp4725/` 下的 `.c` 文件）。属性约束见同目录 [binding](dac_mcp4725.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 是 | - | 挂载的 I2C 总线控制器 phandle |
| `addr` | 是 | - | 7 位 I2C 从机地址（`0x60`~`0x67`，需与订货地址位和 A0 接线一致） |
| `exist-mask` | 否 | `1` | 通道存在掩码（按 1 位裁剪） |

## 快速上手

先对底层 I2C 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/dac/mr_dac.h>

mr_err_t mcp4725_set_mv(mr_int64_t millivolts, mr_int32_t vdd_mv) {
    /* 1. 按 HardTree 节点名查找 DAC 设备 */
    mr_driver_t *drv = mr_driver_find("dac1");
    mr_dac_config_t cfg = {.ref = MR_DAC_REF_VDD_1};
    /* 按实测 VDD（mV）将目标电压换算为 12 位原始码值 */
    mr_uint16_t raw = (mr_uint16_t)mr_dac_millivolt2raw(vdd_mv, 12U, millivolts);
    mr_dac_seq_t seq = {
        .channels = 1U << 0,
        .resolution = 12U,
        .size = sizeof(raw),
        .buf = &raw,
    };
    mr_err_t ret;

    if (drv == MR_NULL) {
        return -MR_ENODEV;
    }

    /* 2. 初始化驱动、配置通道 0 并以 Fast Mode 写入易失寄存器 */
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_dac_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_dac_write(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }

    /* 3. 归还驱动引用 */
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **固定通道与参考源**：仅支持通道 0 与 `MR_DAC_REF_VDD_1`。
- **Fast Mode 易失写入**：`seq->resolution` 必须为 `12`，码值范围 `0..4095`；仅写入易失寄存器，不消耗 EEPROM 擦写寿命。
- **不支持的功能**：不支持 EEPROM 写入、power-down 模式、流输出与异步事件。上电输出由芯片 EEPROM 决定，应用需主动写入期望值。
- **电压换算**：芯片无内部参考（`ref_internal = 0`），换算时必须显式传入实测 VDD 毫伏值。

## 常见问题

- **设备无应答**：核对地址引脚、7 位地址与 I2C 上拉。
- **验证方式**：写入两个不同码值并测量输出电压；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/dac/mcp4725/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [DAC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/dac/dac.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 DAC API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
