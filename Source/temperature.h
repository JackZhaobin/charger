
#ifndef __TEMPERATURE_H__
#define __TEMPERATURE_H__

#include<stdint.h>

extern uint16_t adc_vbus[10];

uint8_t Temperature_lookupTable(uint16_t adc_val);
uint8_t GetTemperature(void);

#endif
