/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_dio.c
  Brief   : Digital outputs of the board.

            One table maps a logical output to its port, pin and polarity, so
            supporting another output is a matter of one more row.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "main.h"
#include "bsp_dio.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Physical description of one output */
typedef struct
{
  GPIO_TypeDef *port;
  uint16_t      pin;
  bool          active_low;   /* true: writing 0 turns the output on */
} bsp_dio_pin_t;

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Order MUST match bsp_dio_ch_t */
static const bsp_dio_pin_t s_pin_map[BSP_DIO_CH_COUNT] =
{
  { GPIOC, GPIO_PIN_13, true },     /* BSP_DIO_LED */
};

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Drive every output to its inactive level.
 * @note   The pins themselves are configured by MX_GPIO_Init().
 */
void bsp_dio_init(void)
{
  uint8_t ch;

  for (ch = 0U; ch < BSP_DIO_CH_COUNT; ch++)
  {
    bsp_dio_set((bsp_dio_ch_t)ch, false);
  }
}

/**
 * @brief  Turn one logical output on or off.
 * @param  ch  logical output, see bsp_dio_ch_t
 * @param  on  true: active, false: inactive
 */
void bsp_dio_set(bsp_dio_ch_t ch, bool on)
{
  const bsp_dio_pin_t *p;
  GPIO_PinState        level;

  if (ch >= BSP_DIO_CH_COUNT)
  {
    return;
  }

  p     = &s_pin_map[ch];
  level = on ? GPIO_PIN_SET : GPIO_PIN_RESET;

  if (p->active_low)
  {
    level = (level == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
  }

  HAL_GPIO_WritePin(p->port, p->pin, level);
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/