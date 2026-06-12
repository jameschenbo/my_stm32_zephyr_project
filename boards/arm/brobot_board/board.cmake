# SPDX-License-Identifier: Apache-2.0

# ST-Link V2 SWD configuration for BRobot STM32F103RC Board
board_runner_args(openocd --cmd-pre-load "reset halt")

include(${ZEPHYR_BASE}/boards/common/openocd-stm32.board.cmake)