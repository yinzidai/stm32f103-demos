/*==============================================================================
  Project : STM32F103 Blink
  File    : rte_pwm.c
  Brief   : RTE adapter for the PWM outputs.

            The application writes Rte_u16_pwm_PB0_permille, Rte_u16_pwm_PB1_
            permille and Rte_i16_pwm_PA8_deg10, this task copies the change to
            the compare register. Writing only when the value really changed
            keeps the timer registers quiet.

            The servo signal carries an angle, not a pulse width, so the
            conversion to microseconds stays private to this file and the rest
            of the system never sees a number in timer counts.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "rte_pwm.h"
#include "rte_interface.h"
#include "bsp_pwm.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Value last written to each channel */
static uint16_t s_last_PB0_permille;
static uint16_t s_last_PB1_permille;
static int16_t  s_last_PA8_deg10;

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/
static void Rte_Pwm_SetServo(int16_t deg10);

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Start the channels and align the shadow copies with the hardware.
 * @note   The servo is parked at mid position so it does not run to an end
 *         stop while the application is still starting up.
 */
void Rte_Pwm_Init(void)
{
  bsp_pwm_init();

  Rte_u16_pwm_PB0_permille = 0U;
  Rte_u16_pwm_PB1_permille = 0U;
  Rte_i16_pwm_PA8_deg10    = 0;

  s_last_PB0_permille = Rte_u16_pwm_PB0_permille;
  s_last_PB1_permille = Rte_u16_pwm_PB1_permille;
  s_last_PA8_deg10    = Rte_i16_pwm_PA8_deg10;

  Rte_Pwm_SetServo(s_last_PA8_deg10);
}

/**
 * @brief  10 ms PWM task, called from Rte_Task_10ms().
 * @note   Only a channel whose value changed gets written again.
 */
void Rte_Pwm_Task_10ms(void)
{
  if (Rte_u16_pwm_PB0_permille != s_last_PB0_permille)
  {
    s_last_PB0_permille = Rte_u16_pwm_PB0_permille;
    bsp_pwm_set_permille(BSP_PWM_CH_MOTOR_A, s_last_PB0_permille);
  }

  if (Rte_u16_pwm_PB1_permille != s_last_PB1_permille)
  {
    s_last_PB1_permille = Rte_u16_pwm_PB1_permille;
    bsp_pwm_set_permille(BSP_PWM_CH_MOTOR_B, s_last_PB1_permille);
  }

  if (Rte_i16_pwm_PA8_deg10 != s_last_PA8_deg10)
  {
    s_last_PA8_deg10 = Rte_i16_pwm_PA8_deg10;
    Rte_Pwm_SetServo(s_last_PA8_deg10);
  }
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
/**
 * @brief  Turn the servo to an angle.
 * @param  deg10  angle in 0.1 degree, 0 is the middle, +-900 is an end stop
 * @note   An integer 1 degree step is already coarser than the dead band of a
 *         hobby servo, so tenths of a degree are kept. The end stops come
 *         from the calibration in bsp_pwm.h, nothing is hard coded here.
 */
static void Rte_Pwm_SetServo(int16_t deg10)
{
  int32_t  delta_us;
  uint16_t us;

  if (deg10 < -BSP_PWM_SERVO_SPAN_DEG10)
  {
    deg10 = -BSP_PWM_SERVO_SPAN_DEG10;
  }
  else if (deg10 > BSP_PWM_SERVO_SPAN_DEG10)
  {
    deg10 = BSP_PWM_SERVO_SPAN_DEG10;
  }

  delta_us = ((int32_t)deg10
              * (int32_t)(BSP_PWM_SERVO_MAX_US - BSP_PWM_SERVO_MID_US))
             / BSP_PWM_SERVO_SPAN_DEG10;

  us = (uint16_t)((int32_t)BSP_PWM_SERVO_MID_US + delta_us);

  bsp_pwm_set_pulse_us(BSP_PWM_CH_SERVO, us);
}
