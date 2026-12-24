/*==============================================================================
  Project : STM32F103 Blink
  File    : bsw.h
  Brief   : Basic software startup and periodic entry.

            One place that knows the order in which the basic software modules
            come up and the order in which they run. Everything above this
            layer calls these two functions and nothing else, so adding a
            module below never changes the caller.
==============================================================================*/

#ifndef __BSW_H__
#define __BSW_H__

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "std_types.h"

/*============================================================================*/
/*                             GLOBAL PROTOTYPES                              */
/*============================================================================*/
Std_ReturnType Bsw_Init(void);
void           Bsw_MainFunction(uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* __BSW_H__ */
