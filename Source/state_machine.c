
#include "state_machine.h"
#include "FreeRTOS.h"
#include "can.h"
#include "gd32c10x_can.h"
#include "log.h"
#include "task.h"
#include "ws2812_led.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define OPTICAL_SWITCH_IO_PORT GPIOC
#define OPTICAL_SWITCH_1 GPIO_PIN_9
#define OPTICAL_SWITCH_4 GPIO_PIN_6
#define HALL_SWITCH_IO_PORT GPIOA
#define HALL_SWITCH_1 GPIO_PIN_4
#define HALL_SWITCH_4 GPIO_PIN_5
#define CAN_ID_EXTENDED 0x000C0103
#define CAN_ID CAN_ID_EXTENDED
#define SUCCESS 0
#define FAILED 1

ChargingState currentState = IDLE;
FlagStatus can0_receive_flag;
can_receive_message_struct g_receive_message;

extern uint8_t power_comm_flag;
extern int start_charging_flag;

int batteryPercentage() { return (int)battery_percentage; }

int batteryTemperature() { return (int)battery_temperature; }

int batteryVoltage() { return (int)battery_voltage; }

int batteryCurrent() { return (int)battery_current; }

bool isHallSwitchActivated() {
  // 检查霍尔开关
  if (((gpio_input_bit_get(HALL_SWITCH_IO_PORT, HALL_SWITCH_1) == 0) ||
       (gpio_input_bit_get(HALL_SWITCH_IO_PORT, HALL_SWITCH_4)) == 0)) {
    return true;
  } else {
    return false;
  }
}

bool isOpticalSwitchActivated() {
  // 检查光电开关
  if ((gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_1) &
       gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_4)) == 1) {
    return true;
  } else {
    return false;
  }
}

void controlRelay(bool activate) {
  if (activate) {
    gpio_bit_set(GPIOB, GPIO_PIN_14);
    gpio_bit_set(GPIOB, GPIO_PIN_15); // 激活继电器 open pb14 and pb15
  } else {
    gpio_bit_reset(GPIOB, GPIO_PIN_14);
    gpio_bit_reset(GPIOB, GPIO_PIN_15); // 关闭继电器 close pb14 and pb15
  }
}

uint16_t readCurrent(void) {
  return (uint16_t)(g_charger_status.output_current * 10);
}

uint16_t readTemperature(void) {
  return (uint16_t)g_charger_status.temperature;
}

void controlFans(bool activate) {
  if (activate) {
    gpio_bit_set(GPIOB, GPIO_PIN_12);
    gpio_bit_set(GPIOB, GPIO_PIN_13); // 激活继电器 open pb14 and pb15
  } else {
    gpio_bit_reset(GPIOB, GPIO_PIN_12);
    gpio_bit_reset(GPIOB, GPIO_PIN_13); // 关闭继电器 close pb14 and pb15
  }
}

void startCharging() { g_charger_mode = CHARGER_LOW; }

void fullCharging() { g_charger_mode = CHARGER_FULL; }

void stopCharging() {
  printf("switch disconnected, stop charging...\r\n");
  // 停止继电器
  controlRelay(0);
  controlFans(0);
  g_charger_mode = CHARGER_FORBIDON;
}

void pre_charging_handler(void) {
  // 启动继电器
  controlRelay(1);
  controlFans(1);
  g_charger_mode = CHARGER_LOW;
}

// 任务：管理状态机
void roboot_touch_check(void) {
  static uint8_t count = 0;
  if ((isHallSwitchActivated() && isOpticalSwitchActivated())) {
    pre_charging_handler();
    count = 0;
  } else {
    if (count++ > 5) {
      stopCharging();
      count = 0;
    }
    print_info("switch not activated, wait...\r\n");
  }
}
