/* services.c - provide POSIX timing and random-number services */

/*
DESCRIPTION [[guide.ports.services]]
The native macOS and terminal builds share these POSIX services. The
services interface supplies monotonic time in microseconds, sleeping,
and pseudorandom numbers. The presentation interface separately covers
display startup, frame presentation, control position, input, and audio.

Both interfaces live under include/private/port/. An embedded port can
provide its own implementations. The legacy score-file locking and MOTD
pager are desktop services to account for on a filesystem-free target.
*/

#include "private/port/services.h"

#include <errno.h>
#include <stdlib.h>
#include <time.h>

/*******************************************************************************
*
* cb_os_now_us - read the monotonic clock
*
* RETURNS: Monotonic time in microseconds.
*/

CbTime cb_os_now_us
    (
    void
    )
    {
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return (CbTime)value.tv_sec * 1000000u + (CbTime)value.tv_nsec / 1000u;
    }

/*******************************************************************************
*
* cb_os_sleep_us - sleep for the requested interval
*/

void cb_os_sleep_us
    (
    CbTime duration            /* sleep interval in microseconds */
    )
    {
    struct timespec request;
    request.tv_sec = (time_t)(duration / 1000000u);
    request.tv_nsec = (long)(duration % 1000000u) * 1000L;
    while (nanosleep(&request, &request) < 0 && errno == EINTR)
        ;
    }

/*******************************************************************************
*
* cb_os_seed - seed the platform pseudorandom generator
*/

void cb_os_seed
    (
    unsigned long seed         /* seed value */
    )
    {
    srandom((unsigned int)seed);
    }
/*******************************************************************************
*
* cb_os_random - advance the platform pseudorandom generator
*
* RETURNS: The next value from random().
*/

long cb_os_random
    (
    void
    )
    {
    return random();
    }
