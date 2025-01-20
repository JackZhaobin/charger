#ifndef __FEETECH_SERVO_H__
#define __FEETECH_SERVO_H__

#include<stdint.h>
#include "main.h"

typedef struct 
{
	  int16_t input_pos;
	  int16_t input_vel;
	  int16_t input_torque;
	
	  uint16_t pos;
		uint16_t vel;
		uint16_t load;
		uint8_t  vol;
	  uint8_t temp;
		uint8_t synsflag;
		uint8_t status;
		uint8_t runflag;
		int16_t i;	
} tfts;

extern tfts	feetechs[3];

void read_fts_pos(uint8_t id);//读取当前位置
void usart2_Send_Data(uint8_t *buf,uint8_t len);
void send_fts_pos(
	uint8_t id0,int16_t pos0,int16_t vel0,int16_t torque0,
	uint8_t id1,int16_t pos1,int16_t vel1,int16_t torque1,
	uint8_t id2,int16_t pos2,int16_t vel2,int16_t torque2
	);//设定位置
void read_fts_data(uint8_t id0,uint8_t id1,uint8_t id2);//读取所有舵机参数
	
#endif
