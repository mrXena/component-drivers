# component-drivers CI

[![CI](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml/badge.svg)](https://github.com/mrXena/component-drivers/actions/workflows/ci.yml)

`tests/test_bindings.py` 分别安装 11 个包，检查源码、binding 和 `README.md` 是否随包安装，
并验证 PCA9685 与 MCP23x17 的属性边界。
`tests/drivers.hts` 为全部驱动建立实例，执行严格 Binding 校验、编译和链接。
`external_drivers` 套件通过 Windows 仿真总线验证 PCA9555 的寄存器和断开错误、
MCP3008 的 SPI 转换帧、HC595 的 GPIO 输出与锁存。

从本仓库根目录执行，默认使用相邻的 `../mrX`，可用 `--mrx` 指定其他检出目录。
需要 Python 3.11+、Git、框架 `scripts/requirements.txt` 和对应的编译器。
测试读取本仓库的工作树，在独立框架快照中安装和构建，包含未提交的改动。

```bash
python ci/run.py --list
python ci/run.py --mrx ../mrX --job win64 --dry-run
python ci/run.py --mrx ../mrX --job win64
python ci/run.py
```

PR：`win64`。推送、手动和每日任务：`win64, win32, win64-sanitizers`。
定时使用 mrX `develop`，其他运行使用组织设定的框架版本。组织变量 `MRX_CI_REF` 应设置为包含 `ci/integration/run.py` 的 mrX 完整提交 SHA；
未设置时使用工作流固定的 [`47cd2d2`](https://github.com/mrXena/mrX/commit/47cd2d298b54f0cd010b5d98990246eb10e4a3e6)。工具链和缓存见 [mrX CI](https://github.com/mrXena/mrX/blob/develop/ci/README.md)。
