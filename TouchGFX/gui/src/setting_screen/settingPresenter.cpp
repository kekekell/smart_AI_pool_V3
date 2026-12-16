#include <gui/setting_screen/settingView.hpp>
#include <gui/setting_screen/settingPresenter.hpp>

settingPresenter::settingPresenter(settingView& v)
    : view(v)
{

}

void settingPresenter::activate()
{

}

void settingPresenter::deactivate()
{

}

void settingPresenter::updateSaveData(SaveData_t* data)
{
    model->setSaveData(data);
}
SaveData_t settingPresenter::getSaveData()
{
    return model->getSaveData();
}
void settingPresenter::saveDataChanged(SaveData_t data)
{
    view.updateSaveDisplay(data);
}
SettingData settingPresenter::getSettingData()
{
    return model->getSettingData();
}
void settingPresenter::setSettingData(SettingData* data)
{
    model->setSettingData(data);
}
void settingPresenter::usartSendpresenter(const char* data)
{
    model->usartSend(data);
}
void settingPresenter::usartESPdataChanged(char* data)
{
    view.updateESPDisplay(data);
}
