/*==============================================================================
  Project : STM32F103 Blink
  File    : rte_interface.h
  Brief   : Every RTE signal shared between the RTE layer and the application.

            Naming rule: Rte_<type>_<pin>_<meaning>

              bl  : bool      e.g. Rte_bl_dio_PC13
              u8  : uint8     e.g. Rte_u8_dio_PB0
              u16 : uint16    e.g. Rte_u16_adc_PA1_mv
              u32 : uint32    e.g. Rte_u32_can_rx_count
              i16 : int16     e.g. Rte_i16_pwm_PA8_deg10
              sg  : float32   e.g. Rte_sg_adc_PA1_v

            The pin is part of the name until the board wiring is frozen. Once
            a pin carries a real job, rename the signal after the job, e.g.
            Rte_bl_motor_en, and the readers keep working unchanged.

            Integer types are preferred: the Cortex-M3 has no FPU, so a
            float costs a call into the soft-float library.

            Direction: the ADC style signals are written by the RTE module and
            only read by the application. The DIO and PWM signals go the other
            way, the application writes them and the RTE module copies them to
            the pins.
==============================================================================*/

#ifndef __RTE_INTERFACE_H__
#define __RTE_INTERFACE_H__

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

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* ---- ADC, unit: millivolt ---- */
extern uint16_t Rte_u16_adc_PA0_mv;    /* ADC1_IN0 */
extern uint16_t Rte_u16_adc_PA1_mv;    /* ADC1_IN1 */
extern uint16_t Rte_u16_adc_PA2_mv;    /* ADC1_IN2 */
extern uint16_t Rte_u16_adc_PA3_mv;    /* ADC1_IN3 */

/* ---- Digital outputs, true: on ---- */
extern bool Rte_bl_dio_PC13;           /* on board LED */

/* ---- PWM outputs, duty cycle unit: per mille ---- */
extern uint16_t Rte_u16_pwm_PB0_permille;   /* motor A, TIM3_CH3 */
extern uint16_t Rte_u16_pwm_PB1_permille;   /* motor B, TIM3_CH4 */

/* ---- PWM outputs, servo angle unit: 0.1 degree ---- */
extern int16_t Rte_i16_pwm_PA8_deg10;       /* servo, 0 = middle */

/* ---- CAN, observation of the received traffic ---- */
extern uint32_t Rte_u32_can_rx_count;       /* frames copied since reset  */
extern uint32_t Rte_u32_can_drop_count;     /* frames lost, queue full    */
extern uint32_t Rte_u32_can_last_id;        /* identifier of the last one */
extern uint8_t  Rte_u8_can_last_dlc;        /* its payload length         */
extern uint8_t  Rte_u8_can_last_data[8];    /* its payload                */

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* __RTE_INTERFACE_H__ */