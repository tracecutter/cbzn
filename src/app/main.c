/* main.c - cbzn game entry */

/*
TITLE [[meta.title]]
cbzn

TAGLINE [[meta.tagline]]
Battlezone Tank Combat Game

SUMMARY [[meta.brief]]
cbzn is a port of Atari's 1980 vector tank game Battlezone. Drive a tank,
use your radar to find enemies, and maneuver around obstacles to line up
shots.

AUTHOR [[meta.author]]
John Fogelin

DESCRIPTION [[section.overview]]
cbzn is a vector tank game whose implementation descended from the Atari Battlezone game
originally released in 1980. This implementation builds on earlier ports,
with special acknowledgement to:

Version 1.0 in Fortran by Justin S. Revenaugh -- MIT (5/86)
C port and modifications by Todd W. Mummert -- CMU (12/90)

The objective is to drive a tank around a battlefield, use the radar to locate enemies,
and maneuver around obstacles while lining up shots. Free-drive mode lets you explore the
same world without losing a tank to enemy attacks.

All views share the same game simulation and framebuffer.

COPYRIGHT [[meta.copyright]]
Original Copyright Notice: This program is freely distributable on a nonprofit basis as long as
this notice is maintained on all copies. Inclusion of any program code or derivative
thereof for commercial purposes is expressly forbidden. December 10, 1990.

LICENSE [[meta.license]]
See the file LICENSE for details.
*/

#include "private/cbzn.h"

LOCAL struct options options;
struct options *pOptions = &options;

/*******************************************************************************
*
* worldBuild - initialize world objects and assign their salvos
*
* Just initialize the array prior to starting play.  Associate
* the salvos with the correct objects.  Set the cosines of some
* of the angles to 1.
*/

LOCAL void worldBuild
    (
    struct obj *pObjs          /* world object array, with the player first */
    )
    {
    struct obj *pSalvo;
    struct obj *pObj;
    struct obj *pPlayer = pObjs;
    int ixSalvo, ixPart;

    pPlayer->type = IS_PLAYER;    /* player is always the first */
    pPlayer->attr = START_LIVING; /* object.  Same size as the */
    pPlayer->criticalx = 45.0;    /* other tanks.  */
    pPlayer->criticaly = 70.0;
    for (pObj = pObjs; pObj < pObjs + pOptions->mobjects; pObj++)
        {
        pObj->ca = 1.0;                        /* for those objects which */
        for (ixPart = 0; ixPart < 5; ixPart++) /* have rotating parts, set */
            pObj->dc[ixPart].ctp = pObj->dc[ixPart].cta =
                1.0;                           /* the cos to 1.0 */
        }

    pSalvo = pObjs + pOptions->sstart; /* player gets msalvos, each  */
    pPlayer->pSalvo = pSalvo;          /* enemy gets one.  the salvos */
    for (ixSalvo = 0; ixSalvo < pOptions->msalvos; ixSalvo++)
        {                              /* must know who their owner */
        pSalvo->pSalvo = pPlayer;      /* is for a variety of reasons */
        pSalvo->type = IS_SALVO;       /* first the player */
        pSalvo->lntype = LN_SALVO;
        pSalvo++;
        }
    for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
        {
        pObj->pSalvo = pSalvo; /* now the enemies */
        pSalvo->pSalvo = pObj;
        pSalvo->type = IS_SALVO;
        pSalvo->lntype = LN_SALVO;
        pSalvo++;
        }
    }

#define BENCHMARK_WARMUP_FRAMES 60

LOCAL const char *const benchmarkMetrics[] = {
    "input and update", "draw and late update", "present", "frame with pacing"
    };

/*******************************************************************************
*
* benchmarkTimeCompare - order two timing samples for percentile calculation
*
* RETURNS: Negative, zero, or positive according to the order of the samples.
*/

LOCAL int benchmarkTimeCompare
    (
    const void *pFirst,        /* first timing sample */
    const void *pSecond        /* second timing sample */
    )
    {
    CbTime first = *(const CbTime *)pFirst;
    CbTime second = *(const CbTime *)pSecond;
    return (first > second) - (first < second);
    }

/*******************************************************************************
*
* benchmarkReport - print median and nearest-rank p95 for each measured phase
*/

LOCAL void benchmarkReport
    (
    CbTime *pTimings,          /* samples grouped by metric */
    int frames                 /* sample count per metric */
    )
    {
    fprintf(stderr, "\nFrame timing (%d frames, %d warm-up, budget %d ms)\n",
            frames, BENCHMARK_WARMUP_FRAMES, pOptions->delay * 12);
    fprintf(stderr, "%-22s %10s %10s\n", "Phase", "Median ms", "P95 ms");
    for (size_t i = 0; i < NELEMENTS(benchmarkMetrics); ++i)
        {
        CbTime *pSamples = pTimings + i * frames;
        qsort(pSamples, frames, sizeof(*pSamples), benchmarkTimeCompare);
        double median = (pSamples[(frames - 1) / 2] / 2.0 +
                         pSamples[frames / 2] / 2.0) / 1000.0;
        double p95 = pSamples[(95 * frames + 99) / 100 - 1] / 1000.0;
        fprintf(stderr, "%-22s %10.3f %10.3f\n", benchmarkMetrics[i], median, p95);
        }
    }

