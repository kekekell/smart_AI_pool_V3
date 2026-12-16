

#include "texts/TextKeysAndLanguages.hpp"
#include <cstdio>
#include <gui/start_screen/startView.hpp>
static touchgfx::Unicode::UnicodeChar progessbuffer[10]={0};
startView::startView()
{

}

void startView::setupScreen()
{
   
    startViewBase::setupScreen();
     tickCounter = 0;
     tick_flag = 0;
    boxProgress1.getRange(boxProgress1Min, boxProgress1Max);
    
}

void startView::tearDownScreen()
{
    startViewBase::tearDownScreen();
}

void startView::updateProgress(uint16_t tick)
{
   
    if (tick % (boxProgress1Max + 2) != 0 && tick_flag == 0)
    {
        boxProgress1.setValue(tick % (boxProgress1Max + 2));
  // 1. 格式化字符串，将percent填入通配符<value>的位置
 
    Unicode::snprintf(progessbuffer, 10, "%d", tick % (boxProgress1Max + 2));
   // this->progessAddStr(progessbuffer, sizeof(progessbuffer));
    progess.setWildcard(progessbuffer);
    progess.invalidate();
    
    }else {
    application().gotomainScreenSlideTransitionEast();
     tick_flag = 1;
    }
       
}
// void startView::progessAddStr(uint8_t* str, uint32_t len)
// {
//     Unicode::fromUTF8(str, progessbuffer, len);
//     progess.invalidate();
// }
void startView::updateIndex(uint16_t tick){

}

void startView::handleTickEvent()
{
    tickCounter++; 
    updateIndex(tickCounter);
    updateProgress(tickCounter);
   
}


