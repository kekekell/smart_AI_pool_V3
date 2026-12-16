#ifndef AI_MAIN_H
#define AI_MAIN_H

#include <stdint.h>
#include "Data_mit.h"
int   AI_Init(void);
int   AI_Run(const uint8_t* rgb888_data);
AI_Result AI_GetResult(void);
const char* AI_Label(int index);

#endif
