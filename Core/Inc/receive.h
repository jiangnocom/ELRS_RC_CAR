#ifndef __RECEIVE_H
#define __RECEIVE_H

#include <stdint.h>

#define CRSF_BUF_SIZE  64

extern uint8_t  CRSF_Buffer[CRSF_BUF_SIZE];
extern uint8_t  CRSF_Frame[CRSF_BUF_SIZE]; /* 帧副本：收满即锁定，供主循环解析 */
extern volatile uint8_t frame_ready;
extern uint16_t CRSF_Ch[16];

void CRSF_ReceiveByte(uint8_t data);   // 中断回调里逐字节调用
uint8_t CRSF_ParseFrame(void);         // 主循环里调用，返回 1 表示解析到新帧

#endif