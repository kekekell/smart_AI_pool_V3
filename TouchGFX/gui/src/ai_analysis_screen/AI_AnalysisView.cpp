#include "touchgfx/Unicode.hpp"
#include "touchgfx/hal/Types.hpp"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <gui/ai_analysis_screen/AI_AnalysisView.hpp>

AI_AnalysisView::AI_AnalysisView() : scrollOffsetSum(0)
{
    memset(usarttrxdata, 0, sizeof(usarttrxdata));
}
void AI_AnalysisView::setupScreen()
{
    AI_AnalysisViewBase::setupScreen();
    scrollOffsetSum = 0;
    refreshDisplay();
    usartSend("API:开发者：用户进入AI分析界面，打个招呼\r\n");
}

void AI_AnalysisView::tearDownScreen()
{
    AI_AnalysisViewBase::tearDownScreen();
}
void AI_AnalysisView::usartSend(const char* data)
{
    presenter->usartSendpresenter(data);
}
void AI_AnalysisView::refreshDisplay()
{
    const uint8_t* buf = presenter->getModelTextBuf();
    if (!buf || !buf[0]) return;

    Unicode::fromUTF8(buf, ai_AnalysisBuffer, AI_ANALYSIS_SIZE);
    ai_Analysis.setWideTextAction(WIDE_TEXT_CHARWRAP);
    ai_Analysis.invalidate();

    int16_t nowTextH = ai_Analysis.getTextHeight();
    int16_t scrollH = scrollableContainer1.getHeight();

    if (nowTextH > scrollH) {
        int16_t targetOffset = nowTextH - scrollH;
        int16_t delta = targetOffset - scrollOffsetSum;
        if (delta > 0) {
            scrollOffsetSum = targetOffset;
            scrollableContainer1.doScroll(0, -delta);
        }
    }
}
void AI_AnalysisView::updateAIAnalysis()
{
    if (usarttrxdata[0]) {
        usarttrxdata[0] = '\0';
        refreshDisplay();
    }
}
void AI_AnalysisView::updateusartrxdata(char* data)
{
    strncpy(usarttrxdata, data, sizeof(usarttrxdata) - 1);
    usarttrxdata[sizeof(usarttrxdata) - 1] = '\0';
}
void AI_AnalysisView::handleTickEvent()
{
    updateAIAnalysis();
}
void AI_AnalysisView::analysis_function()
{
    presenter->triggerAIAnalysis();
    presenter->appendToModelText("\n[系统] 正在分析日志数据，请稍候...\n");
    refreshDisplay();
}
void AI_AnalysisView::Accept_function()
{
    presenter->triggerAccept();
    presenter->appendToModelText("\n[系统] 已采纳，正在执行指令...\n");
    refreshDisplay();
}
void AI_AnalysisView::clearAIText()
{
    presenter->clearModelText();
    scrollOffsetSum = 0;
    scrollableContainer1.doScroll(0, 4000);
    memset(ai_AnalysisBuffer, 0, AI_ANALYSIS_SIZE * sizeof(touchgfx::Unicode::UnicodeChar));
    ai_Analysis.invalidate();
}
