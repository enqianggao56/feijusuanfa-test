/*
 * Licensed under the GNU General Public License version 2 with exceptions. See
 * LICENSE file in the project root for full license information
 */

#include "osal.h"

#include <time.h>
#include <stdlib.h>

#include "tim.h"

#define  timeradd(a, b, result)                             \
  do {                                                      \
    (result)->tv_sec = (a)->tv_sec + (b)->tv_sec;           \
    (result)->tv_usec = (a)->tv_usec + (b)->tv_usec;        \
    if ((result)->tv_usec >= 1000000)                       \
    {                                                       \
       ++(result)->tv_sec;                                  \
       (result)->tv_usec -= 1000000;                        \
    }                                                       \
  } while (0)
#define  timersub(a, b, result)                             \
  do {                                                      \
    (result)->tv_sec = (a)->tv_sec - (b)->tv_sec;           \
    (result)->tv_usec = (a)->tv_usec - (b)->tv_usec;        \
    if ((result)->tv_usec < 0) {                            \
      --(result)->tv_sec;                                   \
      (result)->tv_usec += 1000000;                         \
    }                                                       \
  } while (0)

#define OSAL_SECONDS_MODULUS 50001U
#define USECS_PER_SEC   1000000
#define USECS_PER_TICK  (USECS_PER_SEC / CFG_TICKS_PER_SECOND)


int gettimeofday(timeval *tv)
{
    uint32_t sec, us, verify_sec;

    do
    {
        sec = __HAL_TIM_GET_COUNTER(&htim12);
        us = __HAL_TIM_GET_COUNTER(&htim5);
        verify_sec = __HAL_TIM_GET_COUNTER(&htim12);
        // 翻转后的首个微秒可能早于从定时器进位
    } while ((sec != verify_sec) || (us == 0U));
    
    tv->tv_usec = us;
    tv->tv_sec = sec;

   return 0;
}

int osal_usleep (uint32 usec)
{
   osal_timert qtime;
   osal_timer_start(&qtime, usec);

   while(!osal_timer_is_expired(&qtime));
   return 0;
}

int osal_gettimeofday(timeval *tv)
{
   return gettimeofday(tv);
}

ec_timet osal_current_time (void)
{
   timeval current_time;
   ec_timet return_value;

   gettimeofday (&current_time);
   return_value.sec = current_time.tv_sec;
   return_value.usec = current_time.tv_usec;
   return return_value;
}

void osal_timer_start (osal_timert * self, uint32 timeout_usec)
{
   timeval start_time;
   timeval timeout;
   timeval stop_time;

   gettimeofday (&start_time);
   timeout.tv_sec = timeout_usec / USECS_PER_SEC;
   timeout.tv_usec = timeout_usec % USECS_PER_SEC;
   timeradd (&start_time, &timeout, &stop_time);

   self->stop_time.sec = stop_time.tv_sec % OSAL_SECONDS_MODULUS;
   self->stop_time.usec = stop_time.tv_usec;
}

boolean osal_timer_is_expired (osal_timert * self)
{
   timeval current_time;
   timeval stop_time;
   uint32_t elapsed_sec;

   gettimeofday (&current_time);
   stop_time.tv_sec = self->stop_time.sec;
   stop_time.tv_usec = self->stop_time.usec;
   // SOEM 超时远小于半个秒计数器周期
   elapsed_sec = (current_time.tv_sec + OSAL_SECONDS_MODULUS - stop_time.tv_sec) %
                 OSAL_SECONDS_MODULUS;
   if (elapsed_sec == 0U)
   {
      return current_time.tv_usec >= stop_time.tv_usec;
   }
   return elapsed_sec <= OSAL_SECONDS_MODULUS / 2U;
}

void *osal_malloc(size_t size)
{
   return malloc(size);
}

void osal_free(void *ptr)
{
   free(ptr);
}

int osal_thread_create(void *thandle, int stacksize, void *func, void *param)
{
//   thandle = task_spawn ("worker", func, 6,stacksize, param);
   if(!thandle)
   {
      return 0;
   }
   return 1;
}

int osal_thread_create_rt(void *thandle, int stacksize, void *func, void *param)
{
//   thandle = task_spawn ("worker_rt", func, 15 ,stacksize, param);
   if(!thandle)
   {
      return 0;
   }
   return 1;
}
