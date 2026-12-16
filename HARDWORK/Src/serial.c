
#include "serial.h"
extern UART_HandleTypeDef huart1;
#include <string.h>

extern volatile uint8_t img_tx_ready;

void serial_put(char *str){
    HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 0xFFFF);
}

void serial_put_safe(char *str){
    if (!img_tx_ready) {
        HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 0xFFFF);
    }
}
