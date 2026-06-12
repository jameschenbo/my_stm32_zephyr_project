# Zephyr RTOS 项目交接文档

本文档为 Zephyr RTOS 项目开发的完整指南，适用于新手快速上手。

---

## 目录

1. [项目概述](#项目概述)
2. [如何创建新项目和自定义开发板](#如何创建新项目和自定义开发板)
3. [开发板文件详解](#开发板文件详解)
4. [应用程序代码解释](#应用程序代码解释)
5. [编译和烧录](#编译和烧录)
6. [常见问题](#常见问题)

---

## 项目概述

本项目是基于 Zephyr RTOS 的 STM32F103RCT6 开发板示例项目，包含：

- 自定义开发板定义 (`brobot_board`)
- LED 闪烁 + 按键频率切换示例应用
- OpenOCD 烧录配置（ST-Link V2）

### 项目结构

```
my_stm32_project/
├── CMakeLists.txt          # 项目构建配置
├── prj.conf                # 项目配置文件
├── sample.yaml             # 示例描述文件
├── .gitignore              # Git 忽略文件
├── doc/                    # 文档目录
│   ├── README.md           # 主文档
│   ├── board_guide.md      # 开发板创建指南
│   └── app_guide.md        # 应用代码指南
├── src/
│   └── main.c              # 主应用程序
└── boards/arm/brobot_board/  # 自定义开发板目录
    ├── board.yml
    ├── board.cmake
    ├── brobot_board.dts
    ├── brobot_board.yaml
    ├── brobot_board_defconfig
    ├── Kconfig.brobot_board
    └── support/
        └── openocd.cfg
```

---

## 如何创建新项目和自定义开发板

### 步骤 1：创建项目目录

```bash
# 在 Zephyr 工作目录下创建新项目
cd /home/james/zephyrproject
mkdir my_stm32_project
cd my_stm32_project

# 创建必要的子目录
mkdir -p src
mkdir -p boards/arm/<board_name>
```

### 步骤 2：创建 CMakeLists.txt

```cmake
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)

# 设置 BOARD_ROOT 以包含自定义开发板
set(BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(my_stm32_project)

target_sources(app PRIVATE src/main.c)
```

**重要说明**：`set(BOARD_ROOT ...)` 必须在 `find_package(Zephyr)` 之前，否则 Zephyr 无法找到自定义开发板。

### 步骤 3：创建 prj.conf

```ini
# SPDX-License-Identifier: Apache-2.0

# 串口和日志配置
CONFIG_SERIAL=y
CONFIG_CONSOLE=y
CONFIG_UART_CONSOLE=y
CONFIG_PRINTK=y

# GPIO 配置
CONFIG_GPIO=y

# 调试配置
CONFIG_DEBUG=y
CONFIG_LOG=y
```

### 步骤 4：创建开发板目录结构

```bash
mkdir -p boards/arm/<board_name>/support
```

---

## 开发板文件详解

详细说明请参阅 [board_guide.md](board_guide.md)。

---

## 应用程序代码解释

详细说明请参阅 [app_guide.md](app_guide.md)。

---

## 编译和烧录

### 编译项目

```bash
# 激活虚拟环境
source /home/james/zephyrproject/.venv/bin/activate

# 进入项目目录
cd /home/james/zephyrproject/my_stm32_project

# 编译项目
west build -b brobot_board .

# 清理后重新编译
west build -b brobot_board . --pristine
```

### 烧录程序

```bash
# 使用默认烧录器
west flash

# 指定烧录器
west flash --runner openocd
```

### 查看串口输出

```bash
# 使用 minicom
minicom -D /dev/ttyUSB0 -b 115200

# 或使用 screen
screen /dev/ttyUSB0 115200
```

---

## 常见问题

### 1. 找不到开发板

错误信息：
```
No board named 'brobot_board' found.
```

解决方案：确保 `CMakeLists.txt` 中设置了 `BOARD_ROOT`：
```cmake
set(BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
```

### 2. USB 权限问题

错误信息：
```
Error: libusb_open() failed with LIBUSB_ERROR_ACCESS
```

解决方案：创建 udev 规则
```bash
sudo nano /etc/udev/rules.d/99-stlink.rules
```

添加内容：
```
SUBSYSTEM=="usb", ATTR{idVendor}=="0483", ATTR{idProduct}=="3748", MODE="0666"
```

然后执行：
```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### 3. 编译警告

如果看到 Kconfig 相关警告，检查 `prj.conf` 和 `*_defconfig` 文件中的配置项是否正确。

---

## 参考资源

- [Zephyr 官方文档](https://docs.zephyrproject.org/)
- [Zephyr 开发板移植指南](https://docs.zephyrproject.org/latest/hardware/porting/index.html)
- [STM32F103 数据手册](https://www.st.com/resource/en/datasheet/stm32f103xc.pdf)