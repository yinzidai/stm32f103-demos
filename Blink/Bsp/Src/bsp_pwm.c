/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_pwm.c
  Brief   : PWM outputs of the board.

            One table maps a logical output to its timer, channel, full scale
            value and period. The timer base itself is set up by CubeMX in
            tim.c, this file only starts the channels and moves the compare
            value. ARR preload is enabled, so a new compare value is latched
            at the next update event and never cuts a running pulse short.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "main.h"
#include "tim.h"
#include "bsp_pwm.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Physical description of one output */
typedef struct
{
  TIM_HandleTypeDef *htim;
  uint32_t           channel;
  uint16_t           fullscale;   /* ARR + 1, one whole period in counts */
  uint16_t           period_us;   /* the same period, in microseconds     */
} bsp_pwm_pin_t;

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Order MUST match bsp_pwm_ch_t */
static const bsp_pwm_pin_t s_pin_map[BSP_PWM_CH_COUNT] =
{
  { &htim3, TIM_CHANNEL_3,  3600U,    50U },   /* BSP_PWM_CH_MOTOR_A */
  { &htim3, TIM_CHANNEL_4,  3600U,    50U },   /* BSP_PWM_CH_MOTOR_B */
  { &htim1, TIM_CHANNEL_1, 20000U, 20000U },   /* BSP_PWM_CH_SERVO   */
};

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Start every PWM channel.
 * @note   The timers are already initialised by MX_TIM1_Init() and
 *         MX_TIM3_Init(). For TIM1 this call also enables the main output.
 */
void bsp_pwm_init(void)
{
  uint8_t ch;

  for (ch = 0U; ch < BSP_PWM_CH_COUNT; ch++)
  {
    (void)HAL_TIM_PWM_Start(s_pin_map[ch].htim, s_pin_map[ch].channel);
  }
}

/**
 * @brief  Set a channel to a duty cycle.
 * @param  ch        logical output, see bsp_pwm_ch_t
 * @param  permille  duty cycle in per mille, above 1000 is clamped
 */
void bsp_pwm_set_permille(bsp_pwm_ch_t ch, uint16_t permille)
{
  const bsp_pwm_pin_t *p;
  uint32_t             compare;

  if (ch >= BSP_PWM_CH_COUNT)
  {
    return;
  }

  if (permille > BSP_PWM_FULL_PERMILLE)
  {
    permille = BSP_PWM_FULL_PERMILLE;
  }

  p       = &s_pin_map[ch];
  compare = ((uint32_t)p->fullscale * (uint32_t)permille)
            / BSP_PWM_FULL_PERMILLE;

  __HAL_TIM_SET_COMPARE(p->htim, p->channel, compare);
}

/**
 * @brief  Set a channel to a pulse width.
 * @param  ch  logical output, see bsp_pwm_ch_t
 * @param  us  high level time in microseconds, above the period is clamped
 * @note   Meant for the servo, where the pulse width carries the angle.
 */
void bsp_pwm_set_pulse_us(bsp_pwm_ch_t ch, uint16_t us)
{
  const bsp_pwm_pin_t *p;
  uint32_t             compare;

  if (ch >= BSP_PWM_CH_COUNT)
  {
    return;
  }

  p = &s_pin_map[ch];

  if (us > p->period_us)
  {
    us = p->period_us;
  }

  compare = ((uint32_t)p->fullscale * (uint32_t)us) / (uint32_t)p->period_us;

  __HAL_TIM_SET_COMPARE(p->htim, p->channel, compare);
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
