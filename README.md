# My STM32 Zephyr Project

基于 Zephyr RTOS 的 STM32F103RCT6 开发板示例项目。

## 项目概述

- 自定义开发板：`brobot_board`
- 芯片：STM32F103RCT6 (256KB Flash, 48KB RAM)
- LED：PC7
- 按键：PC6
- 烧录器：ST-Link V2 (SWD)

## 功能

- LED 闪烁（5档频率可调：100ms, 250ms, 500ms, 1000ms, 2000ms）
- 按键中断切换闪烁频率
- 串口输出状态信息

## 快速开始

### 编译

```bash
source /home/james/zephyrproject/.venv/bin/activate
cd my_stm32_project
west build -b brobot_board .
```

### 烧录

```bash
west flash
```

### 查看串口输出

```bash
minicom -D /dev/ttyUSB0 -b 115200
```

## 文档

详细文档请参阅 [doc/](doc/) 目录：

- [README.md](doc/README.md) - 项目交接文档
- [board_guide.md](doc/board_guide.md) - 开发板创建指南
- [app_guide.md](doc/app_guide.md) - 应用代码指南

## 项目结构

```
my_stm32_project/
├── CMakeLists.txt
├── prj.conf
├── sample.yaml
├── .gitignore
├── README.md
├── doc/
│   ├── README.md
│   ├── board_guide.md
│   └── app_guide.md
├── src/
│   └── main.c
└── boards/arm/brobot_board/
    ├── board.yml
    ├── board.cmake
    ├── brobot_board.dts
    ├── brobot_board.yaml
    ├── brobot_board_defconfig
    ├── Kconfig.brobot_board
    └── support/
        └── openocd.cfg
```

## 许可证

Apache-2.0