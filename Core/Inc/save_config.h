#ifndef SAVE_CONFIG_H
#define SAVE_CONFIG_H

#include <stdint.h>

// =============================
// 断电保存的数据结构体
//==============================
typedef struct
{
   

    // 2. 用户可修改的安全阈值
    float temp_min;
    float temp_max;
    float zhuodu_min;
    float zhuodu_max;
    float tds_min; 
    float tds_max;
    float ph_min;
    float ph_max;
    float yewei_min;
    float yewei_max;

    // 4. 校验标志（判断是否第一次开机）
    uint32_t magic;
} SaveData_t;
void SaveData_Read(SaveData_t *data);
uint8_t SaveData_Write(SaveData_t *data);

// 第一次开机标志
#define MAGIC_WORD 0x5A5AA5A5

// 内部Flash存储地址（H743 最后一扇区，不影响程序）
#define SAVE_FLASH_ADDR 0x08180000  // 根据你的实际Flash调整

#endif