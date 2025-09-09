/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:01
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-05 15:58:09
 * Copyright (C) 2024-2050 Corenetic Technology Inc All rights reserved.
 */
/*
�ο����ӣ�https://blog.csdn.net/Xhw3f586/article/details/132295552
*/

#ifndef WS2812_LED_H
#define WS2812_LED_H

#include "main.h"

#define WS2812_NUM 17U

extern uint16_t ws2812_rgb_buf[WS2812_NUM + 40][24];

void set_ws2812_breathing(uint8_t index);
void set_ws2812_running_water(uint8_t red, uint8_t green, uint8_t blue);
void set_ws2812_single_color(uint8_t index, uint8_t red, uint8_t green,
                             uint8_t blue);
void set_ws2812_color(uint8_t red, uint8_t green, uint8_t blue);

void ws2812_dma_irq_handle(void);

#define RED_LED set_ws2812_color(0, 255, 255)
#define GREEN_LED set_ws2812_color(255, 0, 255)
#define BLUE_LED set_ws2812_color(255, 255, 0)
#define YELLOW_LED set_ws2812_color(0, 0, 255)
#define OFF_LED set_ws2812_color(255, 255, 255)

void led_process_task(void *pvParameters);
#endif
