
#include "inspire_servo.h"
#include "util.h"
#include "mc_task.h"
#include "encoder.h"
#include "foc.h"
#include "usr_config.h"
#include "controller.h"

uint8_t U3_Rx_Buf[20] = {0x00};  	
uint8_t U3_Tx_Buf[20] = {0x00}; 
uint8_t U3_Rx_Len=0;

tinspireservo	inspireservo[6];

static uint8_t check_sum(uint8_t *data,uint8_t size)
{
    uint8_t check_sum = 0;
	
    for (uint8_t i = 0; i < size; i++) 
			{
       check_sum += data[i+2];
      }		
    return check_sum;
}

//read servo 
void read_inspireservo_status(uint8_t id0)//读取单个电缸参数
{
	uint8_t buf[10];
	uint8_t sum;
	
	buf[0]=0x55;
	buf[1]=0xAA;	
	buf[2]=0x03;//length
	buf[3]=id0;	//id	
	buf[4]=0x30;//cmd	
	buf[5]=0x00;//addrlow
	buf[6]=0x00;//addrhigh
	buf[7]=check_sum(buf,5);	
	
	//send data
	uart3_Send_Data(buf,8);
}

//set servo mode
void set_inspireservo_mode(uint8_t id0,uint8_t mode)//设置单个电缸模式
{
	uint8_t buf[10];
	uint8_t sum;
	
	buf[0]=0x55;
	buf[1]=0xAA;	
	buf[2]=0x05;//length,从CMD后开始计算
	buf[3]=id0;	//id	
	buf[4]=0x32;//cmd	
	buf[5]=0x25;//addrlow
	buf[6]=0x00;//addrhigh
	buf[7]= mode;//modelow
	buf[8]=0x00;//modehigh
	
	buf[9]=check_sum(buf,7);	
	
	//send data
	uart3_Send_Data(buf,10);
}
/*
pos范围：0~2000；
vel单位：步/s
*/
void set_inspireservo_mode_pos(uint8_t id0,int16_t pos,int16_t vel,int16_t torque_g)//速度力控模式
{
	uint8_t buf[20];
	uint8_t sum;
	
	buf[0]=0x55;
	buf[1]=0xAA;	
	buf[2]=0x0D;//length
	buf[3]=id0;	//id	
	buf[4]=0x32;//cmd	
	buf[5]=0x25;//addrlow
	buf[6]=0x00;//addrhigh
	buf[7]=0x05;//设置控制模式为速度力控模式
	buf[8]=0x00;//
	buf[9]=0x00;//
	buf[10]=0x00;//	
	//配置参数
	buf[11]=torque_g&0xFF;//
	buf[12]=(torque_g>>8)&0xFF;//		
	buf[13]=vel&0xFF;//
	buf[14]=(vel>>8)&0xFF;//			
	buf[15]=pos&0xFF;//
	buf[16]=(pos>>8)&0xFF;//		
	
	buf[17]=check_sum(buf,15); 	
	
	//send data
	uart3_Send_Data(buf,18);
}
/*
pos范围：0~2000；
vel单位：步/s
*/
void set_inspireservo_pos(uint8_t id0,int16_t pos,int16_t vel,int16_t torque_g)//速度力控模式
{
	uint8_t buf[20];
	uint8_t sum;
	
	buf[0]=0x55;
	buf[1]=0xAA;	
	buf[2]=0x09;//length
	buf[3]=id0;	//id	
	buf[4]=0x32;//cmd	
	buf[5]=0x27;//addrlow
	buf[6]=0x00;//addrhigh
	//配置参数
	buf[7]=torque_g&0xFF;//
	buf[8]=(torque_g>>8)&0xFF;//		
	buf[9]=vel&0xFF;//
	buf[10]=(vel>>8)&0xFF;//			
	buf[11]=pos&0xFF;//
	buf[12]=(pos>>8)&0xFF;//		
	
	buf[13]=check_sum(buf,11); 	
	
	//send data
	uart3_Send_Data(buf,14);
}

void uart3_parse_frame(void)//解析帧
{
	//check
	if(U3_Rx_Buf[0]!=0xaa&&U3_Rx_Buf[1]!=0x55) return ;	
//	if(U3_Rx_Buf[4]!=0x30) return ;	

	uint8_t id=	U3_Rx_Buf[3];
	
	switch(id)
		{
			case 1: 
					{ 
					inspireservo[0].current_pos=(int16_t)(U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8));
					inspireservo[0].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[0].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[0].temp=U3_Rx_Buf[17];
					inspireservo[0].error_code=	U3_Rx_Buf[18];					
					}
			break;	
			case 2: 
					{ 
					inspireservo[1].current_pos=U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8);
					inspireservo[1].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[1].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[1].temp=U3_Rx_Buf[17];
					inspireservo[1].error_code=	U3_Rx_Buf[18];					
					}
			break;	
			case 3: 
					{ 
					inspireservo[2].current_pos=U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8);
					inspireservo[2].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[2].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[2].temp=U3_Rx_Buf[17];
					inspireservo[2].error_code=	U3_Rx_Buf[18];					
					}
			break;					
			case 4: 
					{ 
					inspireservo[3].current_pos=U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8);
					inspireservo[3].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[3].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[3].temp=U3_Rx_Buf[17];
					inspireservo[3].error_code=	U3_Rx_Buf[18];					
					}
			break;	
			case 5: 
					{ 
					inspireservo[4].current_pos=U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8);
					inspireservo[4].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[4].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[4].temp=U3_Rx_Buf[17];
					inspireservo[4].error_code=	U3_Rx_Buf[18];					
					}
			break;	
			case 6: 
					{ 
					inspireservo[5].current_pos=U3_Rx_Buf[9]+(U3_Rx_Buf[10]<<8);
					inspireservo[5].current_i=U3_Rx_Buf[11]+(U3_Rx_Buf[12]<<8);
					inspireservo[5].force_sensor=U3_Rx_Buf[13]+(U3_Rx_Buf[14]<<8);
					inspireservo[5].temp=U3_Rx_Buf[17];
					inspireservo[5].error_code=	U3_Rx_Buf[18];					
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
void uart3_Send_Data(uint8_t *buf,uint8_t len)
{
	while(len--)
	{
		usart_data_transmit(UART3,*buf++);
		while(RESET == usart_flag_get(UART3, USART_FLAG_TBE));
		while(RESET == usart_flag_get(UART3, USART_FLAG_TC));
	}
} 

//串口1中断服务程序
void UART3_IRQHandler(void)                	
{
		if(usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE) != RESET)
	{	
		U3_Rx_Buf[U3_Rx_Len++] = usart_data_receive(UART3);
	 	usart_interrupt_flag_clear(UART3,USART_INT_FLAG_RBNE); 
	}	
	if( usart_interrupt_flag_get(UART3, USART_INT_FLAG_IDLE)!= RESET)
	{

    for(uint8_t i=0;i<U3_Rx_Len;i++)
			{
			 printf("%x ",U3_Rx_Buf[i]);
			}
		
		U3_Rx_Len=0;
		usart_data_receive(UART3);//再读一次清除中断标志位；
		uart3_parse_frame();		
	}
} 
	
