/*==============================================================================
  Project : STM32F103 Blink
  File    : dcm.c
  Brief   : Unified diagnostic services, server side.

            The dispatcher only looks at the service identifier, every service
            handler builds its own answer into a small buffer and hands it to
            the transport layer. Responses are single frames for now, so a
            reading that does not fit is refused instead of truncated.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include <stddef.h>
#include "dcm.h"
#include "can_tp.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* Sub function value of the tester present service */
#define DCM_TESTER_PRESENT_SUB     0x00U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Session the server is currently in */
static uint8_t s_session;

/* Tick of the last request, seeds the S3 timeout */
static uint32_t s_last_req_ms;

/* Set by the receive path, consumed by the periodic task */
static bool s_req_seen;

/* Application hook for data identifiers not answered here */
static dcm_read_did_t s_read_did;

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/
static void Dcm_SendNegative(uint8_t sid, uint8_t nrc);
static void Dcm_SessionControl(const uint8_t *data, uint8_t len);
static void Dcm_TesterPresent(const uint8_t *data, uint8_t len);
static void Dcm_ReadDID(const uint8_t *data, uint8_t len);

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Put the server in the default session and drop the hooks.
 * @retval E_OK
 */
Std_ReturnType dcm_init(void)
{
  s_session     = DCM_SESSION_DEFAULT;
  s_last_req_ms = 0U;
  s_req_seen    = false;
  s_read_did    = NULL;

  return E_OK;
}

/**
 * @brief  Register the application hook that fills a data identifier.
 * @param  cb  called for every identifier not answered by this layer
 */
void dcm_register_read_did(dcm_read_did_t cb)
{
  s_read_did = cb;
}

/**
 * @brief  Handle one complete request, already reassembled.
 * @param  data  request bytes, service identifier first
 * @param  len   request length
 */
void dcm_rx_indication(const uint8_t *data, uint8_t len)
{
  if ((data == NULL) || (len == 0U))
  {
    return;
  }

  s_req_seen = true;

  switch (data[0])
  {
    case DCM_SID_SESSION_CONTROL:
      Dcm_SessionControl(data, len);
      break;

    case DCM_SID_TESTER_PRESENT:
      Dcm_TesterPresent(data, len);
      break;

    case DCM_SID_READ_DATA_BY_ID:
      Dcm_ReadDID(data, len);
      break;

    default:
      Dcm_SendNegative(data[0], DCM_NRC_SERVICE_NOT_SUPPORTED);
      break;
  }
}

/**
 * @brief  10 ms diagnostic task, keeps the session alive.
 * @param  now_ms  current time base, injected so this layer stays HAL free
 */
void dcm_mainfunction(uint32_t now_ms)
{
  if (s_req_seen == true)
  {
    s_req_seen    = false;
    s_last_req_ms = now_ms;
    return;
  }

  if (s_session == DCM_SESSION_DEFAULT)
  {
    return;
  }

  /* Unsigned subtraction keeps the 32-bit tick rollover correct */
  if ((now_ms - s_last_req_ms) >= DCM_S3_TIMEOUT_MS)
  {
    s_session = DCM_SESSION_DEFAULT;
  }
}

/**
 * @brief  Session the server is in, for observation and for the application.
 * @retval DCM_SESSION_DEFAULT, DCM_SESSION_PROGRAMMING or DCM_SESSION_EXTENDED
 */
