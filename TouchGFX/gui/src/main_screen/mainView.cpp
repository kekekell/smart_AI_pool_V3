#include "Data_mit.h"
#include "save_config.h"
#include "touchgfx/widgets/Image.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <gui/main_screen/mainView.hpp>
 
uint8_t alpha_flag = 0;
uint8_t temp_status_flag = 0;
uint8_t zhuodu_status_flag = 0;
uint8_t tds_status_flag = 0;
uint8_t ph_status_flag = 0;
uint8_t yewei_status_flag = 0;
mainView::mainView():

FadeAnimationEndedCallback(this, &mainView::FadeAnimationEndedHandler) {
    liuti_alarm_flag = 0;
    ai_liuti_latch = 0;
}


void mainView::beef_one()
{
   if(!alarm_ignored_flag){
    presenter->sendBeefPulseCommand();
   }
}

void mainView::setupScreen()
{
    mainViewBase::setupScreen();
    tick_count = 0;
    alarm_data.shuizhiForm_flag = 0;
    alarm_data.liutiForm_flag = 0;
    alarm_data.internetForm_flag = 0;
    water_data = {0};
   save_data = presenter->updatestatus();
   water_datalast = water_data;
      alarm_send_flag = 0;
      alarm_ignored_flag = 0;
      shuizhi_blink_prev = 0;
      liuti_blink_prev = 0;
      temp_status_flag = 0;
      zhuodu_status_flag = 0;
      tds_status_flag = 0;
      ph_status_flag = 0;
      yewei_status_flag = 0;
    tempdown.setFadeAnimationEndedAction(FadeAnimationEndedCallback);
    tempup.setFadeAnimationEndedAction(FadeAnimationEndedCallback);
    digitalHours = digitalClock1.getCurrentHour();
    digitalMinutes = digitalClock1.getCurrentMinute();
    digitalSeconds = digitalClock1.getCurrentSecond();
    
}
void mainView::FadeAnimationEndedHandler(const touchgfx::FadeAnimator<touchgfx::Image>& b)
{
    if (&b == &tempup)
    {
        // Implement what should happen when fade animation on 'tempup' has ended here.
    tempup.setAlpha(0);
    tempup.invalidate();
      alpha_flag = 0;
    }
    else if (&b == &tempdown)
    {
        // Implement what should happen when fade animation on 'tempdown' has ended here.
       tempdown.setAlpha(0);
    tempdown.invalidate();
      alpha_flag = 0;
    }
}
void mainView::tearDownScreen()
{
    mainViewBase::tearDownScreen();
}
void mainView::updateAlarm(alarmdata* alarm_data, uint16_t tick_count)
{
    
   tick_count *= 6;
    switch (alarm_data->shuizhiForm_flag) {
    case 0:
     shuizhi.setAlpha(0);

        break;
    case 1: 
    {
        uint8_t visible = (tick_count % 255 >= 128);
        shuizhi.setAlpha(visible ? 255 : 0);
        if (visible && !shuizhi_blink_prev) {
            beef_one();
        }
        shuizhi_blink_prev = visible;
    }
    
        break;
    case 2: 
   
        shuizhi.setAlpha(255);
        break;
    default:
        break;
    }
     shuizhi.invalidate();


      switch (alarm_data->liutiForm_flag) {
    case 0:
        liuti.setAlpha(0);
        break;
    case 1:
    {
        uint8_t visible = (tick_count % 255 >= 128);
        liuti.setAlpha(visible ? 255 : 0);
        if (visible && !liuti_blink_prev) {
            beef_one();
        }
        liuti_blink_prev = visible;
    }
    
        break;
    case 2:
    
       liuti.setAlpha(255);
        break;
    default:
        break;
    }
     liuti.invalidate();
     
       switch (alarm_data->internetForm_flag) {
        case 0:
        internet.setAlpha(0);
        break;
    case 1: 
    if(tick_count % 255 < 128){
        internet.setAlpha(0);
    }
    else{
        internet.setAlpha(255);
    }
  
        break;
    case 2: 
    internet.setAlpha(255);
       
        break;
    default:
        break;
    }
      internet.invalidate();

    uint8_t is_alarm = (alarm_data->shuizhiForm_flag || alarm_data->liutiForm_flag || alarm_data->internetForm_flag);
    if (is_alarm && !alarm_send_flag && !alarm_ignored_flag) {
        presenter->sendAlarmOnCommand();
        alarm_send_flag = 1;
    }
    if (!is_alarm) {
        alarm_send_flag = 0;
        alarm_ignored_flag = 0;
    }
      }
    
    


