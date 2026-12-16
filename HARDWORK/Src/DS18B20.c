#include "stm32h7xx_hal.h"
#include "delay.h"
#include "DS18B20.h"

#define DS18B20_GPIO_CLK_ENABLE()  __HAL_RCC_GPIOB_CLK_ENABLE()

void DS18B20_Init(void) {
    DS18B20_GPIO_CLK_ENABLE();

    GPIOB->MODER   = (GPIOB->MODER   & ~(0x03u <<  4)) | (0x01u <<  4);
    GPIOB->OTYPER |= DS18B20_PIN;
    GPIOB->PUPDR   = (GPIOB->PUPDR   & ~(0x03u <<  4)) | (0x01u <<  4);
    GPIOB->OSPEEDR = (GPIOB->OSPEEDR & ~(0x03u <<  4)) | (0x03u <<  4);

    GPIOB->BSRR = DS18B20_PIN;

    DS18B20_Reset();
    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0x4E);
    DS18B20_WriteByte(0x00);
    DS18B20_WriteByte(0x00);
    DS18B20_WriteByte(0x3F);
    DS18B20_Reset();
    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0x48);
    delay_ms(10);
}

uint8_t DS18B20_Reset(void) {
    GPIOB->BSRR = (uint32_t)DS18B20_PIN << 16;
    delay_us(750);
    GPIOB->BSRR = DS18B20_PIN;
    delay_us(70);

    if ((GPIOB->IDR & DS18B20_PIN) == 0) {
        delay_us(200);
        return 1;
    } else {
        delay_us(200);
        return 0;
    }
}

void DS18B20_WriteBit(uint8_t bit) {
    if (bit) {
        GPIOB->BSRR = (uint32_t)DS18B20_PIN << 16;
        delay_us(5);
        GPIOB->BSRR = DS18B20_PIN;
        delay_us(60);
    } else {
        GPIOB->BSRR = (uint32_t)DS18B20_PIN << 16;
        delay_us(60);
        GPIOB->BSRR = DS18B20_PIN;
        delay_us(5);
    }
}

uint8_t DS18B20_ReadBit(void) {
    uint8_t bit_value;

    GPIOB->BSRR = (uint32_t)DS18B20_PIN << 16;
    delay_us(2);
    GPIOB->BSRR = DS18B20_PIN;
    delay_us(13);

    bit_value = (GPIOB->IDR & DS18B20_PIN) ? 1 : 0;

    delay_us(50);
    return bit_value;
}

void DS18B20_WriteByte(uint8_t byte) {
    for (uint8_t i = 0; i < 8; i++) {
        DS18B20_WriteBit((byte >> i) & 0x01);
    }
}

uint8_t DS18B20_ReadByte(void) {
    uint8_t byte = 0;
    for (uint8_t i = 0; i < 8; i++) {
        byte |= (DS18B20_ReadBit() << i);
    }
    return byte;
}

int16_t raw_temp;

float DS18B20_ReadTemperature(void) {
    uint8_t low, high;

    if (DS18B20_Reset() == 0) {
        return -1;
    }

    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0x44);
    delay_ms(200);

    if (DS18B20_Reset() == 0) {
        return -1;
    }

    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0xBE);

    low = DS18B20_ReadByte();
    high = DS18B20_ReadByte();
    raw_temp = (high << 8) | low;

    float temperature = raw_temp * 0.0625f;
    return temperature;
}
