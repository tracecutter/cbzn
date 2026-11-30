/* cbzn.h - shared definitions for the game */

#ifndef CBZN_PRIVATE_H
#define CBZN_PRIVATE_H

#include "cpkg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include <pwd.h>
#include <sys/file.h>
#include <sys/wait.h>
#include "private/port/services.h"
#include "private/port/types.h"

typedef long LONG;

#include "private/config.h"
#include "private/render/colors.h"
#include "private/defs.h"
#include "private/struct.h"
#include "private/extern.h"
#include "private/audio/audio.h"
#include "private/game/encounter.h"

#define TANKDIR "/var/tmp/"

enum
    {
    XOFF = 50,
    YOFF = 50,
    XM = 7,
    XD = 10,
    YM = 7,
    YD = 10
    };

#endif /* CBZN_PRIVATE_H */
