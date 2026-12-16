#ifndef __BSP_H__
#define __BSP_H__

#include "main.h"

#define VOICE_HEADER1   0xAA
#define VOICE_HEADER2   0x55
#define VOICE_TAIL      0xFB
#define VOICE_BUF_SIZE  16

extern volatile uint8_t voice_wakeup_pending;
extern volatile uint8_t g_system_status_report_pending;
extern volatile char g_last_system_status[16];

void Bsp_read(void);
void Bsp_send(uint8_t *data, uint8_t len);
void Bsp_ErrorRecovery(void);

#endif