/*******************************************************************************
*
* main - run the game loop
*
* The main routine for cbzone.  Probably more complicated than it
* need be... but it takes care of all the interobject dependencies.
* Therefore other routines work on a single object (in general).
* worldPopulate() will place however many objects it can, while
* radarUpdate() needs to know where all the enemies are.
*
* RETURNS: The process exit status.
*/

int main
    (
    int argc,                  /* number of command-line arguments */
    char *argv[]               /* command-line argument vector */
    )
    {
    struct obj *pObjs;
    struct obj *pPlayer;
    struct obj *pObj;
    struct obj *pObjOther;
    struct obj *pSalvo;
    char cKey;
    float alpha, ddx2, ddx, ddy2, ddy, dif, diff, dx, dy, v, distanceSq;
    float blockCollisionRadius = 100.0;
    float blockCollisionRadiusSq = 10000.0;
    float check, testx, testy;
    float landerthreshold = 0.5;
    float threshold = 0.7;
    int deathTicks, ixSalvo, bonusScoreTier;
    Position_t joystickPosition;
    int nMissilesActive = 0;
    int missileWaitTicks = 0;
    int missileWaitLimitTicks = 1200;
    int nTanksRemaining = 3;
    LONG score = 0;
    LONG lastBonusScoreTier = 0;
    Bool salvoWarningNeeded, sightWarningNeeded, inputEventReceived,
         tankStranded;
    Bool crosshairsAligned = FALSE;
    Bool blocked_flag = FALSE;
    Bool collisionAudioActive = FALSE;
    Bool playerDead = FALSE;
    Bool firstMissileRun = TRUE;
    Bool firstMissilePending = TRUE;
    Bool keyReady = TRUE;
    Bool landerIndicator = FALSE;
    Bool missileIndicator = FALSE;
    Bool missileRunActive = FALSE;
    Bool salvoWarningShown = FALSE;
    Bool highGear = FALSE;
    Bool sightWarningShown = FALSE;
    Bool player_driving = FALSE;
    //  extern long time();  ***HACK HACK HACK EricFo removed this
    CbTime frameStartUs;
    CbTime frameEndUs;
    long frameSleepUs, frameBudgetUs;
    CbTime *pTimings = NULL;
    CbTime drawStartUs = 0, presentStartUs = 0;
    int benchmarkFrames = 0;
    int warmupFrames = BENCHMARK_WARMUP_FRAMES;

    optionsParse(argc, argv);
    if (pOptions->benchmarkFrames)
        {
        benchmarkFrames = pOptions->benchmarkFrames;
        pTimings = calloc(NELEMENTS(benchmarkMetrics) * benchmarkFrames,
                          sizeof(*pTimings));
        if (!pTimings)
            {
            fprintf(stderr, "Unable to allocate frame timing samples.\n");
            return 1;
            }
        cb_os_seed(1);
        }
    gprinqconfig();
    frameBudgetUs = pOptions->delay * 1.2e4;
    encounterInit(pOptions->original, pOptions->delay);

    /* now that we have parsed the options, we know how large to */
    /* make the world.  Use calloc here as most of the array     */
    /* should start off 0.                                       */

    pPlayer = pObjs = (struct obj *)calloc(pOptions->mobjects, sizeof(struct obj));

    if (pObjs == NULL)
        {
        printf("Malloc failed...trying to create too many objects?\n");
        exit(1);
        }

    worldBuild(pObjs);                              /* prepare the main array */
    if (!pTimings)
        cb_os_seed((unsigned long)cb_os_now_us());  /* start things off randomly */
    cabinetInit();
    hudUpdate(missileIndicator, landerIndicator, score, nTanksRemaining,
              highGear, FALSE);
    crosshairsUpdate(crosshairsAligned);
    gprinqcursor(&joystickPosition);
    inputEventReceived = gprcondeventwait(&cKey, &joystickPosition);
    joystickUpdate(&joystickPosition, highGear, pPlayer);

    /* place the objects out there to start the game.  if the player is */
    /* is_new, then the objects are placed at a random distance, else   */
    /* the objects get placed on the horizon.                           */

    worldPopulate(pObjs, missileRunActive, score);
    pPlayer->attr &= ~IS_NEW;  /* now the objects can be */
                               /* placed at the horizon. */

    /* now calculate ranges to all the objects and translate them */
    /* into a player-centric coordinate system                    */

    pPlayer->ca = cos(pPlayer->azm);
    pPlayer->sa = sin(pPlayer->azm);
    for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects; pObj++)
        if (pObj->attr & IS_ALIVE)
            {
            dx = pObj->x - pPlayer->x;
            dy = pObj->y - pPlayer->y;
            pObj->range = sqrt(dx * dx + dy * dy);
            pObj->proy = -dx * pPlayer->sa + dy * pPlayer->ca;
            pObj->prox = dx * pPlayer->ca + dy * pPlayer->sa;
            }

    radarUpdate(pObjs);
    horizonDraw(pPlayer->azm);

    /* now the work really starts....we just iterate through */
    /* the following loop until the player dies or quits     */
    while (1)
        {
        frameStartUs = cb_os_now_us();
        gprinqcursor(&joystickPosition);
        inputEventReceived = gprcondeventwait(&cKey, &joystickPosition);

        if (inputEventReceived && cKey == 'Q')
            {
            free(pTimings);
            free(pObjs);
            return 0;
            //      exit(scoresProcess(score));  //HACK OUT by Eric Fogelin
            }

        if (inputEventReceived && cKey == 'R')
            {
            clearentirescreen();
            cabinetDraw();
            hudUpdate(FALSE, FALSE, -1, 0, FALSE, TRUE);
            hudUpdate(missileIndicator, landerIndicator, score, nTanksRemaining,
                      highGear, FALSE);
            if (sightWarningShown)
                hudMessageUpdate(1, FALSE);
            if (pPlayer->attr & IS_BLOCKED)
                hudMessageUpdate(2, FALSE);
            if (salvoWarningShown)
                hudMessageUpdate(3, FALSE);
            radarUpdate(pObjs);
            crosshairsUpdate(crosshairsAligned);
            horizonDraw(pPlayer->azm);
            }

        joystickUpdate(&joystickPosition, highGear, pPlayer);
        if (paused)
            {
            audioParamSet(CB_AUDIO_LEFT_TREAD, 0.0f);
            audioParamSet(CB_AUDIO_RIGHT_TREAD, 0.0f);
            audioParamSet(CB_AUDIO_COLLISION_LEVEL, 0.0f);
            collisionAudioActive = FALSE;
            continue;
            }
            {
            float left_tread = ((355.0f - joystickPosition.y) -
                                (joystickPosition.x - 500.0f)) /
                               220.0f;
            float right_tread = ((355.0f - joystickPosition.y) +
                                 (joystickPosition.x - 500.0f)) /
                                220.0f;
            if (left_tread > 1.0f)
                left_tread = 1.0f;
            if (left_tread < -1.0f)
                left_tread = -1.0f;
            if (right_tread > 1.0f)
                right_tread = 1.0f;
            if (right_tread < -1.0f)
                right_tread = -1.0f;
            player_driving =
                fabs(left_tread) > 0.01f || fabs(right_tread) > 0.01f;
            audioParamSet(CB_AUDIO_LEFT_TREAD, left_tread);
            audioParamSet(CB_AUDIO_RIGHT_TREAD, right_tread);
            }

        for (ixSalvo = 0; ixSalvo < pOptions->msalvos; ixSalvo++)
            {                  /* now find a shot we can use */
            pSalvo = pPlayer->pSalvo + ixSalvo;
            if (!(pSalvo->attr & STILL_THERE))
                break;
            pSalvo = NULL;
            }
        if (inputEventReceived && pPlayer->attr & IS_ALIVE)
            {
            if (keyReady)
                {
                for (ixSalvo = 0; ixSalvo < pOptions->msalvos; ixSalvo++)
                    {          /* now find a shot we can use */
                    pSalvo = pPlayer->pSalvo + ixSalvo;
                    if (!(pSalvo->attr & STILL_THERE))
                        break;
                    pSalvo = NULL;
                    }
                if (cKey == 'a' && pSalvo != NULL)
                    {          /* fire up one shot */
                    pSalvo->attr = START_LIVING;
                    pSalvo->ecount = 0;
                    pSalvo->x = pPlayer->x;
                    pSalvo->y = pPlayer->y;
                    pSalvo->z = 0.0;
                    pSalvo->prox = 0;
                    pSalvo->proy = 0;
                    pSalvo->azm = pPlayer->azm;
                    pSalvo->speed = SALVO_SPEED;
                    audioEventEmit(CB_AUDIO_SHELL_FIRE, 1.0f);
                    keyReady = FALSE;
                    }
                else if (cKey == 'b')
                    {          /* center our joystick */
                    joystickPosition.x = 500;
                    joystickPosition.y = 355;
                    gprsetcursorposition(&joystickPosition);
                    joystickUpdate(&joystickPosition, highGear, pPlayer);
                    keyReady = FALSE;
                    }
                else if (cKey == 'c')
                    {          /* toggle sensitivity */
                    highGear = !highGear;
                    joystickUpdate(&joystickPosition, highGear, pPlayer);
                    keyReady = FALSE;
                    }
                }
            else if (cKey == 'A' || cKey == 'B' || cKey == 'C')
                keyReady = TRUE;  /* button released */
            }

        /* if we can move, update our rotation, bearing (azimuth), and */
        /* position.                                                   */

        if (pPlayer->attr & IS_ALIVE && !(pPlayer->attr & IS_BLOCKED))
            {
            pPlayer->azm += pPlayer->rotate;
            if (pPlayer->azm > PI2)
                pPlayer->azm -= PI2;
            if (pPlayer->azm <= 0.0)
                pPlayer->azm += PI2;
            pPlayer->ca = cos(pPlayer->azm);
            pPlayer->sa = sin(pPlayer->azm);
            }
        if (pPlayer->attr & IS_ALIVE)
            {
            pPlayer->x -= pPlayer->sa * pPlayer->speed;
            pPlayer->y += pPlayer->ca * pPlayer->speed;
            }
        else
            pPlayer->speed = 0.0;

        /* now call the move generation routines for the objects */
        /* which require thought,  speed and/or rotation may be  */
        /* affected.                                             */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->sstart; pObj++)
            if (pObj->attr & IS_ALIVE)
                switch (pObj->type)
                {
                case IS_TANK:
                    tankMove(pObj, pPlayer);
                    break;
                case IS_SUPER:
                    supertankMove(pObj, pPlayer);
                    break;
                case IS_MISSILE:
                    missileMove(pObj, pPlayer, firstMissileRun);
                    break;
                case IS_COPTER:
                    copterMove(pObj, pPlayer);
                    break;
                case IS_LANDER:
                    saucerMove(pObj, pPlayer);
                    break;
                default:
                    printf(
                           "Help! Something's alive and I don't know what...\n");
                    exit(1);
                }

        /* now update their bearing and position */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            {
            if (pObj->attr & IS_ALIVE && !(pObj->attr & IS_BLOCKED))
                pObj->azm += pObj->rotate;
            pObj->ca = cos(pObj->azm);
            pObj->sa = sin(pObj->azm);
            pObj->x -= pObj->sa * pObj->speed;
            pObj->y += pObj->ca * pObj->speed;
            }
        for (pObj = pObjs + pOptions->lstart; pObj < pObjs + pOptions->bstart; pObj++)
            if (pObj->attr & IS_ALIVE)
                {
                pObj->ca = cos(pObj->azm);
                pObj->sa = sin(pObj->azm);
                pObj->x -= pObj->sa * pObj->speed;
                pObj->y += pObj->ca * pObj->speed;
                }

        /* now compute ranges from objects to the player */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects; pObj++)
            if (pObj->attr & STILL_THERE)
                pObj->range = sqrt(DIST(pObj, pPlayer));

        for (pObj = pObjs; pObj < pObjs + pOptions->lstart;
             pObj++)                    /* assume all objects are */
            pObj->attr &= ~IS_BLOCKED;  /* unblocked              */

        /* now check to see if they really were unblocked.  If not, then */
        /* project them back along their path until they are.  This      */
        /* section just checks for being blocked by blocks.              */

        for (pObj = pObjs + pOptions->bstart; pObj < pObjs + pOptions->mobjects; pObj++)
            {
            if (!(pObj->attr & IS_ALIVE))
                continue;
            if (pObj->range < blockCollisionRadius)
                {
                pPlayer->attr |= BLOCKED_BY_BLOCK;
                dx = pPlayer->x - pObj->x;
                dy = pPlayer->y - pObj->y;
                diff = dy * pPlayer->ca - dx * pPlayer->sa;
                if (pPlayer->speed > 0.0)
                    v = diff + sqrt(diff * diff + blockCollisionRadiusSq -
                                    pObj->range * pObj->range);
                else if (pPlayer->speed < 0.0)
                    v = diff - sqrt(diff * diff + blockCollisionRadiusSq -
                                    pObj->range * pObj->range);
                pPlayer->x += pPlayer->sa * v;
                pPlayer->y -= pPlayer->ca * v;
                }
            for (pObjOther = pObjs + pOptions->estart;
                 pObjOther < pObjs + pOptions->lstart; pObjOther++)
                if (pObjOther->attr & IS_ALIVE &&
                    (distanceSq = DIST(pObj, pObjOther)) <
                    blockCollisionRadiusSq)
                    {
                    pObjOther->attr |= BLOCKED_BY_BLOCK;
                    if (!(pObjOther->type & (IS_MISSILE | IS_COPTER)))
                        {
                        dx = pObjOther->x - pObj->x;
                        dy = pObjOther->y - pObj->y;
                        diff = dy * pObjOther->ca - dx * pObjOther->sa;
                        if (pObjOther->speed > 0.0)
                            v = diff +
                                sqrt(diff * diff + blockCollisionRadiusSq -
                                     distanceSq);
                        else if (pObjOther->speed < 0.0)
                            v = diff -
                                sqrt(diff * diff + blockCollisionRadiusSq -
                                     distanceSq);
                        pObjOther->x += pObjOther->sa * v;
                        pObjOther->y -= pObjOther->ca * v;
                        }
                    }
            }

        /* if the player moved, or if an enemy did, we need to recompute */
        /* the range to that enemy.                                      */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            if (pObj->attr & IS_ALIVE &&
                (pObj->attr & IS_BLOCKED || pPlayer->attr & IS_BLOCKED))
                pObj->range = sqrt(DIST(pObj, pPlayer));

        /* now check to see if the player is blocked by any enemy.  */
        /* if so, project them back.                                */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            if (pObj->attr & IS_ALIVE && pObj->range < blockCollisionRadius)
                if (!(pObj->type & (IS_MISSILE | IS_COPTER)))
                    {
                    if (pObj->attr & IS_BLOCKED)
                        {
                        pPlayer->speed = 0.0;
                        if (fabs(pObj->speed) < 0.001)
                            pObj->speed = sign(0.001, pObj->speed);
                        }
                    pPlayer->attr |= BLOCKED_BY_ENEMY;
                    pObj->attr |= BLOCKED_BY_ENEMY;
                    ddx = pPlayer->speed * pPlayer->sa - pObj->speed * pObj->sa;
                    ddy = pPlayer->speed * pPlayer->ca - pObj->speed * pObj->ca;
                    ddx2 = ddx * ddx;
                    ddy2 = ddy * ddy;
                    dx = pPlayer->x - pObj->x;
                    dy = pPlayer->y - pObj->y;
                    dif = ddy * dy - ddx * dx;
                    alpha =
                        (dif + sqrt(dif * dif + (blockCollisionRadiusSq -
                                                 pObj->range * pObj->range) *
                                    (ddx2 + ddy2))) /
                        (ddx2 + ddy2);
                    pPlayer->x += alpha * pPlayer->speed * pPlayer->sa;
                    pPlayer->y -= alpha * pPlayer->speed * pPlayer->ca;
                    pObj->x += alpha * pObj->speed * pObj->sa;
                    pObj->y -= alpha * pObj->speed * pObj->ca;
                    }

        /* if we've moved, recompute distance to all the salvos */

        if (pPlayer->attr & IS_BLOCKED)
            for (pObj = pObjs + pOptions->sstart; pObj < pObjs + pOptions->bstart; pObj++)
                if (pObj->attr & IS_ALIVE)
                    pObj->range = sqrt(DIST(pObj, pPlayer));

        /* enemies disappear if their range is greater than 2200. */
        /* We check last[0] to see if they need to be erased.  In */
        /* most cases probably not, unless we really screw with   */
        /* their speed.                                           */

        tankStranded = FALSE;
        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            {
            pObj->ecount++;
            if (pObj->attr & IS_ALIVE)
                {
                if (pObj->range > 2200.0)
                    {
                    if (pObj->dc[0].last)
                        pObj->attr = ERASE;
                    else
                        pObj->attr = 0;
                    }
                else if (pObj->type & (IS_SUPER | IS_TANK) &&
                         pObj->ecount > TANK_STRAND_COUNT)
                    tankStranded = TRUE;
                }
            }

        /* landers are out of range at 2750 */

        for (pObj = pObjs + pOptions->lstart; pObj < pObjs + pOptions->sstart; pObj++)
            {
            pObj->ecount++;
            if (pObj->attr & IS_ALIVE && pObj->range > 2750.0)
                {
                if (pObj->dc[0].last)
                    pObj->attr = ERASE;
                else
                    pObj->attr = 0;
                }
            }

        /* blocks also at 2200 */

        for (pObj = pObjs + pOptions->bstart; pObj < pObjs + pOptions->mobjects; pObj++)
            if (pObj->range > 2200.0)
                {
                if (pObj->dc[0].last)
                    pObj->attr = ERASE;
                else
                    pObj->attr = 0;
                }

        /* salvos are never out of range, but their lifetime is limited */

        for (pObj = pObjs + pOptions->sstart; pObj < pObjs + pOptions->bstart; pObj++)
            {
            pObj->ecount++;
            if (pObj->attr & IS_ALIVE && pObj->ecount >= SALVO_LIFETIME_TICKS)
                {
                if (pObj->dc[0].last)
                    pObj->attr = ERASE;
                else
                    pObj->attr = 0;
                }
            }

        /* we never set the 'salvo fired' message in this routine.  */
        /* however, we do have to turn it off.  if salvos are alive */
        /* we assume the message is on, once no enemy salvos are    */
        /* alive we turn it off.                                    */

        salvoWarningNeeded = FALSE;
        for (pObj = pObjs + pOptions->sstart; pObj < pObjs + pOptions->bstart; pObj++)
            if (pObj->attr & IS_ALIVE)
                {                               /* if salvo exist and   */
                if (pObj->pSalvo != pPlayer)    /* not owned by player  */
                    salvoWarningNeeded = TRUE;  /* then the flag is set */

                /* check to see if a salvo hits a block */

                for (pObjOther = pObjs + pOptions->bstart;
                     pObjOther < pObjs + pOptions->mobjects; pObjOther++)
                    if ((pObjOther->attr & IS_ALIVE) && pObjOther->lntype != LN_ROCK2 &&
                        fabs(pObjOther->x - pObj->x) < pObjOther->criticalx &&
                        fabs(pObjOther->y - pObj->y) < pObjOther->criticaly)
                        {
                        if (pObj->attr & IS_ALIVE)
                            audioEventEmit(CB_AUDIO_EXPLOSION, 0.65f);
                        pObj->attr = START_EXPLODING;
                        pObj->ecount = 0;
                        }

                /* now check to see if the salvo kills a lander. */
                /* If so, and the player fired the salvo, update */
                /* the score.                                    */

                for (pObjOther = pObjs + pOptions->lstart;
                     pObjOther < pObjs + pOptions->sstart; pObjOther++)
                    if (pObjOther->attr & IS_ALIVE)
                        if (DIST(pObj, pObjOther) < pObjOther->criticalx)
                            {
                            if (pObj->attr & IS_ALIVE)
                                audioEventEmit(CB_AUDIO_EXPLOSION, 0.8f);
                            pObj->attr = START_EXPLODING;
                            pObjOther->attr = START_EXPLODING;
                            pObj->ecount = 0;
                            pObjOther->ecount = 0;
                            if (pObj->pSalvo == pPlayer)
                                {
                                score += 10000;
                                bonusScoreTier = score / 100000;
                                if (bonusScoreTier > lastBonusScoreTier)
                                    {
                                    nTanksRemaining++;
                                    if (nTanksRemaining > 4)
                                        nTanksRemaining = 4;
                                    audioEventEmit(CB_AUDIO_BONUS, 1.0f);
                                    lastBonusScoreTier = bonusScoreTier;
                                    }
                                }
                            }

                /* now check to see if the salvo hit any enemy.   The salvo */
                /* cannot hit the one who fired it.  This prevents range    */
                /* checking problems when first fired.                      */

                for (pObjOther = pObjs + pOptions->estart;
                     pObjOther < pObjs + pOptions->lstart; pObjOther++)
                    if (pObjOther->attr & IS_ALIVE && pObj->pSalvo != pObjOther)
                        {
                        dx = pObj->x - pObjOther->x;
                        dy = pObj->y - pObjOther->y;
                        testx = fabs(dx * pObjOther->ca + dy * pObjOther->sa);
                        testy = fabs(-dx * pObjOther->sa + dy * pObjOther->ca);
                        if (testx < pObjOther->criticalx &&
                            testy < pObjOther->criticaly &&
                            (!(pObjOther->type & (IS_MISSILE | IS_COPTER)) ||
                             pObjOther->z < 80.0))
                            {
                            if (pObj->attr & IS_ALIVE)
                                audioEventEmit(CB_AUDIO_EXPLOSION, 1.0f);
                            pObj->attr = START_EXPLODING;
                            pObjOther->attr = START_EXPLODING;
                            pObj->ecount = 0;
                            pObjOther->ecount = 0;

                            /* if the player fired, give him credit */

                            if (pObj->pSalvo == pPlayer)
                                {
                                if (pObjOther->type & IS_SUPER)
                                    score += 5000;
                                else if (pObjOther->type &
                                         (IS_MISSILE | IS_COPTER))
                                    {
                                    score += 5000;
                                    nMissilesActive--;
                                    }
                                else
                                    score += 3000;
                                bonusScoreTier = score / 100000;
                                if (bonusScoreTier > lastBonusScoreTier)
                                    {
                                    nTanksRemaining++;
                                    if (nTanksRemaining > 4)
                                        nTanksRemaining = 4;
                                    audioEventEmit(CB_AUDIO_BONUS, 1.0f);
                                    lastBonusScoreTier = bonusScoreTier;
                                    }
                                }
                            }
                        }
                }

        /* check to see if a missile or copter rams a lander */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            if (pObj->type & (IS_MISSILE | IS_COPTER) && pObj->attr & IS_ALIVE)
                for (pObjOther = pObjs + pOptions->lstart;
                     pObjOther < pObjs + pOptions->sstart; pObjOther++)
                    if (pObjOther->attr & IS_ALIVE &&
                        DIST(pObj, pObjOther) < pObjOther->criticalx &&
                        pObj->z < 80)
                        {
                        nMissilesActive--;
                        pObj->attr = START_EXPLODING;
                        pObjOther->attr = START_EXPLODING;
                        pObj->ecount = 0;
                        pObjOther->ecount = 0;
                        }

        /* now check if we need to draw the object.  */
        /* convert into player-centric coordinates   */
        /* and project a cone forward to see if the  */
        /* enemy is within it. Also align the gun    */
        /* gun sights if necessary.                  */

        sightWarningNeeded = FALSE;
        crosshairsAligned = FALSE;
        landerIndicator = FALSE;
        missileIndicator = FALSE;
        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects; pObj++)
            if (pObj->attr & (IS_ALIVE | IS_EXPLODING))
                {
                if (pObj->type & IS_MISSILE)
                    missileIndicator = TRUE;
                if (pObj->type & IS_LANDER)
                    landerIndicator = TRUE;
                pObj->dc[0].seen = FALSE;
                if (pObj->range < 2000.0)
                    {
                    dx = pObj->x - pPlayer->x;
                    dy = pObj->y - pPlayer->y;
                    pObj->proy = -dx * pPlayer->sa + dy * pPlayer->ca;
                    pObj->prox = dx * pPlayer->ca + dy * pPlayer->sa;
                    check = pObj->proy / (fabs(pObj->prox) + 1.0);
                    if (check > threshold)
                        {
                        pObj->dc[0].seen = TRUE;
                        if (pObj->type & IS_ENEMY && pObj->attr & IS_ALIVE)
                            sightWarningNeeded = TRUE;
                        if (fabs(pObj->prox) < 50 && pObj->attr & IS_ALIVE &&
                            !(pObj->type & (IS_ABLOCK | IS_SALVO)))
                            crosshairsAligned = TRUE;
                        }
                    if (pObj->type & IS_LANDER && pObj->attr & IS_ALIVE &&
                        check > landerthreshold)
                        {
                        if (fabs(pObj->prox) < 60)
                            crosshairsAligned = TRUE;
                        }
                    }
                }

        if (pTimings)
            drawStartUs = cb_os_now_us();

        /* change the various messages, if necessary.  Never use */
        /* the bell, unless pOptions->loud is True.                   */

        if (sightWarningShown && !sightWarningNeeded)
            {
            hudMessageUpdate(-1, FALSE);
            sightWarningShown = FALSE;
            }
        else if (!sightWarningShown && sightWarningNeeded)
            {
            hudMessageUpdate(1, FALSE);
            audioEventEmit(CB_AUDIO_WARNING, 1.0f);
            sightWarningShown = TRUE;
            }
        if (pPlayer->attr & IS_BLOCKED && !blocked_flag)
            {
            hudMessageUpdate(2, FALSE);
            blocked_flag = TRUE;
            }
        else if (!(pPlayer->attr & IS_BLOCKED) && blocked_flag)
            {
            hudMessageUpdate(-2, FALSE);
            blocked_flag = FALSE;
            }
        if ((pPlayer->attr & IS_BLOCKED) && player_driving &&
            !collisionAudioActive)
            {
            audioParamSet(CB_AUDIO_COLLISION_LEVEL, 1.0f);
            collisionAudioActive = TRUE;
            }
        else if ((!(pPlayer->attr & IS_BLOCKED) || !player_driving) &&
                 collisionAudioActive)
            {
            audioParamSet(CB_AUDIO_COLLISION_LEVEL, 0.0f);
            collisionAudioActive = FALSE;
            }
        if (salvoWarningShown && !salvoWarningNeeded)
            {
            hudMessageUpdate(-3, FALSE);
            salvoWarningShown = FALSE;
            }
        else if (!salvoWarningShown && salvoWarningNeeded)
            salvoWarningShown = TRUE;

        radarUpdate(pObjs);
        hudUpdate(missileIndicator, landerIndicator, score, nTanksRemaining,
                  highGear, FALSE);

        /*
         * Erase old foreground vectors before restoring the horizon.  The old
         * ordering erased objects after horizonDraw(), cutting black gaps in the
         * freshly drawn line wherever an object had previously overlapped it.
         */
        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects; pObj++)
            if (pObj->attr & (IS_ALIVE | ERASE))
                objErase(pObj);
            else if (pObj->attr & (IS_EXPLODING | EXERASE))
                explosionErase(pObj);

        crosshairsUpdate(crosshairsAligned);
        horizonDraw(pPlayer->azm);

        /* now draw all the objects */

        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects; pObj++)
            {
            if (pObj->attr & (IS_ALIVE | ERASE))
                objDraw(pObj, pPlayer);
            else if (pObj->attr & (IS_EXPLODING | EXERASE))
                switch (pObj->type)
                {
                case IS_SALVO:
                    salvoExplosionUpdate(pObj, pPlayer);
                    break;
                case IS_COPTER:
                case IS_MISSILE:
                case IS_LANDER:
                case IS_TANK:
                case IS_SUPER:
                    objExplosionUpdate(pObj, pPlayer);
                    break;
                default:
                    printf("Help! Cannot explode what doesn't exist.\n");
                    exit(1);
                }
            pObj->attr &= ~(ERASE | EXERASE);
            }

        /* now start checking for player death.  if there is a missile, */
        /* check to see if it rammed the player.                        */

        if (missileRunActive)
            for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
                if (pObj->attr & IS_ALIVE &&
                    pObj->type & (IS_MISSILE | IS_COPTER) &&
                    pObj->range < blockCollisionRadius && pObj->z < 80)
                    {
                    pObj->attr = START_EXPLODING;
                    if (!pOptions->play)
                        {
                        audioEventEmit(CB_AUDIO_PLAYER_DESTROYED, 1.0f);
                        windshieldCracksDraw();
                        pPlayer->attr &= ~IS_ALIVE;
                        playerDead = TRUE;
                        deathTicks = 0;
                        }
                    }

        /* check to see if any salvos hit. */

        for (pObj = pObjs + pOptions->sstart; pObj < pObjs + pOptions->bstart; pObj++)
            if (pObj->attr & IS_ALIVE && pObj->pSalvo != pPlayer &&
                pObj->range < 100.0 && fabs(pObj->prox) < pPlayer->criticalx &&
                fabs(pObj->proy) < pPlayer->criticaly)
                {
                /*
                 * Erase the cached salvo without drawing it again.  Calling
                 * objDraw while it is still alive first erases and then
                 * redraws it, leaving a ghost after the object is removed.
                 */
                objErase(pObj);
                pObj->attr = 0;
                if (!pOptions->play)
                    {
                    audioEventEmit(CB_AUDIO_PLAYER_DESTROYED, 1.0f);
                    windshieldCracksDraw();
                    pPlayer->attr &= ~IS_ALIVE;
                    playerDead = TRUE;
                    deathTicks = 0;
                    }
                }

        /* if we are dead, redraw the cracks every five turns.  after 50 */
        /* turns, we can start playing again if we have any lives left.  */

        if (playerDead)
            {
            if (deathTicks % 5 == 0)
                windshieldCracksDraw();
            if (deathTicks > 50)
                {
                playerDead = FALSE;
                nTanksRemaining--;
                if (nTanksRemaining < 0)
                    {
                    free(pObjs);
                    exit(scoresProcess(score));
                    }
                if (missileRunActive)
                    {
                    nMissilesActive -= 2;
                    if (nMissilesActive <= 0 && pOptions->mtanks)
                        {
                        missileRunActive = FALSE;
                        missileWaitLimitTicks = 750 * frand() + 750;
                        }
                    }
                viewportClear();
                pPlayer->x = 0.0; /* reset all our attributes */
                pPlayer->y = 0.0;
                pPlayer->speed = 0.0;
                pPlayer->azm = 0.0;
                pPlayer->ca = 1.0;
                pPlayer->sa = 0.0;
                pPlayer->attr = START_LIVING;
                joystickPosition.x = 500; /* return controls to neutral */
                joystickPosition.y = 355;
                gprsetcursorposition(&joystickPosition);
                joystickUpdate(&joystickPosition, highGear, pPlayer);
                hudMessageUpdate(-1, FALSE); /* turn off all the messages */
                sightWarningShown = FALSE;
                hudMessageUpdate(-2, FALSE);
                blocked_flag = FALSE;
                audioParamSet(CB_AUDIO_COLLISION_LEVEL, 0.0f);
                collisionAudioActive = FALSE;
                hudMessageUpdate(-3, FALSE);
                salvoWarningShown = FALSE;
                for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->mobjects;
                     pObj++)
                    pObj->attr = 0;  /* remove all objects */
                }
            }

        /* Now schedule the missile runs.  There will be a missile run if */
        /* mtanks==0 or we are in copter practice or if a tank has been   */
        /* around too long or we haven't had a missile in a while.        */

        /*
         * A faithful missile is one encounter, not a timed run.  End it before
         * selecting the replacement so the next unit gets the original 50/50
         * tank/missile decision too.
         */
        if (encounterArcadeIsEnabled() && missileRunActive &&
            nMissilesActive <= 0)
            missileRunActive = FALSE;

        if (encounterArcadeIsEnabled() && pPlayer->attr & IS_ALIVE &&
            !missileRunActive)
            {
            Bool enemy_present = FALSE;
            for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
                if (pObj->attr & STILL_THERE)
                    {
                    enemy_present = TRUE;
                    break;
                    }
            if (!enemy_present && pOptions->mmissiles &&
                encounterMissileShouldStart(score))
                {
                nMissilesActive = 1;
                firstMissileRun = firstMissilePending;
                firstMissilePending = FALSE;
                missileRunActive = TRUE;
                encounterMissileRecord();
                }
            }

        if (!encounterArcadeIsEnabled() && pPlayer->attr & IS_ALIVE &&
            pOptions->mmissiles &&
            (!pOptions->mtanks || pOptions->copters || tankStranded ||
             missileWaitTicks > missileWaitLimitTicks))
            if (!missileRunActive)
                {
                missileWaitTicks = 0;
                for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->bstart;
                     pObj++)
                    {
                    if (!(pObj->type & (IS_LANDER | IS_MISSILE | IS_COPTER)))
                        {
                        if (pObj->attr & IS_ALIVE)
                            pObj->attr = ERASE;
                        else if (pObj->attr & IS_EXPLODING)
                            pObj->attr = EXERASE;
                        }
                    }
                nMissilesActive = frand() * 3 * pOptions->mmissiles + 1;
                if (firstMissilePending)
                    nMissilesActive = 1;
                firstMissileRun = firstMissilePending;
                firstMissilePending = FALSE;
                missileRunActive = TRUE;
                }

        /* once this run is over, schedule another one for a later date */

        if (missileRunActive && pOptions->mtanks && nMissilesActive <= 0)
            {
            missileRunActive = FALSE;
            missileWaitLimitTicks = 750 * frand() + 750;
            }

        /* now place whatever objects need to be placed.  */

        if (!playerDead)
            worldPopulate(pObjs, missileRunActive, score);
        pPlayer->attr &= ~IS_NEW; /* in case the player was new */

            {
            float missile_level = 0.0f;
            for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
                if ((pObj->attr & IS_ALIVE) && pObj->type == IS_MISSILE)
                    {
                    float approach =
                        (1900.0f - sqrt(DIST(pObj, pPlayer))) / 1800.0f;
                    float level;
                    if (approach < 0.0f)
                        approach = 0.0f;
                    if (approach > 1.0f)
                        approach = 1.0f;
                    /* Keep a distant bomb just audible, then let proximity dominate. */
                    level = 0.12f + 0.88f * approach;
                    if (level > missile_level)
                        missile_level = level;
                    }
            audioParamSet(CB_AUDIO_MISSILE_LEVEL, missile_level);
            }
            {
            Bool saucer_present = FALSE;
            float saucer_audible = 0.0f;
            for (pObj = pObjs + pOptions->lstart; pObj < pObjs + pOptions->sstart; pObj++)
                if (pObj->attr & STILL_THERE)
                    {
                    saucer_present = TRUE;
                    /*
                     * Atari enables SAUSND only after the saucer survives projection
                     * into the current view.  A saucer behind the player is silent.
                     */
                    if ((pObj->attr & IS_ALIVE) && pObj->dc[0].seen)
                        saucer_audible = 1.0f;
                    }
            audioParamSet(CB_AUDIO_SAUCER_PRESENT,
                          saucer_present ? 1.0f : 0.0f);
            audioParamSet(CB_AUDIO_SAUCER_LEVEL, saucer_audible);
            }

        deathTicks++;
        if (!encounterArcadeIsEnabled() && !missileRunActive)
            missileWaitTicks++;

        /*
         * use timeclock here instead of gettimeofday to get a sync(d, 0)
         * just in case there are graphics we need to draw.
         */
        if (pTimings)
            presentStartUs = cb_os_now_us();
        timeclock(&frameEndUs);
        frameSleepUs = frameBudgetUs - (long)(frameEndUs - frameStartUs);
        if (frameSleepUs > 0)
            cb_os_sleep_us((CbTime)frameSleepUs);
        if (pTimings)
            {
            if (warmupFrames > 0)
                {
                --warmupFrames;
                continue;
                }
            int sample = pOptions->benchmarkFrames - benchmarkFrames;
            int stride = pOptions->benchmarkFrames;
            pTimings[sample] = drawStartUs - frameStartUs;
            pTimings[stride + sample] = presentStartUs - drawStartUs;
            pTimings[2 * stride + sample] = frameEndUs - presentStartUs;
            pTimings[3 * stride + sample] = cb_os_now_us() - frameStartUs;
            if (--benchmarkFrames == 0)
                {
                benchmarkReport(pTimings, stride);
                free(pTimings);
                free(pObjs);
                return 0;
                }
            }
        }
    }
