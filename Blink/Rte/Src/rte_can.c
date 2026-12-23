/*==============================================================================
  Project : STM32F103 Blink
  File    : rte_can.c
  Brief   : RTE adapter for the CAN interface.

            The interrupt only parks a frame in the BSP queue. This task moves
            the frames into the RTE signals once every 10 ms, so the rest of
            the system reads a stable copy instead of racing the interrupt.

            The last frame is published rather than a whole mailbox: once UDS
            arrives, the transport layer sits on top of bsp_can_recv() and this
            summary is only for observation.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "rte_can.h"
#include "rte_interface.h"
#include "bsp_can.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Start the CAN peripheral and clear the published signals.
 */
void Rte_Can_Init(void)
{
  uint8_t b;

  (void)bsp_can_init();

  Rte_u32_can_rx_count   = 0U;
  Rte_u32_can_drop_count = 0U;
  Rte_u32_can_last_id    = 0U;
  Rte_u8_can_last_dlc    = 0U;

  for (b = 0U; b < BSP_CAN_MAX_DLC; b++)
  {
    Rte_u8_can_last_data[b] = 0U;
  }
}

/**
 * @brief  10 ms CAN task, called from Rte_Task_10ms().
 * @note   The loop is bounded by the queue length, so a flooding bus cannot
 *         hold the task here forever.
 */
void Rte_Can_Task_10ms(void)
{
  bsp_can_frame_t frame;
  uint8_t         i;
  uint8_t         b;

  for (i = 0U; i < BSP_CAN_RX_QUEUE_SIZE; i++)
  {
    if (bsp_can_recv(&frame) == false)
    {
      break;
    }

    Rte_u32_can_rx_count++;
    Rte_u32_can_last_id = frame.id;
    Rte_u8_can_last_dlc = frame.dlc;

    for (b = 0U; b < BSP_CAN_MAX_DLC; b++)
    {
      Rte_u8_can_last_data[b] = frame.data[b];
    }
  }

  Rte_u32_can_drop_count = bsp_can_get_drop_count();
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
