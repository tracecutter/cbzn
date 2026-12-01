/* move.c - populate the battlefield and update enemy movement */

/*
DESCRIPTION
Creates objects in available world slots and advances tanks, missiles,
helicopters, and saucers during play.

 -- Todd W Mummert, December 1990, CMU

This file is largely based on the Fortran source by
Justin S Revenaugh.  I've added the necessary information
to handle multiple objects in worldPopulate, but that's
about it.  Moved any variables that were controlling
an object that had to be static into the struct obj structure.
*/

#include "private/cbzn.h"

/*******************************************************************************
*
* worldPopulate - populate available world slots with game objects
*/

void worldPopulate
    (
    struct obj *pObjs,         /* world object array */
    Bool missilerun,           /* whether a missile run is active */
    LONG score                 /* current player score */
    )
    {
    static int saucerSpawnDelay = 1000;
    static int saucerSpawnTicks = 0;
    float odds, scale, r, dazm, ca, sa;
    struct obj *pObj;
    struct obj *pPlayer = pObjs;
    int nta = 0;
    int nsu = 0;
    int nmi = 0;
    int nco = 0;
    int nla = 0;

    saucerSpawnTicks++;
    for (pObj = pObjs; pObj < pObjs + pOptions->mobjects; pObj++)
        if (pObj->attr & STILL_THERE)
            switch (pObj->type)
            {
            case IS_TANK:
                nta++;
                break;
            case IS_SUPER:
                nsu++;
                break;
            case IS_MISSILE:
                nmi++;
                break;
            case IS_COPTER:
                nco++;
                break;
            case IS_LANDER:
                nla++;
                break;
            }

    if (pPlayer->attr & IS_ALIVE &&
        ((missilerun && nta + nsu == 0 && nmi + nco < pOptions->mmissiles) ||
         (!missilerun && nmi + nco == 0 && nta + nsu < pOptions->mtanks)))
        {
        for (pObj = pObjs + pOptions->estart; pObj < pObjs + pOptions->lstart; pObj++)
            if (!(pObj->attr & STILL_THERE))
                break;
        if (pObj == pObjs + pOptions->lstart)
            {
            printf("Help! Did not have space available for enemy!\n");
            printf("Should not have been possible.\n");
            exit(1);
            }

        if (missilerun)
            {
            tonetime();
            cb_os_sleep_us(40000);
            tonetime();
            cb_os_sleep_us(40000);
            tonetime();
            odds = score / 500000.0;
            if (score < 75000)
                odds = 0.0;
            if (odds > 0.333)
                odds = 0.333;
            if (pOptions->copters || frand() < odds)
                {
                pObj->type = IS_COPTER;
                pObj->lntype = LN_COPTER;
                scale = 0.2;
                pObj->z = 150.0;
                r = 1900;
                }
            else
                {
                pObj->type = IS_MISSILE;
                pObj->lntype = LN_MISSILE;
                scale = 0.1;
                pObj->z = 250.0;
                r = 1750;
                }
            dazm = frand() * scale;
            if (frand() > 0.5)
                dazm = -dazm;
            dazm += pPlayer->azm;
            ca = cos(dazm);
            sa = sin(dazm);
            pObj->x = pPlayer->x - r * sa;
            pObj->y = pPlayer->y + r * ca;
            pObj->attr = START_LIVING;
            dazm = frand() * 0.015 / scale;
            if (frand() > 0.5)
                dazm = -dazm;
            pObj->azm = pPlayer->azm - PI + dazm;
            }
        else
            {
            odds = (60000.0 - score) / 30000.0;
            if (odds < 0.10)
                odds = 0.10;
            if ((encounterArcadeIsEnabled() &&
                 !encounterSupertankShouldUse()) ||
                (!encounterArcadeIsEnabled() && frand() < odds))
                {
                pObj->type = IS_TANK;
                pObj->lntype = LN_TANK;
                }
            else
                {
                pObj->type = IS_SUPER;
                pObj->lntype = LN_SUPER;
                }
            r = 800.0 + 1200.0 * frand();
            dazm = frand() * PI2;
            pObj->x = pPlayer->x + r * cos(dazm);
            pObj->y = pPlayer->y + r * sin(dazm);
            pObj->z = 0.0;
            pObj->azm = frand() * PI2;
            pObj->attr = START_LIVING;
            }
        pObj->criticalx = 45.0;
        pObj->criticaly = 70.0;
        }

    if ((encounterArcadeIsEnabled()
             ? encounterSaucerSpawnDueUpdate(score, nla != 0)
             : saucerSpawnTicks > saucerSpawnDelay && nla < pOptions->mlanders))
        {
        for (pObj = pObjs + pOptions->lstart; pObj < pObjs + pOptions->sstart; pObj++)
            if (!(pObj->attr & STILL_THERE))
                break;
        if (pObj == pObjs + pOptions->sstart)
            {
            printf("Help! Did not have space available for lander!\n");
            printf("Should not have been possible.\n");
            exit(1);
            }

        r = 1500.0 + 500.0 * frand();
        dazm = frand() * PI2;
        pObj->x = pPlayer->x + r * cos(dazm);
        pObj->y = pPlayer->y + r * sin(dazm);
        pObj->z = 0.0;
        pObj->azm = frand() * PI2;
        pObj->speed = frand() * 10.0;
        pObj->criticalx = pObj->criticaly = 6400.0;
        pObj->type = IS_LANDER;
        pObj->lntype = LN_LANDER;
        pObj->attr = START_LIVING;
        }

    for (pObj = pObjs + pOptions->bstart; pObj < pObjs + pOptions->mobjects; pObj++)
        if (!(pObj->attr & IS_ALIVE))
            {
            float block_kind = frand();
            /*
             * Atari's fixed playfield contains five of each ordinary pyramid,
             * upright cube and ROCK2, plus six ROCK1s.  Preserve that mix while
             * retaining this port's randomized placement.
             */
            if (block_kind < 5.0 / 21.0)
                {
                pObj->type = IS_CUBE;
                pObj->lntype = LN_CUBE;
                pObj->criticalx = pObj->criticaly = 50.0;
                }
            else if (block_kind < 10.0 / 21.0)
                {
                pObj->type = IS_PYRAMID;
                pObj->lntype = LN_PYRAMID;
                pObj->criticalx = pObj->criticaly = 35.0;
                }
            else if (block_kind < 16.0 / 21.0)
                {
                pObj->type = IS_PYRAMID;
                pObj->lntype = LN_ROCK1;
                pObj->criticalx = pObj->criticaly = 54.0;
                }
            else
                {
                pObj->type = IS_CUBE;
                pObj->lntype = LN_ROCK2;
                /* Atari's PRXTBL gives ROCK2 a zero shell-collision radius. */
                pObj->criticalx = pObj->criticaly = 0.0;
                }
            /*
             * The widest model has a 63-unit half-width in both axes.
             * A 200-unit gap clears two footprints even at their corners.
             * Leave a crowded slot inactive and retry during a later update.
             */
            for (unsigned int attempt = 0; attempt < 32; ++attempt)
                {
                const struct obj *pBlock;
                const struct obj *pEnd = pObjs + pOptions->mobjects;

                if (pPlayer->attr & IS_NEW)
                    r = 400 + frand() * 1800.0;
                else
                    r = 2000.0;
                dazm = frand() * PI2;
                pObj->x = pPlayer->x + r * cos(dazm);
                pObj->y = pPlayer->y + r * sin(dazm);
                for (pBlock = pObjs + pOptions->bstart; pBlock < pEnd; ++pBlock)
                    if ((pBlock->attr & IS_ALIVE) && DIST(pObj, pBlock) < 200.0f * 200.0f)
                        break;
                if (pBlock == pEnd)
                    {
                    pObj->z = 0.0;
                    pObj->attr = START_LIVING;
                    break;
                    }
                }
            }
    }

