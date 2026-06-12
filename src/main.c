/*
 * Copyright (c) 2024 BRobot
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

/* LED is on PC7 */
#define LED_NODE DT_ALIAS(led0)

#if DT_NODE_HAS_STATUS(LED_NODE, okay)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);
#else
#error "Unsupported board: led0 devicetree alias is not defined"
#endif

/* Button is on PC6 */
#define SW0_NODE DT_ALIAS(sw0)

#if DT_NODE_HAS_STATUS(SW0_NODE, okay)
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(SW0_NODE, gpios);
#else
#error "Unsupported board: sw0 devicetree alias is not defined"
#endif

/* 闪烁频率档位 (毫秒) */
static const uint32_t blink_freqs[] = {100, 250, 500, 1000, 2000};
static uint8_t freq_index = 2;  /* 默认 500ms */
static struct k_work_delayable blink_work;
static struct k_work_delayable debounce_work;
static atomic_t button_debouncing = ATOMIC_INIT(0);

/* 消抖工作函数 - 在工作队列上下文中处理按键 */
static void debounce_handler(struct k_work *work)
{
	/* 消抖完成，清除标志 */
	atomic_set(&button_debouncing, 0);
}

/* 按键中断回调函数 */
static void button_pressed_handler(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	/* 检查是否正在消抖 */
	if (atomic_get(&button_debouncing) == 0) {
		/* 设置消抖标志 */
		atomic_set(&button_debouncing, 1);
		
		/* 切换到下一个频率档位 */
		freq_index = (freq_index + 1) % ARRAY_SIZE(blink_freqs);
		printk("Button pressed! Blink frequency changed to %d ms\n", blink_freqs[freq_index]);
		
		/* 启动消抖定时器 (200ms) */
		k_work_reschedule(&debounce_work, K_MSEC(200));
	}
}

/* LED 闪烁工作函数 */
static void blink_led(struct k_work *work)
{
	/* 切换 LED 状态 */
	gpio_pin_toggle_dt(&led);
	
	/* 重新调度下一次闪烁 */
	k_work_reschedule(&blink_work, K_MSEC(blink_freqs[freq_index]));
}

int main(void)
{
	int ret;
	static struct gpio_callback button_cb_data;

	printk("BRobot STM32F103RC Board Demo\n");
	printk("LED: PC7, Button: PC6\n");
	printk("Press button to change blink frequency!\n");

	/* Configure LED */
	if (!gpio_is_ready_dt(&led)) {
		printk("LED device not ready\n");
		return 0;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		printk("Failed to configure LED\n");
		return 0;
	}

	/* Configure Button with interrupt */
	if (!gpio_is_ready_dt(&button)) {
		printk("Button device not ready\n");
		return 0;
	}

	ret = gpio_pin_configure_dt(&button, GPIO_INPUT | GPIO_PULL_UP);
	if (ret < 0) {
		printk("Failed to configure Button\n");
		return 0;
	}

	/* 初始化按键中断 */
	ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
	if (ret < 0) {
		printk("Failed to configure button interrupt\n");
		return 0;
	}

	/* 初始化按键回调 */
	gpio_init_callback(&button_cb_data, button_pressed_handler, BIT(button.pin));
	gpio_add_callback(button.port, &button_cb_data);

	/* 初始化消抖工作 */
	k_work_init_delayable(&debounce_work, debounce_handler);

	/* 初始化 LED 闪烁工作 */
	k_work_init_delayable(&blink_work, blink_led);
	
	/* 启动 LED 闪烁 */
	printk("Starting LED blink at %d ms...\n", blink_freqs[freq_index]);
	k_work_reschedule(&blink_work, K_MSEC(10));

	/* 主循环 */
	while (1) {
		k_sleep(K_FOREVER);
	}

	return 0;
}