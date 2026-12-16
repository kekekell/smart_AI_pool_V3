#ifndef DATAPRESENTER_HPP
#define DATAPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class dataView;

class dataPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    dataPresenter(dataView& v);

    virtual void activate();
    virtual void deactivate();
    virtual ~dataPresenter() {}

    virtual void dataviewChanged(waterdata water_data);
    virtual void timemainChanged(timedata time_data);
    virtual void logdataChanged(char* data);
    virtual void snapChanged(uint8_t slot);
    virtual void aiViewResultChanged(float confidence, const char* label);

private:
    dataPresenter();

    dataView& view;
};

#endif // DATAPRESENTER_HPP
