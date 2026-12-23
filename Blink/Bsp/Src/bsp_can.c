/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_can.c
  Brief   : Classic CAN 2.0A interface on CAN1.

            The hardware has two receive FIFOs, three frames deep each. The
            interrupt moves a frame out of FIFO0 into s_queue as soon as it
            arrives, so a busy bus does not overflow the peripheral while the
            10 ms task is busy elsewhere.

            One producer writes s_head inside the interrupt, one consumer
            writes s_tail inside the task, so no critical section is needed.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include <stddef.h>
#include "main.h"
#include "can.h"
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
/* Ring buffer shared between the interrupt and the task */
static volatile bsp_can_frame_t s_queue[BSP_CAN_RX_QUEUE_SIZE];

/* Write index, moved by HAL_CAN_RxFifo0MsgPendingCallback() only */
static volatile uint16_t s_head;

/* Read index, moved by bsp_can_recv() only */
static volatile uint16_t s_tail;

/* Frames lost because s_queue was full */
static volatile uint32_t s_drop;

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Accept every standard identifier on FIFO0 and start the peripheral.
 * @retval E_OK on success, E_NOT_OK if the hardware refused a step
 * @note   Without a filter the hardware drops every frame, so the mask all
 *         zero below is what makes the node listen to the whole bus.
 */
Std_ReturnType bsp_can_init(void)
{
  CAN_FilterTypeDef filter;

  s_head = 0U;
  s_tail = 0U;
  s_drop = 0U;

  filter.FilterBank           = 0U;
  filter.FilterMode           = CAN_FILTERMODE_IDMASK;
  filter.FilterScale          = CAN_FILTERSCALE_32BIT;
  filter.FilterIdHigh         = 0x0000U;
  filter.FilterIdLow          = 0x0000U;
  filter.FilterMaskIdHigh     = 0x0000U;   /* mask 0: do not care, take all */
  filter.FilterMaskIdLow      = 0x0000U;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation     = ENABLE;
  filter.SlaveStartFilterBank = 14U;       /* single CAN instance on the F103 */

  if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
  {
    return E_NOT_OK;
  }

  if (HAL_CAN_Start(&hcan) != HAL_OK)
  {
    return E_NOT_OK;
  }

  if (HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
  {
    return E_NOT_OK;
  }

  return E_OK;
}

/**
 * @brief  Send one standard data frame.
 * @param  id    standard identifier, 11 bit
 * @param  data  payload, BSP_CAN_MAX_DLC bytes at most
 * @param  dlc   payload length, 0 to 8
 * @retval E_OK when the frame was queued in a mailbox
 * @note   Blocks until a mailbox frees up, BSP_CAN_TX_TIMEOUT_MS at most.
 */
Std_ReturnType bsp_can_send(uint32_t id, const uint8_t *data, uint8_t dlc)
{
  CAN_TxHeaderTypeDef header;
  uint32_t            mailbox;
  uint32_t            start;

  if ((data == NULL) && (dlc > 0U))
  {
    return E_NOT_OK;
  }

  if (dlc > BSP_CAN_MAX_DLC)
  {
    return E_NOT_OK;
  }

  header.StdId              = id & BSP_CAN_STD_ID_MASK;
  header.ExtId              = 0U;
  header.IDE                = CAN_ID_STD;
  header.RTR                = CAN_RTR_DATA;
  header.DLC                = dlc;
  header.TransmitGlobalTime = DISABLE;

  start = HAL_GetTick();
  while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0U)
  {
    if ((HAL_GetTick() - start) >= BSP_CAN_TX_TIMEOUT_MS)
    {
      return E_NOT_OK;
    }
  }

  if (HAL_CAN_AddTxMessage(&hcan, &header, (uint8_t *)data, &mailbox) != HAL_OK)
  {
    return E_NOT_OK;
  }

  return E_OK;
}

/**
 * @brief  Take one frame out of the queue.
 * @param  frame  destination, untouched when the queue is empty
 * @retval true when a frame was copied, false when the queue is empty
 */
bool bsp_can_recv(bsp_can_frame_t *frame)
{
  uint16_t i;
  uint8_t  b;

  if (frame == NULL)
  {
    return false;
  }

  if (s_tail == s_head)
  {
    return false;
  }

  i = s_tail;

  frame->id  = s_queue[i].id;
  frame->dlc = s_queue[i].dlc;

  for (b = 0U; b < BSP_CAN_MAX_DLC; b++)
  {
    frame->data[b] = s_queue[i].data[b];
  }

  s_tail = (uint16_t)(i + 1U);
  if (s_tail >= BSP_CAN_RX_QUEUE_SIZE)
  {
    s_tail = 0U;
  }

  return true;
}

/**
 * @brief  Frames dropped because the queue was full.
 * @note   A non zero value here means the task is not draining fast enough.
 */
uint32_t bsp_can_get_drop_count(void)
{
  return s_drop;
}

/**
 * @brief  Hardware callback, called from HAL_CAN_IRQHandler().
 * @note   Drains FIFO0 completely, because the interrupt stays pending until
 *         the FIFO is empty.
 */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan_ptr)
{
  CAN_RxHeaderTypeDef header;
  uint8_t             data[BSP_CAN_MAX_DLC];
  uint16_t            next;
  uint8_t             b;

  while (HAL_CAN_GetRxFifoFillLevel(hcan_ptr, CAN_RX_FIFO0) > 0U)
  {
    if (HAL_CAN_GetRxMessage(hcan_ptr, CAN_RX_FIFO0, &header, data) != HAL_OK)
    {
      break;
    }

    next = (uint16_t)(s_head + 1U);
    if (next >= BSP_CAN_RX_QUEUE_SIZE)
    {
      next = 0U;
    }

    if (next == s_tail)
    {
      s_drop++;
      continue;
    }

    s_queue[s_head].id  = header.StdId;
    s_queue[s_head].dlc = (uint8_t)header.DLC;

    for (b = 0U; b < BSP_CAN_MAX_DLC; b++)
    {
      s_queue[s_head].data[b] = data[b];
    }

    s_head = next;
  }
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
