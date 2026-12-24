/*==============================================================================
  Project : STM32F103 Blink
  File    : can_tp.h
  Brief   : ISO 15765-2 transport protocol on classic CAN.

            Only the single frame path exists for now: a request that fits in
            one CAN frame is unpacked and handed upward, a response of seven
            bytes at most is packed back into one frame. First frame,
            consecutive frame and flow control arrive with the next milestone.

            This layer knows nothing about UDS and nothing about identifiers,
            the CAN interface layer owns every address. It only moves bytes.
==============================================================================*/

#ifndef __CAN_TP_H__
#define __CAN_TP_H__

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
/* Payload bytes that fit behind the PCI byte of a single frame */
#define CAN_TP_SF_MAX_LEN          7U

/* Protocol control information: single frame, four high bits */
#define CAN_TP_PCI_TYPE_SF         0x0U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* One request, already reassembled out of its frame */
typedef void (*can_tp_rx_cb_t)(const uint8_t *data, uint8_t len);

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
Std_ReturnType can_tp_init(can_tp_rx_cb_t on_request);
void           can_tp_rx_indication(const uint8_t *data, uint8_t dlc);
Std_ReturnType can_tp_transmit(const uint8_t *data, uint8_t len);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_TP_H__ */
