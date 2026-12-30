# MCP3008 ADC

SPI 接口的 8 通道 10 位外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                     |
|----------|--------------------------------------------------------------------------------------------------------------------------|
| 包名     | `mcp3008`                                                                                                                |
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "adc_mcp3008"` 或 `"adc,mcp3008"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/adc/mr_adc.h>`                                                                                        |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path adc/mcp3008 --ref main
python scripts package status mcp3008 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 DIN 接 MOSI，DOUT 接 MISO，CH0 接待测信号。示例按 VREF = 3300 mV 换算，请按实际参考电压调整。`spi` 的第二个值是控制器片选编号。

将以下节点加入 `board.hts` 的根节点内，替换 `spi0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
adc8 {
    compatible = "adc,mcp3008";
    spi = <&spi0 0>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/mcp3008/` 下的 C 文件。属性约束见同目录的 [binding](adc_mcp3008.binding.toml)。

### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                              |
|--------------|------|--------|-----------------------------------|
| `spi`        | 是   | -      | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否   | `0xff` | 通道存在掩码（按 8 位裁剪）       |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/adc/mr_adc.h>

mr_err_t mcp3008_read_ch0(mr_uint16_t *raw_out, mr_int64_t *mv_out) {
    mr_driver_t *drv = mr_driver_find("adc8");
    mr_adc_config_t cfg = {
        .diff = MR_ADC_DIFF_SINGLE,
        .ref = MR_ADC_REF_EXTERNAL_0,
        .gain = MR_ADC_GAIN_1,
    };
    mr_adc_seq_t seq = {
        .channels = 1U << 0,
        .resolution = 10U,
        .oversample = 0U,
        .size = sizeof(*raw_out),
        .buf = raw_out,
    };
    mr_err_t ret;

    if (drv == MR_NULL) {
        return -MR_ENODEV;
    }
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_adc_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_adc_read(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }
    if (ret == 0) {
        *mv_out = mr_adc_raw2millivolt(3300, cfg.gain, seq.resolution, *raw_out);
    }
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **SPI 总线配置**：`mr_adc_configure` 会自动将 SPI 配置为 1 MHz、Mode 0、8 位、MSB first、Master 模式，并回读校验配置是否生效。每次采样在单次 CS 片选期间传输 3 字节帧。
- **通道与伪差分**：通道 0~7 默认单端模式；配置为 `MR_ADC_DIFF_DIFF` 时，通道 `n` 对应 `IN+ = CHn`、`IN- = CH(n ^ 1)`（即 0/1、2/3、4/5、6/7 成对）。MCP3008 为单极性伪差分转换，负差值会饱和为 `0`，输出始终为无符号 `0..1023`。
- **固定参数与限制**：仅支持 `MR_ADC_REF_EXTERNAL_0` 与 `MR_ADC_GAIN_1`；`seq->resolution` 必须为 `10`，`seq->oversample` 必须为 `0`。每样本以本地字节序写入 2 字节（`mr_uint16_t`），多通道按通道号升序交错存放。不支持流采样与异步事件。
- **电压换算**：芯片无内部参考电压，驱动 `ref_internal` 为 `0`。调用 `mr_adc_raw2millivolt` 或填写 HardTree ADC spec 的 `ref_voltage` 时，必须显式传入板级实测 VREF 毫伏值。

## 常见问题

采样值异常时，检查 SPI 片选、参考电压和通道编号。

## 本地验证与持续集成

在允许的输入范围内施加两个已知电压，比较 10 位采样值。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX ADC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/adc/adc.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/adc/mcp3008/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
