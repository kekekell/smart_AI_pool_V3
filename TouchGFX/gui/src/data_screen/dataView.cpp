#include "touchgfx/Unicode.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <gui/data_screen/dataView.hpp>
#include "stm32h7xx_hal.h"    // for SCB_CleanInvalidateDCache_by_Addr

dataView::dataView()
    : textBuf(nullptr), scrollOffsetSum(0), last_second(0),
      dynBitmapId1(BITMAP_INVALID), dynBitmapId2(BITMAP_INVALID),
      journalTimeBuffer{0}, last_confidence(0)
{
    memset(&time_data, 0, sizeof(time_data));
    last_label[0] = '\0';
}

void dataView::setupScreen()
{
    dataViewBase::setupScreen();
    textBuf = (uint8_t*)malloc(TEXTBUF_SIZE);
    if (textBuf) memset(textBuf, 0, (size_t)TEXTBUF_SIZE);
    scrollOffsetSum = 0;

    journal_time.setWildcard(journalTimeBuffer);

    if (last_label[0] != '\0') {
        updateAIViewResult(last_confidence, last_label);
    }

    dynBitmapId1 = Bitmap::dynamicBitmapCreate(
        SNAPSHOT_WIDTH, SNAPSHOT_HEIGHT, Bitmap::RGB565);
    dynBitmapId2 = Bitmap::dynamicBitmapCreate(
        SNAPSHOT_WIDTH, SNAPSHOT_HEIGHT, Bitmap::RGB565);

    if (dynBitmapId2 == BITMAP_INVALID)
    {
        dynBitmapId2 = Bitmap::dynamicBitmapCreate(
            SNAPSHOT_WIDTH, SNAPSHOT_HEIGHT, Bitmap::RGB565);
    }

    uint16_t *bmp1 = (dynBitmapId1 != BITMAP_INVALID)
        ? (uint16_t *)Bitmap::dynamicBitmapGetAddress(dynBitmapId1) : nullptr;
    uint16_t *bmp2 = (dynBitmapId2 != BITMAP_INVALID)
        ? (uint16_t *)Bitmap::dynamicBitmapGetAddress(dynBitmapId2) : nullptr;

    if (bmp1)
    {
        ov2640_image1.setBitmap(Bitmap(dynBitmapId1));
        memset(bmp1, 0, (size_t)SNAPSHOT_SCALED_BYTES);
    }
    if (bmp2)
    {
        ov2640_image2.setBitmap(Bitmap(dynBitmapId2));
        memset(bmp2, 0, (size_t)SNAPSHOT_SCALED_BYTES);
    }

    if (bmp1 && g_snap1_ready)
    {
        SCB_InvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_SCALED1_ADDR,
                                      SNAPSHOT_SCALED_BYTES);
        memcpy(bmp1, (uint16_t *)SNAPSHOT_SCALED1_ADDR, SNAPSHOT_SCALED_BYTES);
        SCB_CleanInvalidateDCache_by_Addr((uint32_t *)bmp1,
                                           SNAPSHOT_SCALED_BYTES);
        ov2640_image1.invalidate();
        g_snap1_ready = 0;
    }
    if (bmp2 && g_snap2_ready)
    {
        SCB_InvalidateDCache_by_Addr((uint32_t *)SNAPSHOT_SCALED2_ADDR,
                                      SNAPSHOT_SCALED_BYTES);
        memcpy(bmp2, (uint16_t *)SNAPSHOT_SCALED2_ADDR, SNAPSHOT_SCALED_BYTES);
        SCB_CleanInvalidateDCache_by_Addr((uint32_t *)bmp2,
                                           SNAPSHOT_SCALED_BYTES);
        ov2640_image2.invalidate();
        g_snap2_ready = 0;
    }
}

