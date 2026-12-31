# component-drivers 文档

按芯片选择一个或多个驱动包。每个接入指南都列出了总线依赖、HardTree 节点与配置示例。

## 从哪里开始

| 任务 | 阅读入口 |
|:---|:---|
| 按总线和芯片选择驱动，跟随 HC595 示例快速接入 | [支持的驱动](../README.md#支持的驱动) · [快速开始](../README.md#快速开始) |
| 核对总线所有权、并发和失败恢复 | [运行语义与限制](../README.md#运行语义与限制) · [常见问题](../README.md#常见问题) |
| 复现 `win64` 验证任务 | [测试矩阵](../ci/README.md#测试矩阵) · [本地运行](../ci/README.md#本地运行指南) |

## 包与接入指南

| 包名 | 包目录 | 安装后的说明 |
|:---|:---|:---|
| [ads1x15](../adc/ads1x15/README.md) | `adc/ads1x15` | `components/ads1x15/README.md` |
| [mcp3008](../adc/mcp3008/README.md) | `adc/mcp3008` | `components/mcp3008/README.md` |
| [mcp4725](../dac/mcp4725/README.md) | `dac/mcp4725` | `components/mcp4725/README.md` |
| [mcp4922](../dac/mcp4922/README.md) | `dac/mcp4922` | `components/mcp4922/README.md` |
| [spi-nor](../flash/spi-nor/README.md) | `flash/spi-nor` | `components/spi-nor/README.md` |
| [hc165](../gpio/hc165/README.md) | `gpio/hc165` | `components/hc165/README.md` |
| [hc595](../gpio/hc595/README.md) | `gpio/hc595` | `components/hc595/README.md` |
| [mcp23x17](../gpio/mcp23x17/README.md) | `gpio/mcp23x17` | `components/mcp23x17/README.md` |
| [pca9555](../gpio/pca9555/README.md) | `gpio/pca9555` | `components/pca9555/README.md` |
| [pcf8574](../gpio/pcf8574/README.md) | `gpio/pcf8574` | `components/pcf8574/README.md` |
| [pca9685](../pwm/pca9685/README.md) | `pwm/pca9685` | `components/pca9685/README.md` |

## 安装与验证

在 `mrX/` 根目录执行。示例使用 `main`，可复现构建请替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --ref main --path adc/ads1x15
python scripts package status ads1x15 --check
```

从源码仓库运行测试参见 [CI 说明](../ci/README.md)。更多命令见 [mrX 包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md)。
