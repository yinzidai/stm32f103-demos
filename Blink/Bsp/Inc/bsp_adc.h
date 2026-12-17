/*==============================================================================
  Project : STM32F103 Blink
  File    : bsp_adc.h
  Brief   : ADC1, four channels, moved by DMA.

            The BSP only schedules a conversion round and hands out raw codes.
            The RTE layer decides when a round starts, see bsp_adc_start().
==============================================================================*/

#ifndef __BSP_ADC_H__
#define __BSP_ADC_H__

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
/* ADC reference voltage (VDDA) in millivolts */
#define BSP_ADC_VREF_MV     3300U
/* 12-bit ADC full scale */
#define BSP_ADC_FULLSCALE   4095U

/* Number of ranks configured in CubeMX */
#define BSP_ADC_NUM         4U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Logical channels.
   The order MUST match the Rank order configured in CubeMX (.ioc),
   because DMA fills the buffer in that same sequence. */
typedef enum
{
  BSP_ADC_CH_IN0 = 0,       /* PA0, ADC1_IN0, Rank 1 */
  BSP_ADC_CH_IN1,           /* PA1, ADC1_IN1, Rank 2 */
  BSP_ADC_CH_IN2,           /* PA2, ADC1_IN2, Rank 3 */
  BSP_ADC_CH_IN3,           /* PA3, ADC1_IN3, Rank 4 */
  BSP_ADC_CH_COUNT
} bsp_adc_ch_t;

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
void     bsp_adc_init(void);
void     bsp_adc_start(void);

uint16_t bsp_adc_get_raw(bsp_adc_ch_t ch);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ADC_H__ */