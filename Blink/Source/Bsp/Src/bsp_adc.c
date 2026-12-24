/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_adc.c
  Brief   : ADC1, four channels, moved by DMA.

            ADC1 runs in scan mode without continuous conversion: calling
            bsp_adc_start() triggers one round, DMA moves the four results
            into s_raw[] and stops. The caller decides the pace, so the
            hardware stays idle between rounds.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "main.h"
#include "bsp_adc.h"
#include "adc.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Raw values written by DMA, one entry per rank configured in CubeMX.
   Must be static/global: DMA holds a physical address into this buffer. */
static volatile uint16_t s_raw[BSP_ADC_NUM];

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Calibrate ADC1 and trigger the first conversion round.
 * @note   Call once after MX_ADC1_Init().
 */
void bsp_adc_init(void)
{
  /* F1 needs a calibration before the first conversion */
  HAL_ADCEx_Calibration_Start(&hadc1);

  bsp_adc_start();
}

/**
 * @brief  Trigger one scan round over the four channels.
 * @note   Results land in the buffer about 84 us later, so read them in the
 *         next round, not right after this call.
 */
void bsp_adc_start(void)
{
  HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_raw, BSP_ADC_NUM);
}

/**
 * @brief  Get the latest raw value of one channel (0..4095).
 */
uint16_t bsp_adc_get_raw(bsp_adc_ch_t ch)
{
  if (ch >= BSP_ADC_CH_COUNT)
  {
    return 0U;
  }
  return s_raw[ch];
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/