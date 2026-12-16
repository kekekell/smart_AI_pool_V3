#ifndef CONTROLPRESENTER_HPP
#define CONTROLPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>


using namespace touchgfx;

class controlView;

class controlPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    controlPresenter(controlView& v);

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

    virtual ~controlPresenter() {}

    virtual void contorlDataChanged(ContorlData data);

    void sendFlocculantCommand(uint8_t state);
    void sendBackwashCommand(uint8_t state);
    void sendAerationCommand(uint8_t state);
    void sendPH_AdjustCommand(uint8_t state);
    void sendDisinfectionCommand(uint8_t state);
    void sendReliefvalveCommand(uint8_t state);
    void sendAlarmCommand(uint8_t state);
    void sendBeefCommand(uint8_t state);
    void sendLightCommand(uint8_t state);
    void sendPumpCommand(uint8_t state);
    void refreshFromModel();

private:
    controlPresenter();

    controlView& view;
};

#endif // CONTROLPRESENTER_HPP
