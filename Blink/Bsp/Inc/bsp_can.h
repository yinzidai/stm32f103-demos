/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_can.h
  Brief   : Classic CAN 2.0A interface on CAN1.

            PB8 and PB9 carry the remapped CAN1, so the default PA11/PA12 stay
            free for USB. Reception is interrupt driven: the callback moves
            the frame out of the hardware FIFO into a small queue, and the
            periodic task drains that queue later.
==============================================================================*/

#ifndef __BSP_CAN_H__
#define __BSP_CAN_H__

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "std_types.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* Width of a standard identifier, unit: bit */
#define BSP_CAN_STD_ID_MASK        0x000007FFU

/* Payload length limit of one frame, unit: byte */
#define BSP_CAN_MAX_DLC            8U

/* Frames buffered between the interrupt and the periodic task */
#define BSP_CAN_RX_QUEUE_SIZE      8U

/* Wait limit for a free transmit mailbox, unit: millisecond */
#define BSP_CAN_TX_TIMEOUT_MS      10U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* One received frame, already mapped out of the hardware header */
typedef struct
{
  uint32_t id;                /* standard identifier, 11 bit   */
  uint8_t  dlc;               /* payload length, 0 to 8        */
  uint8_t  data[BSP_CAN_MAX_DLC];
} bsp_can_frame_t;

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
Std_ReturnType bsp_can_init(void);
Std_ReturnType bsp_can_send(uint32_t id, const uint8_t *data, uint8_t dlc);
bool           bsp_can_recv(bsp_can_frame_t *frame);
uint32_t       bsp_can_get_drop_count(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_CAN_H__ */
