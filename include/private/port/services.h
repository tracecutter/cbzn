#ifndef CBZONE_OS_H
#define CBZONE_OS_H

#include <stdint.h>

/*
 * The complete gameplay-facing operating-system contract.  Embedded ports
 * provide these four functions; game code does not call POSIX timing or
 * random-number services directly.
 */
typedef uint64_t CbTime;

CbTime cb_os_now_us
    (
    void
    );
void cb_os_sleep_us
    (
    CbTime duration
    );
void cb_os_seed
    (
    unsigned long seed
    );
long cb_os_random
    (
    void
    );

#endif
