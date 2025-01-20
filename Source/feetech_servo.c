
#include "feetech_servo.h"
#include "util.h"
#include "mc_task.h"
#include "encoder.h"
#include "foc.h"
#include "usr_config.h"
#include "controller.h"

tfts	fts[3];

uint8_t U2_Rx_Buf[30] = {0x00};  	
uint8_t U2_Tx_Buf[30] = {0x00}; 
uint8_t U2_Rx_Len=0;

static uint8_t check_sum(uint8_t *data,uint8_t size)
{
    uint8_t check_sum = 0;
	
    for (uint8_t i = 0; i < size; i++) 
			{
       check_sum += data[i+2];
      }		
    return ~check_sum;
}

//read servo current pos
void read_fts_pos(uint8_t id)//读取当前位置
{
	uint8_t buf[10];
	uint8_t sum;
	
	buf[0]=0xFF;
	buf[1]=0xFF;	
	buf[2]=id;//id	
	buf[3]=0x04;//length	
	buf[4]=0x01;//cmd	
	buf[5]=0x38;//addr
	buf[6]=0x02;//byte num	
	buf[7]=check_sum(buf,5);	
	
	//send data
	usart2_Send_Data(buf,8);
}

//send servo  pos
void read_fts_data(uint8_t id0,uint8_t id1,uint8_t id2)//读取所有舵机参数
{
	uint8_t buf[35];
	uint8_t sum;
	
	buf[0]=0xFF;
	buf[1]=0xFF;	
	buf[2]=0xFE;//id	
	buf[3]=7;//length	
	buf[4]=0x82;//cmd	
	buf[5]=0x38;//addr
	buf[6]=0x10;//byte num	
	
	buf[7]=id0;//id	
	buf[8]=id1;//id	
	buf[9]=id2;//id	
	
	buf[10]=check_sum(buf,8);	
	
	//send data
	usart2_Send_Data(buf,11);
}

//send servo  pos
void send_fts_pos(
	uint8_t id0,int16_t pos0,int16_t vel0,int16_t torque0,
	uint8_t id1,int16_t pos1,int16_t vel1,int16_t torque1,
	uint8_t id2,int16_t pos2,int16_t vel2,int16_t torque2)//设定位置
{
	uint8_t buf[35];
	uint8_t sum;
	
	buf[0]=0xFF;
	buf[1]=0xFF;	
	buf[2]=254;//id	
	buf[3]=31;//length	
	buf[4]=0x83;//cmd	
	buf[5]=0x2A;//addr
	buf[6]=0x08;//byte num	
	
	buf[7]=id0;//id	
	buf[8]=(uint8_t)(pos0&0xFF);//位置低8位
	buf[9]=(uint8_t)(pos0>>8);//位置高8位	
	buf[10]=0x00;//时间低8位
	buf[11]=0x00;//时间高8位		
	buf[12]=(uint8_t)(vel0&0xFF);//速度低8位
	buf[13]=(uint8_t)(vel0>>8);//速度高8位		
	buf[14]=(uint8_t)(torque0&0xFF);//力矩低8位
	buf[15]=(uint8_t)(torque0>>8);//速度高8位	
	
	buf[16]=id1 ;//id	
	buf[17]=(uint8_t)(pos1&0xFF);//位置低8位
	buf[18]=(uint8_t)(pos1>>8);//位置高8位	
	buf[19]=0x00;//时间速度低8位
	buf[20]=0x00;//时间速度高8位		
	buf[21]=(uint8_t)(vel1&0xFF);//速度低8位
	buf[22]=(uint8_t)(vel1>>8);//速度高8位	
	buf[23]=(uint8_t)(torque1&0xFF);//速度低8位
	buf[24]=(uint8_t)(torque1>>8);//速度高8位	
	
	buf[25]=id2 ;//id	
	buf[26]=(uint8_t)(pos2&0xFF);//位置低8位
	buf[27]=(uint8_t)(pos2>>8);//位置高8位	
	buf[28]=0x00;//时间速度低8位
	buf[29]=0x00;//时间速度高8位		
	buf[30]=(uint8_t)(vel2&0xFF);//速度低8位
	buf[31]=(uint8_t)(vel2>>8);//速度高8位	
	buf[32]=(uint8_t)(torque2&0xFF);//速度低8位
	buf[33]=(uint8_t)(torque2>>8);//速度高8位	
	
	buf[34]=check_sum(buf,32);	
	
	//send data
	usart2_Send_Data(buf,35);
}

