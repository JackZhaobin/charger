/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:01
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-05 16:20:24
 * Copyright (C) 2024-2050 Corenetic Technology Inc All rights reserved.
 */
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

#include "gd32c10x_it.h"
#include "can.h"
#include "log.h"
#include "main.h"
#include "ws2812_led.h"

extern can_receive_message_struct g_receive_message;
extern FlagStatus can0_receive_flag;

void NMI_Handler(void) { Error_Handler(); }

void HardFault_Handler(void) { Error_Handler(); }

void MemManage_Handler(void) { Error_Handler(); }

void BusFault_Handler(void) { Error_Handler(); }

void UsageFault_Handler(void) { Error_Handler(); }

void DebugMon_Handler(void) { Error_Handler(); }

#ifndef SYS_SUPPORT_OS
void PendSV_Handler(void) { Error_Handler(); }

void SVC_Handler(void) { Error_Handler(); }
#endif

void ADC0_1_IRQHandler(void) {
  // Clear EOIC
  ADC_STAT(ADC0) &= ~((uint32_t)ADC_INT_FLAG_EOIC);

  // MCT_high_frequency_task();
}

void TIMER1_IRQHandler(void) {
  /* clear update interrupt bit */
  TIMER_INTF(TIMER1) = (~(uint32_t)TIMER_INT_FLAG_UP);

  // MCT_safety_task();

  SystickCount++;
}

uint8_t U3_Rx_Buf[20];
void UART3_IRQHandler(void) {

  static U3_Rx_Len = 0;
  if (usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE) != RESET) {
    U3_Rx_Buf[U3_Rx_Len++] = usart_data_receive(UART3);
    usart_interrupt_flag_clear(UART3, USART_INT_FLAG_RBNE);
  }

  if (usart_interrupt_flag_get(UART3, USART_INT_FLAG_IDLE) != RESET) {

    if (U3_Rx_Buf[1] == 0x01) {
    }
    if (U3_Rx_Buf[2] == 0x01) {
      battery_percentage = U3_Rx_Buf[0];
      if (battery_percentage >= 95) {
        g_charger_mode = CHARGER_FULL;
      }
    }
    if (U3_Rx_Buf[2] == 0x02) {
      battery_temperature = U3_Rx_Buf[0];
    }
    if (U3_Rx_Buf[2] == 0x03) {
      battery_voltage = U3_Rx_Buf[0];
    }
    if (U3_Rx_Buf[2] == 0x04) {
      battery_current = U3_Rx_Buf[0];
    }

    U3_Rx_Len = 0;
    usart_data_receive(UART3);
  }
}
extern QueueHandle_t g_queue_handles[QUEUE_TYPE_MAX];
void CAN0_RX0_IRQHandler(void) {
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  CanFrame frame;
  can_message_receive(CAN0, CAN_FIFO0, &g_receive_message);
  frame.id = g_receive_message.rx_efid;
  memcpy(frame.data, g_receive_message.rx_data, 8);

  if (g_queue_handles[QUEUE_TYPE_CAN_RX] != NULL &&
      frame.fields.proto_type == 0x21) {
    if (xQueueSendFromISR(g_queue_handles[QUEUE_TYPE_CAN_RX], &frame,
                          &xHigherPriorityTaskWoken) != pdPASS) {
      print_info("can queue full\n");
    }
  }
}

// void DMA0_Channel5_IRQHandler(void)
//{
//		if(dma_interrupt_flag_get(DMA0, DMA_CH5, DMA_INT_FTF))
//		{
//			dma_interrupt_flag_clear(DMA0, DMA_CH5, DMA_INT_FTF);
//			ws2812_dma_irq_handle();
//		}
// }