/*******************************************************************************
*
* supertankMove - update a supertank for the current frame
*/

void supertankMove
    (
    struct obj *pObj,          /* supertank to update */
    struct obj *pPlayer        /* player tank */
    )
    {
    int i;
    float dx, dy, tazm, t1, t3, scrot, sctot, scale, cp, sp, dcp;
    float dsp, cm, sm, xmt, ymt, xpt, ypt, rate, temp, dist;
    struct obj *s;

    pObj->pcount++;
    pObj->fcount++;
    if (pObj->attr & IS_NEW)
        {
        pObj->attr &= ~(IS_NEW | IS_PRESET);
        pObj->bcount = 0;
        pObj->ecount = 0;
        pObj->pcount = 10;
        pObj->fcount = 15;
        pObj->orientation = 1.0;
        }
    if (pObj->attr & IS_BLOCKED && pObj->attr & LAST_BLOCKED)
        pObj->orientation = -pObj->orientation;
    pObj->attr &= ~LAST_BLOCKED;

    if (pObj->attr & IS_BLOCKED)
        {
        if (pObj->attr & BLOCKED_BY_ENEMY)
            pObj->attr |= IS_EVADING;
        else
            pObj->attr &= ~IS_EVADING;
        pObj->attr |= IS_PRESET | LAST_BLOCKED;
        pObj->bcount = 0;
        }
    if (pObj->attr & IS_PRESET)
        {
        pObj->bcount++;
        if (!(pObj->attr & IS_EVADING))
            {
            if (pObj->bcount == 1)
                {
                pObj->speed = -12.0 * pObj->orientation;
                pObj->rotate = 0.045;
                if (frand() > 0.5)
                    pObj->rotate = -pObj->rotate;
                }
            else if (pObj->bcount == 30)
                {
                pObj->speed = 12.0 * pObj->orientation;
                pObj->rotate = 0.0;
                }
            else if (pObj->bcount > 60)
                pObj->attr &= ~IS_PRESET;
            }
        else
            {
            if (pObj->bcount == 1)
                {
                pObj->speed = -12.0 * pObj->orientation;
                pObj->rotate = 0.0;
                }
            else if (pObj->bcount == 10 || pObj->bcount == 15 ||
                     pObj->bcount == 20 || pObj->bcount == 25)
                {
                dx = pPlayer->x - pObj->x;
                dy = pPlayer->y - pObj->y;
                if (fabs(dy) < 1.e-7)
                    dy = sign(1.e-7, dy);
                if (dy <= 0.0)
                    tazm = -atan(dx / dy) + ra(180.0);
                else
                    tazm = -atan(dx / dy);
                if (pObj->azm > PI2)
                    pObj->azm -= PI2;
                if (pObj->azm < 0.0)
                    pObj->azm += PI2;
                t1 = (tazm - pObj->azm) / 5.0;
                t3 = (tazm - (pObj->azm - PI2)) / 5.0;
                if (fabs(t3) < fabs(t1))
                    t1 = t3;
                if (fabs(t1) > 0.045)
                    t1 = sign(.045, t1);
                pObj->rotate = t1;
                pObj->speed = 0.0;
                }
            else if (pObj->bcount > 30)
                pObj->attr &= ~IS_PRESET;
            }
        }
    else if (pObj->pcount >= 5)
        {
        pObj->orientation = 1.0;
        pObj->pcount = 0;
        dx = pPlayer->x - pObj->x;
        dy = pPlayer->y - pObj->y;
        if (fabs(dy) < 1.e-7)
            dy = sign(1.e-7, dy);
        if (dy <= 0.0)
            tazm = -atan(dx / dy) + ra(180.0);
        else
            tazm = -atan(dx / dy);
        if (pObj->azm > PI2)
            pObj->azm -= PI2;
        if (pObj->azm < 0.0)
            pObj->azm += PI2;
        t1 = (tazm - pObj->azm) / 5.0;
        t3 = (tazm - (pObj->azm - PI2)) / 5.0;
        if (fabs(t3) < fabs(t1))
            t1 = t3;
        pObj->speed = 12.0 * (PI - fabs(t1) * 5.0) / PI;
        if (fabs(t1) > 0.045)
            t1 = sign(0.045, t1);
        pObj->rotate = t1;
        }

    scrot = pObj->rotate / 0.045 * 12.0;
    sctot = sqrt(pObj->speed * pObj->speed + scrot * scrot);
    if (sctot > 12.0)
        {
        scale = 12.0 / sctot;
        pObj->speed *= scale;
        pObj->rotate *= scale;
        }

    s = pObj->pSalvo;
    if (pPlayer->attr & IS_ALIVE && pObj->fcount > 10 && pObj->ecount > 50 &&
        !(s->attr & STILL_THERE))
        {
        pObj->fcount = 0;
        cp = pPlayer->ca;
        sp = pPlayer->sa;
        dcp = cos(pPlayer->rotate);
        dsp = sin(pPlayer->rotate);
        cm = cos(pObj->azm);
        sm = sin(pObj->azm);
        i = 0;
        xmt = pObj->x;
        ymt = pObj->y;
        xpt = pPlayer->x;
        ypt = pPlayer->y;
        rate = SALVO_SPEED;

        for (i = 0; i < SALVO_LIFETIME_TICKS; i++)
            {
            temp = cp;
            cp = cp * dcp - sp * dsp;
            sp = sp * dcp + dsp * temp;
            xmt -= sm * rate;
            ymt += cm * rate;
            xpt -= sp * pPlayer->speed;
            ypt += cp * pPlayer->speed;
            dist = (xpt - xmt) * (xpt - xmt) + (ymt - ypt) * (ymt - ypt);
            if (dist <= BMS_TOL)
                {
                s->attr = START_LIVING;
                s->x = pObj->x;
                s->y = pObj->y;
                s->z = 0.0;
                s->prox = pObj->prox;
                s->proy = pObj->proy;
                s->azm = pObj->azm;
                s->speed = SALVO_SPEED;
                s->ecount = 0;
                audioEventEmit(CB_AUDIO_SHELL_FIRE, 0.75f);
                hudMessageUpdate(3, FALSE);
                break;
                }
            }
        }
    }

