#include "private/port/services.h"

#include <stdlib.h>

/* A deterministic, no-wait OS adapter for rendering regression tests. */
static CbTime test_time = 1000000;

CbTime cb_os_now_us(void)
    {
    test_time += 1000;
    return test_time;
    }

void cb_os_sleep_us(CbTime duration)
    {
    (void)duration;
    }
void cb_os_seed(unsigned long seed)
    {
    (void)seed;
    srandom(12345u);
    }
long cb_os_random(void)
    {
    return random();
    }
