/*==============================================================================
  Project : STM32F103 Blink
  File    : can_tp.c
  Brief   : ISO 15765-2 single frame path.

            A request frame carries the payload length in the low nibble of
            its first byte, the payload follows right behind. The response is
            always sent on the response data unit, the identifier behind it is
            the business of the interface layer.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include <stddef.h>
#include "can_tp.h"
#include "can_if.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* PCI type lives in the four high bits of the first byte */
#define CAN_TP_PCI_TYPE_MASK       0xF0U

/* Payload length lives in the four low bits of the first byte */
#define CAN_TP_SF_LEN_MASK         0x0FU

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Upper layer entry, called for every request */
static can_tp_rx_cb_t s_on_request;

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Store the upper layer entry and accept requests.
 * @param  on_request  called once per reassembled request
 * @retval E_OK
 */
Std_ReturnType can_tp_init(can_tp_rx_cb_t on_request)
{
  s_on_request = on_request;

  return E_OK;
}

/**
 * @brief  Unpack one request frame, single frame only for now.
 * @param  data payload of the CAN frame, PCI byte first
 * @param  dlc  payload length of the CAN frame
 * @note   Longer requests start with a first frame, which is dropped here on
 *         purpose until the multi frame milestone.
 */
void can_tp_rx_indication(const uint8_t *data, uint8_t dlc)
{
  uint8_t type;
  uint8_t len;

  if ((data == NULL) || (dlc == 0U))
  {
    return;
  }

  type = (uint8_t)(data[0] & CAN_TP_PCI_TYPE_MASK);
  if (type != CAN_TP_PCI_TYPE_SF)
  {
    return;
  }

  len = (uint8_t)(data[0] & CAN_TP_SF_LEN_MASK);
  if ((len == 0U) || (len > CAN_TP_SF_MAX_LEN))
  {
    return;
  }

  if ((uint8_t)(len + 1U) > dlc)
  {
    return;   /* length field claims more bytes than the frame carries */
  }

  if (s_on_request != NULL)
  {
    s_on_request(&data[1], len);
  }
}

/**
 * @brief  Pack one response into a single frame and send it.
 * @param  data  payload, without the PCI byte
 * @param  len   payload length, seven bytes at most
 * @retval E_OK when the frame reached a mailbox, E_NOT_OK otherwise
 */
Std_ReturnType can_tp_transmit(const uint8_t *data, uint8_t len)
{
  uint8_t buf[CAN_TP_SF_MAX_LEN + 1U];
  uint8_t i;

  if ((data == NULL) || (len == 0U) || (len > CAN_TP_SF_MAX_LEN))
  {
    return E_NOT_OK;
  }

  buf[0] = len;

  for (i = 0U; i < len; i++)
  {
    buf[i + 1U] = data[i];
  }

  return can_if_transmit(CAN_IF_PDU_DIAG_RSP, buf, (uint8_t)(len + 1U));
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
