#ifndef __INSPIRE_SERVO_H__
#define __INSPIRE_SERVO_H__

#include<stdint.h>
#include "main.h"

typedef struct 
{
	  int16_t input_pos;
	  int16_t input_vel;
	  int16_t input_torque;
	
	  int16_t current_pos;//当前位置
		uint16_t current_i;//当前电流
		int16_t force_sensor;//力传感器
		int8_t  temp;//温度
	  uint8_t error_code;//错误码

} tinspireservo;

extern tinspireservo	inspireservo[6];

void uart3_Send_Data(uint8_t *buf,uint8_t len);
void read_inspireservo_status(uint8_t id0);//读取单个电缸参数

void set_inspireservo_mode_pos(uint8_t id0,int16_t pos,int16_t vel,int16_t torque_g);//速度力控模式

void set_inspireservo_pos(uint8_t id0,int16_t pos,int16_t vel,int16_t torque_g);//速度力控模式

void set_inspireservo_mode(uint8_t id0,uint8_t mode);//设置单个电缸模式,0-定位模式，1-伺服模式，2-速度模式，3-力控模式，4- 电压模式,5-速度力控模式

//void read_fts_pos(uint8_t id);//读取当前位置
//void usart3_Send_Data(uint8_t *buf,uint8_t len);
////void send_fts_pos(
////	uint8_t id0,int16_t pos0,int16_t vel0,int16_t torque0,
////	uint8_t id1,int16_t pos1,int16_t vel1,int16_t torque1,
////	uint8_t id2,int16_t pos2,int16_t vel2,int16_t torque2
////	);//设定位置
//void read_fts_data(uint8_t id0,uint8_t id1,uint8_t id2);//读取所有舵机参数

#endif