/*******************************************************************************
*
* missileMove - update a guided missile for the current frame
*/

void missileMove
    (
    struct obj *pObj,          /* missile to update */
    struct obj *pPlayer,       /* player tank */
    Bool first                 /* whether this is the first missile run */
    )
    {
    /*
     * Atari headings are bytes: 256 steps per turn.  BUZBOM moves RGOAL by
     * two steps per frame, then adds/subtracts FRAME&31 for its characteristic
     * darting path.  orientation is the port's persistent RGOAL equivalent.
     */
    static const float angle_step = PI2 / 256.0;
    static const float goal_step = 2.0 * PI2 / 256.0;
    float dx, dy, target, delta, player_delta, desired;
    int weave;

    if (pObj->attr & IS_NEW)
        {
        pObj->ecount = 0;
        pObj->pcount = 0;
        pObj->orientation = pObj->azm;
        pObj->attr &= ~IS_NEW;
        }

    pObj->rotate = 0.0;
    pObj->pcount++;
    pObj->z -= 25.0;
    if (pObj->z <= 0.0)
        pObj->z = 0.0;
    if (pObj->attr & IS_BLOCKED)
        pObj->z = 90.0;
    pObj->speed = 35.0;
    if (pObj->z > 91.0)
        pObj->speed = 0.0;

    dx = pPlayer->x - pObj->x;
    dy = pPlayer->y - pObj->y;
    target = atan2(-dx, dy);
    if (target < 0.0)
        target += PI2;

    /*
     * BUZBOM prevents a quiet attack from directly behind.  When RGOAL lies
     * within a quarter turn of the player's heading it steers away from that
     * heading; otherwise TRACK pulls it toward the player's position.
     */
    player_delta = pPlayer->azm - pObj->orientation;
    while (player_delta > PI)
        player_delta -= PI2;
    while (player_delta < -PI)
        player_delta += PI2;
    if (fabs(player_delta) < PI / 2.0)
        delta = player_delta > 0.0 ? -goal_step : goal_step;
    else
        {
        delta = target - pObj->orientation;
        while (delta > PI)
            delta -= PI2;
        while (delta < -PI)
            delta += PI2;
        if (fabs(delta) > goal_step)
            delta = sign(goal_step, delta);
        }
    pObj->orientation += delta;
    while (pObj->orientation >= PI2)
        pObj->orientation -= PI2;
    while (pObj->orientation < 0.0)
        pObj->orientation += PI2;

    desired = pObj->orientation;
    /*
     * NOR2D3 suppresses weaving for the first Buzz Bomber.  Later missiles
     * use the original discontinuous signed FRAME&31 pattern while distant,
     * then point directly along RGOAL for the final approach.
     */
    if (!first && pObj->range > 400.0)
        {
        weave = pObj->ecount & 31;
        if (weave & 8)
            weave = -weave;
        desired += weave * angle_step;
        }
    while (desired >= PI2)
        desired -= PI2;
    while (desired < 0.0)
        desired += PI2;
    delta = desired - pObj->azm;
    while (delta > PI)
        delta -= PI2;
    while (delta < -PI)
        delta += PI2;
    pObj->rotate = delta;
    }

