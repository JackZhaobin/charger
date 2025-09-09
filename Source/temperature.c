
#include "temperature.h"

uint16_t adc_vbus[10];

//温度表格从0度到119度，一共120个数，单位：欧姆
const uint16_t TempTable[120]=
{
32614 ,30997 ,29469 ,28025 ,26661 ,25370 ,24150 ,22996 ,21903 ,20868 , //对应0度到9度
19888 ,18960 ,18081 ,17247 ,16456 ,15706 ,14995 ,14319 ,13678 ,13069 , //对应10度到19度
12491 ,11941 ,11418 ,10922 ,10449 ,10000 ,9572 ,9165 ,8778 ,8409 ,//对应20度到29度
8057 ,7723 ,7403 ,7099 ,6809 ,6532 ,6268 ,6016 ,5776 ,5546 ,//对应30度到39度
5327 ,5117 ,4917 ,4726 ,4543 ,4368 ,4201 ,4041 ,3888 ,3741 ,//对应40度到49度
3601 ,3467 ,3339 ,3215 ,3098 ,2985 ,2876 ,2772 ,2673 ,2577 ,//对应50度到59度
2486 ,2398 ,2313 ,2232 ,2155 ,2080 ,2008 ,1940 ,1873 ,1810 ,//对应60度到69度
1749 ,1690 ,1634 ,1579 ,1527 ,1477 ,1428 ,1382 ,1337 ,1294 ,//对应70度到79度
1252 ,1212 ,1174 ,1137 ,1101 ,1066 ,1033 ,1001 ,970 ,940 ,//对应80度到89度
912 ,884 ,857 ,831 ,806 ,782 ,759 ,737 ,715 ,694 ,//对应90度到99度
674 ,654 ,636 ,617 ,600 ,583 ,566 ,550 ,535 ,520 ,//对应100度到109度
505 ,492 ,478 ,465 ,452 ,440 ,428 ,417 ,405 ,395 //对应110度到119度
};
uint8_t Temperature_lookupTable(uint16_t adc_val)
{
	uint8_t s_idx, m_idx, e_idx;
	uint16_t m_val;

	s_idx = 0;
	e_idx = 119;
	
	if(adc_val>=TempTable[0]) return 0;
	else if (adc_val<=TempTable[119]) return 119;
    // 二分法查找
	while (s_idx + 1 < e_idx) 
		{
			m_idx = (s_idx + e_idx) >> 1;
			m_val = TempTable[m_idx];
			if (adc_val > m_val){e_idx = m_idx; }
			else if (adc_val < m_val){s_idx = m_idx;} 
			else {return m_idx;}
		}
  return s_idx ;
}

//使用电阻10K-3950
uint8_t GetTemperature(void)
{
  uint32_t ADCValue=0;
	for(uint8_t i=0;i<10;)
	{
		ADCValue+=adc_vbus[i++];
	} 
	float Voltage=(float)ADCValue*3.3f/4095.0f/10.0f;//这里10次测量取均值
	float Current=Voltage/10000.0f;	//对应匹配电阻10K；		
  uint16_t Resistance=(3.3f-Voltage)/Current;		
  if(Resistance>=TempTable[0]) return 0;
	else if (Resistance<=TempTable[119]) return 119;
	else  return Temperature_lookupTable(Resistance);
}


