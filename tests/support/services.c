#include "private/port/services.h"

#include <stdlib.h>

/* A deterministic, no-wait OS adapter for rendering regression tests. */
static CbTime test_time = 1000000;

/*******************************************************************************
*
* cb_os_now_us - advance the deterministic test clock
*
* RETURNS: The updated test time in microseconds.
*/

CbTime cb_os_now_us
    (
    void
    )
    {
    test_time += 1000;
    return test_time;
    }

/*******************************************************************************
*
* cb_os_sleep_us - skip real-time delays in render tests
*/

void cb_os_sleep_us
    (
    CbTime duration            /* requested delay in microseconds */
    )
    {
    (void)duration;
    }
/*******************************************************************************
*
* cb_os_seed - seed the test random generator with a fixed value
*/

void cb_os_seed
    (
    unsigned long seed         /* seed supplied by the game */
    )
    {
    (void)seed;
    srandom(12345u);
    }
/*******************************************************************************
*
* cb_os_random - advance the test random generator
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
