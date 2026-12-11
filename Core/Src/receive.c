#include "main.h"
#include "receive.h"
#include "usart.h"
#include <string.h>

uint8_t CRSF_Buffer[CRSF_BUF_SIZE];
uint8_t CRSF_Frame[CRSF_BUF_SIZE];
uint8_t CRSF_Index = 0;
volatile uint8_t frame_ready = 0;

/* 接收状态机 */
typedef enum
{
    CRSF_ST_WAIT_HEADER, /* 等待帧头 */
    CRSF_ST_WAIT_LENGTH, /* 等待长度 */
    CRSF_ST_WAIT_PAYLOAD /* 等待载荷 */
} CRSF_State_t;

CRSF_State_t crsf_state = CRSF_ST_WAIT_HEADER;
uint8_t crsf_frame_len = 0;  /* 当前帧需要接收的剩余字节数 */

uint16_t CRSF_Ch[16] = {0};

// USART1 中断处理接收数据
// void USART1_IRQHandler(void)
// {

// }

/**
 * @brief 逐字节喂入 CRSF 状态机（在 HAL_UART_RxCpltCallback 里调用）
 *
 * 帧结构：地址(1) + 长度(1) + 数据(len) + CRC(1)
 * 状态机在收到完整帧后立即锁定到 CRSF_Frame 副本并回滚到等待帧头，
 * 保证一帧一帧独立处理，避免旧帧残留干扰下一帧。
 */
void CRSF_ReceiveByte(uint8_t data)
{
    switch (crsf_state)
    {
    case CRSF_ST_WAIT_HEADER:
        /* 只认帧头 0xC8 / 0xEE */
        if (data == 0xC8 || data == 0xEE)
        {
            CRSF_Buffer[0] = data;
            crsf_state = CRSF_ST_WAIT_LENGTH;
        }
        /* 否则忽略，继续等待 */
        break;

    case CRSF_ST_WAIT_LENGTH:
        /* 长度字段 == 0 表示空帧，直接跳过 */
        if (data == 0)
        {
            crsf_state = CRSF_ST_WAIT_HEADER;
            break;
        }
        if (data > CRSF_BUF_SIZE - 3) /* 长度非法：地址1+长度1+数据+CRC1 */
        {
            crsf_state = CRSF_ST_WAIT_HEADER; /* 丢弃，重新找帧头 */
            break;
        }
        CRSF_Buffer[1] = data;
        crsf_frame_len = data;
        CRSF_Index = 2;
        crsf_state = CRSF_ST_WAIT_PAYLOAD;
        break;

    case CRSF_ST_WAIT_PAYLOAD:
        CRSF_Buffer[CRSF_Index++] = data;
        if (CRSF_Index >= crsf_frame_len + 2)
        {
            /* 收满一帧：锁定副本到 CRSF_Frame，供主循环解析 */
            memcpy(CRSF_Frame, CRSF_Buffer, crsf_frame_len + 2);
            frame_ready = 1;
            /* 回滚状态，准备接收下一帧 */
            crsf_state = CRSF_ST_WAIT_HEADER;
            CRSF_Index = 0;
        }
        break;
    }
}

/**
 * @brief 解析 CRSF 帧（在主循环里调用）
 * @retval 1 表示解析到新帧，0 表示无新帧
 */
uint8_t CRSF_ParseFrame(void)
{
    if (!frame_ready)
        return 0;
    frame_ready = 0;
    uint8_t len = CRSF_Frame[1];

    /* 空帧 */
    if (len == 0)
        return 0;

    /* RC 通道帧：帧类型 0x16 且长度 24 */
    if (CRSF_Frame[2] == 0x16 && len == 24)
    {
        uint8_t *p = &CRSF_Frame[3];

        CRSF_Ch[0] = (p[0] | p[1] << 8) & 0x07FF;
        CRSF_Ch[1] = (p[1] >> 3 | p[2] << 5) & 0x07FF;
        CRSF_Ch[2] = (p[2] >> 6 | p[3] << 2 | p[4] << 10) & 0x07FF;
        CRSF_Ch[3] = (p[4] >> 1 | p[5] << 7) & 0x07FF;
        CRSF_Ch[4] = (p[5] >> 4 | p[6] << 4) & 0x07FF;
        CRSF_Ch[5] = (p[6] >> 7 | p[7] << 1 | p[8] << 9) & 0x07FF;
        CRSF_Ch[6] = (p[8] >> 2 | p[9] << 6) & 0x07FF;
        CRSF_Ch[7] = (p[9] >> 5 | p[10] << 3) & 0x07FF;
        CRSF_Ch[8] = (p[11] | p[12] << 8) & 0x07FF;
        CRSF_Ch[9] = (p[12] >> 3 | p[13] << 5) & 0x07FF;
        CRSF_Ch[10] = (p[13] >> 6 | p[14] << 2 | p[15] << 10) & 0x07FF;
        CRSF_Ch[11] = (p[15] >> 1 | p[16] << 7) & 0x07FF;
        CRSF_Ch[12] = (p[16] >> 4 | p[17] << 4) & 0x07FF;
        CRSF_Ch[13] = (p[17] >> 7 | p[18] << 1 | p[19] << 9) & 0x07FF;
        CRSF_Ch[14] = (p[19] >> 2 | p[20] << 6) & 0x07FF;
        CRSF_Ch[15] = (p[20] >> 5 | p[21] << 3) & 0x07FF;
    }

    return 1;
}