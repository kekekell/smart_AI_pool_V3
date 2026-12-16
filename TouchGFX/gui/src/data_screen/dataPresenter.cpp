#include <gui/data_screen/dataView.hpp>
#include <gui/data_screen/dataPresenter.hpp>

dataPresenter::dataPresenter(dataView& v)
    : view(v)
{

}

void dataPresenter::activate()
{

}

void dataPresenter::deactivate()
{

}

void dataPresenter::dataviewChanged(waterdata water_data)
{
    view.updateWaterdata(&water_data);
}

void dataPresenter::timemainChanged(timedata time_data)
{
    view.updateTimedata(&time_data);
}

void dataPresenter::logdataChanged(char* data)
{
    view.displayLogData(data);
}

void dataPresenter::snapChanged(uint8_t slot)
{
    view.snapChanged(slot);
}

void dataPresenter::aiViewResultChanged(float confidence, const char* label)
{
    view.updateAIViewResult(confidence, label);
}