uint8_t dcm_get_session(void)
{
  return s_session;
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
/**
 * @brief  Send the three byte negative response of one service.
 * @param  sid  service identifier of the refused request
 * @param  nrc  negative response code
 */
static void Dcm_SendNegative(uint8_t sid, uint8_t nrc)
{
  uint8_t resp[3];

  resp[0] = DCM_SID_NEGATIVE_RESPONSE;
  resp[1] = sid;
  resp[2] = nrc;

  (void)can_tp_transmit(resp, 3U);
}

/**
 * @brief  Switch the session and announce the server timing.
 * @param  data  request bytes
 * @param  len   request length
 */
static void Dcm_SessionControl(const uint8_t *data, uint8_t len)
{
  uint8_t sub;
  uint8_t resp[6];

  if (len < 2U)
  {
    Dcm_SendNegative(DCM_SID_SESSION_CONTROL, DCM_NRC_INVALID_LENGTH);
    return;
  }

  sub = (uint8_t)(data[1] & DCM_SUB_FUNC_MASK);
  if ((sub != DCM_SESSION_DEFAULT) && (sub != DCM_SESSION_PROGRAMMING) &&
      (sub != DCM_SESSION_EXTENDED))
  {
    Dcm_SendNegative(DCM_SID_SESSION_CONTROL,
                     DCM_NRC_SUB_FUNC_NOT_SUPPORTED);
    return;
  }

  s_session = sub;

  if ((data[1] & DCM_SUPPRESS_POS_RSP) != 0U)
  {
    return;
  }

  resp[0] = (uint8_t)(DCM_SID_SESSION_CONTROL + DCM_SID_POSITIVE_OFFSET);
  resp[1] = sub;
  resp[2] = (uint8_t)(DCM_P2_MS >> 8);
  resp[3] = (uint8_t)(DCM_P2_MS & 0xFFU);
  resp[4] = (uint8_t)(DCM_P2_STAR_MS >> 8);
  resp[5] = (uint8_t)(DCM_P2_STAR_MS & 0xFFU);

  (void)can_tp_transmit(resp, 6U);
}

/**
 * @brief  Answer the keep alive service.
 * @param  data  request bytes
 * @param  len   request length
 */
static void Dcm_TesterPresent(const uint8_t *data, uint8_t len)
{
  uint8_t resp[2];

  if (len < 2U)
  {
    Dcm_SendNegative(DCM_SID_TESTER_PRESENT, DCM_NRC_INVALID_LENGTH);
    return;
  }

  if ((uint8_t)(data[1] & DCM_SUB_FUNC_MASK) != DCM_TESTER_PRESENT_SUB)
  {
    Dcm_SendNegative(DCM_SID_TESTER_PRESENT,
                     DCM_NRC_SUB_FUNC_NOT_SUPPORTED);
    return;
  }

  if ((data[1] & DCM_SUPPRESS_POS_RSP) != 0U)
  {
    return;
  }

  resp[0] = (uint8_t)(DCM_SID_TESTER_PRESENT + DCM_SID_POSITIVE_OFFSET);
  resp[1] = DCM_TESTER_PRESENT_SUB;

  (void)can_tp_transmit(resp, 2U);
}

/**
 * @brief  Answer a data identifier reading.
 * @param  data  request bytes, service identifier then two identifier bytes
 * @param  len   request length
 * @note   The active session identifier is answered here, everything else is
 *         forwarded to the application hook. Four payload bytes are left in a
 *         single frame, so a longer reading waits for the multi frame work.
 */
static void Dcm_ReadDID(const uint8_t *data, uint8_t len)
{
  uint8_t  resp[CAN_TP_SF_MAX_LEN];
  uint8_t  extra;
  uint16_t did;

  if (len < 3U)
  {
    Dcm_SendNegative(DCM_SID_READ_DATA_BY_ID, DCM_NRC_INVALID_LENGTH);
    return;
  }

  did = (uint16_t)(((uint16_t)data[1] << 8) | (uint16_t)data[2]);

  resp[0] = (uint8_t)(DCM_SID_READ_DATA_BY_ID + DCM_SID_POSITIVE_OFFSET);
  resp[1] = data[1];
  resp[2] = data[2];

  if (did == DCM_DID_ACTIVE_SESSION)
  {
    resp[3] = s_session;
    (void)can_tp_transmit(resp, 4U);
    return;
  }

  if (s_read_did == NULL)
  {
    Dcm_SendNegative(DCM_SID_READ_DATA_BY_ID, DCM_NRC_REQUEST_OUT_OF_RANGE);
    return;
  }

  extra = (uint8_t)(CAN_TP_SF_MAX_LEN - 3U);
  if (s_read_did(did, &resp[3], &extra) != E_OK)
  {
    Dcm_SendNegative(DCM_SID_READ_DATA_BY_ID, DCM_NRC_REQUEST_OUT_OF_RANGE);
    return;
  }

  (void)can_tp_transmit(resp, (uint8_t)(3U + extra));
}
