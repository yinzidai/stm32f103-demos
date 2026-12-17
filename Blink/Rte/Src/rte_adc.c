/*==============================================================================
  Project : STM32F103 Blink
  File    : rte_adc.c
  Brief   : RTE adapter for the ADC modules. Owns the sampling pace: every
            10 ms it publishes the previous round, then triggers the next one.

            Order matters. A round takes about 42 us, so the results available
            right now are always the ones started in the previous call.
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "rte_adc.h"
#include "rte_interface.h"
#include "bsp_adc.h"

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
static uint16_t Rte_Adc_Convert(bsp_adc_ch_t ch);

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Initialise the ADC driver.
 */
void Rte_Adc_Init(void)
{
  bsp_adc_init();
}

/**
 * @brief  10 ms ADC task, called from Rte_Task_10ms().
 * @note   Publish first, then trigger: the values read here belong to the
 *         round started by the previous call, which is already finished.
 */
void Rte_Adc_Task_10ms(void)
{
  Rte_u16_adc_in0_mv = Rte_Adc_Convert(BSP_ADC_CH_IN0);
  Rte_u16_adc_in1_mv = Rte_Adc_Convert(BSP_ADC_CH_IN1);
  Rte_u16_adc_in2_mv = Rte_Adc_Convert(BSP_ADC_CH_IN2);
  Rte_u16_adc_in3_mv = Rte_Adc_Convert(BSP_ADC_CH_IN3);

  bsp_adc_start();
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
/**
 * @brief  Convert one raw code into millivolts.
 * @retval Millivolts, 0 .. 3300
 */
static uint16_t Rte_Adc_Convert(bsp_adc_ch_t ch)
{
  return (uint16_t)((uint32_t)bsp_adc_get_raw(ch) * BSP_ADC_VREF_MV
                    / BSP_ADC_FULLSCALE);
}