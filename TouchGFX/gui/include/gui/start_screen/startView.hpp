
#ifndef STARTVIEW_HPP
#define STARTVIEW_HPP

#include <cstdint>
#include <gui_generated/start_screen/startViewBase.hpp>
#include <gui/start_screen/startPresenter.hpp>


class startView : public startViewBase
{
public:
    startView();
    virtual ~startView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();
     
    void changeTomain();
 
    void updateProgress(uint16_t tick);
    void updateIndex(uint16_t tick);
protected:
    uint16_t tickCounter;
    uint8_t tick_flag;
    int boxProgress1Max;
    int boxProgress1Min;

};

#endif // STARTVIEW_HPP
