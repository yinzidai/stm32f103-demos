/*==============================================================================
  Project : STM32F103 Blink
  File    : can_if.h
  Brief   : CAN interface layer, the owner of every identifier.

            Below this layer a frame is nothing but an identifier and eight
            bytes. This is the only file that knows which identifier carries
            which protocol data unit, so the transport layer never sees an
            address and a periodic sender never builds one.

            Receive: one lookup on the identifier picks the consumer.
            Transmit: one lookup on the data unit returns the identifier.
            The controller itself is brought up here too, the driver below
            only drives mailboxes and the receive FIFO.
==============================================================================*/

#ifndef __CAN_IF_H__
#define __CAN_IF_H__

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
/* Payload length limit of one frame, unit: byte */
#define CAN_IF_MAX_DLC             8U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Protocol data unit, the addressing unit used above this layer */
typedef enum
{
  CAN_IF_PDU_DIAG_REQ = 0U,   /* tester to ECU, physical or functional */
  CAN_IF_PDU_DIAG_RSP,        /* ECU to tester                         */
  CAN_IF_PDU_COUNT
} can_if_pdu_t;

/* Upper layer entry, called once per received diagnostic request */
typedef void (*can_if_rx_cb_t)(const uint8_t *data, uint8_t dlc);

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
Std_ReturnType can_if_init(can_if_rx_cb_t on_diag_request);
void           can_if_mainfunction(void);
void           can_if_rx_indication(uint32_t id, const uint8_t *data,
                                    uint8_t dlc);
Std_ReturnType can_if_transmit(can_if_pdu_t pdu, const uint8_t *data,
                               uint8_t dlc);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_IF_H__ */
