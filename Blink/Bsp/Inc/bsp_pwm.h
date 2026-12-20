/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_pwm.h
  Brief   : PWM outputs of the board.

            The channels do not share a time base: TIM3 runs at 20 kHz for the
            motors, TIM1 runs at 50 Hz for the servo. Each channel therefore
            owns its own full scale value and its own period, and the compare
            value is derived per channel instead of from one common formula.
==============================================================================*/

#ifndef __BSP_PWM_H__
#define __BSP_PWM_H__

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
/* Duty cycle at full on, unit: per mille */
#define BSP_PWM_FULL_PERMILLE      1000U

/* Servo pulse width, unit: microsecond, 500/1500/2500 = -90/0/+90 degree */
#define BSP_PWM_SERVO_MIN_US       500U
#define BSP_PWM_SERVO_MID_US       1500U
#define BSP_PWM_SERVO_MAX_US       2500U

/* Travel from the middle to either end stop, unit: 0.1 degree */
#define BSP_PWM_SERVO_SPAN_DEG10   900

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Logical PWM outputs */
typedef enum
{
  BSP_PWM_CH_MOTOR_A = 0,   /* PB0, TIM3_CH3, 20 kHz, TB6612 PWMA */
  BSP_PWM_CH_MOTOR_B,       /* PB1, TIM3_CH4, 20 kHz, TB6612 PWMB */
  BSP_PWM_CH_SERVO,         /* PA8, TIM1_CH1, 50 Hz                */
  BSP_PWM_CH_COUNT
} bsp_pwm_ch_t;

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
void bsp_pwm_init(void);
void bsp_pwm_set_permille(bsp_pwm_ch_t ch, uint16_t permille);
void bsp_pwm_set_pulse_us(bsp_pwm_ch_t ch, uint16_t us);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_PWM_H__ */
