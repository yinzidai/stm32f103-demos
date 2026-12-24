/*==============================================================================
  Project : STM32F103 Blink
  File    : can_if.c
  Brief   : Identifier lookup in both directions.

            Two short tables, one per direction, so a data unit is never
            ambiguous: a request arrives on two identifiers and leaves on
            none, a response leaves on one and arrives on none. A periodic
            application frame later costs one more line in the transmit
            table, nothing else in this file has to change.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include <stddef.h>
#include "can_if.h"
#include "bsp_can.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* Number of entries in the receive table.
   The macros expand at their point of use, which is always below the tables,
   so the sizeof here sees the complete array. */
#define CAN_IF_RX_MAP_LEN   (sizeof(s_rx_map) / sizeof(s_rx_map[0]))

/* Number of entries in the transmit table, same expansion rule */
#define CAN_IF_TX_MAP_LEN   (sizeof(s_tx_map) / sizeof(s_tx_map[0]))

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* One line of an addressing table */
typedef struct
{
  uint32_t     id;            /* standard identifier on the wire */
  can_if_pdu_t pdu;           /* data unit it carries            */
} can_if_id_map_t;

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Identifier to data unit, frames coming from the bus */
static const can_if_id_map_t s_rx_map[] =
{
  { 0x7E0U, CAN_IF_PDU_DIAG_REQ },   /* physical request, tester to ECU */
  { 0x7DFU, CAN_IF_PDU_DIAG_REQ },   /* functional request, broadcast   */
};

/* Data unit to identifier, frames leaving for the bus */
static const can_if_id_map_t s_tx_map[] =
{
  { 0x7E8U, CAN_IF_PDU_DIAG_RSP },   /* response, ECU to tester */
};

/* Upper layer entry, called for a request only */
static can_if_rx_cb_t s_on_diag_request;

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Bring the controller up and store the upper layer entry.
 * @param  on_diag_request  called once per received diagnostic request
 * @retval E_OK when the controller started, E_NOT_OK otherwise
 */
Std_ReturnType can_if_init(can_if_rx_cb_t on_diag_request)
{
  s_on_diag_request = on_diag_request;

  return bsp_can_init();
}

/**
 * @brief  Drain the driver queue and dispatch every frame that waited there.
 * @note   The interrupt only parks a frame, it does not route. Pulling the
 *         frames out here keeps the dispatch in one place and bounds the work
 *         by the queue length, so a flooding bus cannot hold this task.
 */
void can_if_mainfunction(void)
{
  bsp_can_frame_t frame;
  uint8_t         i;

  for (i = 0U; i < BSP_CAN_RX_QUEUE_SIZE; i++)
  {
    if (bsp_can_recv(&frame) == false)
    {
      break;
    }

    can_if_rx_indication(frame.id, frame.data, frame.dlc);
  }
}

/**
 * @brief  Hand one received frame to the consumer of its identifier.
 * @param  id    standard identifier as reported by the driver
 * @param  data  payload of the frame
 * @param  dlc   payload length
 * @note   An identifier that is not in the table is dropped here. The driver
 *         already accepted it through the hardware filter, so this is the
 *         software half of the same filter.
 */
void can_if_rx_indication(uint32_t id, const uint8_t *data, uint8_t dlc)
{
  uint32_t i;

  for (i = 0U; i < CAN_IF_RX_MAP_LEN; i++)
  {
    if (s_rx_map[i].id != id)
    {
      continue;
    }

    if ((s_rx_map[i].pdu == CAN_IF_PDU_DIAG_REQ)
        && (s_on_diag_request != NULL))
    {
      s_on_diag_request(data, dlc);
    }

    return;
  }
}

/**
 * @brief  Send one data unit on the identifier that carries it.
 * @param  pdu   data unit to send
 * @param  data  payload, starting at the first protocol byte
 * @param  dlc   payload length, one byte at least
 * @retval E_OK when the frame reached a mailbox, E_NOT_OK otherwise
 */
Std_ReturnType can_if_transmit(can_if_pdu_t pdu, const uint8_t *data,
                               uint8_t dlc)
{
  uint32_t i;

  if ((data == NULL) || (dlc == 0U) || (dlc > CAN_IF_MAX_DLC))
  {
    return E_NOT_OK;
  }

  for (i = 0U; i < CAN_IF_TX_MAP_LEN; i++)
  {
    if (s_tx_map[i].pdu == pdu)
    {
      return bsp_can_send(s_tx_map[i].id, data, dlc);
    }
  }

  return E_NOT_OK;
}
