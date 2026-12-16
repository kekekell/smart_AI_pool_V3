
#include "gui/setting_screen/settingView.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>

Model::Model() : modelListener(0), last_trigger_second(0), last_alarm_state(0), last_page_trigger_second(0)
{
currentalarm_data = {0};
currentwater_data = {0};    
currentsave_data = {5,30,0,15,0,1000,0,10,0,8};
currentContorl_data = {0};
memset(&current_setting, 0, sizeof(SettingData));
current_setting.AI_Trigger = 0;
current_setting.AI_control = 0;
current_setting.AI_Trigger_Interval = 10;
current_setting.AI_Page_Interval = 10;
    memset(&current_aipage_data, 0, sizeof(AI_PageData));
    current_ai_result.index = -1;
current_ai_result.confidence = 0.0f;
current_ai_result.label = "unknown";
::memset(ai_analysis_textBuf, 0, AI_TEXTBUF_SIZE);
}

void Model::tick()
{
    
    getSaveData();

if(getSensordata() == 1){
        checkThresholdsAndSetAlarm();
        modelListener->notifyDataChanged(currentwater_data, currentalarm_data);
        modelListener->dataviewChanged(currentwater_data);
}
if(getTimedata() == 1){
    modelListener->timemainChanged(currenttime_data);
}
    
  if (getRespAction()) {
    char buf[500];
    snprintf(buf, sizeof(buf), "\n[AI申请指令]：%s\n[回复] %s\n", currentRespAction.action, currentRespAction.report);
    appendAIAnalysisText(buf);
    modelListener->usartrxdataChanged(currentRespAction.report);
  }
  if (getusartdata(usartrxdata)) {
    char buf[600];
    snprintf(buf, sizeof(buf), "\n%s\n", usartrxdata);
    appendAIAnalysisText(buf);
    modelListener->usartrxdataChanged(usartrxdata);
  }
  if (getAIslmdata(usartAIslmdata))
    modelListener->usartAIslmdataChanged(usartAIslmdata);
  if (getAIpagedata(usartAIpagedata))
    modelListener->usartAIpagedataChanged(usartAIpagedata);
  if (getESPdata(usartESPdata))
    modelListener->usartESPdataChanged(usartESPdata);
  if (getLogdata(logdata))
    modelListener->logdataChanged(logdata);
  if (getSafetydata()) {
    modelListener->saveDataChanged(currentsave_data);
  }
  checkAIAlarm();
  checkAITrigger();
  checkAIPageTrigger();
  if (getAIPageData()) {
    modelListener->aiPageDataChanged(current_aipage_data);
  }
  if (getContorlData()) {
    modelListener->contorlDataChanged(currentContorl_data);
  }
  if (getLiutidata()) {
    modelListener->liutiDataChanged(currentliuti_data);
  }
  if (getAIViewData()) {
    modelListener->aiViewResultChanged(current_ai_result.confidence, current_ai_result.label);
  }
  uint8_t snap_slot;
  if (osMessageQueueGet(SnapUpdateHandle, &snap_slot, NULL, 0) == osOK) {
      modelListener->snapChanged(snap_slot);
  }
 
}
void Model::getwaterdata(waterdata* waterdata)
{
    *waterdata = currentwater_data;
}
uint8_t Model::getSensordata()
{
    waterdata water_data;
    
    if( osMessageQueueGet(Sensordata1Handle, &water_data, NULL, 0) == osOK){
        currentwater_data = water_data;
        return 1;
    }else{
        return 0;
    }
   
} 
uint8_t Model::getTimedata()
{
    timedata time_data;
    if( osMessageQueueGet(timedataHandle, &time_data, NULL, 0) == osOK){
        currenttime_data = time_data;
        return 1;
    }else{
        return 0;
    }
}
void Model::getAlarmdata(alarmdata* alarmdata)
{
    *alarmdata = currentalarm_data;
}
void Model::setAlarmdata()
{
    currentalarm_data = {0};
}

void Model::setSaveData(SaveData_t* data)
{
    currentsave_data = *data;
    osMessageQueuePut(SafetydataHandle, data, 0, 50);
}
SaveData_t Model::getSaveData()
{
    // SaveData_t data;
    // SaveData_Read(&data);
    // return data;
    return currentsave_data;
}
void Model::usartSend(const char* data)
{
   char* copy = (char*)malloc(strlen(data) + 1);
   if (copy) {
       strcpy(copy, data);
       osMessageQueuePut(usartdataHandle, &copy, 0, 0);
   }
}