void mainView::updatewater(uint16_t tick_count){
   
    //接入传感器数据，更新数据
    water_datalast = water_data;
    
    Unicode::snprintfFloat(temp_1Buffer, TEMP_1_SIZE, "%.2f", water_data.temp);
    temp_1.invalidate();
    Unicode::snprintfFloat(zhuodu_1Buffer, ZHUODU_1_SIZE, "%.2f", water_data.zhuodu);
    zhuodu_1.invalidate();
    Unicode::snprintfFloat(tds_1Buffer, TDS_1_SIZE, "%.2f", water_data.TDS);   
    tds_1.invalidate();
    Unicode::snprintfFloat(ph_1Buffer, PH_1_SIZE, "%.2f", water_data.PH);
    ph_1.invalidate();
    Unicode::snprintfFloat(yewei_1Buffer, YEWEI_1_SIZE, "%.2f", water_data.yewei);
    yewei_1.invalidate();
    Unicode::snprintfFloat(waterspeedBuffer, WATERSPEED_SIZE, "%.2f", water_data.waterspeed); 
    waterspeed.invalidate();
    if(water_data.temp < save_data.temp_min){
        if(temp_status_flag != 1){ 
            const uint8_t* Mystring = (const uint8_t*)"过低";
            Unicode::fromUTF8(Mystring,temp_statusBuffer,TEMP_STATUS_SIZE);
        temp_status.invalidate();
            temp_status_flag = 1;
        }
    }
    else if(water_data.temp > save_data.temp_max){  
        if(temp_status_flag != 2){ 
            const uint8_t* Mystring = (const uint8_t*)"过高";
            Unicode::fromUTF8(Mystring,temp_statusBuffer,TEMP_STATUS_SIZE);
        temp_status.invalidate();
            temp_status_flag = 2;
        }
    }
    else{
        if(temp_status_flag != 3){ 
            const uint8_t* Mystring = (const uint8_t*)"正常";
            Unicode::fromUTF8(Mystring,temp_statusBuffer,TEMP_STATUS_SIZE);
        temp_status.invalidate();
            temp_status_flag = 3;
        }
    }
    if(water_data.zhuodu < save_data.zhuodu_min){
        if(zhuodu_status_flag != 1){ 
            const uint8_t* Mystring = (const uint8_t*)"过低";
            Unicode::fromUTF8(Mystring,zhuodu_statusBuffer,ZHUODU_STATUS_SIZE);
        zhuodu_status.invalidate();
            zhuodu_status_flag = 1;
        }
    }
    else if(water_data.zhuodu > save_data.zhuodu_max){
        if(zhuodu_status_flag != 2){ 
            const uint8_t* Mystring = (const uint8_t*)"过高";
            Unicode::fromUTF8(Mystring,zhuodu_statusBuffer,ZHUODU_STATUS_SIZE);
        zhuodu_status.invalidate();
            zhuodu_status_flag = 2;
        }
    }
    else{
        if(zhuodu_status_flag != 3){ 
            const uint8_t* Mystring = (const uint8_t*)"正常";
            Unicode::fromUTF8(Mystring,zhuodu_statusBuffer,ZHUODU_STATUS_SIZE);
        zhuodu_status.invalidate();
            zhuodu_status_flag = 3;
        }
    }
    
    if(water_data.TDS < save_data.tds_min){
        if(tds_status_flag != 1){ 
            const uint8_t* Mystring = (const uint8_t*)"过低";
            Unicode::fromUTF8(Mystring,tds_statusBuffer,TDS_STATUS_SIZE);
        tds_status.invalidate();
            tds_status_flag = 1;
        }
    }
    else if(water_data.TDS > save_data.tds_max){
        if(tds_status_flag != 2){ 
            const uint8_t* Mystring = (const uint8_t*)"过高";
            Unicode::fromUTF8(Mystring,tds_statusBuffer,TDS_STATUS_SIZE);
        tds_status.invalidate();
            tds_status_flag = 2;
        }
    }
    else{
        if(tds_status_flag != 3){ 
            const uint8_t* Mystring = (const uint8_t*)"正常";
            Unicode::fromUTF8(Mystring,tds_statusBuffer,TDS_STATUS_SIZE);
        tds_status.invalidate();
            tds_status_flag = 3;
        }
    }
    if(water_data.PH < save_data.ph_min){
        if(ph_status_flag != 1){ 
            const uint8_t* Mystring = (const uint8_t*)"过低";
            Unicode::fromUTF8(Mystring,ph_statusBuffer,PH_STATUS_SIZE);
        ph_status.invalidate();
            ph_status_flag = 1;
        }
    }
    else if(water_data.PH > save_data.ph_max){
        if(ph_status_flag != 2){ 
            const uint8_t* Mystring = (const uint8_t*)"过高";
            Unicode::fromUTF8(Mystring,ph_statusBuffer,PH_STATUS_SIZE);
        ph_status.invalidate();
            ph_status_flag = 2;
        }
    }
    else{
        if(ph_status_flag != 3){ 
            const uint8_t* Mystring = (const uint8_t*)"正常";
            Unicode::fromUTF8(Mystring,ph_statusBuffer,PH_STATUS_SIZE);
        ph_status.invalidate();
            ph_status_flag = 3;
        }
    }
    if(water_data.yewei < save_data.yewei_min){
        if(yewei_status_flag != 1){ 
            const uint8_t* Mystring = (const uint8_t*)"过低";
            Unicode::fromUTF8(Mystring,yewei_statusBuffer,YEWEI_STATUS_SIZE);
        yewei_status.invalidate();
            yewei_status_flag = 1;
        }
    }
    else if(water_data.yewei > save_data.yewei_max){
        if(yewei_status_flag != 2){ 
            const uint8_t* Mystring = (const uint8_t*)"过高";
            Unicode::fromUTF8(Mystring,yewei_statusBuffer,YEWEI_STATUS_SIZE);
        yewei_status.invalidate();
            yewei_status_flag = 2;
        }
    }
    else{
        if(yewei_status_flag != 3){ 
            const uint8_t* Mystring = (const uint8_t*)"正常";
            Unicode::fromUTF8(Mystring,yewei_statusBuffer,YEWEI_STATUS_SIZE);
        yewei_status.invalidate();
            yewei_status_flag = 3;
        }
    }

    alarm_data.shuizhiForm_flag = (temp_status_flag == 1 || temp_status_flag == 2 ||
                                   zhuodu_status_flag == 1 || zhuodu_status_flag == 2 ||
                                   tds_status_flag == 1 || tds_status_flag == 2 ||
                                   ph_status_flag == 1 || ph_status_flag == 2 ||
                                   yewei_status_flag == 1 || yewei_status_flag == 2) ? 1 : 0;

if(water_data.temp - water_datalast.temp > 0&&alpha_flag == 0){
    
     tempdown.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
   
}else if(water_data.temp - water_datalast.temp < 0&&alpha_flag == 0){
     tempup.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.zhuodu - water_datalast.zhuodu > 0&&alpha_flag == 0){
     zhuodudown.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
   
}else if(water_data.zhuodu - water_datalast.zhuodu < 0&&alpha_flag == 0){
     zhuoduup.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.TDS - water_datalast.TDS > 0&&alpha_flag == 0){
     tdsdown.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.TDS - water_datalast.TDS < 0&&alpha_flag == 0){
     tdsup.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.PH - water_datalast.PH > 0&&alpha_flag == 0){
     phdown.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.PH - water_datalast.PH < 0&&alpha_flag == 0){
     phup.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.yewei - water_datalast.yewei > 0&&alpha_flag == 0){
     yeweidown.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}else if(water_data.yewei - water_datalast.yewei < 0&&alpha_flag == 0){
     yeweiup.startFadeAnimation(255, 40, EasingEquations::linearEaseNone);
   alpha_flag = 1;
    
}



}
void mainView::updateAlarmdata(alarmdata* data)
{
  
        alarm_data = *data;
    
}
void mainView::updateTimedata(timedata* data)
{
    time_data = *data;
}
    

