#include "private/common.h"
#include "private/game/encounter.h"

/* The production cabinet allowed missiles to begin at 5K, 10K, 20K or
 * 30K.  Use 20K for the default profile; this can become a named option
 * when we expose the original DIP switches. */
#define ARCADE_MISSILE_SCORE 20000L
#define ARCADE_SAUCER_SCORE 2000L
#define ARCADE_SAUCER_MAX_DELAY_US 17000000L

typedef struct
    {
    Bool arcadeEnabled;
    Bool saucerWasPresent;
    long tickUs;
    int saucerDelayTicks;
    unsigned int missileCount;
    } EncounterState;

static EncounterState encounterState;

static int saucerDelayRandomize(void)
    {
    long maxTicks;

    if (encounterState.tickUs <= 0)
        return 0;
    maxTicks = ARCADE_SAUCER_MAX_DELAY_US / encounterState.tickUs;
    if (maxTicks < 1)
        maxTicks = 1;
    return (int)(frand() * (maxTicks + 1));
    }

void encounterInit(Bool arcadeEnabled, int delay)
    {
    encounterState.arcadeEnabled = arcadeEnabled;
    encounterState.saucerWasPresent = False;
    encounterState.tickUs = (long)delay * 12000L;
    encounterState.saucerDelayTicks = 0;
    encounterState.missileCount = 0;
    }

Bool encounterArcadeIsEnabled(void)
    {
    return encounterState.arcadeEnabled;
    }

Bool encounterMissileShouldStart(LONG score)
    {
    if (!encounterState.arcadeEnabled || score < ARCADE_MISSILE_SCORE)
        return False;
    return frand() >= 0.5;
    }

void encounterMissileRecord(void)
    {
    encounterState.missileCount++;
    }

Bool encounterSupertankShouldUse(void)
    {
    /* The byte-sized original counter selects supertanks for 5..127 and
   * returns to slow tanks for 128..255. */
    unsigned int count = encounterState.missileCount & 0xff;
    return encounterState.arcadeEnabled && count >= 5 && count < 128;
    }

Bool encounterSaucerSpawnDueUpdate(LONG score, Bool saucerPresent)
    {
    if (!encounterState.arcadeEnabled)
        return False;

    if (saucerPresent)
        {
        encounterState.saucerWasPresent = True;
        return False;
        }

    if (encounterState.saucerWasPresent)
        {
        encounterState.saucerWasPresent = False;
        encounterState.saucerDelayTicks = saucerDelayRandomize();
        }

    if (score < ARCADE_SAUCER_SCORE)
        return False;
    if (encounterState.saucerDelayTicks > 0)
        {
        encounterState.saucerDelayTicks--;
        return False;
        }

    encounterState.saucerWasPresent = True;
    return True;
    }
