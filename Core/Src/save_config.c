#include "save_config.h"
#include "stm32h7xx_hal.h"
#include <string.h>
// 读取保存的数据
void SaveData_Read(SaveData_t *data)
{
    memcpy(data, (void*)SAVE_FLASH_ADDR, sizeof(SaveData_t));
}

// 写入数据到Flash
uint8_t SaveData_Write(SaveData_t *data)
{
    FLASH_EraseInitTypeDef EraseInitStruct = {0};
    uint32_t PAGEError = 0;
    HAL_StatusTypeDef status;

    // 解锁Flash
    HAL_FLASH_Unlock();

    // 擦除扇区
    EraseInitStruct.TypeErase = FLASH_TYPEERASE_SECTORS;
    EraseInitStruct.Sector = FLASH_SECTOR_3;  // 根据实际调整
    EraseInitStruct.NbSectors = 1;
    EraseInitStruct.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    if(HAL_FLASHEx_Erase(&EraseInitStruct, &PAGEError) != HAL_OK)
    {
        HAL_FLASH_Lock();
        return 1;
    }

    // 按字写入（32bit）
    uint32_t i;
    uint32_t *p_data = (uint32_t*)data;
    uint32_t addr = SAVE_FLASH_ADDR;

    for(i=0; i<sizeof(SaveData_t)/4; i++)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, addr, p_data[i]);
        addr += 4;
    }

    HAL_FLASH_Lock();
    return 0;
}