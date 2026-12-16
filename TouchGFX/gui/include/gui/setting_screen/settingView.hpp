#ifndef SETTINGVIEW_HPP
#define SETTINGVIEW_HPP

#include <gui_generated/setting_screen/settingViewBase.hpp>
#include <gui/setting_screen/settingPresenter.hpp>

class settingView : public settingViewBase
{
public:
    settingView();
    virtual ~settingView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void tempminup_function();
    virtual void tempmindown_function();
    virtual void tempmaxdown_function();
    virtual void tempmaxup_function();
    virtual void zhuoduminup_function();
    virtual void zhuodumindown_function();
    virtual void zhuodumaxup_function();
    virtual void zhuodumaxdown_function();
    virtual void phminup_function();
    virtual void phmindown_function();
    virtual void phmaxup_function();
    virtual void phmaxdown_function();
    virtual void tdsminup_function();
    virtual void tdsmindown_function();
    virtual void tdsmaxup_function();
    virtual void tdsmaxdown_function();
    virtual void yeweiminup_function();
    virtual void yeweimindown_function();
    virtual void yeweimaxup_function();
    virtual void yeweimaxdown_function();
    virtual void AIDisable_function();
    virtual void AIauto_function();
    virtual void AIautoself_function();
    virtual void AISmlAnb_function();
    virtual void AISmlTime_function();
    virtual void wifiDef_function();
    virtual void SPISwitch_function();
    virtual void AISml10s_function();
    virtual void AISml30s_function();
    virtual void AISml1min_function();
    virtual void AIpage10s_function();
    virtual void AIpage30s_function();
    virtual void AIpage1min_function();
    void updateSaveDisplay(SaveData_t data);
    void loadAISetting();
    void usartSend(const char* data);
    void updateESPDisplay(char* data);
    SettingData setting_data;
protected:
};

#endif // SETTINGVIEW_HPP
