# 开发板创建指南

本文档详细介绍如何创建自定义开发板，以及每个文件的作用和内容。

---

## 开发板目录结构

```
boards/arm/brobot_board/
├── board.yml              # 开发板元数据（Zephyr 4.x 新格式）
├── board.cmake            # 烧录器配置
├── brobot_board.dts       # 设备树文件
├── brobot_board.yaml      # 开发板能力定义
├── brobot_board_defconfig # 默认配置
├── Kconfig.brobot_board   # Kconfig 配置
└── support/
    └── openocd.cfg        # OpenOCD 配置文件
```

---

## 文件详解

### 1. board.yml

**作用**：定义开发板的基本信息，Zephyr 4.x 版本使用的新格式。

**文件位置**：`boards/arm/brobot_board/board.yml`

**内容示例**：
```yaml
board:
  name: brobot_board
  full_name: BRobot STM32F103RC Board
  vendor: custom
  socs:
    - name: stm32f103xe
```

**字段说明**：
| 字段 | 说明 |
|------|------|
| `name` | 开发板标识符，用于编译时指定 `-b <name>` |
| `full_name` | 开发板完整名称，用于显示 |
| `vendor` | 厂商名称，自定义开发板可使用 `custom` |
| `socs` | 开发板使用的 SoC 列表，STM32F103RC 对应 `stm32f103xe` |

---

### 2. brobot_board.yaml

**作用**：定义开发板的能力和资源信息。

**文件位置**：`boards/arm/brobot_board/brobot_board.yaml`

**内容示例**：
```yaml
identifier: brobot_board
name: BRobot STM32F103RC Board
type: mcu
arch: arm
toolchain:
  - zephyr
  - gnuarmemb
ram: 48
flash: 256
supported:
  - gpio
  - i2c
  - spi
  - pwm
  - watchdog
  - adc
  - counter
  - rtc
vendor: custom
```

**字段说明**：
| 字段 | 说明 |
|------|------|
| `identifier` | 开发板标识符（与 board.yml 中的 name 一致） |
| `type` | 设备类型，MCU 开发板使用 `mcu` |
| `arch` | CPU 架构，STM32F1 为 `arm` |
| `toolchain` | 支持的工具链 |
| `ram` | RAM 大小（KB） |
| `flash` | Flash 大小（KB） |
| `supported` | 支持的功能列表 |

---

### 3. brobot_board.dts

**作用**：设备树文件，定义硬件配置（GPIO、串口、SPI、I2C 等）。

**文件位置**：`boards/arm/brobot_board/brobot_board.dts`

**内容详解**：

```dts
/dts-v1/;
#include <st/f1/stm32f103Xc.dtsi>           // SoC 基础定义
#include <st/f1/stm32f103r(c-d-e)tx-pinctrl.dtsi>  // 引脚配置

/ {
    model = "BRobot STM32F103RC Board";
    compatible = "brobot,stm32f103rc";

    chosen {
        zephyr,console = &usart1;    // 默认串口
        zephyr,shell-uart = &usart1; // Shell 串口
        zephyr,sram = &sram0;        // RAM 区域
        zephyr,flash = &flash0;      // Flash 区域
    };

    leds {
        compatible = "gpio-leds";
        green_led: led_0 {
            gpios = <&gpioc 7 GPIO_ACTIVE_LOW>;  // LED 在 PC7
            label = "User LED";
        };
    };

    gpio_keys {
        compatible = "gpio-keys";
        user_button: button_0 {
            gpios = <&gpioc 6 GPIO_ACTIVE_LOW>;  // 按键在 PC6
            label = "User Button";
        };
    };

    aliases {
        led0 = &green_led;    // LED 别名，代码中使用 DT_ALIAS(led0)
        sw0 = &user_button;   // 按键别名，代码中使用 DT_ALIAS(sw0)
    };
};

/* 时钟配置 */
&clk_hse {
    clock-frequency = <DT_FREQ_M(8)>;  // 8MHz 外部晶振
    status = "okay";
};

&pll {
    mul = <9>;                         // PLL 倍频：8MHz * 9 = 72MHz
    clocks = <&clk_hse>;
    status = "okay";
};

/* 串口配置 */
&usart1 {
    pinctrl-0 = <&usart1_tx_pa9 &usart1_rx_pa10>;
    pinctrl-names = "default";
    current-speed = <115200>;
    status = "okay";
};
```