void usart2_parse_frame(void)//解析帧
{
	uint8_t id=	U2_Rx_Buf[2];
	switch(id)
		{
			case 1: 
					{ 
					fts[0].pos=	      U2_Rx_Buf[5]+(U2_Rx_Buf[6]<<8);
					fts[0].input_vel=	U2_Rx_Buf[7]+(U2_Rx_Buf[8]<<8);
					fts[0].load=	    U2_Rx_Buf[9]+(U2_Rx_Buf[10]<<8);
					fts[0].vol=	      U2_Rx_Buf[11];
					fts[0].temp=	    U2_Rx_Buf[12];
					fts[0].synsflag=  U2_Rx_Buf[13];
					fts[0].status=	  U2_Rx_Buf[14];
					fts[0].runflag= 	U2_Rx_Buf[15];
					fts[0].i=	        U2_Rx_Buf[18]+(U2_Rx_Buf[19]<<8);				
					}
			break;
			case 2: 
					{ 
					fts[1].pos=	      U2_Rx_Buf[5]+(U2_Rx_Buf[6]<<8);
					fts[1].input_vel=	U2_Rx_Buf[7]+(U2_Rx_Buf[8]<<8);
					fts[1].load=	    U2_Rx_Buf[9]+(U2_Rx_Buf[10]<<8);
					fts[1].vol=	      U2_Rx_Buf[11];
					fts[1].temp=	    U2_Rx_Buf[12];
					fts[1].synsflag=  U2_Rx_Buf[13];
					fts[1].status=	  U2_Rx_Buf[14];
					fts[1].runflag= 	U2_Rx_Buf[15];
					fts[1].i=	        U2_Rx_Buf[18]+(U2_Rx_Buf[19]<<8);				
					}
			break;
			case 3: 
					{ 
					fts[2].pos=	      U2_Rx_Buf[5]+(U2_Rx_Buf[6]<<8);
					fts[2].input_vel=	U2_Rx_Buf[7]+(U2_Rx_Buf[8]<<8);
					fts[2].load=	    U2_Rx_Buf[9]+(U2_Rx_Buf[10]<<8);
					fts[2].vol=	      U2_Rx_Buf[11];
					fts[2].temp=	    U2_Rx_Buf[12];
					fts[2].synsflag=  U2_Rx_Buf[13];
					fts[2].status=	  U2_Rx_Buf[14];
					fts[2].runflag= 	U2_Rx_Buf[15];
					fts[2].i=	        U2_Rx_Buf[18]+(U2_Rx_Buf[19]<<8);				
					}
			break;					
			default:break;
	}	

}
/***********************************************
函数名称：RS485_Send_Data(u8 *buf,u8 len)
函数参数：buf -发送数据的指针   len - 发送的长度
返回值  ：无
函数功能：通过485发送指定长度的字符数组 
备注    ：
***********************************************/
void usart2_Send_Data(uint8_t *buf,uint8_t len)
{
  usart_receive_config(USART2, USART_RECEIVE_DISABLE);
	while(len--)
	{
		usart_data_transmit(USART2,*buf++);
		while(RESET == usart_flag_get(USART2, USART_FLAG_TBE));
		while(RESET == usart_flag_get(USART2, USART_FLAG_TC));
	}
	usart_receive_config(USART2, USART_RECEIVE_ENABLE);
} 

//串口2中断服务程序
void USART2_IRQHandler(void)                	
{
		if(usart_interrupt_flag_get(USART2, USART_INT_FLAG_RBNE) != RESET)
	{	
		U2_Rx_Buf[U2_Rx_Len++] = usart_data_receive(USART2);
	 	usart_interrupt_flag_clear(USART2,USART_INT_FLAG_RBNE); 
	}	
	if( usart_interrupt_flag_get(USART2, USART_INT_FLAG_IDLE)!= RESET)
	{
    for(uint8_t i=0;i<U2_Rx_Len;i++)
			{
			 printf("u2%x ",U2_Rx_Buf[i]);
			}
			
		U2_Rx_Len=0;
		usart_data_receive(USART2);//再读一次清除中断标志位；
		usart2_parse_frame();		
	}
} 