/*******************************************************************************
*
* copterMove - update a helicopter for the current frame
*/

void copterMove
    (
    struct obj *pObj,          /* helicopter to update */
    struct obj *pPlayer        /* player tank */
    )
    {
    float dx, dy, tazm, t1, t2, t3, cp, sp, dcp, dsp, cm, sm;
    float xmt, ymt, xpt, ypt, rate, temp, dist;
    int i;
    struct obj *s;

    pObj->pcount++;
    if (!(pPlayer->attr & IS_ALIVE))
        {
        pObj->pcount = 0;
        pObj->attr &= ~CAN_SHOOT;
        }

    if (pObj->attr & IS_NEW)
        {
        pObj->pcount = 10;
        pObj->ecount = 0;
        pObj->attr |= CAN_SHOOT;
        pObj->attr &= ~IS_NEW;
        if (frand() > 0.5)
            pObj->orientation = PI / 2.0;
        else
            pObj->orientation = -PI / 2.0;
        }

    s = pObj->pSalvo;
    if (pObj->ecount < 150 && pObj->range > 400.0)
        if (!(s->attr & STILL_THERE))
            pObj->z -= 5.0;
        else
            pObj->z += 5.0;
    else
        pObj->z += 5.0;

    if (pObj->z <= 40.0)
        pObj->z = 40.0;
    if (pObj->z > 150.0)
        pObj->z = 150.0;
    if (pObj->attr & IS_BLOCKED && pObj->z < 90.0)
        {
        pObj->z = 90.0;
        pObj->attr &= ~IS_BLOCKED;
        }

    pObj->speed = 20.0;
    if (pObj->pcount >= 10)
        {
        pObj->pcount = 0;
        if (pObj->range > 400.0 && pObj->ecount < 150)
            {
            dx = pPlayer->x - pObj->x;
            dy = pPlayer->y - pObj->y;
            if (fabs(dy) < 1.e-7)
                dy = sign(1.e-7, dy);
            if (dy <= 0.0)
                tazm = -atan(dx / dy) + ra(180.0);
            else
                tazm = -atan(dx / dy);
            if (pObj->azm > PI2)
                pObj->azm -= PI2;
            if (pObj->azm < 0.0)
                pObj->azm += PI2;
            t1 = (tazm - pObj->azm) / 10.0;
            t3 = (tazm - (pObj->azm - PI2)) / 10.0;
            if (fabs(t3) < fabs(t1))
                t1 = t3;
            if (fabs(t1) > 0.06)
                t1 = sign(0.06, t1);
            pObj->rotate = t1;
            }
        else
            {
            tazm = pObj->orientation;
            if (tazm < 0.0)
                tazm += PI2;
            if (tazm > PI2)
                tazm -= PI2;
            if (pObj->azm < 0.0)
                pObj->azm += PI2;
            if (pObj->azm > PI2)
                pObj->azm -= PI2;
            t1 = (tazm - pObj->azm) / 10.0;
            t2 = (tazm - (pObj->azm - PI2)) / 10.0;
            if (fabs(t2) < fabs(t1))
                t1 = t2;
            if (fabs(t1) > 0.06)
                t1 = sign(0.06, t1);
            pObj->rotate = t1;
            pObj->speed = 30.0;
            }
        }

    if (pObj->attr & CAN_SHOOT && pObj->z < 50.0 && !(s->attr & STILL_THERE))
        {
        /*
         * the original Fortran had the following
         *    sp = pl->sa     and    cp = pl->ca
         *
         * however, sa and ca were undefined...fortran was really good
         * about making these 0, C doesn't guarantee this will occur.
         * the two choices to fix this are to make sp and cp
         * 0 initially or to make them the sin/cos of azm.
         * the first method makes the copter fire as it hits
         * the ground, the second method the copter won't fire
         * until it is very close unless you are moving straight
         * toward it or straight away from it.
         */
        cp = sp = 0;
        dcp = cos(pPlayer->rotate);
        dsp = sin(pPlayer->rotate);
        cm = cos(pObj->azm);
        sm = sin(pObj->azm);
        xmt = pObj->x;
        ymt = pObj->y;
        xpt = pPlayer->x;
        ypt = pPlayer->y;
        rate = SALVO_SPEED;

        for (i = 0; i < SALVO_LIFETIME_TICKS; i++)
            {
            temp = cp;
            cp = cp * dcp - sp * dsp;
            sp = sp * dcp + dsp * temp;
            xmt -= sm * rate;
            ymt += cm * rate;
            xpt -= sp * pPlayer->speed;
            ypt += cp * pPlayer->speed;
            dist = (xpt - xmt) * (xpt - xmt) + (ymt - ypt) * (ymt - ypt);
            if (dist <= BMC_TOL)
                {
                s->attr = START_LIVING;
                s->x = pObj->x;
                s->y = pObj->y;
                s->z = 0.0;
                s->prox = pObj->prox;
                s->proy = pObj->proy;
                s->azm = pObj->azm;
                s->speed = SALVO_SPEED;
                s->ecount = 0;
                audioEventEmit(CB_AUDIO_SHELL_FIRE, 0.75f);
                hudMessageUpdate(3, FALSE);
                break;
                }
            }
        }
    }

