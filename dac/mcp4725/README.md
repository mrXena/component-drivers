# MCP4725 DAC

I2C 接口的单通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                     |
|----------|--------------------------------------------------------------------------------------------------------------------------|
| 包名     | `mcp4725`                                                                                                                |
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "dac_mcp4725"` 或 `"dac,mcp4725"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/dac/mr_dac.h>`                                                                                        |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path dac/mcp4725 --ref main
python scripts package status mcp4725 --check
python scripts kconfig
```

### 接线与 HardTree 示例

根据器件地址版本和 A0 电平确认地址。VOUT 接负载，换算时传入实测 VDD（mV）。SDA、SCL 需要上拉，`addr` 填未左移的 7 位地址。

将以下节点加入 `board.hts` 的根节点内，替换 `i2c0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
dac1 {
    compatible = "dac,mcp4725";
    i2c = <&i2c0>;
    addr = <0x60>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/mcp4725/` 下的 C 文件。属性约束见同目录的 [binding](dac_mcp4725.binding.toml)。

### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                                                             |
|--------------|------|--------|------------------------------------------------------------------|
| `i2c`        | 是   | -      | 挂载的 I2C 总线控制器 phandle                                    |
| `addr`       | 是   | -      | 7 位 I2C 从机地址（`0x60`~`0x67`，需与订货地址位和 A0 接线一致） |
| `exist-mask` | 否   | `1`    | 通道存在掩码（按 1 位裁剪）                                      |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/dac/mr_dac.h>

mr_err_t mcp4725_set_mv(mr_int64_t millivolts, mr_int32_t vdd_mv) {
    mr_driver_t *drv = mr_driver_find("dac1");
    mr_dac_config_t cfg = {.ref = MR_DAC_REF_VDD_1};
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
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_dac_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_dac_write(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **固定通道与参考源**：仅支持通道 0 与 `MR_DAC_REF_VDD_1`，`mr_dac_configuration` 固定回读 `MR_DAC_REF_VDD_1`。
- **Fast Mode 易失写入**：`seq->resolution` 必须为 `12`，每样本为本地字节序 `mr_uint16_t`（范围 `0..4095`）。驱动在写入前先校验整个序列的码值范围，再逐样本以两字节 Fast Mode 命令写入易失寄存器，不消耗 EEPROM 擦写寿命。
- **不支持的功能**：不支持 EEPROM 写入、power-down 模式、流输出与异步事件。`setup` 与 `configure` 不会清零芯片输出，上电输出由芯片 EEPROM 决定，应用需主动写入期望值。
- **电压换算**：芯片无内部参考，`ref_internal` 为 `0`。调用 `mr_dac_millivolt2raw` 或配置 HardTree DAC spec 的 `ref_voltage` 时，必须显式传入实测 VDD 毫伏值。

## 常见问题

设备无应答时，核对地址引脚、7 位地址和 I2C 上拉。

## 本地验证与持续集成

在负载允许的范围内写入两个不同的码值，测量输出电压。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX DAC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/dac/dac.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/dac/mcp4725/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
