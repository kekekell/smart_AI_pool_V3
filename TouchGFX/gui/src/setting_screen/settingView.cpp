#include <gui/setting_screen/settingView.hpp>
#include <touchgfx/Unicode.hpp>

settingView::settingView()
{

}

void settingView::setupScreen()
{
    settingViewBase::setupScreen();
    memset(&setting_data, 0, sizeof(SettingData));
    updateSaveDisplay(presenter->getSaveData());
    loadAISetting();
}

void settingView::tearDownScreen()
{
    settingViewBase::tearDownScreen();
}



//Flash的地址管理记得搞！！！！



void settingView::tempminup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.temp_min += 1;
    Unicode::snprintfFloat(temp_minBuffer, TEMP_MIN_SIZE, "%.2f", save_data.temp_min);
    presenter->updateSaveData(&save_data);
    temp_min.invalidate();
}
void settingView::tempmindown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.temp_min -= 1;
    Unicode::snprintfFloat(temp_minBuffer, TEMP_MIN_SIZE, "%.2f", save_data.temp_min);
    presenter->updateSaveData(&save_data);
    temp_min.invalidate();
}



void settingView::tempmaxdown_function()
{
  SaveData_t save_data = presenter->getSaveData();
    save_data.temp_max -= 1;
    Unicode::snprintfFloat(temp_maxBuffer, TEMP_MAX_SIZE, "%.2f", save_data.temp_max);
    presenter->updateSaveData(&save_data);
    temp_max.invalidate();
}

void settingView::tempmaxup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.temp_max += 1;
    Unicode::snprintfFloat(temp_maxBuffer, TEMP_MAX_SIZE, "%.2f", save_data.temp_max);
    presenter->updateSaveData(&save_data);
    temp_max.invalidate();
}

void settingView::zhuoduminup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.zhuodu_min += 5;
    Unicode::snprintfFloat(zhuodu_minBuffer, ZHUODU_MIN_SIZE, "%.2f", save_data.zhuodu_min);
    presenter->updateSaveData(&save_data);
    zhuodu_min.invalidate();
}

void settingView::zhuodumindown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.zhuodu_min -= 5;
    Unicode::snprintfFloat(zhuodu_minBuffer, ZHUODU_MIN_SIZE, "%.2f", save_data.zhuodu_min);
    presenter->updateSaveData(&save_data);
    zhuodu_min.invalidate();
}

void settingView::zhuodumaxup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.zhuodu_max += 5;
    Unicode::snprintfFloat(zhuodu_maxBuffer, ZHUODU_MAX_SIZE, "%.2f", save_data.zhuodu_max);
    presenter->updateSaveData(&save_data);
    zhuodu_max.invalidate();
}

void settingView::zhuodumaxdown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.zhuodu_max -= 5;
    Unicode::snprintfFloat(zhuodu_maxBuffer, ZHUODU_MAX_SIZE, "%.2f", save_data.zhuodu_max);
    presenter->updateSaveData(&save_data);
    zhuodu_max.invalidate();
}

void settingView::phminup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.ph_min += 1;
    Unicode::snprintfFloat(ph_minBuffer, PH_MIN_SIZE, "%.2f", save_data.ph_min);
    presenter->updateSaveData(&save_data);
    ph_min.invalidate();
}

void settingView::phmindown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.ph_min -= 1;
    Unicode::snprintfFloat(ph_minBuffer, PH_MIN_SIZE, "%.2f", save_data.ph_min);
    presenter->updateSaveData(&save_data);
    ph_min.invalidate();
}

void settingView::phmaxup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.ph_max += 1;
    Unicode::snprintfFloat(ph_maxBuffer, PH_MAX_SIZE, "%.2f", save_data.ph_max);
    presenter->updateSaveData(&save_data);
    ph_max.invalidate();
}

void settingView::phmaxdown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.ph_max -= 1;
    Unicode::snprintfFloat(ph_maxBuffer, PH_MAX_SIZE, "%.2f", save_data.ph_max);
    presenter->updateSaveData(&save_data);
    ph_max.invalidate();
}

void settingView::tdsminup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.tds_min += 10;
    Unicode::snprintfFloat(tds_minBuffer, TDS_MIN_SIZE, "%.2f", save_data.tds_min);
    presenter->updateSaveData(&save_data);
    tds_min.invalidate();
}

void settingView::tdsmindown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.tds_min -= 10;
    Unicode::snprintfFloat(tds_minBuffer, TDS_MIN_SIZE, "%.2f", save_data.tds_min);
    presenter->updateSaveData(&save_data);
    tds_min.invalidate();
}

void settingView::tdsmaxup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.tds_max += 10;
    Unicode::snprintfFloat(tds_maxBuffer, TDS_MAX_SIZE, "%.2f", save_data.tds_max);
    presenter->updateSaveData(&save_data);
    tds_max.invalidate();
}

void settingView::tdsmaxdown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.tds_max -= 10;
    Unicode::snprintfFloat(tds_maxBuffer, TDS_MAX_SIZE, "%.2f", save_data.tds_max);
    presenter->updateSaveData(&save_data);
    tds_max.invalidate();
}

void settingView::yeweiminup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.yewei_min += 1;
    Unicode::snprintfFloat(yewei_minBuffer, YEWEI_MIN_SIZE, "%.2f", save_data.yewei_min);
    presenter->updateSaveData(&save_data);
    yewei_min.invalidate();
}

void settingView::yeweimindown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.yewei_min -= 1;
    Unicode::snprintfFloat(yewei_minBuffer, YEWEI_MIN_SIZE, "%.2f", save_data.yewei_min);
    presenter->updateSaveData(&save_data);
    yewei_min.invalidate();
}