uint8_t Model::getusartdata( char* data)
{
    char* rx_ptr = NULL;
    if( osMessageQueueGet(usartrxdataHandle, &rx_ptr, NULL, 0) == osOK){
        if (rx_ptr) {
            strncpy(data, rx_ptr, 511);
            data[511] = '\0';
            free(rx_ptr);
        }
        return 1;
    }else{
        return 0;
    }
}
uint8_t Model::getAIslmdata( char* data)
{
    char* rx_ptr = NULL;
    if (osMessageQueueGet(usartAIslmdataHandle, &rx_ptr, NULL, 0) == osOK) {
        if (rx_ptr) {
            strncpy(data, rx_ptr, 99);
            data[99] = '\0';
            free(rx_ptr);
        }
        return 1;
    }
    return 0;
}
uint8_t Model::getAIpagedata( char* data)
{
    char* rx_ptr = NULL;
    if (osMessageQueueGet(usartAIpagedataHandle, &rx_ptr, NULL, 0) == osOK) {
        if (rx_ptr) {
            strncpy(data, rx_ptr, 99);
            data[99] = '\0';
            free(rx_ptr);
        }
        return 1;
    }
    return 0;
}
uint8_t Model::getESPdata(char* data)
{
    char* rx_ptr = NULL;
    if (osMessageQueueGet(usartESPdataHandle, &rx_ptr, NULL, 0) == osOK) {
        if (rx_ptr) {
            strncpy(data, rx_ptr, 255);
            data[255] = '\0';
            free(rx_ptr);
        }
        return 1;
    }
    return 0;
}
uint8_t Model::getLogdata(char* data)
{
    char* log_ptr = NULL;
    int got = 0;
    while (osMessageQueueGet(LogdataHandle, &log_ptr, NULL, 0) == osOK) {
        if (log_ptr) {
            strncpy(data, log_ptr, 499);
            data[499] = '\0';
            free(log_ptr);
            got = 1;
        }
        log_ptr = NULL;
    }
    return got;
}
uint8_t Model::getSafetydata()
{
    SaveData_t data;
    if (osMessageQueueGet(SafetydataHandle, &data, NULL, 0) == osOK) {
        currentsave_data = data;
        return 1;
    }
    return 0;
}
void Model::notifySaveDataChanged()
{
    modelListener->saveDataChanged(currentsave_data);
}
void Model::triggerAnalysis()
{
    osSemaphoreRelease(Analysis_flagHandle);
}
void Model::triggerAIPage()
{
    osSemaphoreRelease(AIPage_flagHandle);
}
uint8_t Model::getAIPageData()
{
    if (osMessageQueueGet(AIPagedataHandle, &current_aipage_data, NULL, 0) == osOK) {
        return 1;
    }
    return 0;
}
AI_PageData Model::getCachedAIPageData()
{
    return current_aipage_data;
}
void Model::triggerAccept()
{
    osSemaphoreRelease(Accept_flagHandle);
}

