#ifndef MODEL_HPP
#define MODEL_HPP
extern "C" {
#include "Data_mit.h"

#include "cmsis_os2.h"  // FreeRTOS头文件
#include "save_config.h"  // 保存数据结构体
#include <stdlib.h>
#include <string.h>
extern volatile uint8_t g_aisl_ready;
extern volatile char g_aisl_action[32];
extern volatile char g_aisl_report[256];
extern volatile char g_aisl_alarm[4];
extern volatile uint8_t g_spi_enable;
}
extern osMessageQueueId_t Sensordata1Handle;
extern osMessageQueueId_t timedataHandle;
extern osMessageQueueId_t usartdataHandle;
extern osMessageQueueId_t usartrxdataHandle;
extern osMessageQueueId_t usartAIslmdataHandle;
extern osMessageQueueId_t usartAIpagedataHandle;
extern osMessageQueueId_t LogdataHandle;
extern osMessageQueueId_t SafetydataHandle;
extern osMessageQueueId_t SensorcmdHandle;
extern osMessageQueueId_t ContorlQueueDataHandle;
extern osMessageQueueId_t usartESPdataHandle;
extern osSemaphoreId_t Analysis_flagHandle;
extern osSemaphoreId_t AIPage_flagHandle;
extern osSemaphoreId_t Accept_flagHandle;
extern osSemaphoreId_t AIslm_flagHandle;
extern osMessageQueueId_t AIPagedataHandle;
extern osMessageQueueId_t AIViewdataHandle;
extern osMessageQueueId_t SnapUpdateHandle;
extern osMessageQueueId_t AISLActQueueHandle;
extern osMessageQueueId_t liutiaidataHandle;
extern osMessageQueueId_t respActionHandle;
class ModelListener;

class Model
{
public:
    Model();
waterdata currentwater_data;
alarmdata currentalarm_data;
SaveData_t currentsave_data;
timedata currenttime_data;
ContorlData currentContorl_data;
liutidata currentliuti_data;
    char usartrxdata[512];
    char usartAIslmdata[100];
    char usartAIpagedata[100];
    char usartESPdata[256];
    char logdata[500];
    AI_PageData current_aipage_data;
    SettingData current_setting;
    AI_Result current_ai_result;
    uint8_t last_trigger_second;
    uint8_t last_alarm_state;
    uint8_t last_page_trigger_second;
    static const uint32_t AI_TEXTBUF_SIZE = 4096;
    uint8_t ai_analysis_textBuf[AI_TEXTBUF_SIZE];
    void setAlarmdata();
    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }
    
    void tick();
    void getwaterdata(waterdata* waterdata);
    void getAlarmdata(alarmdata* alarmdata);
    uint8_t getSensordata();
    uint8_t getTimedata();
    void setSaveData(SaveData_t* data);
    SaveData_t getSaveData();
    void usartSend(const char* data);
    uint8_t getusartdata( char* data);
    uint8_t getAIslmdata( char* data);
    uint8_t getAIpagedata( char* data);
    uint8_t getLogdata(char* data);
    uint8_t getESPdata(char* data);
    uint8_t getSafetydata();
    void notifySaveDataChanged();
    void triggerAnalysis();
    void triggerAIPage();
    uint8_t getAIPageData();
    AI_PageData getCachedAIPageData();
    void triggerAccept();
    void triggerRespAccept();
    void checkThresholdsAndSetAlarm();
    void checkAIAlarm();
    void checkAITrigger();
    void checkAIPageTrigger();
    void setSettingData(SettingData* data);
    SettingData getSettingData();
    void sendControlCommand(CommandType_t cmd);
    void triggerAIAlarmSend();
    uint8_t getContorlData();
    uint8_t getLiutidata();
    uint8_t getAIViewData();
    void appendAIAnalysisText(const char* str);
    const uint8_t* getAIAnalysisTextBuf() const;
    void clearAIAnalysisText();
    RespActionData currentRespAction;
    uint8_t getRespAction();
protected:
    ModelListener* modelListener;
    
};

#endif // MODEL_HPP
