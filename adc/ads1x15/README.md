# ADS1015 / ADS1115 ADC

I2C 接口的 4 通道 12 位（ADS1015）或 16 位（ADS1115）外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力。

| 项目 | 说明 |
|:---|:---|
| 包名 | `ads1x15` |
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "adc_ads1x15"` 或 `"adc,ads1x15"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/adc/mr_adc.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_I2C`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path adc/ads1x15 --ref main
python scripts package status ads1x15 --check
python scripts kconfig
```

### 接线与 HardTree 示例

示例为 ADS1115（ADDR 接地，AIN0 接待测信号）。换用 ADS1015 时，同时把节点与 C 采样序列中的分辨率改为 `12`。SDA、SCL 需要上拉。在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
ads {
    /* 绑定 ADS1x15 驱动 */
    compatible = "adc,ads1x15";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x48>;
    /* 分辨率：ADS1015 填 12，ADS1115 填 16 */
    resolution = <16>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/ads1x15/` 下的 `.c` 文件）。属性约束见同目录 [binding](adc_ads1x15.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 是 | - | 挂载的 I2C 总线控制器 phandle |
| `addr` | 是 | - | 7 位 I2C 从机地址（`0x48`~`0x4b`） |
| `resolution` | 是 | - | 采样分辨率：ADS1015 填 `12`，ADS1115 填 `16` |
| `data-rate` | 否 | `4` | 配置寄存器 DR 编码（`0`~`7`），对应采样率见下表 |
| `exist-mask` | 否 | `0x0f` | 通道存在掩码（按 4 位裁剪） |

`data-rate` 编码对应采样率（SPS）：

| 编码 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|:---|:---|:---|:---|:---|:---|:---|:---|:---|
| ADS1115 (SPS) | 8 | 16 | 32 | 64 | 128 | 250 | 475 | 860 |
| ADS1015 (SPS) | 128 | 250 | 490 | 920 | 1600 | 2400 | 3300 | 3300 |

## 快速上手

先对底层 I2C 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/adc/mr_adc.h>

mr_err_t ads1x15_read_ch0(mr_int16_t *raw_out) {
    /* 1. 按 HardTree 节点名查找 ADC 设备 */
    mr_driver_t *drv = mr_driver_find("ads");
    /* 通道配置：单端、内部参考、1 倍增益（±2048 mV） */
    mr_adc_config_t cfg = {
        .diff = MR_ADC_DIFF_SINGLE,
        .ref = MR_ADC_REF_INTERNAL,
        .gain = MR_ADC_GAIN_1,
    };
    /* 采样序列：ADS1015 需将 resolution 改为 12U */
    mr_adc_seq_t seq = {
        .channels = 1U << 0,
        .resolution = 16U,
        .oversample = 0U,
        .size = sizeof(*raw_out),
        .buf = raw_out,
    };
    mr_err_t ret;

    if (drv == MR_NULL) {
        return -MR_ENODEV;
    }

    /* 2. 初始化驱动、配置通道 0 并阻塞读取一次采样 */
    ret = mr_driver_setup(drv);
    if (ret == 0) {
        ret = mr_adc_configure(drv, 0U, &cfg);
    }
    if (ret == 0) {
        ret = (mr_adc_read(drv, &seq) == (mr_ssize_t)seq.size) ? 0 : -MR_EIO;
    }

    /* 3. 归还驱动引用 */
    mr_driver_put(drv);
    return ret;
}
```

## 运行语义与限制

- **通道与差分映射**：逻辑通道 0~3 独立缓存配置（默认单端、`MR_ADC_REF_INTERNAL`、`MR_ADC_GAIN_1`）。单端模式对应 `AIN0`~`AIN3`；差分模式 0~3 分别对应 `AIN0-AIN1`、`AIN0-AIN3`、`AIN1-AIN3`、`AIN2-AIN3`。不支持 ADS1013/1014/1113/1114。
- **参考源与增益**：仅支持 `MR_ADC_REF_INTERNAL`，增益档位与满量程如下：

| 增益 | `MR_ADC_GAIN_1_3` | `MR_ADC_GAIN_1_2` | `MR_ADC_GAIN_1` | `MR_ADC_GAIN_2` | `MR_ADC_GAIN_4` | `MR_ADC_GAIN_8` |
|:---|:---|:---|:---|:---|:---|:---|
| 满量程 (mV) | ±6144 | ±4096 | ±2048 | ±1024 | ±512 | ±256 |

- **阻塞采样与输出格式**：每次采样触发 single-shot 转换并按 1 ms 轮询 OS 位（超时返回 `-MR_ETIMEDOUT`）。不支持过采样、流采样和异步事件。每样本固定 2 字节（ADS1015 右对齐 12 位并符号扩展到 16 位）；单端负偏移码钳位为 `0`，差分结果需先强转为 `mr_int16_t` 再做换算。
- **电压换算等效参考**：驱动将 `ref_internal` 固定设为 `4096`（双极性等效跨度 mV）；HardTree ADC spec 中 `ref_voltage` 应填 `0` 或 `4096`（切勿填 `2048`，否则换算结果减半）。

## 常见问题

- **采样值异常**：核对 `resolution` 与采样序列（ADS1015 为 12 位，ADS1115 为 16 位）。
- **验证方式**：向同一通道输入两个量程内的已知电压并比较采样值；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/adc/ads1x15/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [ADC 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/adc/adc.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 ADC API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
