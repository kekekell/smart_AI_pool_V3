#include "Beef.h"
#include "cmsis_os2.h"

/*
 * GPIO 控制逻辑：
 *   普通输出：低电平触发(ON)，高电平关闭(OFF)   →  on=RESET,  off=SET
 *   Beef：     高电平触发(ON)，低电平关闭(OFF)   →  on=SET,    off=RESET
 */

void beef_one(void)
{
    HAL_GPIO_WritePin(Beef_GPIO_Port, Beef_Pin, GPIO_PIN_SET);
    osDelay(20);
    HAL_GPIO_WritePin(Beef_GPIO_Port, Beef_Pin, GPIO_PIN_RESET);
}

void beef_con(void)
{
    HAL_GPIO_WritePin(Beef_GPIO_Port, Beef_Pin, GPIO_PIN_SET);
}

void beef_off(void)
{
    HAL_GPIO_WritePin(Beef_GPIO_Port, Beef_Pin, GPIO_PIN_RESET);
}

void light_on(void)
{
    HAL_GPIO_WritePin(Light_GPIO_Port, Light_Pin, GPIO_PIN_RESET);
}

void light_off(void)
{
    HAL_GPIO_WritePin(Light_GPIO_Port, Light_Pin, GPIO_PIN_SET);
}

void alarm_on(void)
{
    beef_con();
    light_on();
}

void alarm_off(void)
{
    beef_off();
    light_off();
}

// 消毒 PA3 低电平=开 高电平=关
void disinfection_on(void)
{
    HAL_GPIO_WritePin(Bisinfection_GPIO_Port, Bisinfection_Pin, GPIO_PIN_RESET);
}
void disinfection_off(void)
{
    HAL_GPIO_WritePin(Bisinfection_GPIO_Port, Bisinfection_Pin, GPIO_PIN_SET);
}

// 反洗 PA5 低电平=开 高电平=关
void backwash_on(void)
{
    HAL_GPIO_WritePin(Backwash_GPIO_Port, Backwash_Pin, GPIO_PIN_RESET);
}
void backwash_off(void)
{
    HAL_GPIO_WritePin(Backwash_GPIO_Port, Backwash_Pin, GPIO_PIN_SET);
}

// PH调整 PA7 低电平=开 高电平=关
void ph_adjust_on(void)
{
    HAL_GPIO_WritePin(PH_adjust_GPIO_Port, PH_adjust_Pin, GPIO_PIN_RESET);
}
void ph_adjust_off(void)
{
    HAL_GPIO_WritePin(PH_adjust_GPIO_Port, PH_adjust_Pin, GPIO_PIN_SET);
}

// 释放阀 PA8 低电平=开 高电平=关
void reliefvalve_on(void)
{
    HAL_GPIO_WritePin(Reliefvalve_GPIO_Port, Reliefvalve_Pin, GPIO_PIN_RESET);
}
void reliefvalve_off(void)
{
    HAL_GPIO_WritePin(Reliefvalve_GPIO_Port, Reliefvalve_Pin, GPIO_PIN_SET);
}

// 凝结剂 PA11 低电平=开 高电平=关
void flocculant_on(void)
{
    HAL_GPIO_WritePin(Flocculant_GPIO_Port, Flocculant_Pin, GPIO_PIN_RESET);
}
void flocculant_off(void)
{
    HAL_GPIO_WritePin(Flocculant_GPIO_Port, Flocculant_Pin, GPIO_PIN_SET);
}

// 曝气机 PA12 低电平=开 高电平=关
void aeration_on(void)
{
    HAL_GPIO_WritePin(Aeration_GPIO_Port, Aeration_Pin, GPIO_PIN_RESET);
}
void aeration_off(void)
{
    HAL_GPIO_WritePin(Aeration_GPIO_Port, Aeration_Pin, GPIO_PIN_SET);
}

void pump_on(void)
{
    HAL_GPIO_WritePin(Pump_GPIO_Port, Pump_Pin, GPIO_PIN_SET);
}

void pump_off(void)
{
    HAL_GPIO_WritePin(Pump_GPIO_Port, Pump_Pin, GPIO_PIN_RESET);
}

void SensorControl(const ContorlData *pd){
switch (pd->Alarm) {
    case 1:
        alarm_on();
        break;
    case 0:
        alarm_off();
        break;
    default:
        break;
}
switch (pd->Light) {
    case 1:
        light_on();
        break;
    case 0:
        light_off();
        break;
    default:
        break;
}
switch (pd->Disinfection) {
    case 1:
        disinfection_on();
        break;
    case 0:
        disinfection_off();
        break;
    default:
        break;
}
switch (pd->Backwash) {
    case 1:
        backwash_on();
        break;
    case 0:
        backwash_off();
        break;
    default:
        break;
}
switch (pd->PH_Adjust) {
    case 1:
        ph_adjust_on();
        break;
    case 0:
        ph_adjust_off();
        break;
    default:
        break;
}
switch (pd->Reliefvalve) {
    case 1:
        reliefvalve_on();
        break;
    case 0:
        reliefvalve_off();
        break;
    default:
        break;
}
switch (pd->Flocculant) {
    case 1:
        flocculant_on();
        break;
    case 0:
        flocculant_off();
        break;
    default:
        break;
}
switch (pd->Aeration) {
    case 1:
        aeration_on();
        break;
    case 0:
        aeration_off();
        break;
    default:
        break;
}
   switch(pd->Beef){
    case 1:
    case 2:
        beef_con();
        break;
    case 0:
        beef_off();
        break;
    default:
        break;
   }
   switch (pd->Pump) {
    case 1:
        pump_on();
        break;
    case 0:
        pump_off();
        break;
    default:
        break;
}
}