#include <gui/ai_analysis_screen/AI_AnalysisView.hpp>
#include <gui/ai_analysis_screen/AI_AnalysisPresenter.hpp>

AI_AnalysisPresenter::AI_AnalysisPresenter(AI_AnalysisView& v)
    : view(v)
{

}

void AI_AnalysisPresenter::activate()
{

}

void AI_AnalysisPresenter::deactivate()
{

}

void AI_AnalysisPresenter::usartSendpresenter(const char* data)
{
  model->usartSend(data);
}
void AI_AnalysisPresenter::triggerAIAnalysis()
{
    model->triggerAnalysis();
}
void AI_AnalysisPresenter::triggerAccept()
{
    model->triggerRespAccept();
}
void AI_AnalysisPresenter::usartrxdataChanged(char* data)
{
    view.updateusartrxdata(data);
}

void AI_AnalysisPresenter::usartrxdataFind(char* data)
{
    view.updateAIAnalysis();
}
void AI_AnalysisPresenter::appendToModelText(const char* str)
{
    model->appendAIAnalysisText(str);
}
const uint8_t* AI_AnalysisPresenter::getModelTextBuf()
{
    return model->getAIAnalysisTextBuf();
}
void AI_AnalysisPresenter::clearModelText()
{
    model->clearAIAnalysisText();
}
