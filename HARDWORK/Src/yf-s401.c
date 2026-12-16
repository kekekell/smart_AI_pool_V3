#include "yf-s401.h"
#include <stdio.h>

GOLBAL_FLOW golbal_flow;

static const float flowK[4] = {5.0f, 5.5f, 80.0f, 90.0f};
static const float pulseCntPerLiter[4] = {300.0f, 330.0f, 4800.0f, 5400.0f};

FlowModel flowModel = MODE_YFS401;

uint32_t pluse1L;

void Flow_Read(void)
{
    float pulseCntValue = pulseCntPerLiter[flowModel];

    if (golbal_flow.pluse_1s > 0)
    {
        golbal_flow.acculat += (golbal_flow.pluse_1s * 1000.0f / pulseCntValue);
        pluse1L += golbal_flow.pluse_1s;
        golbal_flow.instant = golbal_flow.pluse_1s * 10.0f / flowK[flowModel];

        if (golbal_flow.acculat >= 1000000)
        {
            golbal_flow.acculat = 0;
        }
    }
    else
    {
        golbal_flow.instant = 0;
    }

    golbal_flow.receive_flag = 0;
    golbal_flow.pluse_1s = 0;
}

float get_waterspeed_data(void)
{
    return golbal_flow.instant;

}

uint32_t get_pulse_raw_data(void)
{
    return golbal_flow.pluse_1s;
}