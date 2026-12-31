# MCP3008 ADC

SPI 接口的 8 通道 10 位外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力。

| 项目 | 说明 |
|:---|:---|
| 包名 | `mcp3008` |
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "adc_mcp3008"` 或 `"adc,mcp3008"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/adc/mr_adc.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_SPI`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path adc/mcp3008 --ref main
python scripts package status mcp3008 --check
python scripts kconfig
```

### 接线与 HardTree 示例

将 DIN 接 MOSI，DOUT 接 MISO，CH0 接待测信号；示例按 VREF = 3300 mV 换算。在 `board.hts` 根节点下添加节点（将 `spi0` 替换为板级控制器标签，第二个值为片选编号）：

```dts
adc8 {
    /* 绑定 MCP3008 驱动 */
    compatible = "adc,mcp3008";
    /* SPI 控制器与片选编号 */
    spi = <&spi0 0>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/mcp3008/` 下的 `.c` 文件）。属性约束见同目录 [binding](adc_mcp3008.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `spi` | 是 | - | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否 | `0xff` | 通道存在掩码（按 8 位裁剪） |

## 快速上手

先对底层 SPI 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/adc/mr_adc.h>

mr_err_t mcp3008_read_ch0(mr_uint16_t *raw_out, mr_int64_t *mv_out) {
    /* 1. 按 HardTree 节点名查找 ADC 设备 */
    mr_driver_t *drv = mr_driver_find("adc8");
    /* 仅支持外部参考源与 1 倍增益 */
    mr_adc_config_t cfg = {
        .diff = MR_ADC_DIFF_SINGLE,
        .ref = MR_ADC_REF_EXTERNAL_0,
        .gain = MR_ADC_GAIN_1,
    };
    /* 分辨率固定 10 位，不支持过采样 */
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

    /* 2. 初始化驱动、配置通道 0 并执行单次采样 */
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_adc_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_adc_read(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }

    /* 3. 按实测 VREF（此处为 3300 mV）换算毫伏值 */
    if (ret == 0) {
        *mv_out = mr_adc_raw2millivolt(3300, cfg.gain, seq.resolution, *raw_out);
    }

    /* 4. 归还驱动引用 */
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **SPI 总线配置**：`mr_adc_configure` 会自动将 SPI 配置为 1 MHz、Mode 0、8 位、MSB first、Master 模式并回读校验；每次采样在单次 CS 期间传输 3 字节帧。
- **通道与伪差分**：通道 0~7 默认单端；`MR_ADC_DIFF_DIFF` 下按 `0/1`、`2/3`、`4/5`、`6/7` 成对伪差分（负差值饱和为 `0`，输出为无符号 `0..1023`）。
- **固定参数与限制**：仅支持 `MR_ADC_REF_EXTERNAL_0`、`MR_ADC_GAIN_1`、`resolution = 10`、`oversample = 0`；不支持流采样与异步事件。
- **电压换算**：芯片无内部参考（`ref_internal = 0`），换算时必须显式传入板级实测 VREF 毫伏值。

## 常见问题

- **采样值异常**：检查 SPI 片选、参考电压与通道编号。
- **验证方式**：施加两个已知电压并比较 10 位采样值；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/adc/mcp3008/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [ADC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/adc/adc.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 ADC API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
