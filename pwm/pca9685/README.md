# PCA9685 PWM

I2C 接口的 16 通道 12 位外部 PWM 控制器，通过标准 PWM 驱动接口提供连续、边沿对齐输出能力。

| 项目 | 说明 |
|:---|:---|
| 包名 | `pca9685` |
| 启用方式 | 随 `MR_USE_DRIVER_PWM` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "pwm_pca9685"` 或 `"pwm,pca9685"` 节点触发 |
| 头文件 | 复用 `<mrX/drivers/pwm/mr_pwm.h>` |

## 安装与配置

在 `mrX/` 根目录执行，并在 Kconfig 中启用 `MR_USE_DRIVER_PWM` 与 `MR_USE_DRIVER_I2C`。可复现构建请将 `main` 替换为完整提交 SHA。

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path pwm/pca9685 --ref main
python scripts package status pca9685 --check
python scripts kconfig
```

### 接线与 HardTree 示例

地址脚全部接低时 7 位地址为 `0x40`；`OE` 必须硬件拉低（驱动不控制 `OE` GPIO）。SDA、SCL 需要上拉。舵机应使用独立电源供电并与控制器共地。在 `board.hts` 根节点下添加节点（将 `i2c0` 替换为板级控制器标签）：

```dts
servo {
    /* 绑定 PCA9685 驱动 */
    compatible = "pwm,pca9685";
    /* I2C 总线控制器与 7 位从机地址 */
    i2c = <&i2c0>;
    addr = <0x40>;
};
```

在 `mrX/` 根目录运行 `python scripts htc -i board.hts` 并重新构建（手工工程请加入 `components/pca9685/` 下的 `.c` 文件）。属性约束见同目录 [binding](pwm_pca9685.binding.toml)。

### HardTree 属性

| 属性 | 必需 | 默认值 | 说明 |
|:---|:---|:---|:---|
| `i2c` | 是 | - | 挂载的 I2C 总线控制器 phandle |
| `addr` | 是 | - | 7 位 I2C 从机地址（`0x40`~`0x77`，不含 ALLCALL 地址 `0x70`） |
| `oscillator-hz` | 否 | `25000000` | 内部振荡器标定频率（Hz，范围 `1000000`~`50000000`） |
| `channel-mask` | 否 | `0xffff` | 可用通道掩码（按 16 位裁剪，不可为 `0`） |

`comp_mask` 与 `fault_mask` 固定为 `0`。

## 快速上手

先对底层 I2C 控制器执行 `mr_driver_setup()`，使用期间保持其有效；关闭总线前先停止访问并关闭外设。

```c
#include <mrX/drivers/pwm/mr_pwm.h>

mr_err_t pca9685_servo_ch0(void) {
    /* 1. 按 HardTree 节点名查找 PWM 控制器 */
    mr_driver_t *pwm = mr_driver_find("servo");
    /* 控制器时基：50 Hz（20 ms 周期）、连续输出、立即更新 */
    mr_pwm_config_t ctrl = {
        .period = 20000000ULL,
        .cycles = 0U,
        .alignment = MR_PWM_ALIGN_EDGE_UP,
        .update_mode = MR_PWM_UPDATE_IMMEDIATE,
    };
    /* 通道 0 参数：1.5 ms 脉宽（常见舵机中位） */
    mr_pwm_channel_config_t ch = {
        .pulse = 1500000ULL,
        .phase = 0U,
        .polarity = MR_PWM_POLARITY_ACTIVE_HIGH,
        .idle = MR_PWM_IDLE_INACTIVE,
    };
    mr_err_t ret;

    if (pwm == MR_NULL) {
        return -MR_ENODEV;
    }

    /* 2. 初始化驱动、配置周期与通道 0，随后启动输出 */
    ret = mr_driver_setup(pwm);
    if (ret == 0) {
        ret = mr_pwm_configure(pwm, &ctrl);
    }
    if (ret == 0) {
        ret = mr_pwm_channel_configure(pwm, 0U, &ch);
    }
    if (ret == 0) {
        ret = mr_pwm_start(pwm, 1U << 0);
    }

    /* 3. 归还驱动引用 */
    mr_driver_put(pwm);
    return ret;
}
```

## 运行语义与限制

- **控制器与时基**：16 通道共享同一周期，仅支持 `MR_PWM_ALIGN_EDGE_UP`、连续输出（`cycles = 0`）与 `MR_PWM_UPDATE_IMMEDIATE`；25 MHz 振荡器下周期范围约 `655360..41943040` ns。每次 `mr_pwm_configure` 会清除所有通道配置并将输出置为 full-off。
- **通道配置与量化**：通道须先 `mr_pwm_channel_configure` 才能 `start` 或 `update`；`pulse` 与 `phase` 按 4096 刻度量化，仅支持 `MR_PWM_POLARITY_ACTIVE_HIGH` 与 `MR_PWM_IDLE_INACTIVE`。
- **单事务原子提交**：`mr_pwm_update` 通过单次 65 字节 I2C `STOP` 事务提交所有通道寄存器，底层 I2C 控制器必须支持 65 字节单消息传输。
- **停机行为**：`shutdown` / `del` 会自动提交 full-off，停机期间底层 I2C 控制器需保持可用。

## 常见问题

- **没有波形**：检查 OE 电平、通道使能状态与更新操作。
- **验证方式**：在负载安全条件下用示波器核对输出频率与占空比；[CI 检查](https://github.com/mrXena/component-drivers/blob/main/ci/README.md) 覆盖安装文件与 binding。

## 文档导航

| 分类 | 文档 | 说明 |
|:---|:---|:---|
| **组件库** | [支持的驱动](https://github.com/mrXena/component-drivers#支持的驱动) · [安装清单](https://github.com/mrXena/component-drivers/blob/main/pwm/pca9685/package.toml) | 全部外扩驱动索引与包映射 |
| **mrX 框架** | [PWM 接口](https://github.com/mrXena/mrX/blob/develop/documents/drivers/pwm/pwm.md) · [包管理](https://github.com/mrXena/mrX/blob/develop/documents/scripts/package/package.md) | 公共 PWM API 与包命令 |

## 许可证

本项目基于 [Apache-2.0](https://github.com/mrXena/component-drivers/blob/main/LICENSE) 许可证开源。
