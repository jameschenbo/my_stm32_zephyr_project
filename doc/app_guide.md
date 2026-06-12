# 应用程序代码指南

本文档详细解释应用程序代码的实现原理和 Zephyr API 使用方法。

---

## 应用功能概述

本应用实现以下功能：
- LED 闪烁（默认 500ms 频率）
- 按键按下时切换闪烁频率（5档循环）
- 使用按键中断检测
- 使用原子变量实现按键消抖

---

## 代码结构分析

### 1. 头文件引用

```c
#include <zephyr/kernel.h>       // Zephyr 核心功能（工作队列、原子变量等）
#include <zephyr/device.h>       // 设备模型
#include <zephyr/drivers/gpio.h> // GPIO 驱动
#include <zephyr/sys/printk.h>   // 打印函数
```

---

### 2. 设备树节点获取

```c
/* LED is on PC7 */
#define LED_NODE DT_ALIAS(led0)

#if DT_NODE_HAS_STATUS(LED_NODE, okay)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED_NODE, gpios);
#else
#error "Unsupported board: led0 devicetree alias is not defined"
#endif
```

**说明**：
- `DT_ALIAS(led0)`：从设备树获取 `led0` 别名对应的节点
- `DT_NODE_HAS_STATUS()`：检查节点状态是否为 `okay`
- `GPIO_DT_SPEC_GET()`：获取 GPIO 规范（端口、引脚号、标志）

---

### 3. 全局变量定义

```c
/* 闪烁频率档位 (毫秒) */
static const uint32_t blink_freqs[] = {100, 250, 500, 1000, 2000};
static uint8_t freq_index = 2;  /* 默认 500ms */

static struct k_work_delayable blink_work;    // LED 闪烁工作
static struct k_work_delayable debounce_work; // 消抖工作
static atomic_t button_debouncing = ATOMIC_INIT(0);  // 消抖标志
```

**说明**：
- `k_work_delayable`：延迟工作队列结构，用于异步任务调度
- `atomic_t`：原子变量，用于多中断安全访问

---

### 4. 按键中断回调函数

```c
static void button_pressed_handler(const struct device *dev, 
                                   struct gpio_callback *cb, 
                                   uint32_t pins)
{
    /* 检查是否正在消抖 */
    if (atomic_get(&button_debouncing) == 0) {
        /* 设置消抖标志 */
        atomic_set(&button_debouncing, 1);
        
        /* 切换到下一个频率档位 */
        freq_index = (freq_index + 1) % ARRAY_SIZE(blink_freqs);
        printk("Button pressed! Blink frequency changed to %d ms\n", 
               blink_freqs[freq_index]);
        
        /* 启动消抖定时器 (200ms) */
        k_work_reschedule(&debounce_work, K_MSEC(200));
    }
}
```

**重要注意事项**：
- **中断回调中不能使用 `k_sleep()`**，会导致系统异常
- 使用原子变量确保多中断安全
- 使用延迟工作队列处理消抖

---

### 5. LED 闪烁工作函数

```c
static void blink_led(struct k_work *work)
{
    /* 切换 LED 状态 */
    gpio_pin_toggle_dt(&led);
    
    /* 重新调度下一次闪烁 */
    k_work_reschedule(&blink_work, K_MSEC(blink_freqs[freq_index]));
}
```

**说明**：
- `gpio_pin_toggle_dt()`：切换 GPIO 状态
- `k_work_reschedule()`：重新调度延迟工作

---

### 6. 消抖处理函数

```c
static void debounce_handler(struct k_work *work)
{
    /* 消抖完成，清除标志 */
    atomic_set(&button_debouncing, 0);
}
```

**说明**：200ms 后清除消抖标志，允许下一次按键触发。

---

### 7. GPIO 配置

```c
/* Configure LED */
ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);

/* Configure Button with interrupt */
ret = gpio_pin_configure_dt(&button, GPIO_INPUT | GPIO_PULL_UP);

/* 初始化按键中断 */
ret = gpio_pin_interrupt_configure_dt(&button, GPIO_INT_EDGE_TO_ACTIVE);
```

**GPIO 标志说明**：
| 标志 | 说明 |
|------|------|
| `GPIO_OUTPUT_ACTIVE` | 输出模式，初始状态为激活（高电平或低电平取决于设备树配置） |
| `GPIO_INPUT` | 输入模式 |
| `GPIO_PULL_UP` | 内部上拉电阻 |
| `GPIO_PULL_DOWN` | 内部下拉电阻 |
| `GPIO_INT_EDGE_TO_ACTIVE` | 边沿触发中断（激活状态时触发） |

---