void dataView::imagenext_function()
{
    static uint32_t last_tick = 0;
    if (HAL_GetTick() - last_tick < 300) return;
    last_tick = HAL_GetTick();

    uint8_t cmd = IMG_CMD_NEXT;
    osMessageQueuePut(ImgNavHandleHandle, &cmd, 0, 0);
}
void dataView::imagebefore_function()
{
    static uint32_t last_tick = 0;
    if (HAL_GetTick() - last_tick < 300) return;
    last_tick = HAL_GetTick();

    uint8_t cmd = IMG_CMD_PREV;
    osMessageQueuePut(ImgNavHandleHandle, &cmd, 0, 0);
}
void dataView::updateWaterdata(waterdata* water_data)
{
   water_usedata = *water_data;
}

void dataView::updateTimedata(timedata* time_data)
{
    this->time_data = *time_data;
}

void dataView::updateAIViewResult(float confidence, const char* label)
{
    if (strcmp(label, "clean") == 0) return;

    strncpy(last_label, label, LAST_LABEL_SIZE - 1);
    last_label[LAST_LABEL_SIZE - 1] = '\0';
    last_confidence = confidence;

    Unicode::snprintf(AIView_timeBuffer, AIVIEW_TIME_SIZE, "%02d:%02d:%02d",
        time_data.hour, time_data.minute, time_data.second);
    AIView_time.invalidate();

    const char* cn_label = "未知";
    if (strcmp(label, "black") == 0)      cn_label = "黑水";
    else if (strcmp(label, "foam") == 0)    cn_label = "泡沫";
    else if (strcmp(label, "something") == 0) cn_label = "异物";

    char buf[AIVIEW_ANALYSIS_SIZE];
    snprintf(buf, sizeof(buf), "%s(%.1f%%)", cn_label, confidence * 100.0f);
    Unicode::fromUTF8((const uint8_t*)buf, AIView_AnalysisBuffer, AIVIEW_ANALYSIS_SIZE);
    AIView_Analysis.invalidate();
}

void dataView::displayLogData(const char* data)
{
    if (textBuf) memset(textBuf, 0, (size_t)TEXTBUF_SIZE);
    scrollOffsetSum = 0;
    scrollableContainer1.doScroll(0, 4000);

    {
        char tbuf[20];
        if (g_log_page_index == 0) {
            snprintf(tbuf, sizeof(tbuf), "LIVE");
        } else {
            snprintf(tbuf, sizeof(tbuf), "Page %d", (int)g_log_page_index);
        }
        Unicode::fromUTF8((const uint8_t*)tbuf, journalTimeBuffer, JOURNALTIME_SIZE);
        journal_time.invalidate();
    }
    LogDataAddStr(data);
}

void dataView::tearDownScreen()
{
    if (textBuf) { free(textBuf); textBuf = nullptr; }

    if (dynBitmapId1 != BITMAP_INVALID) Bitmap::dynamicBitmapDelete(dynBitmapId1);
    if (dynBitmapId2 != BITMAP_INVALID) Bitmap::dynamicBitmapDelete(dynBitmapId2);
    dynBitmapId1 = dynBitmapId2 = BITMAP_INVALID;

    dataViewBase::tearDownScreen();
}

