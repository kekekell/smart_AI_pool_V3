#include "Bsp.h"
#include "Data_mit.h"
#include "cmsis_os2.h"
#include "stm32h7xx_hal_uart.h"
extern UART_HandleTypeDef huart4;
extern ContorlData contorl_data;
extern BspOtherData bsp_other_data;
extern osMessageQueueId_t BspDataHandle;
extern UART_HandleTypeDef huart1;
static uint8_t voice_buf[VOICE_BUF_SIZE];
static uint8_t voice_len = 0;
static uint8_t voice_rx_byte;
static enum { HEADER1, HEADER2, DATA } voice_rx_state = HEADER1;
volatile uint8_t voice_wakeup_pending = 0;
volatile uint8_t g_system_status_report_pending = 0;

static void Bsp_contorl(uint8_t *data, uint8_t len)
{
    if (len < 2) return;
    switch (data[0])
    {
    case 0x00:
        switch (data[1])
        {
        case 0x01:
            bsp_other_data.DisplayFlag = 1;
            break;
        case 0x02:
            bsp_other_data.DisplayFlag = 0;
            break;
        case 0x03:
            bsp_other_data.AI_analysisFlag = 1;
            osMessageQueuePut(BspDataHandle, &bsp_other_data, 0, 0);
            break;
        case 0x05:
            contorl_data.Alarm = 1;
            contorl_data.Beef  = 1;
            contorl_data.Light = 1;
            break;
        case 0x06:
            contorl_data.Alarm = 0;
            contorl_data.Beef  = 0;
            contorl_data.Light = 0;
            break;
        case 0x07:
            contorl_data.Pump = 1;
            break;
        case 0x08:
            contorl_data.Pump = 0;
            break;
        case 0x09:
            contorl_data.Flocculant = 1;
            break;
        case 0x0A:
            contorl_data.Flocculant = 0;
            break;
        case 0x0B:
            contorl_data.Backwash = 1;
            break;
        case 0x0C:
            contorl_data.Backwash = 0;
            break;
        case 0x0D:
            contorl_data.Aeration = 1;
            break;
        case 0x0E:
            contorl_data.Aeration = 0;
            break;
        case 0x0F:
            contorl_data.PH_Adjust = 1;
            break;
        case 0x10:
            contorl_data.PH_Adjust = 0;
            break;
        case 0x11:
            contorl_data.Disinfection = 1;
            break;
        case 0x12:
            contorl_data.Disinfection = 0;
            break;
        case 0x13:
            contorl_data.Reliefvalve = 1;
            break;
        case 0x14:
            contorl_data.Reliefvalve = 0;
            break;
        case 0x15:
            bsp_other_data.VoiceAnalyzeReq = 1;
            osMessageQueuePut(BspDataHandle, &bsp_other_data, 0, 0);
            break;
        case 0x20:
            g_system_status_report_pending = 1;
            break;
        default:
            break;
        }
        break;
    case 0x03:
        break;
    default:
        break;
    }
}

void Bsp_send(uint8_t *data, uint8_t len)
{
    uint8_t header[2] = {VOICE_HEADER1, VOICE_HEADER2};
    uint8_t tail = VOICE_TAIL;
    HAL_UART_Transmit(&huart4, header, 2, 100);
    HAL_UART_Transmit(&huart4, data, len, 100);
    HAL_UART_Transmit(&huart4, &tail, 1, 100);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != UART4) return;
    
  
    switch (voice_rx_state)
    {
    case HEADER1:
        if (voice_rx_byte == VOICE_HEADER1) voice_rx_state = HEADER2;
        break;
    case HEADER2:
        if (voice_rx_byte == VOICE_HEADER2) {
            voice_rx_state = DATA;
            voice_len = 0;
        } else {
            voice_rx_state = HEADER1;
        }
        break;
    case DATA:
        if (voice_rx_byte == VOICE_TAIL) {
            if (voice_len > 0)
                Bsp_contorl(voice_buf, voice_len);
            voice_rx_state = HEADER1;
        } else if (voice_len < VOICE_BUF_SIZE) {
            voice_buf[voice_len++] = voice_rx_byte;
        } else {
            voice_rx_state = HEADER1;
        }
        break;
    }

    HAL_UART_Receive_IT(&huart4, &voice_rx_byte, 1);
}

void Bsp_read(void)
{
    HAL_UART_Receive_IT(&huart4, &voice_rx_byte, 1);

    if (voice_wakeup_pending) {
        voice_wakeup_pending = 0;
        uint8_t wakeup_data[2] = {0x03, 0x00};
        Bsp_send(wakeup_data, 2);
    }
}

void Bsp_ErrorRecovery(void)
{
    voice_rx_state = HEADER1;
    __HAL_UART_CLEAR_FLAG(&huart4, UART_FLAG_PE | UART_FLAG_FE | UART_FLAG_NE | UART_FLAG_ORE);
    HAL_UART_Receive_IT(&huart4, &voice_rx_byte, 1);
}
