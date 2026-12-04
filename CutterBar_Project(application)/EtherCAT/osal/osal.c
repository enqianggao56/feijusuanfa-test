/*
 * Licensed under the GNU General Public License version 2 with exceptions. See
 * LICENSE file in the project root for full license information
 */

#include "osal.h"

#include <time.h>
#include <stdlib.h>

#include "tim.h"

#define  timercmp(a, b, CMP)                                \
  (((a)->tv_sec == (b)->tv_sec) ?                           \
   ((a)->tv_usec CMP (b)->tv_usec) :                        \
   ((a)->tv_sec CMP (b)->tv_sec))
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

#define USECS_PER_SEC   1000000
#define USECS_PER_TICK  (USECS_PER_SEC / CFG_TICKS_PER_SECOND)


/* Owned by the SOEM task. Sample at least once per TIM12 wrap. */
uint64_t osal_monotonic_us(void)
{
    static uint32_t previous_sec;
    static uint64_t epoch_sec;
    static uint32_t previous_us;
    uint32_t sec, usec;
    do {
        sec = TIM12->CNT;
        usec = TIM5->CNT;
    } while (sec != TIM12->CNT || (sec == previous_sec && usec < previous_us));
    previous_us = usec;
    if (sec < previous_sec)
        epoch_sec += (uint64_t)TIM12->ARR + 1;
    previous_sec = sec;
    return (epoch_sec + sec) * 1000000ULL + usec;
}

static int gettimeofday(timeval *tv)
{
    uint64_t now = osal_monotonic_us();
    tv->tv_sec = (uint32_t)(now / 1000000);
    tv->tv_usec = (uint32_t)(now % 1000000);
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
   return_value.sec = 946684800U + current_time.tv_sec;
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

   self->stop_time.sec = stop_time.tv_sec;
   self->stop_time.usec = stop_time.tv_usec;
}

boolean osal_timer_is_expired (osal_timert * self)
{
   timeval current_time;
   timeval stop_time;
   int is_not_yet_expired;

   gettimeofday (&current_time);
   stop_time.tv_sec = self->stop_time.sec;
   stop_time.tv_usec = self->stop_time.usec;
   is_not_yet_expired = timercmp (&current_time, &stop_time, <);

   return is_not_yet_expired == FALSE;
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