**重要概念**：

1. **chosen 节点**：指定 Zephyr 使用的默认设备
2. **aliases 节点**：创建设备别名，便于代码引用
3. **pinctrl**：引脚控制器配置，定义 GPIO 功能映射
4. **status**：设备状态，`"okay"` 表示启用，`"disabled"` 表示禁用

---

### 4. brobot_board_defconfig

**作用**：开发板默认 Kconfig 配置。

**文件位置**：`boards/arm/brobot_board/brobot_board_defconfig`

**内容示例**：
```ini
# SPDX-License-Identifier: Apache-2.0

CONFIG_SERIAL=y
CONFIG_CONSOLE=y
CONFIG_UART_CONSOLE=y
CONFIG_GPIO=y
```

**说明**：这些是开发板必须启用的基础配置，会在编译时自动加载。

---

### 5. Kconfig.brobot_board

**作用**：定义开发板的 Kconfig 选项，选择正确的 SoC。

**文件位置**：`boards/arm/brobot_board/Kconfig.brobot_board`

**内容示例**：
```kconfig
# Copyright (c) 2024 BRobot
# SPDX-License-Identifier: Apache-2.0

config BOARD_BROBOT_BOARD
    select SOC_STM32F103XE
```

**说明**：`select SOC_STM32F103XE` 自动选择正确的 SoC 配置。

---

### 6. board.cmake

**作用**：配置烧录器和调试器。

**文件位置**：`boards/arm/brobot_board/board.cmake`

**内容示例**：
```cmake
# SPDX-License-Identifier: Apache-2.0

board_runner_args(openocd --cmd-pre-load "reset halt")

include(${ZEPHYR_BASE}/boards/common/openocd-stm32.board.cmake)
```

**说明**：
- `board_runner_args()` 配置烧录器参数
- `include()` 引入 Zephyr 提供的烧录器配置

---

### 7. support/openocd.cfg

**作用**：OpenOCD 配置文件，定义调试器连接方式。

**文件位置**：`boards/arm/brobot_board/support/openocd.cfg`

**内容示例**：
```cfg
# SPDX-License-Identifier: Apache-2.0

source [find interface/stlink.cfg]    # ST-Link 接口
transport select hla_swd              # SWD 传输模式
adapter speed 4000                    # 4MHz 速度
source [find target/stm32f1x.cfg]     # STM32F1 目标
reset_config none                     # 复位配置
```

---

## 如何确定 SoC 名称

STM32F103 系列的 SoC 名称对应关系：

| 芯片型号 | Flash | RAM | SoC 名称 |
|----------|-------|-----|----------|
| STM32F103C8 | 64KB | 20KB | stm32f103xb |
| STM32F103CB | 128KB | 20KB | stm32f103xb |
| STM32F103RB | 128KB | 20KB | stm32f103xb |
| STM32F103RC | 256KB | 48KB | stm32f103xe |
| STM32F103RE | 512KB | 64KB | stm32f103xe |
| STM32F103VC | 256KB | 48KB | stm32f103xe |
| STM32F103VE | 512KB | 64KB | stm32f103xe |
| STM32F103ZC | 256KB | 48KB | stm32f103xe |
| STM32F103ZE | 512KB | 64KB | stm32f103xe |

---

## 设备树引用文件

创建开发板时需要引用正确的设备树文件：

```dts
#include <st/f1/stm32f103Xc.dtsi>              // SoC 定义
#include <st/f1/stm32f103r(c-d-e)tx-pinctrl.dtsi>  // 引脚配置
```

查找方式：
```bash
# 在 Zephyr 目录中查找
find /home/james/zephyrproject/zephyr -name "*.dtsi" | grep stm32f103
```

---

## 创建新开发板的步骤总结

1. 创建目录：`boards/arm/<board_name>/`
2. 创建 `board.yml` - 定义开发板基本信息
3. 创建 `<board_name>.yaml` - 定义开发板能力
4. 创建 `<board_name>.dts` - 定义硬件配置
5. 创建 `<board_name>_defconfig` - 定义默认配置
6. 创建 `Kconfig.<board_name>` - 选择正确的 SoC
7. 创建 `board.cmake` - 配置烧录器
8. 创建 `support/openocd.cfg` - OpenOCD 配置（可选）