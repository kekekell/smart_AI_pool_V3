#ifndef AI_ANALYSISPRESENTER_HPP
#define AI_ANALYSISPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class AI_AnalysisView;

class AI_AnalysisPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    AI_AnalysisPresenter(AI_AnalysisView& v);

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

    virtual ~AI_AnalysisPresenter() {}
    void usartSendpresenter(const char* data);
    void triggerAIAnalysis();
    void triggerAccept();
    virtual void usartrxdataChanged(char* data);
    void usartrxdataFind(char* data);
    void appendToModelText(const char* str);
    const uint8_t* getModelTextBuf();
    void clearModelText();
private:
    AI_AnalysisPresenter();

    AI_AnalysisView& view;
};

#endif // AI_ANALYSISPRESENTER_HPP
