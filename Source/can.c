/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:01
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-08 14:34:19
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
#include "stdint.h"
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

charger_status_t g_charger_status = {0};
charger_mode_t g_charger_mode = CHARGER_FORBIDON;

void CAN_set_node_id(uint8_t nodeID) { mNodeID = nodeID; }

// IQ10定点数转float
float iq10_to_float(uint8_t *data) {
  uint32_t iq10_num;
  iq10_num = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
  // 定点数 = 整数表示 × 2^(-10)
  return (float)iq10_num / 1024.0f;
}

// float转IQ10定点数
uint32_t float_to_iq10(float float_num) {
  // 四舍五入处理，提高转换精度
  return (uint32_t)(float_num * 1024.0f);
}

void CAN_receive_callback(CanFrame *frame) {
  if ((frame->data[0] >> 4) != 0) {
    print_info("CAN RX ERR: 0x%X \n", frame->data[0] >> 4);
    return;
  }
  uint16_t addr = ((frame->data[0] << 8) | frame->data[1]) & 0xfff;
  print_info("CAN RX ID: 0x%X, 0x%x \n", frame->fields.cmd_id, addr);
  if (frame->fields.cmd_id == 0x40) {

    print_info(" 0x%x, 0x%x, 0x%x, 0x%x, 0x%x ,0x%x\n", frame->data[2],
               frame->data[3], frame->data[4], frame->data[5], frame->data[6],
               frame->data[7]);
    switch (addr) {
    case ADDR_RUN_TIME:
      g_charger_status.run_time = (frame->data[6] << 8) | frame->data[7];
      break;
    case ADDR_INPUT_POWER:
      g_charger_status.input_power = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_INPUT_FREQUENCY:
      g_charger_status.input_frequency = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_INPUT_CURRENT:
      g_charger_status.input_current = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_OUTPUT_POWER:
      g_charger_status.output_power = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_EFFICTIVE:
      g_charger_status.effictive = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_OUTPUT_VOLTAGE:
      g_charger_status.output_voltage = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_OUTPUT_CURRENT_LIMIT:
      g_charger_status.output_current_limit = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_SINGLE_INPUT_VOLTAGE:
      g_charger_status.single_input_voltage =
          (frame->data[6] << 8) | frame->data[7];
      break;
    case ADDR_VOLTAGE_A:
      g_charger_status.voltage_a = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_VOLTAGE_B:
      g_charger_status.voltage_b = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_VOLTAGE_C:
      g_charger_status.voltage_c = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_TEMPERATURE:
      g_charger_status.temperature = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_OUTPUT_CURRENT:
      g_charger_status.output_current = iq10_to_float(&frame->data[4]);
      break;
    case ADDR_WARRING:
      g_charger_status.warring[0] = frame->data[2];
      g_charger_status.warring[1] = frame->data[3];
      g_charger_status.warring[2] = frame->data[4];
      g_charger_status.warring[3] = frame->data[5];
      g_charger_status.warring[4] = frame->data[6];
      g_charger_status.warring[5] = frame->data[7];
      break;
    default:
      break;
    }
  }
}

void CAN_reset_rx_timeout(void) { mRxTick = SystickCount; }

void CAN_reset_tx_timeout(void) { mTxTick = SystickCount; }
/**
 * @brief Send CAN command with specified DLC
 * @param command_code: Two bytes command code
 * @param parameters: Two bytes parameters
 * @param dlc: Data length code (2 for read commands, 4 for set commands)
 * @return SUCCESS or FAILED
 */
int can_send(CanFrame *frame) {
  can_trasnmit_message_struct tx_message = {0};

  // Configure message
  tx_message.tx_efid = frame->id;
  tx_message.tx_ff = CAN_FF_EXTENDED;
  tx_message.tx_ft = CAN_FT_DATA;
  tx_message.tx_dlen = 8;
  tx_message.fd_flag = CAN_FDF_CLASSIC;

  memcpy(tx_message.tx_data, frame->data, 8);

  // Transmit message
  uint8_t mailbox = can_message_transmit(CAN0, &tx_message);

  if (mailbox == CAN_NOMAILBOX) {
    printf("Command 0x%04X failed: No mailbox available\r\n", mailbox);
    return ERROR;
  }
  return SUCCESS;
}
void can_process_task(void *pvParameters) {
  CanFrame rx_msg;                                      // 接收消息缓冲区
  CanFrame tx_msg;                                      // 发送消息缓冲区
  const TickType_t xShortBlockTime = pdMS_TO_TICKS(10); // 短阻塞时间

  while (1) {
    if (xQueueReceive(g_queue_handles[QUEUE_TYPE_CAN_TX], &tx_msg, 0) ==
        pdPASS) {
      if (can_send(&tx_msg) != SUCCESS) {
        // xQueueSendToFront(g_queue_handles[QUEUE_TYPE_CAN_TX], &tx_msg, 0);
      }
    }

    if (xQueueReceive(g_queue_handles[QUEUE_TYPE_CAN_RX], &rx_msg,
                      xShortBlockTime) == pdPASS) {
      CAN_receive_callback(&rx_msg);
    }
  }
}

/**
 * @brief  发送CAN帧到发送队列
 * @param  frame: 需要发送的CAN帧指针
 * @param  timeout: 队列阻塞超时时间（单位：tick）
 * @retval true 发送成功，false 发送失败
 */
