#ifndef MAINVIEW_HPP
#define MAINVIEW_HPP

#include <cstdint>
#include <gui_generated/main_screen/mainViewBase.hpp>
#include <gui/main_screen/mainPresenter.hpp>
#include <sys/types.h>

extern "C" volatile uint8_t g_touchgfxRedrawNeeded;

class mainView : public mainViewBase
{
public:
    mainView();
    uint8_t alarm_send_flag;
    uint8_t alarm_ignored_flag;
    uint8_t shuizhi_blink_prev;
    uint8_t liuti_blink_prev;
    uint8_t liuti_alarm_flag;
    uint8_t ai_liuti_latch;
    alarmdata alarm_data;
    SaveData_t save_data;
    waterdata water_data;
    waterdata water_datalast;
    timedata time_data;
    virtual ~mainView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();
    virtual void ignore_function();
    virtual void AIpage_function();
    virtual void AIAccept_function();
    void updateAlarm(alarmdata* alarm_data, uint16_t tick_count);
    void updateAlarmdata(alarmdata* data); 
    void updateTimedata(timedata* data);
    void beef_one();
    void updatewater(uint16_t tick_count);
    void updatewaterdata(waterdata* data);
    void FadeAnimationEndedHandler(const touchgfx::FadeAnimator<touchgfx::Image>& comp);
    void AI_Page();
    void updateAIPageData(AI_PageData* data);
    void handleAIAlarm(char* report, char* action, uint8_t alarm_on, uint8_t mode);
    void updateAIViewResult(float confidence, const char* label);
    void updateSaveData(SaveData_t* data);
    void updateLiutiData(liutidata* data);

protected:
    char usarttrxdata[100];
    #define PROGESS_SIZE 10
    #define alarm_SIZE 100
    uint16_t tick_count;
    Callback <mainView, const touchgfx::FadeAnimator<touchgfx::Image>&> FadeAnimationEndedCallback;
    int digitalHours;
    int digitalMinutes;
    int digitalSeconds;
};

#endif // MAINVIEW_HPP