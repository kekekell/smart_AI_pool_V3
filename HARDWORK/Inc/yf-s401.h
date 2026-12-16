#ifndef __YF_S401_H__
#define __YF_S401_H__
#include "main.h"

// 流量模型枚举
typedef enum {
    MODE_4_PIPE = 0,
    MODE_6_PIPE = 1,
    MODE_6MM_PIPE = 2,
    MODE_YFS401 = 3          // YF-S401(2.0) 5400脉冲/L, f=90×Q
} FlowModel;

// 流量全局结构体
typedef struct {
    float acculat;
    float instant;
    uint32_t pluse_1s;
    uint8_t receive_flag;
} GOLBAL_FLOW;

extern GOLBAL_FLOW golbal_flow;
extern FlowModel flowModel;

void Flow_Read(void);
float get_waterspeed_data(void);
uint32_t get_pulse_raw_data(void);

#endif