void mainView::updatewaterdata(waterdata* data){
    water_data = *data;
}
void mainView::updateSaveData(SaveData_t* data){
    save_data = *data;
}
void mainView::updateLiutiData(liutidata* data){
    static const char* mpu_text[] = {"", "水体正常", "水体轻微晃动", "水体剧烈晃动"};
    if (data->mpu >= 1 && data->mpu <= 3) {
        Unicode::fromUTF8((const uint8_t*)mpu_text[data->mpu], mpuBuffer, MPU_SIZE);
        mpu.invalidate();
    }
    char mpu2_txt[16];
    snprintf(mpu2_txt, sizeof(mpu2_txt), "%.0f%%", (double)(data->mpu2 * 100.0f));
    Unicode::fromUTF8((const uint8_t*)mpu2_txt, mpu2Buffer, MPU2_SIZE);
    mpu2.invalidate();
    liuti_alarm_flag = (data->mpu >= 3) ? 1 : 0;
    Unicode::snprintfFloat(waterspeed2Buffer, WATERSPEED2_SIZE, "%.1f mL", data->waterspeed2);
    waterspeed2.invalidate();
}
void mainView::AI_Page(){
    Unicode::snprintf(AI_timeBuffer, AI_TIME_SIZE, "%02d:%02d:%02d",
        time_data.hour, time_data.minute, time_data.second);
    AI_time.invalidate();
    System_status.invalidate();
    AI_suggest.invalidate();
}
void mainView::AIpage_function(){
    presenter->triggerAIPage();
}
void mainView::updateAIPageData(AI_PageData* data){
    Unicode::fromUTF8((const uint8_t*)data->AI_time, AI_timeBuffer, AI_TIME_SIZE);
    Unicode::fromUTF8((const uint8_t*)data->System_status, System_statusBuffer, SYSTEM_STATUS_SIZE);
    Unicode::fromUTF8((const uint8_t*)data->AI_suggest, AI_suggestBuffer, AI_SUGGEST_SIZE);
    AI_time.invalidate();
    System_status.invalidate();
    AI_suggest.invalidate();
   
}
void mainView::ignore_function(){
    presenter->sendAlarmOffCommand();
    alarm_send_flag = 0;
    alarm_ignored_flag = 1;
    ai_liuti_latch = 0;
}
void mainView::AIAccept_function(){
    presenter->triggerAccept();
    AIsmall_Win.setVisible(false);
    AIsmall_Win.invalidate();
}
void mainView::handleAIAlarm(char* report, char* action, uint8_t alarm_on, uint8_t mode)
{
    AI_warning.setVisible(alarm_on);
    AI_warning.invalidate();
    if (!alarm_on) {
        AIsmall_Win.setVisible(false);
        AIsmall_Win.invalidate();
        return;
    }
    Unicode::fromUTF8((const uint8_t*)report, AI_reportBuffer, AI_REPORT_SIZE);
    uint16_t len = Unicode::strlen(AI_reportBuffer);
    if (len < AI_REPORT_SIZE - 8) {
        if (mode == 1) {
            Unicode::fromUTF8((const uint8_t*)"(需采纳)", AI_reportBuffer + len, AI_REPORT_SIZE - len);
        } else if (mode == 2) {
            Unicode::fromUTF8((const uint8_t*)"(自动采纳)", AI_reportBuffer + len, AI_REPORT_SIZE - len);
        }
    }
    AI_report.invalidate();
    AIsmall_Win.setVisible(true);
    AIsmall_Win.invalidate();
}
void mainView::updateAIViewResult(float confidence, const char* label)
{
    Unicode::snprintf(AIView_timeBuffer, AIVIEW_TIME_SIZE, "%02d:%02d:%02d",
        time_data.hour, time_data.minute, time_data.second);
    AIView_time.invalidate();

    const char* cn_label = "未知";
    if (strcmp(label, "black") == 0)      cn_label = "黑水";
    else if (strcmp(label, "clean") == 0)   cn_label = "清洁";
    else if (strcmp(label, "foam") == 0)    cn_label = "泡沫";
    else if (strcmp(label, "something") == 0) cn_label = "异物";

    char buf[AIVIEW_ANALYSIS_SIZE];
    snprintf(buf, sizeof(buf), "%s(%.1f%%)", cn_label, confidence * 100.0f);
    Unicode::fromUTF8((const uint8_t*)buf, AIView_AnalysisBuffer, AIVIEW_ANALYSIS_SIZE);
    AIView_Analysis.invalidate();
    if (strcmp(label, "clean") != 0 && confidence > 0.5f)
        ai_liuti_latch = 1;
}
void mainView::handleTickEvent()
{
    // if(){
    //     updateAlarmdata();
    // }
    if (g_touchgfxRedrawNeeded)
    {
        g_touchgfxRedrawNeeded = 0;
        invalidate();
    }
    tick_count++;
    updatewater(tick_count);
    alarm_data.liutiForm_flag = liuti_alarm_flag || ai_liuti_latch;
    updateAlarm(&alarm_data, tick_count);
    //   if (tick_count % 60 == 0)
    // {
    //     if (++digitalSeconds >= 60)
    //     {
    //         digitalSeconds = 0;
    //         if (++digitalMinutes >= 60)
    //         {
    //             digitalMinutes = 0;
    //             if (++digitalHours >= 24)
    //             {
    //                 digitalHours = 0;
    //             }
    //         }
    //     }
digitalHours = time_data.hour;
digitalMinutes = time_data.minute;
digitalSeconds = time_data.second;
        // Update the clock
        digitalClock1.setTime24Hour(digitalHours, digitalMinutes, digitalSeconds);
      //  digitalClock1.invalidate();

}

