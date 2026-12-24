/*==============================================================================
  Project : STM32F103 Blink
  File    : bsw.c
  Brief   : Wiring and periodic pass of the basic software.

            The wiring lives here and not inside the modules: the interface
            layer must not know the transport layer, the transport layer must
            not know the diagnostic one. Whoever owns the startup is the one
            that hands each module its upper layer entry, so every dependency
            arrow points one way only.

            One pass per 10 ms slot handed down by the RTE task, in this order
            on purpose. There is no second time base, two of them would drift
            apart and no one would know which one to trust.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "bsw.h"
#include "can_if.h"
#include "can_tp.h"
#include "dcm.h"

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Start the basic software in dependency order.
 * @retval E_OK when the CAN controller started, E_NOT_OK otherwise
 * @note   The transport and the diagnostic layer keep running even when the
 *         controller failed, so that a later restart only has to touch the
 *         interface layer.
 */
Std_ReturnType Bsw_Init(void)
{
  Std_ReturnType ret;

  ret = can_if_init(can_tp_rx_indication);

  (void)can_tp_init(dcm_rx_indication);
  (void)dcm_init();

  return ret;
}

/**
 * @brief  10 ms pass of the basic software.
 * @param  now_ms  current tick, handed down by the RTE task
 * @note   Add the next module below, in the order it wants to run.
 */
void Bsw_MainFunction(uint32_t now_ms)
{
  can_if_mainfunction();

  dcm_mainfunction(now_ms);
}
