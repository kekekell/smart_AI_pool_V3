#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include "Data_mit.h"

#include <gui/model/Model.hpp>

class ModelListener
{
public:
    ModelListener() : model(0) {}
    
    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }
    virtual void notifyDataChanged(waterdata water_data, alarmdata alarm_data)
    {
        // default implementation does nothing
    }
    virtual void dataviewChanged(waterdata water_data)
    {
        // default implementation does nothing
    }
    virtual void timemainChanged(timedata time_data)
    {
        // default implementation does nothing
    }
    virtual void usartrxdataChanged(char* data)
    {
        // default implementation does nothing
    }
    virtual void usartAIslmdataChanged(char* data)
    {
        // default implementation does nothing
    }
    virtual void usartAIpagedataChanged(char* data)
    {
        // default implementation does nothing
    }
    virtual void usartESPdataChanged(char* data)
    {
        // default implementation does nothing
    }
    virtual void logdataChanged(char* data)
    {
        // default implementation does nothing
    }
    virtual void saveDataChanged(SaveData_t data)
    {
        // default implementation does nothing
    }
    virtual void aiPageDataChanged(AI_PageData data)
    {
        // default implementation does nothing
    }
    virtual void settingDataChanged(SettingData data)
    {
        // default implementation does nothing
    }
    virtual void aiAlarmChanged(char* report, char* action, uint8_t alarm_on, uint8_t mode)
    {
        // default implementation does nothing
    }
    virtual void contorlDataChanged(ContorlData data)
    {
        // default implementation does nothing
    }
    virtual void liutiDataChanged(liutidata data)
    {
        // default implementation does nothing
    }
    virtual void aiViewResultChanged(float confidence, const char* label)
    {
        // default implementation does nothing
    }
    virtual void snapChanged(uint8_t slot)
    {
    }

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
