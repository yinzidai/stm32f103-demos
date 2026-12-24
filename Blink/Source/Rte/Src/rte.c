/*==============================================================================
  Project : STM32F103 Blink
  File    : rte.c
  Brief   : Runtime environment - periodic task scheduling.

            The scheduler knows nothing about peripherals: a period task only
            calls the matching module task, e.g. Rte_Adc_Task_10ms().
==============================================================================*/

/*============================================================================*/
/*                                  INCLUDES                                  */
/*============================================================================*/
#include "main.h"
#include "rte.h"
#include "bsw.h"
#include "rte_adc.h"
#include "rte_dio.h"
#include "rte_pwm.h"

/*============================================================================*/
/*                                  DEFINES                                   */
/*============================================================================*/
/* Number of entries in s_task_list. The macro is expanded at its point of
   use, which is always below s_task_list[], so the sizeof below is valid. */
#define RTE_TASK_NUM   (sizeof(s_task_list) / sizeof(s_task_list[0]))

/*============================================================================*/
/*                                  TYPEDEF                                   */
/*============================================================================*/
/* One entry of the periodic task list */
typedef struct
{
  void      (*pfn)(void);   /* task entry                        */
  uint32_t    period;       /* period in milliseconds            */
  uint32_t    last;         /* tick of the previous execution    */
} rte_task_t;

/* Execution counters, one field per task slot.
   Incremented at the entry of the matching Rte_Task_xxx(). */
typedef struct
{
  uint32_t    cnt_10ms;     /* Rte_Task_10ms executions          */
} rte_counter_t;

/*============================================================================*/
/*                                 VARIABLES                                  */
/*============================================================================*/
/* Periodic task list. Add new tasks here. */
static rte_task_t s_task_list[] =
{
  { Rte_Task_10ms, 10U, 0U },
};

/* Execution counters, cleared at startup */
static rte_counter_t coret;

/*============================================================================*/
/*                              LOCAL PROTOTYPES                              */
/*============================================================================*/
static uint32_t Rte_GetTick(void);

/*============================================================================*/
/*                              GLOBAL FUNCTIONS                              */
/*============================================================================*/
/**
 * @brief  Initialise every RTE module and align the task list.
 */
void Rte_Init(void)
{
  uint32_t now;
  uint32_t i;

  Rte_Dio_Init();
  Rte_Adc_Init();
  Rte_Pwm_Init();
  (void)Bsw_Init();

  now = Rte_GetTick();
  for (i = 0U; i < RTE_TASK_NUM; i++)
  {
    s_task_list[i].last = now;
  }
}

/**
 * @brief  Run every task whose period has expired.
 * @note   Call this from the main loop. Never blocks.
 */
void Rte_MainFunction(void)
{
  uint32_t now = Rte_GetTick();
  uint32_t i;

  for (i = 0U; i < RTE_TASK_NUM; i++)
  {
    /* Unsigned subtraction keeps the 32-bit tick rollover correct */
    if ((now - s_task_list[i].last) >= s_task_list[i].period)
    {
      s_task_list[i].last = now;
      s_task_list[i].pfn();
    }
  }
}

/**
 * @brief  10 ms task slot.
 * @note   Add the 10 ms work of every module here.
 */
void Rte_Task_10ms(void)
{
  coret.cnt_10ms++;
  Rte_Dio_Task_10ms();
  Rte_Adc_Task_10ms();
  Rte_Pwm_Task_10ms();
  Bsw_MainFunction(Rte_GetTick());
}

/*============================================================================*/
/*                              LOCAL FUNCTIONS                               */
/*============================================================================*/
/**
 * @brief  Time base of the scheduler.
 * @note   Wrapped on purpose: replace the body with a dedicated 1 ms counter
 *         refreshed by a timer interrupt, without touching the callers.
 */
static uint32_t Rte_GetTick(void)
{
  return HAL_GetTick();
}