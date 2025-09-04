/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:01
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-04 18:17:37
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

#include "can.h"
#include "controller.h"
#include "dfu.h"
#include "encoder.h"
#include "foc.h"
#include "log.h"
#include "main.h"
#include "task.h"
#include "usr_config.h"
#include "util.h"
#include <string.h>

static uint8_t mNodeID;
static uint32_t mRxTick = 0;
static uint32_t mTxTick = 0;
static uint32_t mCanBusErrNew = 0;
static uint32_t mCanBusErrOld = 0;

static bool can_tx(CanFrame *tx_frame);
static bool can_rx(CanFrame *rx_frame);
extern QueueHandle_t g_queue_handles[QUEUE_TYPE_MAX];
void CAN_set_node_id(uint8_t nodeID) { mNodeID = nodeID; }

void CAN_receive_callback(CanFrame *frame) {
  print_info("CAN RX ID: 0x%X, %d %d \n", frame->fields.cmd_id, frame->data[0],
             frame->data[1]);
}

void CAN_reset_rx_timeout(void) { mRxTick = SystickCount; }

void CAN_reset_tx_timeout(void) { mTxTick = SystickCount; }

void can_process_task(void *pvParameters) {
  CanFrame msg;
  while (1) {

    if (xQueueReceive(g_queue_handles[QUEUE_TYPE_CAN], &msg, portMAX_DELAY) ==
        pdPASS) {
      CAN_receive_callback(&msg);
      // 处理CAN消息
    }
  }
}

void set_can_frame_fields(CanFrame *frame, uint8_t proto_type,
                          uint8_t node_addr, uint8_t cmd_id, uint8_t ms,
                          uint8_t reserved, uint8_t cnt, uint8_t dlc,
                          const uint8_t *data, uint8_t is_remote) {
  // 使用memset清零结构体，避免未初始化的位
  memset(frame, 0, sizeof(CanFrame));

  // 直接设置位域字段
  frame->fields.proto_type = proto_type & 0x3F; // 确保不超过6位
  frame->fields.node_addr = node_addr & 0x7F;   // 确保不超过7位
  frame->fields.cmd_id = cmd_id & 0xFF;         // 确保不超过8位
  frame->fields.ms = ms & 0x1;                  // 确保不超过1位
  frame->fields.reserved = reserved & 0x3F;     // 确保不超过6位
  frame->fields.cnt = cnt & 0x1;                // 确保不超过1位

  // 复制数据
  if (data && !is_remote) {
    for (uint8_t i = 0; i < 8; i++) {
      frame->data[i] = data[i];
    }
  }
}