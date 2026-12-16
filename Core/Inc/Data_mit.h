
#ifndef __DATA_MIT_H__
#define __DATA_MIT_H__
#include <stdint.h>
  typedef struct {
        uint8_t shuizhiForm_flag;
        uint8_t liutiForm_flag;
        uint8_t internetForm_flag;
    } alarmdata;

    typedef struct {
        uint8_t mpu;
        float   mpu2;
        float   waterspeed2;
    } liutidata;
   
    typedef struct {
    float temp;
    float zhuodu;
    float TDS;
    float PH;
    float yewei;
    float waterspeed;
    float tempmax;
    float tempmin;
    float tempavg;
    float zhuodumax;
    float zhuodumin;
    float zhuoduavg;
    float TDSmax;
    float TDSmin;
    float TDSavg;
    float PHmax;
    float PHmin;
    float PHavg;
    float yeweimax;
    float yeweimin;
    float yeweiavg;
    } waterdata;
    
    typedef struct {
        uint8_t hour;
        uint8_t minute;
        uint8_t second;
        uint8_t month;
        uint8_t day;
        uint8_t year;
        uint8_t week;
    } timedata;

    typedef struct {
        char AI_time[16];
        char System_status[16];
        char AI_suggest[100];
    } AI_PageData;
    typedef struct {
        uint8_t AI_control;
        uint8_t AI_Trigger;
        uint8_t AI_Trigger_Interval;
        uint8_t AI_Page_Interval;
        uint8_t SPI_enable;
    } SettingData;
typedef enum {
    CMD_Beef_One,
    CMD_Beef_cou,
    CMD_Beef_Off,
    CMD_Alarm_On,
    CMD_Alarm_Off,
    CMD_Light_On,
    CMD_Light_Off,    
    CMD_Flocculant_On,  // 打开凝结剂
    CMD_Flocculant_Off, // 关闭凝结剂
    CMD_Aeration_On,   // 打开曝气机
    CMD_Aeration_Off, // 关闭曝气机
    CMD_PH_Adjust_On,  // 打开PH调整
    CMD_PH_Adjust_Off, // 关闭PH调整
    CMD_Reliefvalve_On, // 打开释放阀
    CMD_Reliefvalve_Off, // 关闭释放阀
    CMD_Backwash_On,     // 打开反洗
    CMD_Backwash_Off, // 关闭反洗
    CMD_Disinfection_On, // 打开消毒
    CMD_Disinfection_Off, // 关闭消毒
    CMD_Pump_On, // 打开水泵
    CMD_Pump_Off, // 关闭水泵
    
    CMD_Beef_Pulse,
    CMD_Ignore_ALL,
} CommandType_t;

typedef struct {
    uint8_t Beef;
    uint8_t Light;
    uint8_t Alarm;
    uint8_t Backwash;
    uint8_t PH_Adjust;
    uint8_t Reliefvalve;
    uint8_t Flocculant;
    uint8_t Aeration;
    uint8_t Disinfection;
    uint8_t Pump;
} ContorlData;


typedef struct {
    int   index;
    float confidence;
    const char* label;
} AI_Result;

typedef struct {
    uint8_t AI_analysisFlag;
    uint8_t DisplayFlag;
    uint8_t VoiceAnalyzeReq;
} BspOtherData;

typedef struct {
    char action[128];
    char report[256];
} RespActionData;

typedef struct {
    char name[16];
    uint8_t value;
} DeviceControlMsg;

extern volatile char g_datasl_alarm_detail[256];
#endif