bool can_send_frame(const CanFrame *frame, TickType_t timeout) {
  if (g_queue_handles[QUEUE_TYPE_CAN_TX] == NULL || frame == NULL) {
    return false;
  }
  // 将CAN帧发送到CAN发送队列
  if (xQueueSend(g_queue_handles[QUEUE_TYPE_CAN_TX], frame, timeout) ==
      pdPASS) {
    return true;
  } else {
    // 可选：记录发送失败
    // print_info("CAN send queue full\n");
    return false;
  }
}

void send_to_charger(uint8_t cmd_id, uint16_t addr, const uint8_t *data) {
  CanFrame frame = {0};

  // 直接设置位域字段
  // frame.fields.proto_type = proto_type & 0x3F; // 确保不超过6位
  // frame.fields.node_addr = node_addr & 0x7F;   // 确保不超过7位
  // frame.fields.cmd_id = cmd_id & 0xFF;         // 确保不超过8位
  // frame.fields.ms = ms & 0x1;                  // 确保不超过1位
  // frame.fields.reserved = reserved & 0x3F;     // 确保不超过6位
  // frame.fields.cnt = cnt & 0x1;                // 确保不超过1位

  frame.fields.proto_type = 0x21 & 0x3F; //
  frame.fields.node_addr = 0x01 & 0x7F;  // 确保不超过7位
  frame.fields.cmd_id = cmd_id & 0xFF;   // 确保不超过8位
  frame.fields.ms = 0x1 & 0x1;           // 确保不超过1位
  frame.fields.reserved = 0xff & 0x3F;   // 确保不超过6位
  frame.fields.cnt = 0x0 & 0x1;          // 确保不超过1位
  // 复制数据
  if (data) {
    frame.data[0] = (addr >> 8) & 0xFF;
    frame.data[1] = addr & 0xFF;
    frame.data[2] = data[0];
    frame.data[3] = data[1];

    frame.data[4] = data[5];
    frame.data[5] = data[4];
    frame.data[6] = data[3];
    frame.data[7] = data[2];
  }
  can_send_frame(&frame, pdMS_TO_TICKS(5));
}

// ...existing code...
void charger_init(void) {
  uint8_t data[6] = {0};
  uint8_t cmd_id = 0x0; // 初始化命令ID
  uint16_t addr = 0x00; // 初始化地址
  uint32_t value = 0;   // 初始化值

  // 配置电压缺省值
  cmd_id = 0x81;
  addr = 0x101;
  value = float_to_iq10(CHARGER_VOLTAGE_LIMIT);
  memcpy(&data[2], &value, 4);
  send_to_charger(cmd_id, addr, data);
  vTaskDelay(pdMS_TO_TICKS(200));

  // 配置电流缺省值
  cmd_id = 0x81;
  addr = 0x104;
  value = float_to_iq10(CHARGER_CURRENT_LIMIT);
  memcpy(&data[2], &value, 4);
  send_to_charger(cmd_id, addr, data);
  vTaskDelay(pdMS_TO_TICKS(200));

  // 配置过压保护值
  cmd_id = 0x81;
  addr = 0x102;
  value = float_to_iq10(CHARGER_PROTECT_voltage);
  memcpy(&data[2], &value, 4);
  send_to_charger(cmd_id, addr, data);
  vTaskDelay(pdMS_TO_TICKS(200));

  // 配置输出电压值
  cmd_id = 0x80;
  addr = 0x100;
  value = float_to_iq10(CHARGER_VOLTAGE_54);
  memcpy(&data[2], &value, 4);
  send_to_charger(cmd_id, addr, data);
  vTaskDelay(pdMS_TO_TICKS(200));

  // 配置电流输出值
  cmd_id = 0x80;
  addr = 0x103;
  value = float_to_iq10(CHARGER_CURRENT_10A);
  memcpy(&data[2], &value, 4);
  send_to_charger(cmd_id, addr, data);
  vTaskDelay(pdMS_TO_TICKS(200));
}

void charger_process_task(void *pvParameters) {

  charger_init();

  uint8_t data[6] = {0};
  uint8_t cmd_id = 0x0; // 初始化命令ID
  uint16_t addr = 0x00; // 初始化地址
  uint32_t value = 0;   // 初始化值

  while (1) {
    switch (g_charger_mode) {
      break;
    case CHARGER_FORBIDON:
      cmd_id = 0x80;
      addr = 0x100;
      value = float_to_iq10(0.0f);
      memcpy(&data[2], &value, 4);
      send_to_charger(cmd_id, addr, data);
      vTaskDelay(pdMS_TO_TICKS(1000));
      break;
    case CHARGER_LOW:
      cmd_id = 0x80;
      addr = 0x103;
      value = float_to_iq10(CHARGER_CURRENT_10A);
      memcpy(&data[2], &value, 4);
      send_to_charger(cmd_id, addr, data);
      break;
    case CHARGER_FAST:
      cmd_id = 0x80;
      addr = 0x103;
      value = float_to_iq10(CHARGER_VOLTAGE_57);
      memcpy(&data[2], &value, 4);
      send_to_charger(cmd_id, addr, data);
      break;
    case CHARGER_FAST_MORE:
      cmd_id = 0x80;
      addr = 0x100;
      value = float_to_iq10(CHARGER_VOLTAGE_57);
      memcpy(&data[2], &value, 4);
      send_to_charger(cmd_id, addr, data);
      break;
    case CHARGER_FULL:
      cmd_id = 0x80;
      addr = 0x100;
      value = float_to_iq10(0.0f);
      memcpy(&data[2], &value, 4);
      send_to_charger(cmd_id, addr, data);
      break;
      // 配置电压缺省值
    }
    cmd_id = 0x40;
    send_to_charger(cmd_id, addr, data);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}