/*==============================================================================
  Project : STM32F103 Blink
  File    : std_types.h
  Brief   : Platform independent types and return codes.

            Every layer may include this header. It depends on nothing but the
            C standard library, so it never drags a HAL header along.
==============================================================================*/

#ifndef __STD_TYPES_H__
#define __STD_TYPES_H__

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include <stdint.h>
#include <stdbool.h>

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* Common return codes of every layer */
#define E_OK            0U
#define E_NOT_OK        1U

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* Return type of the module APIs */
typedef uint8_t Std_ReturnType;

#ifdef __cplusplus
}
#endif

#endif /* __STD_TYPES_H__ */