#include "ws2812_led.h"
#include "FreeRTOS.h"
#include "can.h"
#include "log.h"
#include "main.h"
#include "stdint.h"
#include "task.h"
#include <string.h>

#define BIT_1 114
#define BIT_0 42

uint16_t ws2812_rgb_buf[WS2812_NUM + 40][24] = {0};

void ws2812_enable(void) {
  dma_channel_disable(DMA0, DMA_CH5);
  dma_transfer_number_config(DMA0, DMA_CH5, (WS2812_NUM + 40) * 24);
  dma_channel_enable(DMA0, DMA_CH5);
}

void set_ws2812_color(uint8_t red, uint8_t green, uint8_t blue) {
  int i = 0, j = 0;

  memset(ws2812_rgb_buf, 0, sizeof(ws2812_rgb_buf));
  //		rt_sem_take(&ws2812_sync_sem, RT_WAITING_FOREVER);

  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 20][j] = (green & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }
  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 20][j + 8] = (red & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }
  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 20][j + 16] =
          (blue & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }

  ws2812_enable();
}

void set_ws2812_single_color(uint8_t index, uint8_t red, uint8_t green,
                             uint8_t blue) {
  int i = 0, j = 0;

  memset(ws2812_rgb_buf, 0, sizeof(ws2812_rgb_buf));
  //		rt_sem_take(&ws2812_sync_sem, RT_WAITING_FOREVER);

  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 10][j] = (0x00 & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }
  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 10][j + 8] =
          (0x00 & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }
  for (i = 0; i < WS2812_NUM; i++) {
    for (j = 0; j < 8; j++)
      ws2812_rgb_buf[i + 10][j + 16] =
          (0x00 & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  }

  for (j = 0; j < 8; j++)
    ws2812_rgb_buf[index + 10][j] = (green & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  for (j = 0; j < 8; j++)
    ws2812_rgb_buf[index + 10][j + 8] =
        (red & (0x01 << (7 - j))) ? BIT_1 : BIT_0;
  for (j = 0; j < 8; j++)
    ws2812_rgb_buf[index + 10][j + 16] =
        (blue & (0x01 << (7 - j))) ? BIT_1 : BIT_0;

  ws2812_enable();
}

void set_ws2812_breathing(uint8_t index) {
  int i = 0;
  switch (index) {
  case 0: /* red */
    for (i = 0; i < 254; i += 2) {
      set_ws2812_color(i, 0, 0);
      delay_ms(30);
    }
    for (i = 254; i > 0; i -= 2) {
      set_ws2812_color(i, 0, 0);
      delay_ms(30);
    }
    break;
  case 1: /* green */
    for (i = 0; i < 254; i += 2) {
      set_ws2812_color(0, i, 0);
      delay_ms(30);
    }
    for (i = 254; i > 0; i -= 2) {
      set_ws2812_color(0, i, 0);
      delay_ms(30);
    }
    break;
  case 2: /* blue */
    for (i = 0; i < 254; i += 2) {
      set_ws2812_color(0, 0, i);
      delay_ms(30);
    }
    for (i = 254; i > 0; i -= 2) {
      set_ws2812_color(0, 0, i);
      delay_ms(30);
    }
    break;
  }
}

void set_ws2812_running_water(uint8_t red, uint8_t green, uint8_t blue) {
  int i = 0;
  for (i = 0; i < WS2812_NUM; i++) {
    set_ws2812_single_color(i, red, green, blue);
    delay_ms(100);
  }
  for (i = WS2812_NUM; i >= 0; i--) {
    set_ws2812_single_color(i, red, green, blue);
    delay_ms(100);
  }
}

void led_process_task(void *pvParameters) {
  while (1) {
    switch (g_charger_mode) {
    case CHARGER_FORBIDON:
      RED_LED;
      break;
    case CHARGER_FAST:
      GREEN_LED;
      break;
    case CHARGER_LOW:
      YELLOW_LED;
      break;
    case CHARGER_FULL:
      set_ws2812_color(0, 0, 0);
      break;
    default:
      OFF_LED;
      break;
    }
    roboot_touch_check();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}