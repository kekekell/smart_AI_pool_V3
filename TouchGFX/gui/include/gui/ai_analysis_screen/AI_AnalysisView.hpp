#ifndef AI_ANALYSISVIEW_HPP
#define AI_ANALYSISVIEW_HPP

#include <gui_generated/ai_analysis_screen/AI_AnalysisViewBase.hpp>
#include <gui/ai_analysis_screen/AI_AnalysisPresenter.hpp>

class AI_AnalysisView : public AI_AnalysisViewBase
{
public:
    AI_AnalysisView();
    virtual ~AI_AnalysisView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();
    virtual void analysis_function();
    virtual void Accept_function();
    void updateAIAnalysis();
    void updateusartrxdata(char* data);
    char usarttrxdata[512];
    void refreshDisplay();
    void clearAIText();
protected:
    void usartSend(const char* data);
    int16_t scrollOffsetSum;
};

#endif // AI_ANALYSISVIEW_HPP
