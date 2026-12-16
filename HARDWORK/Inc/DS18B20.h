#ifndef __DS18B20_H
#define __DS18B20_H
#include "stm32h7xx_hal.h"



#define DS18B20_PORT        GPIOB
#define DS18B20_PIN         GPIO_PIN_2


// ��ʼ��GPIO PB2 ����DS18B20
void DS18B20_Init(void);

// DS18B20��λʱ��(��ʼ��)
uint8_t DS18B20_Reset(void) ;
extern int16_t raw_temp;
// DS18B20д��һλ 0/1
void DS18B20_WriteBit(uint8_t bit);
// DS18B20��ȡһλ 0/1
uint8_t DS18B20_ReadBit(void) ;

// DS18B20д��һ���ֽ�
void DS18B20_WriteByte(uint8_t byte);
// DS18B20��ȡһ���ֽ�
uint8_t DS18B20_ReadByte(void);

// DS18B20��ȡ�¶�
float DS18B20_ReadTemperature(void);

#endif
