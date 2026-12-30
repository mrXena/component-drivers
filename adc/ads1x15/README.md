# ADS1015 / ADS1115 ADC

I2C 接口的 4 通道 12 位（ADS1015）或 16 位（ADS1115）外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力。

[功能概览](#功能概览) · [安装与配置](#安装与配置) · [快速上手](#快速上手) · [常见问题](#常见问题) · [本地验证与持续集成](#本地验证与持续集成)

## 功能概览

| 项目     | 说明                                                                                                                     |
|----------|--------------------------------------------------------------------------------------------------------------------------|
| 包名     | `ads1x15`                                                                                                                |
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "adc_ads1x15"` 或 `"adc,ads1x15"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/adc/mr_adc.h>`                                                                                        |

## 安装与配置

在 mrX 根目录执行，按上表启用外设和所需的总线驱动。要复现构建，请把 `main` 换成已验证的完整提交 ID。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path adc/ads1x15 --ref main
python scripts package status ads1x15 --check
python scripts kconfig
```

### 接线与 HardTree 示例

示例为 ADS1115，ADDR 接地，AIN0 接待测信号。换用 ADS1015 时，同时把节点和 C 采样序列的分辨率改为 12 位。SDA、SCL 需要上拉，`addr` 填未左移的 7 位地址。

将以下节点加入 `board.hts` 的根节点内，替换 `i2c0` 为板上的控制器标签。节点名与下方 `mr_driver_find()` 的参数一致。

```dts
ads {
    compatible = "adc,ads1x15";
    i2c = <&i2c0>;
    addr = <0x48>;
    resolution = <16>;
};
```

在 mrX 根目录运行 `python scripts htc -i board.hts`，重新构建工程。手动管理源码时加入 `components/ads1x15/` 下的 C 文件。属性约束见同目录的 [binding](adc_ads1x15.binding.toml)。

### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                                            |
|--------------|------|--------|-------------------------------------------------|
| `i2c`        | 是   | -      | 挂载的 I2C 总线控制器 phandle                   |
| `addr`       | 是   | -      | 7 位 I2C 从机地址（`0x48`~`0x4b`）              |
| `resolution` | 是   | -      | 采样分辨率：ADS1015 填 `12`，ADS1115 填 `16`    |
| `data-rate`  | 否   | `4`    | 配置寄存器 DR 编码（`0`~`7`），对应采样率见下表 |
| `exist-mask` | 否   | `0x0f` | 通道存在掩码（按 4 位裁剪）                     |

`data-rate` 编码对应采样率（SPS）：

| 编码          | 0   | 1   | 2   | 3   | 4    | 5    | 6    | 7    |
|---------------|-----|-----|-----|-----|------|------|------|------|
| ADS1115 (SPS) | 8   | 16  | 32  | 64  | 128  | 250  | 475  | 860  |
| ADS1015 (SPS) | 128 | 250 | 490 | 920 | 1600 | 2400 | 3300 | 3300 |

## 快速上手

先对底层总线控制器执行 `mr_driver_setup()`，使用期间保持其有效。关闭总线前，先停止访问并关闭外设。共享总线时按完整操作串行访问，避免在中断中调用。短传输视为失败；恢复总线后核对芯片状态，再决定是否重发配置。

```c
#include <mrX/drivers/adc/mr_adc.h>

mr_err_t ads1x15_read_ch0(mr_int16_t *raw_out) {
    mr_driver_t *drv = mr_driver_find("ads");
    mr_adc_config_t cfg = {
        .diff = MR_ADC_DIFF_SINGLE,
        .ref = MR_ADC_REF_INTERNAL,
        .gain = MR_ADC_GAIN_1,
    };
    mr_adc_seq_t seq = {
        .channels = 1U << 0,
        .resolution = 16U,          /* ADS1015 需改为 12U */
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
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **通道与差分映射**：逻辑通道 0 ~3 独立缓存配置（默认单端、`MR_ADC_REF_INTERNAL`、`MR_ADC_GAIN_1`）。单端模式对应 `AIN0`~`AIN3`；差分模式 0~3 分别对应 `AIN0-AIN1`、`AIN0-AIN3`、`AIN1-AIN3`、`AIN2-AIN3`。不支持 ADS1013/1014/1113/1114。
- **参考源与增益**：仅支持 `MR_ADC_REF_INTERNAL`；支持的增益档位与满量程如下：

| 增益        | `MR_ADC_GAIN_1_3` | `MR_ADC_GAIN_1_2` | `MR_ADC_GAIN_1` | `MR_ADC_GAIN_2` | `MR_ADC_GAIN_4` | `MR_ADC_GAIN_8` |
|-------------|-------------------|-------------------|-----------------|-----------------|-----------------|-----------------|
| 满量程 (mV) | ±6144             | ±4096             | ±2048           | ±1024           | ±512            | ±256            |

- **阻塞采样与输出格式**：每次采样触发 single-shot 转换，按 1 ms 间隔轮询 OS 位（约两倍转换周期超时后返回 `-MR_ETIMEDOUT`）。不支持过采样（`oversample != 0` 返回 `-MR_ENOSYS`）、流采样和异步事件。每样本固定占 2 字节（ADS1015 右对齐 12 位并符号扩展到 16 位）；单端负偏移码会被钳位为 `0`，差分结果需先强转为 `mr_int16_t` 再做电压换算。
- **电压换算等效参考**：为适配公共层 `2^resolution` 分母，驱动将 `ref_internal` 固定设为 `4096`（双极性等效跨度 mV），配合原生 `resolution` 与有符号 `raw` 即可由 `mr_adc_raw2millivolt` 得到正确电压；HardTree ADC spec 中 `ref_voltage` 应填 `0` 或 `4096`（切勿填 `2048`，否则换算结果减半）。

## 常见问题

核对 `resolution` 与采样序列，ADS1015 使用 12 位，ADS1115 使用 16 位。

## 本地验证与持续集成

向同一通道输入两个量程内的已知电压，比较采样值。仓库的 [CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件和 binding，接线与电气特性需在目标板验证。

## 文档导航

[组件列表](https://github.com/mrXena/component-drivers#功能概览) · [mrX ADC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/adc/adc.md) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/adc/ads1x15/package.toml)

## 许可证

[Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE)