void dataView::LogDataAddStr(const char* str)
{
    if (!textBuf || !str || !str[0]) return;

    int16_t textHeight = LogData.getHeight();
    int16_t nowTextH = LogData.getTextHeight();
    int16_t scrollH = scrollableContainer1.getHeight();

    if (nowTextH > textHeight) {
        if (textBuf) memset(textBuf, 0, (size_t)TEXTBUF_SIZE);
        scrollOffsetSum = 0;
        scrollableContainer1.doScroll(0, 4000);
        nowTextH = 0;
    }

    if (nowTextH > scrollH + scrollOffsetSum) {
        int16_t delta = nowTextH - (scrollH + scrollOffsetSum);
        scrollOffsetSum += delta;
        scrollableContainer1.doScroll(0, -delta);
    }

    uint32_t curLen = strlen((char*)textBuf);
    uint32_t addLen = strlen(str);
    if (curLen + addLen < TEXTBUF_SIZE - 1) {
        memcpy(textBuf + curLen, str, addLen);
        textBuf[curLen + addLen] = '\0';
    } else {
        if (textBuf) memset(textBuf, 0, (size_t)TEXTBUF_SIZE);
        uint32_t copyLen = (addLen < TEXTBUF_SIZE - 1) ? addLen : TEXTBUF_SIZE - 2;
        memcpy(textBuf, str, copyLen);
        textBuf[copyLen] = '\0';
    }

    Unicode::fromUTF8(textBuf, LogDataBuffer, LOGDATA_SIZE);
    LogData.setWideTextAction(WIDE_TEXT_CHARWRAP);
    LogData.invalidate();
}
void dataView::journalbefore_function()
{
    static uint32_t last_tick = 0;
    if (HAL_GetTick() - last_tick < 300) return;
    last_tick = HAL_GetTick();

    uint8_t cmd = IMG_CMD_PREV;
    osMessageQueuePut(JournalNavHandle, &cmd, 0, 0);
}
void dataView::journalnext_function()
{
    static uint32_t last_tick = 0;
    if (HAL_GetTick() - last_tick < 300) return;
    last_tick = HAL_GetTick();

    uint8_t cmd = IMG_CMD_NEXT;
    osMessageQueuePut(JournalNavHandle, &cmd, 0, 0);
}
void dataView::temp_page()
{
    touchgfx::Unicode::snprintfFloat(tempBuffer, TEMP_SIZE,"%f", water_usedata.temp);
    temp.invalidate();
    touchgfx::Unicode::snprintfFloat(tempmaxBuffer, TEMP_SIZE,"%f", water_usedata.tempmax);
    tempmax.invalidate();
    touchgfx::Unicode::snprintfFloat(tempminBuffer, TEMP_SIZE,"%f", water_usedata.tempmin);
    tempmin.invalidate();
    touchgfx::Unicode::snprintfFloat(templeastBuffer, TEMP_SIZE,"%f", water_usedata.tempavg);
    templeast.invalidate();

    temp_graph.addDataPoint(water_usedata.temp);
}
void dataView::zhuodu_page()
{
    touchgfx::Unicode::snprintfFloat(zhuoduBuffer, ZHUODU_SIZE,"%f", water_usedata.zhuodu);
    zhuodu.invalidate();
    touchgfx::Unicode::snprintfFloat(zhuodumaxBuffer, ZHUODUMAX_SIZE,"%f", water_usedata.zhuodumax);
    zhuodumax.invalidate();
    touchgfx::Unicode::snprintfFloat(zhuoduminBuffer, ZHUODUMIN_SIZE,"%f", water_usedata.zhuodumin);
    zhuodumin.invalidate();
    touchgfx::Unicode::snprintfFloat(zhuoduavgBuffer, ZHUODUAVG_SIZE,"%f", water_usedata.zhuoduavg);
    zhuoduavg.invalidate();
   zhuodu_graph.addDataPoint(water_usedata.zhuodu);
}
void dataView::tds_page()
{
    touchgfx::Unicode::snprintfFloat(tdsBuffer, TDS_SIZE,"%f", water_usedata.TDS);
    tds.invalidate();
    touchgfx::Unicode::snprintfFloat(tdsmaxBuffer, TDSMAX_SIZE,"%f", water_usedata.TDSmax);
    tdsmax.invalidate();
    touchgfx::Unicode::snprintfFloat(tdsminBuffer, TDSMIN_SIZE,"%f", water_usedata.TDSmin);
    tdsmin.invalidate();
    touchgfx::Unicode::snprintfFloat(tdsavgBuffer, TDSAVG_SIZE,"%f", water_usedata.TDSavg);
    tdsavg.invalidate();

    tds_graph.addDataPoint(water_usedata.TDS);
}
void dataView::ph_page()
{
    touchgfx::Unicode::snprintfFloat(phBuffer, PH_SIZE,"%f", water_usedata.PH);
    ph.invalidate();
    touchgfx::Unicode::snprintfFloat(phmaxBuffer, PH_SIZE,"%f", water_usedata.PHmax);
    phmax.invalidate();
    touchgfx::Unicode::snprintfFloat(phminBuffer, PH_SIZE,"%f", water_usedata.PHmin);
    phmin.invalidate();
    touchgfx::Unicode::snprintfFloat(phavgBuffer, PH_SIZE,"%f", water_usedata.PHavg);
    phavg.invalidate();
    ph_graph.addDataPoint(water_usedata.PH);
}