/*******************************************************************************
*
* tankMove - update a tank for the current frame
*/

void tankMove
    (
    struct obj *pObj,          /* tank to update */
    struct obj *pPlayer        /* player tank */
    )
    {
    int i;
    float dx, dy, tazm, t1, t3, scrot, sctot, scale, cp, sp, dcp;
    float dsp, cm, sm, xmt, ymt, xpt, ypt, rate, temp, dist;
    struct obj *s;

    pObj->pcount++;
    pObj->fcount++;
    if (pObj->attr & IS_NEW)
        {
        pObj->attr &= ~(IS_NEW | IS_PRESET);
        pObj->bcount = 0;
        pObj->ecount = 0;
        pObj->pcount = 5;
        pObj->fcount = 5;
        pObj->orientation = 1.0;
        }
    if (pObj->attr & IS_BLOCKED && pObj->attr & LAST_BLOCKED)
        pObj->orientation = -pObj->orientation;
    pObj->attr &= ~LAST_BLOCKED;

    if (pObj->attr & IS_BLOCKED)
        {
        if (pObj->attr & BLOCKED_BY_ENEMY)
            pObj->attr |= IS_EVADING;
        else
            pObj->attr &= ~IS_EVADING;
        pObj->attr |= IS_PRESET | LAST_BLOCKED;
        pObj->bcount = 0;
        }

    if (pObj->attr & IS_PRESET)
        {
        pObj->bcount++;
        if (!(pObj->attr & IS_EVADING))
            {
            if (pObj->bcount == 1)
                {
                pObj->speed = -8.0 * pObj->orientation;
                pObj->rotate = 0.030;
                if (frand() > 0.5)
                    pObj->rotate = -pObj->rotate;
                }
            else if (pObj->bcount == 45)
                {
                pObj->speed = 8.0 * pObj->orientation;
                pObj->rotate = 0.0;
                }
            else if (pObj->bcount > 90)
                pObj->attr &= ~IS_PRESET;
            }
        else
            {
            if (pObj->bcount == 1)
                {
                pObj->speed = -8.0 * pObj->orientation;
                pObj->rotate = 0.0;
                }
            else if (pObj->bcount == 10 || pObj->bcount == 15 ||
                     pObj->bcount == 20 || pObj->bcount == 25)
                {
                dx = pPlayer->x - pObj->x;
                dy = pPlayer->y - pObj->y;
                if (fabs(dy) < 1.e-7)
                    dy = sign(1.e-7, dy);
                if (dy <= 0.0)
                    tazm = -atan(dx / dy) + ra(180.0);
                else
                    tazm = -atan(dx / dy);
                if (pObj->azm > PI2)
                    pObj->azm -= PI2;
                if (pObj->azm < 0.0)
                    pObj->azm += PI2;
                t1 = (tazm - pObj->azm) / 5.0;
                t3 = (tazm - (pObj->azm - PI2)) / 5.0;
                if (fabs(t3) < fabs(t1))
                    t1 = t3;
                if (fabs(t1) > 0.030)
                    t1 = sign(.030, t1);
                pObj->rotate = t1;
                pObj->speed = 0.0;
                }
            else if (pObj->bcount > 30)
                pObj->attr &= ~IS_PRESET;
            }
        }
    else if (pObj->pcount >= 10)
        {
        pObj->orientation = 1.0;
        pObj->pcount = 0;
        dx = pPlayer->x - pObj->x;
        dy = pPlayer->y - pObj->y;
        if (fabs(dy) < 1.e-7)
            dy = sign(1.e-7, dy);
        if (dy <= 0.0)
            tazm = -atan(dx / dy) + ra(180.0);
        else
            tazm = -atan(dx / dy);
        if (pObj->azm > PI2)
            pObj->azm -= PI2;
        if (pObj->azm < 0.0)
            pObj->azm += PI2;
        t1 = (tazm - pObj->azm) / 10.0;
        t3 = (tazm - (pObj->azm - PI2)) / 10.0;
        if (fabs(t3) < fabs(t1))
            t1 = t3;
        pObj->speed = 8.0 * (PI - fabs(t1) * 10.0) / PI;
        if (fabs(t1) > 0.030)
            t1 = sign(0.030, t1);
        pObj->rotate = t1;
        }

    scrot = pObj->rotate / 0.030 * 8.0;
    sctot = sqrt(pObj->speed * pObj->speed + scrot * scrot);
    if (sctot > 8.0)
        {
        scale = 8.0 / sctot;
        pObj->speed *= scale;
        pObj->rotate *= scale;
        }

    s = pObj->pSalvo;
    if (pPlayer->attr & IS_ALIVE && pObj->fcount > 10 && pObj->ecount > 100 &&
        !(s->attr & STILL_THERE))
        {
        pObj->fcount = 0;
        cp = pPlayer->ca;
        sp = pPlayer->sa;
        dcp = cos(pPlayer->rotate);
        dsp = sin(pPlayer->rotate);
        cm = cos(pObj->azm);
        sm = sin(pObj->azm);
        i = 0;
        xmt = pObj->x;
        ymt = pObj->y;
        xpt = pPlayer->x;
        ypt = pPlayer->y;
        rate = SALVO_SPEED;

        for (i = 0; i < SALVO_LIFETIME_TICKS; i++)
            {
            temp = cp;
            cp = cp * dcp - sp * dsp;
            sp = sp * dcp + dsp * temp;
            xmt -= sm * rate;
            ymt += cm * rate;
            xpt -= sp * pPlayer->speed;
            ypt += cp * pPlayer->speed;
            dist = (xpt - xmt) * (xpt - xmt) + (ymt - ypt) * (ymt - ypt);
            if (dist <= BMT_TOL)
                {
                s->attr = START_LIVING;
                s->x = pObj->x;
                s->y = pObj->y;
                s->z = 0.0;
                s->prox = pObj->prox;
                s->proy = pObj->proy;
                s->azm = pObj->azm;
                s->speed = SALVO_SPEED;
                s->ecount = 0;
                audioEventEmit(CB_AUDIO_SHELL_FIRE, 0.75f);
                hudMessageUpdate(3, FALSE);
                break;
                }
            }
        }
    }

/*******************************************************************************
*
* saucerMove - update a saucer for the current frame
*/

void saucerMove
    (
    struct obj *pObj,          /* saucer to update */
    struct obj *pPlayer        /* player tank */
    )
    {
    float dx, dy, theta;

    if (++pObj->pcount > 20)
        {
        pObj->pcount = 0;

        if (pObj->range <= 750.0)
            {
            dx = pObj->x - pPlayer->x;
            dy = pObj->y - pPlayer->y;
            theta = atan(dy / (fabs(dx) + 1.0));
            if (dx <= 0.0)
                theta = PI - theta;
            /*
             * the original fortran went to all the trouble of calculating
             * theta above, but never used it.  perhaps the following
             * statement was left out.
             */
            pObj->azm = theta;
            }

        if (frand() >= 0.5)
            {
            pObj->azm += frand() * PI / 4.0;
            }
        else
            {
            pObj->azm -= frand() * PI / 4.0;
            }
        pObj->speed = frand() * 20.0;
        }
    }
