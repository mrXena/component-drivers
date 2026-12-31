# component-drivers 本地验证与持续集成

[![CI](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

`tests/test_bindings.py` 分别安装 11 个包，检查源码、binding 和 `README.md` 是否随包安装，并验证 PCA9685 与 MCP23x17 的属性边界。`tests/drivers.hts` 为全部驱动建立实例，执行严格 Binding 校验、编译和链接。`external_drivers` 套件通过 Windows 仿真总线验证 PCA9555 的寄存器和断开错误、MCP3008 的 SPI 转换帧、HC595 的 GPIO 输出与锁存。

## 目录结构

- [ci/run.py](run.py)：将当前工作树传给 [mrX 集成测试入口](https://github.com/mrXena/mrX/blob/develop/ci/integration/run.py)。
- [驱动用例](../tests/) 与 [HardTree 样例](../tests/drivers.hts)
- [CI 工作流](../.github/workflows/ci.yml)：选择运行环境、触发条件与测试任务。

## GitHub Actions 流水线

| 触发条件 | 任务 |
|---|---|
| 目标分支为 `main`、`develop` 的 PR | `win64` |
| 推送到 `main`、`develop`，或手动运行 | `win64`、`win32`、`win64-sanitizers` |
| 每日 UTC 01:30 | 完整矩阵 |

任务在 `windows-2025` 上检出 mrX `develop`，通过 [setup-ci-python](https://github.com/mrXena/mrX/blob/develop/.github/actions/setup-ci-python/action.yml) 安装框架指定的 Python 和依赖。当前仓库检出到 `out/package/`，工作流从框架根目录调用 `python out/package/ci/run.py --mrx . --job win64`（以 `win64` 为例）。

复现时按检出日志中的 SHA 准备框架，用 `--mrx` 指向该目录。工具链和缓存见 [mrX CI](https://github.com/mrXena/mrX/blob/develop/ci/README.md)。

## 测试矩阵

| 任务    | 入口                                                          | 检查重点                               |
|---------|---------------------------------------------------------------|----------------------------------------|
| `win64` | [Python 测试](../tests/test_bindings.py)                      | 单包安装文件、I2C 地址和振荡器属性边界 |
| `win64` | [HardTree](../tests/drivers.hts)                              | 节点类型、总线引用与片选               |
| `win64` | [PCA9555](../tests/pca9555.c) · [串行器件](../tests/serial.c) | 寄存器读写、断开、SPI 帧和 GPIO 时序   |

新增驱动时先在框架 `ci/dependencies.toml` 的包列表中登记测试路径，再检查独立安装与组合安装。需要验证新芯片运行行为时，为它添加具体总线交互断言；仅通过 binding 检查无法覆盖运行行为。

## 本地运行指南

从本仓库根目录执行，默认使用相邻的 `../mrX`，可用 `--mrx` 指定其他检出目录。需要 Python 3.11+、Git、框架 `scripts/requirements.txt` 和对应的编译器。测试读取本仓库的工作树，在独立框架快照中安装和构建，包含未提交的改动。

```bash
python -m pip install -r ../mrX/scripts/requirements.txt
python ci/run.py --list
python ci/run.py --check
python ci/run.py --mrx ../mrX --job win64 --dry-run
python ci/run.py --mrx ../mrX --job win64
python ci/run.py
```

## 排查失败

1. 先用 `--list` 确认任务名，再通过 `--dry-run` 核对框架路径和将要执行的命令。
2. 复现远程失败时，使用日志中的框架提交、工具链版本和同一任务。工作树包含本地修改，必要时同时核对两个仓库的 `git status`。
3. 如果只有每日检查失败，比较该次运行与普通推送使用的依赖版本。保留首条编译或测试错误及其上下文。

返回[文档目录](../documents/README.md) · [仓库首页](../README.md)。
