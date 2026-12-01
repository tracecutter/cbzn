/* encounter.c - schedule arcade encounters */

/*
DESCRIPTION [[guide.game]]
The arcade profile schedules one main enemy at a time. A flying saucer can
appear alongside it after 2,000 points. The scheduler allows one saucer at a
time and starts a random delay when it disappears.

From 20,000 points, each eligible encounter has an even chance of becoming
a missile run. The low byte of the missile count controls supertank
eligibility. Counts 5 through 127 select supertanks when a tank is due.
The game loop decides when to ask for a new encounter, and move.c populates
the world and updates the active objects.
*/

#include "private/cbzn.h"
#include "private/game/encounter.h"

/*
 * The production cabinet allowed missiles to begin at 5K, 10K, 20K or
 * 30K.  Use 20K for the default profile; this can become a named option
 * when we expose the original DIP switches.
 */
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

LOCAL EncounterState encounterState;

/*******************************************************************************
*
* saucerDelayRandomize - choose a saucer respawn delay
*
* RETURNS: The delay in game ticks, or 0 if the tick length is invalid.
*/

LOCAL int saucerDelayRandomize
    (
    void
    )
    {
    long maxTicks;

    if (encounterState.tickUs <= 0)
        return 0;
    maxTicks = ARCADE_SAUCER_MAX_DELAY_US / encounterState.tickUs;
    if (maxTicks < 1)
        maxTicks = 1;
    return (int)(frand() * (maxTicks + 1));
    }

/*******************************************************************************
*
* encounterInit - reset the encounter scheduler
*/

void encounterInit
    (
    Bool arcadeEnabled,        /* enable arcade progression */
    int delay                  /* tick length in 12 ms units */
    )
    {
    encounterState.arcadeEnabled = arcadeEnabled;
    encounterState.saucerWasPresent = FALSE;
    encounterState.tickUs = (long)delay * 12000L;
    encounterState.saucerDelayTicks = 0;
    encounterState.missileCount = 0;
    }

/*******************************************************************************
*
* encounterArcadeIsEnabled - query arcade encounter progression
*
* RETURNS: TRUE when arcade progression is enabled, otherwise FALSE.
*/

Bool encounterArcadeIsEnabled
    (
    void
    )
    {
    return encounterState.arcadeEnabled;
    }

/*******************************************************************************
*
* encounterMissileShouldStart - decide whether to start a missile run
*
* Once the player reaches the arcade score threshold, the scheduler
* chooses a missile run half the time.
*
* RETURNS: TRUE when a missile run is selected, otherwise FALSE.
*/

Bool encounterMissileShouldStart
    (
    LONG score                 /* current player score */
    )
    {
    if (!encounterState.arcadeEnabled || score < ARCADE_MISSILE_SCORE)
        return FALSE;
    return frand() >= 0.5;
    }

/*******************************************************************************
*
* encounterMissileRecord - count a missile run
*/

void encounterMissileRecord
    (
    void
    )
    {
    encounterState.missileCount++;
    }

/*******************************************************************************
*
* encounterSupertankShouldUse - decide whether to use a supertank
*
* Arcade progression uses the low byte of the missile count. Counts from
* 5 through 127 select supertanks.
*
* RETURNS: TRUE when a supertank should be used, otherwise FALSE.
*/

Bool encounterSupertankShouldUse
    (
    void
    )
    {
    unsigned int count = encounterState.missileCount & 0xff;
    return encounterState.arcadeEnabled && count >= 5 && count < 128;
    }

/*******************************************************************************
*
* encounterSaucerSpawnDueUpdate - advance the saucer respawn timer
*
* Start a delay when a saucer disappears. Count down while the player
* meets the arcade saucer score threshold.
*
* RETURNS: TRUE when the caller should spawn a saucer, otherwise FALSE.
*/

Bool encounterSaucerSpawnDueUpdate
    (
    LONG score,                /* current player score */
    Bool saucerPresent         /* a saucer is still in play */
    )
    {
    if (!encounterState.arcadeEnabled)
        return FALSE;

    if (saucerPresent)
        {
        encounterState.saucerWasPresent = TRUE;
        return FALSE;
        }

    if (encounterState.saucerWasPresent)
        {
        encounterState.saucerWasPresent = FALSE;
        encounterState.saucerDelayTicks = saucerDelayRandomize();
        }

    if (score < ARCADE_SAUCER_SCORE)
        return FALSE;
    if (encounterState.saucerDelayTicks > 0)
        {
        encounterState.saucerDelayTicks--;
        return FALSE;
        }

    encounterState.saucerWasPresent = TRUE;
    return TRUE;
    }
