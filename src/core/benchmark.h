#ifndef PATHFIND_BENCHMARK_H
#define PATHFIND_BENCHMARK_H

#include "types.h"

#if defined(__TARGET_84PCE__) || defined(__TI84PCE__) || defined(__eZ80__)
#include <sys/timers.h>
#include <time.h>

static inline void benchmark_timer_start(uint32_t *start_tick)
{
    *start_tick = (uint32_t)clock();
}

static inline uint32_t benchmark_timer_stop_us(uint32_t start_tick)
{
    uint32_t end_tick = (uint32_t)clock();
    uint32_t elapsed_ticks = (end_tick >= start_tick) ? (end_tick - start_tick) : 0;
    /* CEdev clock() runs at 32768 Hz: (ticks * 1000000) / 32768 */
    return (uint32_t)(((uint32_t)elapsed_ticks * 15625UL) / 512UL);
}

#else

#include <time.h>

static inline void benchmark_timer_start(uint32_t *start_time)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    *start_time = (uint32_t)((ts.tv_sec * 1000000UL) + (ts.tv_nsec / 1000UL));
}

static inline uint32_t benchmark_timer_stop_us(uint32_t start_time)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint32_t current = (uint32_t)((ts.tv_sec * 1000000UL) + (ts.tv_nsec / 1000UL));
    return (current >= start_time) ? (current - start_time) : 0;
}

#endif

#endif /* PATHFIND_BENCHMARK_H */
