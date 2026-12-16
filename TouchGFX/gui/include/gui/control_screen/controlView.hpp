#ifndef CONTROLVIEW_HPP
#define CONTROLVIEW_HPP

#include <gui_generated/control_screen/controlViewBase.hpp>
#include <gui/control_screen/controlPresenter.hpp>


class controlView : public controlViewBase
{
public:
    controlView();
    virtual ~controlView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void Flocculant_function();
    virtual void Backwash_function(); 
    virtual void Aeration_function();   
    virtual void PH_Adjust_function();  
    virtual void Disinfection_function(); 
    virtual void Reliefvalue_function();
    virtual void Alarm_function();    
    virtual void Beef_function();   
    virtual void Light_function();
    virtual void pump_function();
   virtual void handleTickEvent();
    
    void updateControlButtons(ContorlData* data);
    
protected:
uint8_t tick_count = 0;
};

#endif // CONTROLVIEW_HPP
