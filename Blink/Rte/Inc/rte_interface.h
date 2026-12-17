/*==============================================================================
  Project : STM32F103 Blink
  File    : rte_interface.h
  Brief   : Every RTE signal shared between the RTE layer and the application.

            Naming rule: Rte_<type>_<signal>

              u8  : uint8     e.g. Rte_u8_motor_state
              u16 : uint16    e.g. Rte_u16_adc_in1_mv
              sg  : float32   e.g. Rte_sg_current

            Integer types are preferred: the Cortex-M3 has no FPU, so a
            float costs a call into the soft-float library.

            Direction is one way: only a RTE module writes a signal, the
            application only reads it.
==============================================================================*/

#ifndef __RTE_INTERFACE_H__
#define __RTE_INTERFACE_H__

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "main.h"
#include <stdbool.h>

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* ---- ADC, unit: millivolt ---- */
extern uint16_t Rte_u16_adc_in0_mv;    /* PA0, ADC1_IN0 */
extern uint16_t Rte_u16_adc_in1_mv;    /* PA1, ADC1_IN1 */
extern uint16_t Rte_u16_adc_in2_mv;    /* PA2, ADC1_IN2 */
extern uint16_t Rte_u16_adc_in3_mv;    /* PA3, ADC1_IN3 */

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* __RTE_INTERFACE_H__ */