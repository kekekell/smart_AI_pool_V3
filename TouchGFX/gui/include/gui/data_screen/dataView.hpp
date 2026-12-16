#ifndef DATAVIEW_HPP
#define DATAVIEW_HPP

#include <gui_generated/data_screen/dataViewBase.hpp>
#include <gui/data_screen/dataPresenter.hpp>
#include <touchgfx/Bitmap.hpp>
#include "dcmi_ov2640.h"
#include "sd_storage.h"

extern "C" {
#include "cmsis_os2.h"

}
extern osMessageQueueId_t ImgNavHandleHandle;
extern osMessageQueueId_t JournalNavHandle;


class dataView : public dataViewBase
{
public:
    dataView();
    virtual ~dataView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();
    void updateWaterdata(waterdata* water_data);
    void updateTimedata(timedata* time_data);
    void displayLogData(const char* data);
    void snapChanged(uint8_t slot);
    void updateAIViewResult(float confidence, const char* label);

    virtual void imagenext_function();
    virtual void imagebefore_function();
    virtual void journalbefore_function();
    virtual void journalnext_function();
protected:
    void temp_page();
    void zhuodu_page();
    void tds_page();
    void ph_page();
    void yewei_page();
    void LogDataAddStr(const char* str);
    waterdata water_usedata;
    timedata time_data;
    uint8_t last_second;
    static const uint32_t TEXTBUF_SIZE = 4096;
    uint8_t* textBuf;
    int16_t scrollOffsetSum;

    uint16_t dynBitmapId1;
    uint16_t dynBitmapId2;

    static const uint16_t JOURNALTIME_SIZE = 20;
    touchgfx::Unicode::UnicodeChar journalTimeBuffer[JOURNALTIME_SIZE];

    static const uint16_t LAST_LABEL_SIZE = 20;
    char last_label[LAST_LABEL_SIZE];
    float last_confidence;
};

#endif // DATAVIEW_HPP
