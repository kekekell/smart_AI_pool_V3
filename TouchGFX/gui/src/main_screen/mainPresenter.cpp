#include "Data_mit.h"
#include "save_config.h"
#include <gui/main_screen/mainView.hpp>
#include <gui/main_screen/mainPresenter.hpp>

mainPresenter::mainPresenter(mainView& v)
    : view(v)
{

}

void mainPresenter::activate()
{

alarmdata alarm_data;

model->getAlarmdata(&alarm_data);
view.updateAlarmdata(&alarm_data);

AI_PageData aipage = model->getCachedAIPageData();
if (aipage.AI_time[0] != '\0') {
    view.updateAIPageData(&aipage);
}
}

void mainPresenter::deactivate()
{

}

void mainPresenter::notifyDataChanged(waterdata water_data, alarmdata alarm_data)
{
   
  
    view.updatewaterdata(&water_data);
  
    view.updateAlarmdata(&alarm_data);
}
void mainPresenter::timemainChanged(timedata time_data)
{
    view.updateTimedata(&time_data);
}
SaveData_t mainPresenter::updatestatus()
{
    return model->getSaveData();
}

waterdata mainPresenter::getwaterdata()
{
    //return model->getwaterdata();
}
void mainPresenter::triggerAIPage()
{
    model->triggerAIPage();
}
void mainPresenter::triggerAccept()
{
    model->triggerAccept();
}
void mainPresenter::aiPageDataChanged(AI_PageData data)
{
    view.updateAIPageData(&data);
}
void mainPresenter::aiAlarmChanged(char* report, char* action, uint8_t alarm_on, uint8_t mode)
{
    view.handleAIAlarm(report, action, alarm_on, mode);
}
void mainPresenter::saveDataChanged(SaveData_t data)
{
    view.updateSaveData(&data);
}

void mainPresenter::liutiDataChanged(liutidata data)
{
    view.updateLiutiData(&data);
}

void mainPresenter::sendAlarmOffCommand()
{
    model->sendControlCommand(CMD_Alarm_Off);
}
void mainPresenter::aiViewResultChanged(float confidence, const char* label)
{
    view.updateAIViewResult(confidence, label);
}
void mainPresenter::sendAlarmOnCommand()
{
    model->sendControlCommand(CMD_Alarm_On);
}
void mainPresenter::sendBeefPulseCommand()
{
    model->sendControlCommand(CMD_Beef_Pulse);
}