void dataView::yewei_page()
{
    touchgfx::Unicode::snprintfFloat(yeweiBuffer, YEWEI_SIZE,"%f", water_usedata.yewei);
    yewei.invalidate();
    touchgfx::Unicode::snprintfFloat(yeweimaxBuffer, YEWEIMAX_SIZE,"%f", water_usedata.yeweimax);
    yeweimax.invalidate();
    touchgfx::Unicode::snprintfFloat(yeweiminBuffer, YEWEIMIN_SIZE,"%f", water_usedata.yeweimin);
    yeweimin.invalidate();
    touchgfx::Unicode::snprintfFloat(yeweiavgBuffer, YEWEIAVG_SIZE,"%f", water_usedata.yeweiavg);
    yeweiavg.invalidate();  
    yewei_graph.addDataPoint(water_usedata.yewei);
}

static bool recreateBitmap(uint16_t& id, touchgfx::Image& img)
{
    if (id != BITMAP_INVALID) return true;
    id = Bitmap::dynamicBitmapCreate(SNAPSHOT_WIDTH, SNAPSHOT_HEIGHT, Bitmap::RGB565);
    if (id == BITMAP_INVALID) return false;
    img.setBitmap(Bitmap(id));
    return true;
}

void dataView::snapChanged(uint8_t slot)
{
    uint16_t *bmp;
    uint32_t src;
    touchgfx::Image *img;

    if (slot == 1) {
        if (!recreateBitmap(dynBitmapId1, ov2640_image1)) return;
        bmp = (uint16_t *)Bitmap::dynamicBitmapGetAddress(dynBitmapId1);
        src = SNAPSHOT_SCALED1_ADDR;
        img = &ov2640_image1;
    } else if (slot == 2) {
        if (!recreateBitmap(dynBitmapId2, ov2640_image2)) return;
        bmp = (uint16_t *)Bitmap::dynamicBitmapGetAddress(dynBitmapId2);
        src = SNAPSHOT_SCALED2_ADDR;
        img = &ov2640_image2;
    } else {
        return;
    }

    SCB_InvalidateDCache_by_Addr((uint32_t *)src, SNAPSHOT_SCALED_BYTES);
    memcpy(bmp, (uint16_t *)src, SNAPSHOT_SCALED_BYTES);
    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)bmp, SNAPSHOT_SCALED_BYTES);
    img->invalidate();

    if (slot == 1) {
        char buf[IMAGE1_TIME_SIZE];
        if (g_image_time_info.valid) {
            snprintf(buf, sizeof(buf), "%lu.%02d:%02d:%02d",
                (unsigned long)g_image_time_info.sequence,
                g_image_time_info.hour,
                g_image_time_info.minute,
                g_image_time_info.second);
        } else {
            snprintf(buf, sizeof(buf), "LIVE");
        }
        Unicode::fromUTF8((const uint8_t*)buf, image1_timeBuffer, IMAGE1_TIME_SIZE);
        image1_time.invalidate();
    }
}

void dataView::handleTickEvent()
{
    if (time_data.second == last_second) return;
    last_second = time_data.second;

    
    temp_page(); 
    zhuodu_page(); 
    tds_page(); 
    ph_page(); 
    yewei_page(); 
}