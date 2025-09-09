/*
 * @Description:
 * @Version: V1.0
 * @Author: zhen.zhang@corenetic.ai
 * @Date: 2025-07-01 20:42:01
 * @LastEditors: zhen.zhang@corenetic.ai
 * @LastEditTime: 2025-09-05 15:38:20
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

#ifndef __CAN_H__
#define __CAN_H__

#include "main.h"

// CAN ID 11 bit high to low
#define ID_ECHO_BIT 0x400 // 1 bit
#define ID_NODE_BIT 0x3E0 // 5 bit
#define ID_CMD_BIT 0x01F  // 5 bit

#define IS_ECHO(can_id) (can_id & ID_ECHO_BIT)
#define GET_NODE_ID(can_id) ((can_id & ID_NODE_BIT) >> 5)
#define GET_CMD(can_id) (can_id & ID_CMD_BIT)

#define CHARGER_VOLTAGE_LIMIT 56.6f
#define CHARGER_CURRENT_LIMIT (15.0f / 30.0f)
#define CHARGER_PROTECT_voltage 57.6f
#define CHARGER_CURRENT_10A (10.0f / 30.0f)
#define CHARGER_CURRENT_25A (25.0f / 30.0f)
#define CHARGER_VOLTAGE_54 54.0f
#define CHARGER_VOLTAGE_56 56.0f
#define CHARGER_VOLTAGE_57 57.0f

#define ADDR_RUN_TIME 0x10e
#define ADDR_INPUT_POWER 0x170
#define ADDR_INPUT_FREQUENCY 0x171
#define ADDR_INPUT_CURRENT 0x172
#define ADDR_OUTPUT_POWER 0x173
#define ADDR_EFFICTIVE 0x174
#define ADDR_OUTPUT_VOLTAGE 0x175
#define ADDR_OUTPUT_CURRENT_LIMIT 0x176
#define ADDR_SINGLE_INPUT_VOLTAGE 0x178
#define ADDR_VOLTAGE_A 0x179
#define ADDR_VOLTAGE_B 0x17a
#define ADDR_VOLTAGE_C 0x17b
#define ADDR_TEMPERATURE 0x180
#define ADDR_OUTPUT_CURRENT 0x182
#define ADDR_WARRING 0x183

// CAN扩展帧ID域位域结构体 - 直接使用位域定义按位分布
typedef struct {
  uint32_t cnt : 1;      // 1bit: 后续是否有后续帧（最低位，第0位）
  uint32_t reserved : 6; // 6bits: 保留位（第1-6位）
  uint32_t ms : 1;       // 1bit: 通讯帧的来源（第7位）
  uint32_t cmd_id : 8; // 8bits: 命令ID（第8-15位）0x80：控制命令 0x81：配置命令
                       // 0x82:查询命令 0x40:查询命令
  uint32_t node_addr : 7;  // 7bits: 节点地址（第16-22位）
  uint32_t proto_type : 6; // 6bits: 协议号类型（最高位，第23-28位）
  uint32_t unused : 3;     // 3bits: 未使用位（为了凑够32位）
} CanIdBitField;

// CAN扩展帧结构体
typedef struct {
  union {
    uint32_t id;          // 29位ID域（整体访问）
    CanIdBitField fields; // ID域按位域访问
  }; // 联合体用于同时支持整体和按位访问
  uint8_t data[8]; // 数据字节 (最多8个字节)
} CanFrame;
typedef enum {
  CHARGER_FORBIDON = 0,
  CHARGER_LOW,
  CHARGER_FAST,
  CHARGER_FAST_MORE,
  CHARGER_FULL
} charger_mode_t;

typedef struct charger_status {
  uint16_t run_time;             // 总运行时间,0x10e
  float input_power;             // 输入功率,0x170
  float input_frequency;         // 输入频率,0x171
  float input_current;           // 输入电流,0x172
  float output_power;            // 输出功率,0x173
  float effictive;               // 效率,0x174
  float output_voltage;          // 输出电压,0x175
  float output_current_limit;    // 输出限流,0x176
  uint16_t single_input_voltage; // 单相输入电压,0x178
  float voltage_a;               // A相电压,0x179
  float voltage_b;               // B相电压,0x17a
  float voltage_c;               // C相电压,0x17b
  float temperature;             // 温度,0x180
  float output_current;          // 输出电流,0x182
  uint8_t warring[6];            // 报警,0x183
} charger_status_t;

void CAN_set_node_id(uint8_t nodeID);
void CAN_comm_loop(void);
void CAN_reset_rx_timeout(void);
void CAN_reset_tx_timeout(void);

void CAN_receive_callback(CanFrame *frame);
extern void can_process_task(void *pvParameters);
void charger_process_task(void *pvParameters);
extern charger_mode_t g_charger_mode;
extern charger_status_t g_charger_status;
#endif /* __CAN_H__ */
