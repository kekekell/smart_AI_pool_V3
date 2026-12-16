#include <gui/control_screen/controlView.hpp>

controlView::controlView()
{

}

void controlView::setupScreen()
{
    controlViewBase::setupScreen();
}

void controlView::tearDownScreen()
{
    controlViewBase::tearDownScreen();
}

void controlView::updateControlButtons(ContorlData* data)
{
    if (!data) return;
    Flocculant_Button.forceState(data->Flocculant);
    Backwash_Button.forceState(data->Backwash);
    Aeration_Button.forceState(data->Aeration);
    PH_Adjust_Button.forceState(data->PH_Adjust);
    Disinfection_Button.forceState(data->Disinfection);
    Reliefvalve_Button.forceState(data->Reliefvalve);
    Alarm_Button.forceState(data->Alarm);
    Beef_Button.forceState(data->Beef != 0);
    light_Button.forceState(data->Light);
    pump_Button.forceState(data->Pump);
}

void controlView::Flocculant_function()
{
    uint8_t state = Flocculant_Button.getState();
    Flocculant_Button.forceState(state);
    presenter->sendFlocculantCommand(state);
}

void controlView::Backwash_function()
{
    uint8_t state = Backwash_Button.getState();
    Backwash_Button.forceState(state);
    presenter->sendBackwashCommand(state);
}

void controlView::Aeration_function()
{
    uint8_t state = Aeration_Button.getState();
    Aeration_Button.forceState(state);
    presenter->sendAerationCommand(state);
}

void controlView::PH_Adjust_function()
{
    uint8_t state = PH_Adjust_Button.getState();
    PH_Adjust_Button.forceState(state);
    presenter->sendPH_AdjustCommand(state);
}

void controlView::Disinfection_function()
{
    uint8_t state = Disinfection_Button.getState();
    Disinfection_Button.forceState(state);
    presenter->sendDisinfectionCommand(state);
}

void controlView::Reliefvalue_function()
{
    uint8_t state = Reliefvalve_Button.getState();
    Reliefvalve_Button.forceState(state);
    presenter->sendReliefvalveCommand(state);
}
void controlView::Alarm_function()
{
    uint8_t state = Alarm_Button.getState();
    Alarm_Button.forceState(state);
    Beef_Button.forceState(state);
    light_Button.forceState(state);
    presenter->sendAlarmCommand(state);
  
}
void controlView::Beef_function()
{
    uint8_t state = Beef_Button.getState();
    Beef_Button.forceState(state);
    presenter->sendBeefCommand(state);
}
void controlView::Light_function()
{
    uint8_t state = light_Button.getState();
    light_Button.forceState(state);
    presenter->sendLightCommand(state);
}
void controlView::pump_function()
{
    uint8_t state = pump_Button.getState();
    pump_Button.forceState(state);
    presenter->sendPumpCommand(state);
}
void controlView::handleTickEvent(){
    tick_count++;
    if (tick_count >= 100) {
        tick_count = 0;
        presenter->refreshFromModel();
    }
    controlViewBase::handleTickEvent();
}
