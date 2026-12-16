#include "yewei.h"

float Yewei_GetData(uint16_t ADC_Value)
{
    float YEWEI_DAT;
    YEWEI_DAT = (ADC_Value / 4096.0f) * 3.3f;
    YEWEI_DAT = YEWEI_MAX_MM * (1.0f - YEWEI_DAT / 3.3f) / 10.0f;
    if (YEWEI_DAT < 0.0f) YEWEI_DAT = 0.0f;
    if (YEWEI_DAT > YEWEI_MAX_MM / 10.0f) YEWEI_DAT = YEWEI_MAX_MM / 10.0f;
    return YEWEI_DAT;
}