void Model::triggerRespAccept()
{
    if (!currentRespAction.action[0]) return;

    char tmp[128];
    strncpy(tmp, currentRespAction.action, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';

    const char *delim = ",";
    char *cmd = strtok(tmp, delim);
    while (cmd) {
        while (*cmd == ' ' || *cmd == '\t') cmd++;
        if (cmd[0]) {
            osMessageQueuePut(AISLActQueueHandle, cmd, 0, 0);
        }
        cmd = strtok(NULL, delim);
    }
}

uint8_t Model::getRespAction()
{
    RespActionData rad;
    if (osMessageQueueGet(respActionHandle, &rad, NULL, 0) == osOK) {
        currentRespAction = rad;
        return 1;
    }
    return 0;
}
void Model::checkThresholdsAndSetAlarm()
{
    uint8_t alarm = 0;
    if (currentwater_data.temp < currentsave_data.temp_min ||
        currentwater_data.temp > currentsave_data.temp_max) alarm = 1;
    if (currentwater_data.zhuodu < currentsave_data.zhuodu_min ||
        currentwater_data.zhuodu > currentsave_data.zhuodu_max) alarm = 1;
    if (currentwater_data.TDS < currentsave_data.tds_min ||
        currentwater_data.TDS > currentsave_data.tds_max) alarm = 1;
    if (currentwater_data.PH < currentsave_data.ph_min ||
        currentwater_data.PH > currentsave_data.ph_max) alarm = 1;
    if (currentwater_data.yewei < currentsave_data.yewei_min ||
        currentwater_data.yewei > currentsave_data.yewei_max) alarm = 1;
    currentalarm_data.shuizhiForm_flag = alarm ? 1 : 0;
}

void Model::checkAIAlarm()
{
    if (!g_aisl_ready) return;

    char action[128], report[256], alarm[4];
    osKernelLock();
    g_aisl_ready = 0;
    strncpy(action, (const char*)g_aisl_action, sizeof(action) - 1);
    strncpy(report, (const char*)g_aisl_report, sizeof(report) - 1);
    strncpy(alarm,  (const char*)g_aisl_alarm,  sizeof(alarm)  - 1);
    osKernelUnlock();
    action[sizeof(action) - 1] = '\0';
    report[sizeof(report) - 1] = '\0';
    alarm[sizeof(alarm)  - 1] = '\0';

    uint8_t alarm_on = (strcmp(alarm, "ON") == 0) ? 1 : 0;
    uint8_t mode = current_setting.AI_control;

    modelListener->aiAlarmChanged(report, action, alarm_on, mode);

    if (mode == 2 && alarm_on) {
        char tmp[128];
        strncpy(tmp, action, sizeof(tmp) - 1);
        tmp[sizeof(tmp) - 1] = '\0';
        const char *delim = ",";
        char *cmd = strtok(tmp, delim);
        while (cmd) {
            while (*cmd == ' ' || *cmd == '\t') cmd++;
            if (cmd[0]) {
                osMessageQueuePut(AISLActQueueHandle, cmd, 0, 0);
            }
            cmd = strtok(NULL, delim);
        }
    }
}
void Model::checkAITrigger()
{
    if (current_setting.AI_control == 0) return;

    uint8_t should_trigger = 0;
    uint8_t cur_alarm = (currentalarm_data.shuizhiForm_flag || currentalarm_data.liutiForm_flag) ? 1 : 0;

    if (current_setting.AI_Trigger == 0) {
        // 异常触发
        if (cur_alarm && !last_alarm_state) {
            should_trigger = 1;
        }
    } else {
        // 时间触发：根据设置的时间间隔
        uint8_t interval = (current_setting.AI_Trigger_Interval > 0)
                           ? current_setting.AI_Trigger_Interval : 10;
        if (currenttime_data.second != last_trigger_second &&
            (currenttime_data.second % interval) == 0) {
            should_trigger = 1;
        }
    }

    last_alarm_state = cur_alarm;
    last_trigger_second = currenttime_data.second;

    if (should_trigger) {
        const char* liuti_text;
        if (currentliuti_data.mpu >= 3)      liuti_text = "剧烈";
        else if (currentliuti_data.mpu >= 2) liuti_text = "轻微";
        else                                 liuti_text = "正常";

        const char* ai_label = current_ai_result.label;
        if (!ai_label || !ai_label[0]) ai_label = "无";

        snprintf((char*)g_datasl_alarm_detail, 255,
            "temp=%.1f,zhuodu=%.1f,TDS=%.1f,PH=%.1f,yewei=%.0f,liuti=%s,ai=%s",
            currentwater_data.temp, currentwater_data.zhuodu,
            currentwater_data.TDS, currentwater_data.PH, currentwater_data.yewei,
            liuti_text, ai_label);

        triggerAIAlarmSend();
    }
}
void Model::checkAIPageTrigger()
{
    if (current_setting.AI_control == 0) return;

    uint8_t interval = (current_setting.AI_Page_Interval > 0)
                       ? current_setting.AI_Page_Interval : 10;
    if (currenttime_data.second != last_page_trigger_second &&
        (currenttime_data.second % interval) == 0) {
        last_page_trigger_second = currenttime_data.second;
        triggerAIPage();
    }
}
void Model::triggerAIAlarmSend()
{
    osSemaphoreRelease(AIslm_flagHandle);
}
void Model::sendControlCommand(CommandType_t cmd)
{
    osMessageQueuePut(SensorcmdHandle, &cmd, 0, 0);
}
uint8_t Model::getContorlData()
{
    ContorlData data;
    if (osMessageQueueGet(ContorlQueueDataHandle, &data, NULL, 0) == osOK) {
        currentContorl_data = data;
        return 1;
    }
    return 0;
}
uint8_t Model::getLiutidata()
{
    liutidata data;
    if (osMessageQueueGet(liutiaidataHandle, &data, NULL, 0) == osOK) {
        currentliuti_data = data;
        return 1;
    }
    return 0;
}
void Model::setSettingData(SettingData* data)
{
    current_setting = *data;
    g_spi_enable = data->SPI_enable;
}
SettingData Model::getSettingData()
{
    return current_setting;
}
uint8_t Model::getAIViewData()
{
    AI_Result result;
    if (osMessageQueueGet(AIViewdataHandle, &result, NULL, 0) == osOK) {
        current_ai_result = result;
        return 1;
    }
    return 0;
}

void Model::appendAIAnalysisText(const char* str)
{
    if (!str || !str[0]) return;
    uint32_t curLen = strlen((char*)ai_analysis_textBuf);
    uint32_t addLen = strlen(str);
    if (curLen + addLen < AI_TEXTBUF_SIZE - 1) {
        memcpy(ai_analysis_textBuf + curLen, str, addLen);
        ai_analysis_textBuf[curLen + addLen] = '\0';
    } else {
        ::memset(ai_analysis_textBuf, 0, AI_TEXTBUF_SIZE);
        uint32_t copyLen = (addLen < AI_TEXTBUF_SIZE - 1) ? addLen : AI_TEXTBUF_SIZE - 2;
        memcpy(ai_analysis_textBuf, str, copyLen);
        ai_analysis_textBuf[copyLen] = '\0';
    }
}
const uint8_t* Model::getAIAnalysisTextBuf() const
{
    return ai_analysis_textBuf;
}
void Model::clearAIAnalysisText()
{
::memset(ai_analysis_textBuf, 0, AI_TEXTBUF_SIZE);
}
