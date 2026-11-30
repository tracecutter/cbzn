#include "private/port/services.h"

#include <errno.h>
#include <stdlib.h>
#include <time.h>

CbTime cb_os_now_us(void)
    {
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return (CbTime)value.tv_sec * 1000000u + (CbTime)value.tv_nsec / 1000u;
    }

void cb_os_sleep_us(CbTime duration)
    {
    struct timespec request;
    request.tv_sec = (time_t)(duration / 1000000u);
    request.tv_nsec = (long)(duration % 1000000u) * 1000L;
    while (nanosleep(&request, &request) < 0 && errno == EINTR)
        ;
    }

void cb_os_seed(unsigned long seed)
    {
    srandom((unsigned int)seed);
    }
long cb_os_random(void)
    {
    return random();
    }
