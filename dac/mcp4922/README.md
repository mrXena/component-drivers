# MCP4922 DAC

SPI 接口的双通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                     |
|----------|--------------------------------------------------------------------------------------------------------------------------|
| 包名     | `mcp4922`                                                                                                                |
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "dac_mcp4922"` 或 `"dac,mcp4922"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/dac/mr_dac.h>`                                                                                        |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path dac/mcp4922 --ref main
python scripts package status mcp4922 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 SDI 接 MOSI，为 A/B 两路接好参考电压。需要写完即更新时将 LDAC 拉低；独立控制 LDAC 时由板级代码提供锁存脉冲。`spi` 的第二个值是控制器片选编号。

将以下节点加入 `board.hts` 的根节点内，替换 `spi0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
dac2 {
    compatible = "dac,mcp4922";
    spi = <&spi0 1>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/mcp4922/` 下的 C 文件。属性约束见同目录的 [binding](dac_mcp4922.binding.toml)。

### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                              |
|--------------|------|--------|-----------------------------------|
| `spi`        | 是   | -      | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否   | `3`    | 通道存在掩码（按 2 位裁剪）       |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/dac/mr_dac.h>

mr_err_t mcp4922_write_ab(mr_uint16_t raw_a, mr_uint16_t raw_b) {
    mr_driver_t *drv = mr_driver_find("dac2");
    mr_dac_config_t cfg = {.ref = MR_DAC_REF_EXTERNAL_0};
    mr_uint16_t buf[2] = {raw_a, raw_b};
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
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_dac_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = mr_dac_configure(drv, 1U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_dac_write(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **硬件接线与 SPI 配置**：`LDAC` 必须接地（低电平），`SHDN` 必须接高电平，驱动不接管这两个引脚。`mr_dac_configure` 会自动将 SPI 配置为 1 MHz、Mode 0、8 位、MSB first、Master 模式并回读校验。
- **通道与帧格式**：通道 0 对应 DAC A，通道 1 对应 DAC B。仅支持 `MR_DAC_REF_EXTERNAL_0`，控制位固定为 unbuffered VREF、1x 增益、使能输出。`seq->resolution` 必须为 `12`，每样本为本地字节序 `mr_uint16_t`（范围 `0..4095`）。
- **多通道顺序锁存**：写入前会先校验所有样本范围；多通道按 A、B 升序逐样本通过独立 CS 事务锁存，不保证双通道严格同时更新。不支持 2x 增益、VREF 缓冲、关断模式、流输出与异步事件。
- **电压换算**：芯片无内部参考，`ref_internal` 为 `0`。VREFA 与 VREFB 可接不同外部基准，换算时需按目标通道的实际参考电压传入 `mr_dac_millivolt2raw` 或 consumer spec 的 `ref_voltage`。

## 常见问题

输出不变时，检查片选、LDAC 和所选通道的参考电压。

## 本地验证与持续集成

在安全范围内为两个通道设置不同码值，分别测量输出电压。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX DAC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/dac/dac.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/dac/mcp4922/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
