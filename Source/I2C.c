
/*
参考链接：https://blog.csdn.net/sinat_41752325/article/details/127710996
参考链接：https://blog.csdn.net/m0_46333812/article/details/139074894
*/

#include "i2c.h"
#include "util.h"
#include "usr_config.h"

#include "i2c.h"

uint8_t tactile_sensor[9];

// 延时10us
void Delay10us(void)
{
    volatile uint16_t i = 100;
	
    while (i-- > 0) { __NOP(); }
}
//SDA 引脚
static void SDA(uint8_t BitValue)//根据BitValue，设置SDA引脚的电平
{
	if(BitValue) { GPIO_BOP(GPIOB) = (uint32_t) GPIO_PIN_5;}
	else  { GPIO_BC(GPIOB) = (uint32_t) GPIO_PIN_5; }										
	Delay10us();//延时10us，防止时序频率超过要求
}
//SCL 引脚
static void SCL(uint8_t BitValue)//根据BitValue，设置SCL引脚的电平
{
	if(BitValue) { GPIO_BOP(GPIOB) = (uint32_t) GPIO_PIN_6;}
	else  { GPIO_BC(GPIOB) = (uint32_t) GPIO_PIN_6; }										
	Delay10us();//延时10us，防止时序频率超过要求
}
//SDA 读取
static uint8_t R_SDA(void)
{
	uint8_t BitValue;
	BitValue = gpio_input_bit_get(GPIOB, GPIO_PIN_5);	//读取SDA电平
	Delay10us();												//延时10us，防止时序频率超过要求
	return BitValue;									  //返回SDA电平
}

// 模拟起始信号
void I2CStart()
{
	// SCL=H,SCL=H->L,delay4.7us
	SDA(1);
	SCL(1);	
	SDA(0);
	SCL(0);	
}

// 模拟终止信号
void I2CStop()
{
	// SCL=H,SCL=L->H,delay4.7us
	SDA(0);
	SCL(1);	
	SDA(1);
}

// 模拟发送数据
unsigned char I2CWriteByte(unsigned char dat)
{
	uint8_t  i=0;
	for(i=0;i<8;i++)
	{
		SDA(dat&(0x80>>i));
		SCL(1);	
		SCL(0);			
	}
	
	SDA(1);  // 释放时钟线和数据线
	SCL(1);	
	
	while(R_SDA())   // 应答信号SDA=0 ，非应答SDA=1
	{	
		 i++;
		 if(i>10)  // 非应答超过200次，至少200us
		 {
			SCL(0);	
			return 0;   // 表示发送信号失败
		 }
	}
	SCL(0);	
	return 1;	
}

// 模拟接收数据
unsigned char I2CReadByte()
{
	unsigned char i=0,dat;
	SDA(1);   // SDA=1拉高使其处于空闲状态
	for(i=0;i<8;i++)
	{
	SCL(1);
	if(R_SDA() == 1){dat |= (0x80 >> i);}			
	SCL(0);
	}
	return dat;
}

void  I2CRead(void)
{
	unsigned char dat=0;
 
	I2CStart();//起始信号
	I2CWriteByte(0x01);	//器件地址
	tactile_sensor[0] = I2CReadByte();	//读取数据
	I2CStop();	//停止信号
}
