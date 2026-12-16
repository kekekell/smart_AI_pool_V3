#include <gui/control_screen/controlView.hpp>
#include <gui/control_screen/controlPresenter.hpp>

controlPresenter::controlPresenter(controlView& v)
    : view(v)
{

}

void controlPresenter::activate()
{
    view.updateControlButtons(&model->currentContorl_data);
}

void controlPresenter::deactivate()
{

}

void controlPresenter::contorlDataChanged(ContorlData data)
{
    view.updateControlButtons(&data);
}

void controlPresenter::sendFlocculantCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Flocculant_On : CMD_Flocculant_Off);
}

void controlPresenter::sendBackwashCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Backwash_On : CMD_Backwash_Off);
}

void controlPresenter::sendAerationCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Aeration_On : CMD_Aeration_Off);
}

void controlPresenter::sendPH_AdjustCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_PH_Adjust_On : CMD_PH_Adjust_Off);
}

void controlPresenter::sendDisinfectionCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Disinfection_On : CMD_Disinfection_Off);
}

void controlPresenter::sendReliefvalveCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Reliefvalve_On : CMD_Reliefvalve_Off);
}

void controlPresenter::sendAlarmCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Alarm_On : CMD_Alarm_Off);
}

void controlPresenter::sendBeefCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Beef_One : CMD_Beef_Off);
}

void controlPresenter::sendLightCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Light_On : CMD_Light_Off);
}

void controlPresenter::sendPumpCommand(uint8_t state)
{
    model->sendControlCommand(state ? CMD_Pump_On : CMD_Pump_Off);
}

void controlPresenter::refreshFromModel()
{
    view.updateControlButtons(&model->currentContorl_data);
}
