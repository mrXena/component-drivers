# component-drivers CI

[![CI](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg)](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

`tests/test_bindings.py` 分别安装 11 个包，检查源码、binding 和 `README.md` 是否随包安装，
并验证 PCA9685 与 MCP23x17 的属性边界。
`tests/drivers.hts` 为全部驱动建立实例，执行严格 Binding 校验、编译和链接。
`external_drivers` 套件通过 Windows 仿真总线验证 PCA9555 的寄存器和断开错误、
MCP3008 的 SPI 转换帧、HC595 的 GPIO 输出与锁存。

## 选择验证目标

| 任务 | 入口 | 检查重点 |
|---|---|---|
| `win64` | [Python 测试](../tests/test_bindings.py) | 单包安装文件、I2C 地址和振荡器属性边界 |
| `win64` | [HardTree](../tests/drivers.hts) | 节点类型、总线引用与片选 |
| `win64` | [PCA9555](../tests/pca9555.c) · [串行器件](../tests/serial.c) | 寄存器读写、断开、SPI 帧和 GPIO 时序 |

新增驱动时先在框架 `ci/dependencies.toml` 的包列表中登记测试路径，再检查独立安装与组合安装。需要验证新芯片运行行为时，为它添加具体总线交互断言；仅通过 binding 检查无法覆盖运行行为。

## 本地运行

从本仓库根目录执行，默认使用相邻的 `../mrX`，可用 `--mrx` 指定其他检出目录。
需要 Python 3.11+、Git、框架 `scripts/requirements.txt` 和对应的编译器。
测试读取本仓库的工作树，在独立框架快照中安装和构建，包含未提交的改动。

```bash
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64 --dry-run
python ci/run.py --mrx ../mrX --job win64
python ci/run.py
```

## GitHub Actions

PR：`win64`。推送、手动和每日任务：`win64, win32, win64-sanitizers`。
定时使用 mrX `develop`，其他运行使用组织设定的框架版本。组织变量 `MRX_CI_REF` 应设置为包含 `ci/integration/run.py` 的 mrX 完整提交 SHA；
未设置时使用工作流固定的 [`4c4ca0c`](https://github.com/mrXena/mrX/commit/4c4ca0cd2b9dea7d80bcafb8da9dbd8ad7fb531a)。工具链和缓存见 [mrX CI](https://github.com/mrXena/mrX/blob/develop/ci/README.md)。

## 排查失败

1. 先用 `--list` 确认任务名，再通过 `--dry-run` 核对框架路径和将要执行的命令。
2. 复现远程失败时，使用日志中的框架提交、工具链版本和同一任务。工作树包含本地修改，必要时同时核对两个仓库的 `git status`。
3. 如果只有每日检查失败，比较该次运行与普通推送使用的依赖版本。保留首条编译或测试错误及其上下文。

返回[仓库首页](../README.md)。
