/*
    Copyright 2021 codenocold codenocold@qq.com
    Address : https://github.com/codenocold/dgm
    This file is part of the dgm firmware.
    The dgm firmware is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.
    The dgm firmware is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef __MAIN_H__
#define __MAIN_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "FreeRTOS.h"
#include "gd32c10x.h"
#include "queue.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

extern volatile uint32_t SystickCount;

// LED0 ACT
#define LED0_ACT_SET() GPIO_BOP(GPIOB) = (uint32_t)GPIO_PIN_14;
#define LED0_ACT_RESET() GPIO_BC(GPIOB) = (uint32_t)GPIO_PIN_14;
#define LED0_ACT_GET() (GPIO_OCTL(GPIOB) & (GPIO_PIN_14))

static inline void LED0_ACT_TOGGLE(void) {
  if (LED0_ACT_GET()) {
    LED0_ACT_RESET();
  } else {
    LED0_ACT_SET();
  }
}
// LED1 ACT
#define LED1_ACT_SET() GPIO_BOP(GPIOB) = (uint32_t)GPIO_PIN_13;
#define LED1_ACT_RESET() GPIO_BC(GPIOB) = (uint32_t)GPIO_PIN_13;
#define LED1_ACT_GET() (GPIO_OCTL(GPIOB) & (GPIO_PIN_13))

static inline void LED1_ACT_TOGGLE(void) {
  if (LED1_ACT_GET()) {
    LED1_ACT_RESET();
  } else {
    LED1_ACT_SET();
  }
}

// SPI NCS
#define NCS_SET() GPIO_BOP(GPIOA) = (uint32_t)GPIO_PIN_15;
#define NCS_RESET() GPIO_BC(GPIOA) = (uint32_t)GPIO_PIN_15;

/* FLASH MAP ---------------------------------------------*/
#define PAGE_SIZE ((uint32_t)0x400U) // 1KB

#define APP_MAIN_ADDR ((uint32_t)(0x8000000 + 0 * PAGE_SIZE))  // Page 0
#define APP_BACK_ADDR ((uint32_t)(0x8000000 + 50 * PAGE_SIZE)) // Page 50
#define APP_MAX_SIZE ((uint32_t)(50 * PAGE_SIZE))              // 50KB

#define BOOTLOADER_ADDR ((uint32_t)(0x8000000 + 100 * PAGE_SIZE)) // Page 100
#define BOOTLOADER_MAX_SIZE ((uint32_t)(10 * PAGE_SIZE))          // 10KB

#define USR_CONFIG_ADDR ((uint32_t)(0x8000000 + 110 * PAGE_SIZE)) // Page 110
#define USR_CONFIG_MAX_SIZE ((uint32_t)(5 * PAGE_SIZE))           // 5KB

#define COGGING_MAP_ADDR ((uint32_t)(0x8000000 + 115 * PAGE_SIZE)) // Page 115
#define COGGING_MAP_MAX_SIZE ((uint32_t)(10 * PAGE_SIZE))          // 10KB

/* Exported functions prototypes ---------------------------------------------*/
static inline void watch_dog_feed(void) { FWDGT_CTL = FWDGT_KEY_RELOAD; }

static inline uint32_t get_ms_since(uint32_t tick) {
  return (uint32_t)((SystickCount - tick) / 2U);
}

void Error_Handler(void);
void delay_ms(const uint16_t ms);

extern uint8_t battery_percentage;
extern uint8_t battery_temperature;
extern uint8_t battery_voltage;
extern uint8_t battery_current;

#ifdef __cplusplus
}
#endif

// 消息队列类型枚举
typedef enum {
  QUEUE_TYPE_CAN_TX,
  QUEUE_TYPE_CAN_RX,
  QUEUE_TYPE_UART_TX,
  QUEUE_TYPE_UART_RX,
  QUEUE_TYPE_SENSOR,
  QUEUE_TYPE_MAX
} QueueType;

// 任务类型枚举
typedef enum {
  TASK_TYPE_INIT_PROCESS = 0,
  TASK_TYPE_CAN_PROCESS,
  TASK_TYPE_UART_PROCESS,
  TASK_TYPE_LED_PROCESS,
  TASK_TYPE_CHARGER_PROCESS,
  TASK_TYPE_MAX
} TaskType;
// 消息队列配置结构体
typedef struct {
  QueueType type;        // 队列类型
  QueueHandle_t handle;  // 队列句柄
  uint32_t queue_length; // 队列长度
  uint32_t item_size;    // 每个元素大小
  const char *name;      // 队列名称
} QueueConfig;

// 任务配置结构体
typedef struct {
  TaskType type;             // 任务类型
  TaskHandle_t handle;       // 任务句柄
  void (*task_func)(void *); // 任务函数
  const char *name;          // 任务名称
  uint32_t stack_depth;      // 栈深度
  UBaseType_t priority;      // 优先级
  void *parameters;          // 任务参数
} TaskConfig;
// 系统核心配置结构体
typedef struct {
  QueueConfig queues[QUEUE_TYPE_MAX]; // 所有队列配置
  TaskConfig tasks[TASK_TYPE_MAX];    // 所有任务配置
  uint8_t queue_count;                // 队列数量
  uint8_t task_count;                 // 任务数量
} SystemConfig;

#endif /* __MAIN_H */