void settingView::yeweimaxup_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.yewei_max += 1;
    Unicode::snprintfFloat(yewei_maxBuffer, YEWEI_MAX_SIZE, "%.2f", save_data.yewei_max);
    presenter->updateSaveData(&save_data);
    yewei_max.invalidate();
}

void settingView::yeweimaxdown_function()
{
    SaveData_t save_data = presenter->getSaveData();
    save_data.yewei_max -= 1;
    Unicode::snprintfFloat(yewei_maxBuffer, YEWEI_MAX_SIZE, "%.2f", save_data.yewei_max);
    presenter->updateSaveData(&save_data);
    yewei_max.invalidate();
}   
void settingView::updateSaveDisplay(SaveData_t data)
{
    Unicode::snprintfFloat(temp_minBuffer,    TEMP_MIN_SIZE,    "%.2f", data.temp_min);
    Unicode::snprintfFloat(temp_maxBuffer,    TEMP_MAX_SIZE,    "%.2f", data.temp_max);
    Unicode::snprintfFloat(zhuodu_minBuffer,  ZHUODU_MIN_SIZE,  "%.2f", data.zhuodu_min);
    Unicode::snprintfFloat(zhuodu_maxBuffer,  ZHUODU_MAX_SIZE,  "%.2f", data.zhuodu_max);
    Unicode::snprintfFloat(ph_minBuffer,      PH_MIN_SIZE,      "%.2f", data.ph_min);
    Unicode::snprintfFloat(ph_maxBuffer,      PH_MAX_SIZE,      "%.2f", data.ph_max);
    Unicode::snprintfFloat(tds_minBuffer,     TDS_MIN_SIZE,     "%.2f", data.tds_min);
    Unicode::snprintfFloat(tds_maxBuffer,     TDS_MAX_SIZE,     "%.2f", data.tds_max);
    Unicode::snprintfFloat(yewei_minBuffer,   YEWEI_MIN_SIZE,   "%.2f", data.yewei_min);
    Unicode::snprintfFloat(yewei_maxBuffer,   YEWEI_MAX_SIZE,   "%.2f", data.yewei_max);
    temp_min.invalidate();    temp_max.invalidate();
    zhuodu_min.invalidate();  zhuodu_max.invalidate();
    ph_min.invalidate();      ph_max.invalidate();
    tds_min.invalidate();     tds_max.invalidate();
    yewei_min.invalidate();   yewei_max.invalidate();
}

void settingView::AIDisable_function(){
    setting_data.AI_control = 0;
    presenter->setSettingData(&setting_data);
}
void settingView::AIautoself_function(){
    setting_data.AI_control = 1;
    presenter->setSettingData(&setting_data);
}
void settingView::AIauto_function(){
    setting_data.AI_control = 2;
    presenter->setSettingData(&setting_data);
}

//AI设置有问题，需要修改
void settingView::AISmlAnb_function(){
    setting_data.AI_Trigger = 0;
    presenter->setSettingData(&setting_data);
}
void settingView::AISmlTime_function(){
    setting_data.AI_Trigger = 1;
    presenter->setSettingData(&setting_data);
}
void settingView::AISml10s_function(){
    setting_data.AI_Trigger_Interval = 10;
    presenter->setSettingData(&setting_data);
}
void settingView::AISml30s_function(){
    setting_data.AI_Trigger_Interval = 30;
    presenter->setSettingData(&setting_data);
}
void settingView::AISml1min_function(){
    setting_data.AI_Trigger_Interval = 60;
    presenter->setSettingData(&setting_data);
}
void settingView::AIpage10s_function(){
    setting_data.AI_Page_Interval = 10;
    presenter->setSettingData(&setting_data);
}
void settingView::AIpage30s_function(){
    setting_data.AI_Page_Interval = 30;
    presenter->setSettingData(&setting_data);
}
void settingView::AIpage1min_function(){
    setting_data.AI_Page_Interval = 60;
    presenter->setSettingData(&setting_data);
}

void settingView::loadAISetting(){
    setting_data = presenter->getSettingData();

    switch (setting_data.AI_control) {
        case 0: AIDisable_Button.setSelected(true); break;
        case 1: AIautoself_botton.setSelected(true); break;
        case 2: AIauto_botton.setSelected(true); break;
    }

    if (setting_data.AI_Trigger == 0) {
        AISmlAnb_Button.setSelected(true);
    } else {
        AISmlTime_Button.setSelected(true);
    }

    switch (setting_data.AI_Trigger_Interval) {
        case 10: AISml10s_Button.setSelected(true); break;
        case 30: AISml30s_Button.setSelected(true); break;
        case 60: AISml1min_Button.setSelected(true); break;
        default: AISml10s_Button.setSelected(true); break;
    }

    switch (setting_data.AI_Page_Interval) {
        case 10: AIpage10s_Button.setSelected(true); break;
        case 30: AIpage30s_Button.setSelected(true); break;
        case 60: AIpage1min_Button.setSelected(true); break;
        default: AIpage10s_Button.setSelected(true); break;
    }

    SPI_Button.forceState(setting_data.SPI_enable != 0);
}
void settingView::SPISwitch_function(){
    setting_data.SPI_enable = SPI_Button.getState() ? 1 : 0;
    presenter->setSettingData(&setting_data);
}
void settingView::usartSend(const char* data)
{
    presenter->usartSendpresenter(data);
}
void settingView::wifiDef_function(){
    usartSend("wifi:vivo S18:57688785");
}
void settingView::updateESPDisplay(char* data)
{
    Unicode::fromUTF8((const uint8_t*)data, ESP_UsartBuffer, ESP_USART_SIZE);
    ESP_Usart.setWideTextAction(WIDE_TEXT_CHARWRAP);
    ESP_Usart.invalidate();
}
