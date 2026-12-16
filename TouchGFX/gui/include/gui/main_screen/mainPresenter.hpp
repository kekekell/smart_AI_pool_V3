#ifndef MAINPRESENTER_HPP
#define MAINPRESENTER_HPP

#include "Data_mit.h"
#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class mainView;

class mainPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    mainPresenter(mainView& v);

    /**
     * The activate function is called automatically when this screen is "switched in"
     * (ie. made active). Initialization logic can be placed here.
     */
    virtual void activate();

    /**
     * The deactivate function is called automatically when this screen is "switched out"
     * (ie. made inactive). Teardown functionality can be placed here.
     */
    virtual void deactivate();

    virtual ~mainPresenter() {}

     void getWaterData(waterdata* data);
     virtual void notifyDataChanged(waterdata waterdata, alarmdata alarmdata);

     virtual void timemainChanged(timedata time_data);
     SaveData_t updatestatus();
     waterdata getwaterdata();
     void triggerAIPage();
     void triggerAccept();
     virtual void aiPageDataChanged(AI_PageData data);
      virtual void aiAlarmChanged(char* report, char* action, uint8_t alarm_on, uint8_t mode);
      virtual void aiViewResultChanged(float confidence, const char* label);
     virtual void saveDataChanged(SaveData_t data);
     virtual void liutiDataChanged(liutidata data);
     void sendAlarmOffCommand();
     void sendAlarmOnCommand();
     void sendBeefPulseCommand();
private:
    mainPresenter();

    mainView& view;
};

#endif // MAINPRESENTER_HPP
