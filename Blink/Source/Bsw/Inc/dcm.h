/*==============================================================================
  Project : STM32F103 Blink
  File    : dcm.h
  Brief   : Unified diagnostic services, server side.

            This layer owns the session state machine, the service dispatch and
            the positive and negative response framing. Data that only the
            application can know, a vehicle identifier for example, arrives
            through a callback, so adding a reading never touches this file.
==============================================================================*/

#ifndef __DCM_H__
#define __DCM_H__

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
/* Services handled here */
#define DCM_SID_SESSION_CONTROL    0x10U
#define DCM_SID_READ_DATA_BY_ID    0x22U
#define DCM_SID_TESTER_PRESENT     0x3EU
#define DCM_SID_NEGATIVE_RESPONSE  0x7FU

/* Positive response identifier is the request one plus this offset */
#define DCM_SID_POSITIVE_OFFSET    0x40U

/* Diagnostic sessions */
#define DCM_SESSION_DEFAULT        0x01U
#define DCM_SESSION_PROGRAMMING    0x02U
#define DCM_SESSION_EXTENDED       0x03U

/* Data identifier answered here, the active session, ISO 14229 */
#define DCM_DID_ACTIVE_SESSION     0xF186U

/* Sub function byte: value mask and the suppress positive response bit */
#define DCM_SUB_FUNC_MASK          0x7FU
#define DCM_SUPPRESS_POS_RSP       0x80U

/* Negative response codes used so far */
#define DCM_NRC_SERVICE_NOT_SUPPORTED   0x11U
#define DCM_NRC_SUB_FUNC_NOT_SUPPORTED  0x12U
#define DCM_NRC_INVALID_LENGTH          0x13U
#define DCM_NRC_REQUEST_OUT_OF_RANGE    0x31U

/* Server timing announced in the session control response, unit: ms */
#define DCM_P2_MS                  50U
#define DCM_P2_STAR_MS             500U

/* Idle time after which the session falls back to default, unit: ms */
#define DCM_S3_TIMEOUT_MS          5000U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Application hook that fills one data identifier.
   On entry len holds the room left, on success it holds the bytes written. */
typedef Std_ReturnType (*dcm_read_did_t)(uint16_t did, uint8_t *buf,
                                         uint8_t *len);

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
Std_ReturnType dcm_init(void);
void           dcm_register_read_did(dcm_read_did_t cb);
void           dcm_rx_indication(const uint8_t *data, uint8_t len);
void           dcm_mainfunction(uint32_t now_ms);
uint8_t        dcm_get_session(void);

#ifdef __cplusplus
}
#endif

#endif /* __DCM_H__ */