### 8. 中断回调注册

```c
static struct gpio_callback button_cb_data;

gpio_init_callback(&button_cb_data, button_pressed_handler, BIT(button.pin));
gpio_add_callback(button.port, &button_cb_data);
```

**说明**：
- `gpio_init_callback()`：初始化回调结构
- `gpio_add_callback()`：注册回调到 GPIO 端口
- `BIT(button.pin)`：创建引脚位掩码

---

### 9. 工作队列初始化

```c
/* 初始化消抖工作 */
k_work_init_delayable(&debounce_work, debounce_handler);

/* 初始化 LED 闪烁工作 */
k_work_init_delayable(&blink_work, blink_led);

/* 启动 LED 闪烁 */
k_work_reschedule(&blink_work, K_MSEC(10));
```

**API 说明**：
| API | 说明 |
|-----|------|
| `k_work_init_delayable()` | 初始化延迟工作 |
| `k_work_reschedule()` | 调度延迟工作（可重新调度） |
| `k_work_submit()` | 提交立即执行的工作 |

---

## Zephyr 常用 API 参考

### GPIO API

```c
// 检查 GPIO 是否就绪
gpio_is_ready_dt(&spec);

// 配置 GPIO
gpio_pin_configure_dt(&spec, flags);

// 设置/清除/切换 GPIO
gpio_pin_set_dt(&spec, value);
gpio_pin_clear_dt(&spec);
gpio_pin_toggle_dt(&spec);

// 读取 GPIO 状态
gpio_pin_get_dt(&spec);

// 配置中断
gpio_pin_interrupt_configure_dt(&spec, flags);

// 回调管理
gpio_init_callback(&cb, handler, pin_mask);
gpio_add_callback(port, &cb);
gpio_remove_callback(port, &cb);
```

### 工作队列 API

```c
// 初始化
k_work_init_delayable(&work, handler);

// 调度
k_work_reschedule(&work, K_MSEC(ms));
k_work_reschedule_for_queue(&queue, &work, K_MSEC(ms));

// 取消
k_work_cancel_delayable(&work);

// 等待完成
k_work_flush_delayable(&work, &sync);
```

### 原子变量 API

```c
// 初始化
atomic_t var = ATOMIC_INIT(0);

// 读取/设置
atomic_get(&var);
atomic_set(&var, value);

// 原子操作
atomic_inc(&var);
atomic_dec(&var);
atomic_add(&var, value);
atomic_sub(&var, value);

// 位操作
atomic_test_bit(&var, bit);
atomic_set_bit(&var, bit);
atomic_clear_bit(&var, bit);
```

### 线程睡眠 API

```c
// 睡眠指定时间
k_sleep(K_MSEC(ms));
k_sleep(K_SECONDS(s));
k_sleep(K_FOREVER);  // 永久睡眠

// 精确睡眠（忙等待）
k_msleep(ms);
k_usleep(us);
```

---

## 设备树宏参考

```c
// 获取节点
DT_ALIAS(alias)          // 通过别名获取
DT_NODELABEL(label)      // 通过标签获取
DT_PATH(path)            // 通过路径获取

// 检查状态
DT_NODE_HAS_STATUS(node, status)

// 获取属性
DT_PROP(node, property)

// GPIO 相关
GPIO_DT_SPEC_GET(node, prop)     // 获取 GPIO 规范
GPIO_DT_SPEC_GET_BY_IDX(node, prop, idx)  // 获取 GPIO 规范（索引）
```

---

## 调试技巧

### 1. 使用 printk 输出调试信息

```c
printk("Debug: value = %d\n", value);
```

### 2. 使用 LOG 模块（更强大的日志系统）

```c
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(my_app, LOG_LEVEL_DBG);

LOG_DBG("Debug message");
LOG_INF("Info message");
LOG_WRN("Warning message");
LOG_ERR("Error message");
```

需要在 `prj.conf` 中启用：
```ini
CONFIG_LOG=y
```

### 3. 查看运行时状态

```bash
# 查看线程状态
west build -t ram_report
west build -t rom_report
```

---

## 常见错误及解决方案

### 1. 中断中使用 k_sleep

**错误**：在中断回调中使用 `k_sleep()` 导致系统异常。

**解决**：使用延迟工作队列代替。

### 2. 未检查设备就绪状态

**错误**：直接使用 GPIO 而未检查 `gpio_is_ready_dt()`。

**解决**：始终检查设备状态。

### 3. 设备树别名未定义

**错误**：`#error "Unsupported board: led0 devicetree alias is not defined"`

**解决**：在设备树 `.dts` 文件中添加 `aliases` 节点。