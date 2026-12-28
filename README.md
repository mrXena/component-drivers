# component-drivers

[mrX](https://github.com/mrXena/mrX) 可选外扩芯片驱动组件，提供 GPIO 扩展、ADC、DAC、PWM 与 SPI NOR Flash 芯片后端。
各后端依赖 mrX 核心的外设类驱动框架；安装后由 CMake 自动收集 `components/` 下的源码，并由 HTC 自动加载
`components/` 下的 HardTree binding。驱动仍由对应的 `MR_USE_DRIVER_*` 与总线驱动开关控制编译。

## 包列表

| 外设  | 包名       | 仓库路径        | 芯片 / 功能                         | 依赖外设         |
|-------|------------|-----------------|-------------------------------------|------------------|
| GPIO  | `hc165`    | `gpio/hc165`    | 74HC165 并行输入串行输出扩展        | GPIO             |
| GPIO  | `hc595`    | `gpio/hc595`    | 74HC595 串行输入并行输出扩展        | GPIO             |
| GPIO  | `mcp23x17` | `gpio/mcp23x17` | MCP23017（I2C）/ MCP23S17（SPI）    | GPIO、I2C 或 SPI |
| GPIO  | `pca9555`  | `gpio/pca9555`  | PCA9555 16 位 I2C GPIO 扩展         | GPIO、I2C        |
| GPIO  | `pcf8574`  | `gpio/pcf8574`  | PCF8574/PCF8574A 8 位 I2C GPIO 扩展 | GPIO、I2C        |
| ADC   | `ads1x15`  | `adc/ads1x15`   | ADS1015/ADS1115 4 通道 I2C ADC      | ADC、I2C         |
| ADC   | `mcp3008`  | `adc/mcp3008`   | MCP3008 8 通道 SPI ADC              | ADC、SPI         |
| DAC   | `mcp4725`  | `dac/mcp4725`   | MCP4725 12 位 I2C DAC               | DAC、I2C         |
| DAC   | `mcp4922`  | `dac/mcp4922`   | MCP4922 双通道 12 位 SPI DAC        | DAC、SPI         |
| PWM   | `pca9685`  | `pwm/pca9685`   | PCA9685 16 通道 12 位 I2C PWM       | PWM、I2C         |
| FLASH | `spi-nor`  | `flash/spi-nor` | 通用 JEDEC SPI NOR Flash            | FLASH、SPI       |

## 安装

在支持 `package` 命令的 mrX 根目录按需安装，`--path` 指定包所在子目录，`--ref` 可固定为标签或完整提交 ID：

```bash
python scripts package install https://github.com/mrXena/component-drivers.git --path gpio/pca9555 --ref v1.0.0
python scripts package status pca9555 --check
python scripts package uninstall pca9555
```

安装后源码和 binding 位于 `components/<包名>/`（例如 `components/pca9555/`）。在 Kconfig 中启用对应外设类与
总线驱动后，即可在 HardTree 中使用该芯片的 `compatible`（如 `"gpio,pca9555"`）。各芯片的 HardTree 属性、快速上手与
运行语义见下文[驱动文档](#驱动文档)。

也可以在工程的 `packages.toml` 中声明并执行 `python scripts package sync`：

```toml
[packages]
pca9555 = { git = "https://github.com/mrXena/component-drivers.git", path = "gpio/pca9555", ref = "v1.0.0" }
```

## 通用行为

适用于通过 I2C 或 SPI 接入的 PCF8574、MCP23x17、PCA9555、ADS1x15、MCP3008、MCP4725、MCP4922 和 PCA9685 驱动。
芯片特有的能力、接线和 HardTree 属性见下文各芯片章节。

### 生命周期与总线所有权

- 应用必须先 setup 底层 I2C/SPI controller，再 setup 和使用外扩驱动。
- 外扩驱动只保存 HardTree 提供的 controller 指针，不取得 controller 的引用，也不代替应用 setup 或 shutdown controller。外扩驱动存活或正在执行操作时，controller 对象及其 backend 私有数据必须保持有效且处于可用状态。
- shutdown 或删除 controller 前，先停止对其所有外扩设备的访问，并 shutdown 这些外扩驱动。外扩驱动的 shutdown 不会自动关闭底层 controller。

### 并发与调用上下文

- 这些 backend 不提供实例锁或总线锁。调用方必须串行化同一外扩驱动实例的所有 `configure`、`configuration`、`read`、`write`、`start`、`stop`、`update` 和状态查询操作。
- 同一 controller 上不同设备的访问也必须按 controller 契约串行化。若 controller backend 自带总线队列或互斥，仍需保证一个外扩驱动公共调用包含的全部传输不会被另一个调用插入；仅保证单条 I2C/SPI message 原子性并不足够。
- ADS1x15 的启动转换、轮询和读取跨越多个总线事务，并发调用可能覆盖 MUX 配置导致读到其他通道的结果；GPIO 的读改写、PCA9685 的配置和提交也包含多步状态转换，交错执行可能造成丢失更新或软硬件状态失步。
- 不要从中断上下文调用这些 backend。部分操作会轮询、延时或执行多个总线事务，底层 controller 也未必支持中断上下文调用。

### 传输失败与恢复

- backend 只把完整完成预期消息数或字节数视为成功；短传输按 I/O 错误处理，底层 controller 返回的负错误码原样向上传递。
- 总线失败不保证物理芯片没有接收部分数据。带软件 shadow 或缓存状态的驱动只在完整成功后提交软件状态，因此错误后可能出现软硬件失步。恢复总线后，应用应按下文对应芯片章节重发完整目标配置或输出值；对安全相关输出，还应先通过板级手段进入安全状态。

## 驱动文档

以下按芯片列出 HardTree 属性、快速上手与运行语义；公共驱动 API 见主仓库 [设备驱动文档](https://github.com/mrXena/mrX/blob/develop/document/drivers/README.md)。

### 74HC165 并行输入扩展（GPIO-HC165）

基于 3~5 个宿主 GPIO 引脚的 bit-bang 时序驱动 74HC165 并行输入移位寄存器，将级联芯片呈现为只读的 32 位 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/gpio/gpio.md) 端口。

| 项目     | 说明                                                                                            |
|----------|-------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 编译，由 HardTree `compatible = "gpio_hc165"` 或 `"gpio,hc165"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                             |

#### HardTree 属性

| 属性          | 必需 | 默认值        | 说明                                                 |
|---------------|------|---------------|------------------------------------------------------|
| `clk`         | 是   | -             | 移位时钟引脚 CLK，格式 `[phandle, pin]`              |
| `sh`          | 是   | -             | 锁存/移位控制引脚 SH/!LD，格式 `[phandle, pin]`      |
| `qh`          | 是   | -             | 串行数据输出引脚 QH，格式 `[phandle, pin]`           |
| `clk-inh`     | 否   | 无            | 时钟禁止引脚 CLK-INH，格式 `[phandle, pin]`          |
| `ser`         | 否   | 无            | 串行级联输入引脚 SER，格式 `[phandle, pin]`          |
| `cascade-num` | 否   | `1`           | 级联芯片数（`1`~`4`），对应 `cascade_num * 8` 个输入 |
| `exist-mask`  | 否   | `0xffffffffU` | 存在掩码，建议设为实际级联位宽（如 1 片设为 `0xff`） |
| `invert-mask` | 否   | `0x00000000U` | 低有效反相掩码                                       |

#### 快速上手

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc165_example(void) {
    mr_uint32_t mask = 0;
    mr_driver_t *drv = mr_driver_find("gpio_hc165"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    mr_driver_setup(drv);

    /* 首次配置合法引脚时自动初始化 CLK/SH/QH 及可选引脚 */
    mr_gpio_input(drv, 0, MR_GPIO_PULL_NONE);
    mr_gpio_port_read(drv, &mask);

    mr_driver_put(drv);
}
```

#### 运行语义与限制

- **只读输入**：`mr_gpio_configure` 仅接受 `MR_GPIO_MODE_INPUT`（且 `pin < cascade_num * 8`），其余返回 `-MR_EINVAL`；`mr_gpio_configuration` 固定回读为 `INPUT`、`PULL_NONE`、`ALT_DISABLE`。`mr_gpio_write` 与 `mr_gpio_port_write` 返回 `-MR_EPERM`。
- **宿主引脚初始化幂等**：首次读取前必须至少调用一次 `mr_gpio_configure` 或 `mr_gpio_input` 以初始化宿主引脚；内部 `configured` 标记保证仅在首次合法配置时设置宿主引脚方向与初始电平，后续合法调用仅校验引脚范围与模式。
- **整链移位读取**：每次 `mr_gpio_read` 或 `mr_gpio_port_read` 都会触发完整锁存与 `cascade_num * 8` 次移位脉冲；同时读取多个引脚时应优先使用 `mr_gpio_port_read`。若 `exist-mask` 保留默认全 1，读取超出 `cascade_num * 8` 的高位会返回 `0`。
- **无中断与并发保护**：未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`），需轮询读取。驱动内部无互斥锁，多执行流并发读取会破坏移位时序，且不适合在中断上下文中调用。

### 74HC595 并行输出扩展（GPIO-HC595）

基于 3~5 个宿主 GPIO 引脚的 bit-bang 时序驱动 74HC595 串入并出移位寄存器，将级联芯片呈现为可写的 32 位 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/gpio/gpio.md) 端口。

| 项目     | 说明                                                                                            |
|----------|-------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 编译，由 HardTree `compatible = "gpio_hc595"` 或 `"gpio,hc595"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                             |

#### HardTree 属性

| 属性          | 必需 | 默认值        | 说明                                                  |
|---------------|------|---------------|-------------------------------------------------------|
| `ser`         | 是   | -             | 串行数据输入引脚 SER，格式 `[phandle, pin]`           |
| `srclk`       | 是   | -             | 移位时钟引脚 SRCLK，格式 `[phandle, pin]`             |
| `rclk`        | 是   | -             | 锁存时钟引脚 RCLK，格式 `[phandle, pin]`              |
| `oe`          | 否   | 无            | 输出使能引脚 OE（低有效），格式 `[phandle, pin]`      |
| `srclr`       | 否   | 无            | 寄存器清零引脚 SRCLR（低有效），格式 `[phandle, pin]` |
| `cascade-num` | 否   | `1`           | 级联芯片数（`1`~`4`），对应 `cascade_num * 8` 个输出  |
| `exist-mask`  | 否   | `0xffffffffU` | 存在掩码，建议设为实际级联位宽（如 1 片设为 `0xff`）  |
| `invert-mask` | 否   | `0x00000000U` | 低有效反相掩码                                        |

#### 快速上手

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void hc595_example(void) {
    mr_driver_t *drv = mr_driver_find("gpio_hc595"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    mr_driver_setup(drv);

    /* 首次配置自动初始化宿主引脚、移入全 0 并拉低 OE 使能输出，再应用目标电平 */
    mr_gpio_output(drv, 5, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH);
    mr_gpio_port_write(drv, 0x000000a5U);

    mr_driver_put(drv);
}
```

#### 运行语义与限制

- **只写输出与影子寄存器**：`mr_gpio_configure` 仅校验 `pin < cascade_num * 8` 与 `MR_GPIO_MODE_OUTPUT`（其余返回 `-MR_EINVAL`，忽略 `otype`/`pull`/`alt`）；`mr_gpio_configuration` 固定回读为 `OUTPUT`、`PP`、`PULL_NONE` 及影子位电平。`mr_gpio_read` 与 `mr_gpio_port_read` 直接返回内部 `shadow` 缓存值，不回读硬件引脚。
- **按需移位优化**：`mr_gpio_write` 若检测到目标位与 `shadow` 一致，会跳过移位时序直接返回成功；`mr_gpio_port_write` 则始终执行整链移位锁存，可用于强制刷新硬件输出（如外部清零 `SRCLR` 后恢复同步）。
- **首次上电清零**：首次写入前必须至少调用一次 `mr_gpio_configure` 或 `mr_gpio_output` 以初始化宿主引脚；首次合法配置时，驱动会先置无效电平（`OE`/`SRCLR` 拉高），初始化时钟与数据线，移入全 `0` 并锁存后再拉低 `OE` 使能输出，避免上电毛刺；此后再次调用 `mr_gpio_configure` 仅更新对应引脚输出。
- **无中断与并发保护**：未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。驱动内部无互斥锁，多执行流并发写入会破坏移位时序并导致 `shadow` 失步，且不适合在中断上下文中调用。

### MCP23017 / MCP23S17 GPIO 扩展（GPIO-MCP23x17）

通过 I2C（MCP23017）或 SPI（MCP23S17）总线驱动 16 位 GPIO 扩展芯片，将其 GPA0~7（引脚 `0`~`7`）与 GPB0~7（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/gpio/gpio.md) 端口。

| 项目     | 说明                                                                                                                                              |
|----------|---------------------------------------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与（`MR_USE_DRIVER_I2C` 或 `MR_USE_DRIVER_SPI`）编译，由 HardTree `compatible = "gpio_mcp23x17"` 或 `"gpio,mcp23x17"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                                               |

#### HardTree 属性

| 属性          | 必需   | 默认值    | 说明                                                            |
|---------------|--------|-----------|-----------------------------------------------------------------|
| `i2c`         | 二选一 | 无        | I2C 总线驱动 phandle（MCP23017 使用）                           |
| `spi`         | 二选一 | 无        | SPI 规格 `[phandle, cs]`（MCP23S17 使用）                       |
| `addr`        | 是     | -         | I2C 7 位地址（`0x20`~`0x27`）或 SPI 硬件地址 `A2:A0`（`0`~`7`） |
| `exist-mask`  | 否     | `0xffffU` | 存在掩码（强制裁剪为 16 位）                                    |
| `invert-mask` | 否     | `0x0000U` | 低有效反相掩码                                                  |

每实例必须且只能配置 `i2c` 或 `spi` 其中之一，同时配置或均未配置时配置阶段返回 `-MR_EINVAL`。

#### 快速上手

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void mcp23x17_example(void) {
    mr_uint8_t level = 0;
    mr_driver_t *drv = mr_driver_find("io16"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    mr_driver_setup(drv);

    /* 需先确保上游 I2C/SPI 控制器已完成 setup */
    mr_gpio_input(drv, 0, MR_GPIO_PULL_UP);
    mr_gpio_output(drv, 8, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_LOW);
    mr_gpio_write(drv, 8, MR_GPIO_LEVEL_HIGH);
    mr_gpio_read(drv, 0, &level);

    mr_driver_put(drv);
}
```

#### 运行语义与限制

- **模式与电气能力**：支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE` / `MR_GPIO_PULL_UP`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`）。不支持开漏输出、下拉、复用功能、模拟模式及中断模式，传入返回 `-MR_ENOSYS`；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。
- **首次初始化与 SPI 寻址**：上游总线校验（未就绪返回 `-MR_ENODEV`，地址或总线非法返回 `-MR_EINVAL`）与芯片初始化仅在 `mr_gpio_configure` 中执行，读写或回读前须先成功调用至少一次 `mr_gpio_configure`。首次配置时驱动将 `IOCON` 设为 `BANK=0`、`HAEN=1`，并清零 `GPINTEN` 与 `POLARITY` 寄存器（极性反相统一由 GPIO 公共层 `invert_mask` 处理）。由于 MCP23S17 复位后 `HAEN=0`，第一次写 `IOCON` 固定使用 SPI 地址 `0`，此后事务再使用 HardTree 的 `addr`；因此多片共用片选时切勿同时接管未启用 `HAEN` 的芯片，RESET 引脚需由外部保持释放。
- **输出预装与端口写**：配置输出模式时先写 `OLAT` 再切换 `IODIR`，避免切换瞬间输出旧锁存值。`mr_gpio_port_write` 仅更新当前配置为输出的引脚，输入引脚的锁存位保持不变；两字节端口操作分两次单字节总线事务完成，不保证 16 位原子性，且 SPI 模式请求 1 MHz（校验实际生效速率在 `(0, 1 MHz]`）、Mode 0、8 位、MSB First、Master，不匹配时返回 `-MR_ENOSYS`。
- **并发与上下文**：总线事务为同步阻塞操作，内部无互斥锁，多执行流并发访问同一实例需由调用方或总线层序列化，不可在 ISR 中调用。

### PCA9555 GPIO 扩展（GPIO-PCA9555）

通过 I2C 总线驱动 16 位 GPIO 扩展芯片 PCA9555，将 P00~P07（引脚 `0`~`7`）与 P10~P17（引脚 `8`~`15`）呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/gpio/gpio.md) 端口。

| 项目     | 说明                                                                                                                    |
|----------|-------------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pca9555"` 或 `"gpio,pca9555"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                     |

#### HardTree 属性

| 属性          | 必需 | 默认值    | 说明                               |
|---------------|------|-----------|------------------------------------|
| `i2c`         | 是   | -         | I2C 总线驱动 phandle               |
| `addr`        | 是   | -         | 7 位 I2C 从机地址（`0x20`~`0x27`） |
| `exist-mask`  | 否   | `0xffffU` | 存在掩码（强制裁剪为 16 位）       |
| `invert-mask` | 否   | `0x0000U` | 低有效反相掩码                     |

#### 快速上手

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pca9555_example(void) {
    mr_uint32_t mask = 0;
    mr_driver_t *drv = mr_driver_find("io16"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    mr_driver_setup(drv);

    /* 需先确保上游 I2C 控制器已完成 setup */
    mr_gpio_input(drv, 2, MR_GPIO_PULL_NONE);
    mr_gpio_output(drv, 10, MR_GPIO_OTYPE_PP, MR_GPIO_LEVEL_HIGH);
    mr_gpio_port_read(drv, &mask);

    mr_driver_put(drv);
}
```

#### 运行语义与限制

- **模式与电气能力**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_PP`、`MR_GPIO_PULL_NONE`）。不支持上下拉、开漏输出、复用功能、模拟模式及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`），芯片 `INT` 引脚需由应用在任务上下文自行轮询或通过宿主 GPIO 监控。上游 I2C 总线就绪与地址合法性校验（`-MR_ENODEV` / `-MR_EINVAL`）在 `mr_gpio_configure` 中执行。
- **输出预装与端口写**：配置输出模式时先更新输出锁存寄存器（`0x02`/`0x03`），再切换方向寄存器（`0x06`/`0x07`）。`mr_gpio_port_write` 仅更新当前方向为输出的引脚位，输入引脚锁存位保持不变。
- **读写语义**：`mr_gpio_read` / `mr_gpio_port_read` 读取输入端口寄存器（`0x00`/`0x01`）反映引脚实际电平；`mr_gpio_configuration` 回读方向与输出锁存寄存器。
- **非原子性与上下文**：两个 8 位端口寄存器分两次独立 I2C 事务读写，不保证 16 位原子更新或同时采样；接口为同步阻塞总线传输，内部无互斥锁，不可在 ISR 中调用。

### PCF8574 / PCF8574A GPIO 扩展（GPIO-PCF8574）

通过 I2C 总线驱动 8 位准双向 I/O 扩展芯片 PCF8574/PCF8574A，将引脚 `0`~`7` 呈现为标准 [GPIO 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/gpio/gpio.md) 端口。

| 项目     | 说明                                                                                                                    |
|----------|-------------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_GPIO` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "gpio_pcf8574"` 或 `"gpio,pcf8574"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/gpio/mr_gpio.h>`                                                                                     |

#### HardTree 属性

| 属性          | 必需 | 默认值  | 说明                                                                 |
|---------------|------|---------|----------------------------------------------------------------------|
| `i2c`         | 是   | -       | I2C 总线驱动 phandle                                                 |
| `addr`        | 是   | -       | 7 位 I2C 地址（PCF8574 为 `0x20`~`0x27`，PCF8574A 为 `0x38`~`0x3f`） |
| `exist-mask`  | 否   | `0xffU` | 存在掩码（强制裁剪为 8 位）                                          |
| `invert-mask` | 否   | `0x00U` | 低有效反相掩码                                                       |

#### 快速上手

```c
#include <mrX/drivers/gpio/mr_gpio.h>

void pcf8574_example(void) {
    mr_uint8_t level = 0;
    mr_driver_t *drv = mr_driver_find("io8"); /* 名称取自 HardTree 节点名 */

    if (drv == MR_NULL) {
        return;
    }
    mr_driver_setup(drv);

    /* 需先确保上游 I2C 控制器已完成 setup */
    mr_gpio_input(drv, 0, MR_GPIO_PULL_NONE);
    mr_gpio_output(drv, 1, MR_GPIO_OTYPE_OD, MR_GPIO_LEVEL_HIGH);
    mr_gpio_write(drv, 1, MR_GPIO_LEVEL_LOW);
    mr_gpio_read(drv, 0, &level);

    mr_driver_put(drv);
}
```

#### 运行语义与限制

- **准双向 I/O 与模式限制**：仅支持 `MR_GPIO_MODE_INPUT`（`MR_GPIO_PULL_NONE`）与 `MR_GPIO_MODE_OUTPUT`（仅 `MR_GPIO_OTYPE_OD`、`MR_GPIO_PULL_NONE`）。拒绝推挽输出、上下拉、模拟、复用及中断模式（返回 `-MR_ENOSYS`）；未实现 `event_attach`/`event_control`（返回 `-MR_ENOSYS`）。芯片内部高电平带有弱上拉电流，此处用 `MR_GPIO_OTYPE_OD` 表达“低电平强下拉、高电平释放”的准双向语义。上游 I2C 总线就绪（`-MR_ENODEV`）与地址合法性（`-MR_EINVAL`）校验在 `mr_gpio_configure` 中执行。
- **输入位锁定与软件缓存**：软件初始状态为全输入（`inputs = 0xff`）、锁存全高（`shadow = 0xff`）。每次写端口时均执行 `shadow | inputs`，保证所有输入引脚在总线上维持高电平释放态；`mr_gpio_configuration` 直接读取软件缓存的 `inputs` 与 `shadow`。
- **读写语义**：芯片无寄存器地址，每次端口读写仅传输 1 字节。`mr_gpio_read` / `mr_gpio_port_read` 直接从 I2C 读取当前真实引脚电平；仅当 I2C 写事务成功时才提交更新 `inputs` 与 `shadow`，总线出错后可通过重新写入恢复同步。
- **上下文限制**：I2C 传输为同步阻塞操作，内部无互斥锁，不可在 ISR 中调用。

### ADS1015 / ADS1115 ADC

I2C 接口的 4 通道 12 位（ADS1015）或 16 位（ADS1115）外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力（遵循[通用行为](#通用行为)）。

| 项目     | 说明                                                                                                                  |
|----------|-----------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "adc_ads1x15"` 或 `"adc,ads1x15"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/adc/mr_adc.h>`                                                                                     |

#### HardTree 属性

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

#### 快速上手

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

    if ((drv == MR_NULL) || (mr_driver_setup(drv) != 0)) {
        return -MR_ENODEV;
    }
    if (mr_adc_configure(drv, 0U, &cfg) != 0) {
        return -MR_EIO;
    }
    return (mr_adc_read(drv, &seq) == (mr_ssize_t)sizeof(*raw_out)) ? 0 : -MR_EIO;
}
```

#### 运行语义与限制

- **通道与差分映射**：逻辑通道 0~3 独立缓存配置（默认单端、`MR_ADC_REF_INTERNAL`、`MR_ADC_GAIN_1`）。单端模式对应 `AIN0`~`AIN3`；差分模式 0~3 分别对应 `AIN0-AIN1`、`AIN0-AIN3`、`AIN1-AIN3`、`AIN2-AIN3`。不支持 ADS1013/1014/1113/1114。
- **参考源与增益**：仅支持 `MR_ADC_REF_INTERNAL`；支持的增益档位与满量程如下：

| 增益        | `MR_ADC_GAIN_1_3` | `MR_ADC_GAIN_1_2` | `MR_ADC_GAIN_1` | `MR_ADC_GAIN_2` | `MR_ADC_GAIN_4` | `MR_ADC_GAIN_8` |
|-------------|-------------------|-------------------|-----------------|-----------------|-----------------|-----------------|
| 满量程 (mV) | ±6144             | ±4096             | ±2048           | ±1024           | ±512            | ±256            |

- **阻塞采样与输出格式**：每次采样触发 single-shot 转换，按 1 ms 间隔轮询 OS 位（约两倍转换周期超时后返回 `-MR_ETIMEDOUT`）。不支持过采样（`oversample != 0` 返回 `-MR_ENOSYS`）、流采样和异步事件。每样本固定占 2 字节（ADS1015 右对齐 12 位并符号扩展到 16 位）；单端负偏移码会被钳位为 `0`，差分结果需先强转为 `mr_int16_t` 再做电压换算。
- **电压换算等效参考**：为适配公共层 `2^resolution` 分母，驱动将 `ref_internal` 固定设为 `4096`（双极性等效跨度 mV），配合原生 `resolution` 与有符号 `raw` 即可由 `mr_adc_raw2millivolt` 得到正确电压；HardTree ADC spec 中 `ref_voltage` 应填 `0` 或 `4096`（切勿填 `2048`，否则换算结果减半）。

### MCP3008 ADC

SPI 接口的 8 通道 10 位外部 ADC 芯片，通过标准 ADC 驱动接口对外提供采样能力（遵循[通用行为](#通用行为)）。

| 项目     | 说明                                                                                                                  |
|----------|-----------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_ADC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "adc_mcp3008"` 或 `"adc,mcp3008"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/adc/mr_adc.h>`                                                                                     |

#### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                              |
|--------------|------|--------|-----------------------------------|
| `spi`        | 是   | -      | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否   | `0xff` | 通道存在掩码（按 8 位裁剪）       |

#### 快速上手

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

    if ((drv == MR_NULL) || (mr_driver_setup(drv) != 0)) {
        return -MR_ENODEV;
    }
    if (mr_adc_configure(drv, 0U, &cfg) != 0) {
        return -MR_EIO;
    }
    if (mr_adc_read(drv, &seq) != (mr_ssize_t)sizeof(*raw_out)) {
        return -MR_EIO;
    }

    *mv_out = mr_adc_raw2millivolt(3300, cfg.gain, seq.resolution, *raw_out);
    return 0;
}
```

#### 运行语义与限制

- **SPI 总线配置**：`mr_adc_configure` 会自动将 SPI 配置为 1 MHz、Mode 0、8 位、MSB first、Master 模式，并回读校验配置是否生效。每次采样在单次 CS 片选期间传输 3 字节帧。
- **通道与伪差分**：通道 0~7 默认单端模式；配置为 `MR_ADC_DIFF_DIFF` 时，通道 `n` 对应 `IN+ = CHn`、`IN- = CH(n ^ 1)`（即 0/1、2/3、4/5、6/7 成对）。MCP3008 为单极性伪差分转换，负差值会饱和为 `0`，输出始终为无符号 `0..1023`。
- **固定参数与限制**：仅支持 `MR_ADC_REF_EXTERNAL_0` 与 `MR_ADC_GAIN_1`；`seq->resolution` 必须为 `10`，`seq->oversample` 必须为 `0`。每样本以本地字节序写入 2 字节（`mr_uint16_t`），多通道按通道号升序交错存放。不支持流采样与异步事件。
- **电压换算**：芯片无内部参考电压，驱动 `ref_internal` 为 `0`。调用 `mr_adc_raw2millivolt` 或填写 HardTree ADC spec 的 `ref_voltage` 时，必须显式传入板级实测 VREF 毫伏值。

### MCP4725 DAC

I2C 接口的单通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力（遵循[通用行为](#通用行为)）。

| 项目     | 说明                                                                                                                  |
|----------|-----------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "dac_mcp4725"` 或 `"dac,mcp4725"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/dac/mr_dac.h>`                                                                                     |

#### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                                                             |
|--------------|------|--------|------------------------------------------------------------------|
| `i2c`        | 是   | -      | 挂载的 I2C 总线控制器 phandle                                    |
| `addr`       | 是   | -      | 7 位 I2C 从机地址（`0x60`~`0x67`，需与订货地址位和 A0 接线一致） |
| `exist-mask` | 否   | `1`    | 通道存在掩码（按 1 位裁剪）                                      |

#### 快速上手

```c
#include <mrX/drivers/dac/mr_dac.h>

mr_err_t mcp4725_set_mv(mr_int64_t millivolts, mr_int32_t vdd_mv) {
    mr_driver_t *drv = mr_driver_find("dac1");
    mr_dac_config_t cfg = {.ref = MR_DAC_REF_VDD_1};
    mr_uint16_t raw = (mr_uint16_t)mr_dac_millivolt2raw(vdd_mv, 12U, millivolts);
    mr_dac_seq_t seq = {
        .channels = 1U << 0,
        .resolution = 12U,
        .size = sizeof(raw),
        .buf = &raw,
    };

    if ((drv == MR_NULL) || (mr_driver_setup(drv) != 0)) {
        return -MR_ENODEV;
    }
    if (mr_dac_configure(drv, 0U, &cfg) != 0) {
        return -MR_EIO;
    }
    return (mr_dac_write(drv, &seq) == (mr_ssize_t)sizeof(raw)) ? 0 : -MR_EIO;
}
```

#### 运行语义与限制

- **固定通道与参考源**：仅支持通道 0 与 `MR_DAC_REF_VDD_1`，`mr_dac_configuration` 固定回读 `MR_DAC_REF_VDD_1`。
- **Fast Mode 易失写入**：`seq->resolution` 必须为 `12`，每样本为本地字节序 `mr_uint16_t`（范围 `0..4095`）。驱动在写入前先校验整个序列的码值范围，再逐样本以两字节 Fast Mode 命令写入易失寄存器，不消耗 EEPROM 擦写寿命。
- **不支持的功能**：不支持 EEPROM 写入、power-down 模式、流输出与异步事件。`setup` 与 `configure` 不会清零芯片输出，上电输出由芯片 EEPROM 决定，应用需主动写入期望值。
- **电压换算**：芯片无内部参考，`ref_internal` 为 `0`。调用 `mr_dac_millivolt2raw` 或配置 HardTree DAC spec 的 `ref_voltage` 时，必须显式传入实测 VDD 毫伏值。

### MCP4922 DAC

SPI 接口的双通道 12 位外部 DAC 芯片，通过标准 DAC 驱动接口对外提供输出能力（遵循[通用行为](#通用行为)）。

| 项目     | 说明                                                                                                                  |
|----------|-----------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_DAC` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "dac_mcp4922"` 或 `"dac,mcp4922"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/dac/mr_dac.h>`                                                                                     |

#### HardTree 属性

| 属性         | 必需 | 默认值 | 说明                              |
|--------------|------|--------|-----------------------------------|
| `spi`        | 是   | -      | SPI 从设备规格（`<&spi_bus cs>`） |
| `exist-mask` | 否   | `3`    | 通道存在掩码（按 2 位裁剪）       |

#### 快速上手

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

    if ((drv == MR_NULL) || (mr_driver_setup(drv) != 0)) {
        return -MR_ENODEV;
    }
    if ((mr_dac_configure(drv, 0U, &cfg) != 0)
        || (mr_dac_configure(drv, 1U, &cfg) != 0)) {
        return -MR_EIO;
    }
    return (mr_dac_write(drv, &seq) == (mr_ssize_t)sizeof(buf)) ? 0 : -MR_EIO;
}
```

#### 运行语义与限制

- **硬件接线与 SPI 配置**：`LDAC` 必须接地（低电平），`SHDN` 必须接高电平，驱动不接管这两个引脚。`mr_dac_configure` 会自动将 SPI 配置为 1 MHz、Mode 0、8 位、MSB first、Master 模式并回读校验。
- **通道与帧格式**：通道 0 对应 DAC A，通道 1 对应 DAC B。仅支持 `MR_DAC_REF_EXTERNAL_0`，控制位固定为 unbuffered VREF、1x 增益、使能输出。`seq->resolution` 必须为 `12`，每样本为本地字节序 `mr_uint16_t`（范围 `0..4095`）。
- **多通道顺序锁存**：写入前会先校验所有样本范围；多通道按 A、B 升序逐样本通过独立 CS 事务锁存，不保证双通道严格同时更新。不支持 2x 增益、VREF 缓冲、关断模式、流输出与异步事件。
- **电压换算**：芯片无内部参考，`ref_internal` 为 `0`。VREFA 与 VREFB 可接不同外部基准，换算时需按目标通道的实际参考电压传入 `mr_dac_millivolt2raw` 或 consumer spec 的 `ref_voltage`。

### PCA9685 PWM

I2C 接口的 16 通道 12 位外部 PWM 控制器，通过标准 PWM 驱动接口提供连续、边沿对齐输出能力（遵循[通用行为](#通用行为)）。

| 项目     | 说明                                                                                                                  |
|----------|-----------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_PWM` 与 `MR_USE_DRIVER_I2C` 编译，由 HardTree `compatible = "pwm_pca9685"` 或 `"pwm,pca9685"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/pwm/mr_pwm.h>`                                                                                     |

#### HardTree 属性

| 属性            | 必需 | 默认值     | 说明                                                         |
|-----------------|------|------------|--------------------------------------------------------------|
| `i2c`           | 是   | -          | 挂载的 I2C 总线控制器 phandle                                |
| `addr`          | 是   | -          | 7 位 I2C 从机地址（`0x40`~`0x77`，不含 ALLCALL 地址 `0x70`） |
| `oscillator-hz` | 否   | `25000000` | 内部振荡器标定频率（Hz，范围 `1000000`~`50000000`）          |
| `channel-mask`  | 否   | `0xffff`   | 可用通道掩码（按 16 位裁剪，不可为 `0`）                     |

`comp_mask` 与 `fault_mask` 固定为 `0`。芯片 `OE` 引脚必须硬件接低电平（驱动不控制 `OE` GPIO）。

#### 快速上手

```c
#include <mrX/drivers/pwm/mr_pwm.h>

mr_err_t pca9685_servo_ch0(void) {
    mr_driver_t *pwm = mr_driver_find("servo");
    mr_pwm_config_t ctrl = {
        .period = 20000000ULL,      /* 50 Hz (20 ms) */
        .cycles = 0U,
        .alignment = MR_PWM_ALIGN_EDGE_UP,
        .update_mode = MR_PWM_UPDATE_IMMEDIATE,
    };
    mr_pwm_channel_config_t ch = {
        .pulse = 1500000ULL,        /* 1.5 ms 脉宽 */
        .phase = 0U,
        .polarity = MR_PWM_POLARITY_ACTIVE_HIGH,
        .idle = MR_PWM_IDLE_INACTIVE,
    };
    mr_err_t ret;

    if ((pwm == MR_NULL) || (mr_driver_setup(pwm) != 0)) {
        return -MR_ENODEV;
    }
    ret = mr_pwm_configure(pwm, &ctrl);
    if (ret != 0) {
        return ret;
    }
    ret = mr_pwm_channel_configure(pwm, 0U, &ch);
    if (ret != 0) {
        return ret;
    }
    return mr_pwm_start(pwm, 1U << 0);
}
```

#### 运行语义与限制

- **控制器与时基**：16 通道共享同一周期，仅支持 `MR_PWM_ALIGN_EDGE_UP`、连续输出（`cycles = 0`）与 `MR_PWM_UPDATE_IMMEDIATE`。预分频器范围为 `3..255`（在 25 MHz 振荡器下对应约 `655360..41943040` ns），超出范围返回 `-MR_ERANGE`。每次调用 `mr_pwm_configure` 会清除所有通道配置并将全部输出置为 full-off。
- **通道配置与量化**：通道必须先调用 `mr_pwm_channel_configure` 才能 `start` 或 `update`（未配置查询返回 `-MR_ENODEV`）。`pulse`（`0..period`）与 `phase`（`0..period - 1`）按 4096 刻度量化，`0%` 与 `100%` 使用硬件 full-off/full-on 位。仅支持 `MR_PWM_POLARITY_ACTIVE_HIGH` 与 `MR_PWM_IDLE_INACTIVE`，不支持互补输出、死区与高阻态。
- **单事务原子提交**：`mr_pwm_update` 支持已配置通道的 `PWM` / `INACTIVE` / `ACTIVE` 状态（`HIGH_Z` 返回 `-MR_ENOSYS`），不接受重复通道或超过 16 个条目。所有通道寄存器（共 65 字节）通过单次 I2C `STOP` 事务提交，底层 I2C 控制器必须支持 65 字节单消息传输；若传输失败，软件状态保持上一次成功快照，应用需重发目标以重新同步硬件输出。
- **不支持的功能与停机行为**：不支持故障保护、硬件同步信号（signal）、周期边界更新与异步等待事件。`shutdown` / `del` 会通过 PWM 公共层 `pwm_deinit` 自动停止当前运行中的通道（经 I2C 提交 full-off），因此停机期间底层 I2C 控制器需保持可用。

### SPI NOR Flash（FLASH-SPI-NOR）

通过标准 [SPI 总线](https://github.com/mrXena/mrX/blob/develop/document/drivers/spi/spi.md) 驱动通用 SPI NOR Flash（支持 JEDEC SFDP 参数自动探测与 4-Byte 地址模式），呈现为标准 [FLASH 驱动](https://github.com/mrXena/mrX/blob/develop/document/drivers/flash/flash.md)。

| 项目     | 说明                                                                                                                        |
|----------|-----------------------------------------------------------------------------------------------------------------------------|
| 启用方式 | 随 `MR_USE_DRIVER_FLASH` 与 `MR_USE_DRIVER_SPI` 编译，由 HardTree `compatible = "flash_spi_nor"` 或 `"flash,spi-nor"` 节点触发 |
| 头文件   | 复用 `<mrX/drivers/flash/mr_flash.h>`                                                                                       |

#### HardTree 属性

| 属性                 | 必需 | 默认值   | 说明                                                            |
|----------------------|------|----------|-----------------------------------------------------------------|
| `spi`                | 是   | —        | 绑定的 SPI 总线与片选节点引用（`MR_HT_SPI_SPEC`）               |
| `clock-rate`         | 否   | `100000` | SPI 通信时钟频率（Hz，`min = 1`，为 `0` 返回 `-MR_EINVAL`）     |
| `mode`               | 否   | `0`      | SPI 工作模式（仅支持 `MR_SPI_MODE_0` 或 `MR_SPI_MODE_3`，其余返回 `-MR_EINVAL`） |
| `program-timeout-ms` | 否   | `100`    | 页编程等待就绪超时（ms，`min = 1`，为 `0` 返回 `-MR_EINVAL`）   |
| `erase-timeout-ms`   | 否   | `10000`  | 扇区/块擦除等待就绪超时（ms，`min = 1`，为 `0` 返回 `-MR_EINVAL`） |

#### 快速上手

```c
#include <mrX/drivers/flash/mr_flash.h>

mr_err_t spi_nor_demo(void) {
    mr_driver_t *flash = mr_driver_find("nor0");
    mr_flash_info_t info;
    mr_uint8_t buf[16];

    if ((flash == MR_NULL) || (mr_driver_setup(flash) != 0)) {
        return -MR_ENODEV;
    }
    mr_flash_info(flash, &info);
    mr_flash_read(flash, 0ULL, buf, sizeof(buf));
    return 0;
}
```

#### 运行语义与限制

- **总线与探测**：仅支持 8-bit MSB、主模式（`MR_SPI_ROLE_MASTER`）以及 `MR_SPI_MODE_0` / `MR_SPI_MODE_3` SPI 通信；`probe` 时优先解析 SFDP 表获取容量与擦除粒度，若芯片不支持 SFDP（如 ST M25P128）则回退到内置 JEDEC ID 兼容表。容量大于 16 MiB 的器件必须通过 SFDP 4BAIT 或兼容表提供显式 4-Byte 地址指令，否则返回 `-MR_ENOSYS`。
- **编程与擦除语义**：`mr_flash_program` 写入前会预检目标区间可编程位（若存在 `0 -> 1` 翻转直接返回 `-MR_EIO`），并自动按 `page_size` 边界拆分跨页写入；`mr_flash_erase` 要求 `offset` 与 `size` 按 `erase_size` 对齐（否则返回 `-MR_EINVAL`），并自动选择满足对齐的最大擦除指令。每次编程与擦除后都会等待状态寄存器就绪，超时按 `program-timeout-ms` / `erase-timeout-ms` 判定。
- **并发与上下文**：`read` / `program` / `erase` 使用非阻塞自旋锁（`mr_spinlock_try_lock`）保护实例状态，并发访问立即返回 `-MR_EBUSY`；总线传输为同步阻塞操作，不可在中断上下文中调用。
