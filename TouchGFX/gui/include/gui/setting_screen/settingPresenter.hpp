#ifndef SETTINGPRESENTER_HPP
#define SETTINGPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class settingView;

class settingPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    settingPresenter(settingView& v);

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

    virtual ~settingPresenter() {}
    void updateSaveData(SaveData_t* data);
    SaveData_t getSaveData();
    SettingData getSettingData();
    void setSettingData(SettingData* data);
    void usartSendpresenter(const char* data);
    virtual void saveDataChanged(SaveData_t data);
    virtual void usartESPdataChanged(char* data);
private:
    settingPresenter();

    settingView& view;
};

#endif // SETTINGPRESENTER_HPP
