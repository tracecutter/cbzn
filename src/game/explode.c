/* explode.c - animate object and salvo explosions */

/*
DESCRIPTION
Projects, draws, and erases explosion fragments using the player viewpoint
and the state kept in each exploding object.

Todd W Mummert, CMU, January 1991

This is an attempt at cleaning up the explosion routines.  Why is this
not the same as the drawing routines?  probably should be, but because
of the way pieces explode, the equations are more complex.  Rather
than slow down the draw routines, we just have a similiar, but
different, set of equations here.
*/

#include "private/cbzn.h"

static const int explosion_piece_count[] = {0, 0, 3, 3, 4, 3};

/*******************************************************************************
*
* explosionPieceProject - project a non-rotating explosion piece into the view
*
* the standard routine for exploding pieces, which will not take
* into account rotating objects.
*/

void explosionPieceProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* exploding object */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float dx, dy, dz, xn, yn, zn, cn, sn, cp, sp, rx, ry, rz, prx, pry, prz;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;

    dx = pPlayer->x - pObj->x - pDc->pos.x;
    dy = pPlayer->y - pObj->y - pDc->pos.y;
    dz = -pDc->pos.z;
    xn = dx * pDc->cta + dy * pDc->sta;
    yn = -dx * pDc->sta * pDc->ctp + dy * pDc->cta * pDc->ctp + dz * pDc->stp;
    zn = dx * pDc->sta * pDc->stp - dy * pDc->cta * pDc->stp + dz * pDc->ctp;
    cn = pPlayer->ca * pDc->cta + pPlayer->sa * pDc->sta;
    sn = pPlayer->sa * pDc->cta - pPlayer->ca * pDc->sta;
    cp = pDc->ctp;
    sp = -pDc->stp;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        rx = pModelPoint->x - xn;
        ry = pModelPoint->y - yn;
        rz = pModelPoint->z - zn;
        prx = rx * cn + ry * sn * cp + rz * sn * sp;
        pry = -rx * sn + ry * cn * cp + rz * cn * sp;
        if (pry < 10.0)
            pry = 10.0;
        prz = -ry * sp + rz * cp;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* explosionCopterBladeProject - project a rotating helicopter blade into the view
*/

void explosionCopterBladeProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* exploding helicopter */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float dx, dy, dz, xn, yn, zn, c1, s1, c2, s2, cp, sp;
    float t1, t2, t3, t4, t5, t6, t7, t8, t9, rx, ry, rz, prx, pry, prz;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;

    dx = pPlayer->x - pObj->x - pDc->pos.x;
    dy = pPlayer->y - pObj->y - pDc->pos.y;
    dz = -pDc->pos.z;
    xn = dx * pDc->cta + dy * pDc->sta * pDc->ctp + dz * pDc->sta * pDc->stp;
    yn = -dx * pDc->sta + dy * pDc->cta * pDc->ctp + dz * pDc->cta * pDc->stp;
    zn = -dy * pDc->stp + dz * pDc->ctp;
    c1 = pPlayer->ca * pDc->cta;
    s1 = pPlayer->sa * pDc->sta;
    c2 = pPlayer->ca * pDc->sta;
    s2 = pPlayer->sa * pDc->cta;
    cp = pDc->ctp;
    sp = pDc->stp;
    t1 = c1 + s1 * cp;
    t2 = -c2 + s2 * cp;
    t3 = -pPlayer->sa * sp;
    t4 = -s2 + c2 * cp;
    t5 = s1 + c1 * cp;
    t6 = -pPlayer->ca * sp;
    t7 = pDc->sta * sp;
    t8 = pDc->cta * sp;
    t9 = cp;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        rx = pModelPoint->x - xn;
        ry = pModelPoint->y - yn;
        rz = pModelPoint->z - zn;
        prx = rx * t1 + ry * t2 + rz * t3;
        pry = rx * t4 + ry * t5 + rz * t6;
        prz = rx * t7 + ry * t8 + rz * t9;
        if (pry < 10.0)
            pry = 10.0;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* objExplosionUpdate - advance and draw an object explosion
*/

void objExplosionUpdate
    (
    struct obj *pObj,          /* exploding object */
    struct obj *pPlayer        /* player viewpoint */
    )
    {
    static float vars0[] = {0.996195, 0.087156, 0.996195, 0.087156};
    static float vars1[] = {0.996195, -0.087156, 0.996195, -0.087156};
    static float vars2[] = {0.819152, 0.573576, 0.996195, 0.087156};
    static Coord3d tank0[] = {30, -53, -15, 35,  -60, 15,  35,  60, -5,  30,
                              37, -15, -30, 37,  -15, -35, 60,  -5, -35, -60,
                              15, -30, -53, -15, 30,  -53, -15, 30, 37,  -15,
                              35, -60, 15,  -35, -60, 15,  35,  60, -5,  -35,
                              60, -5,  -30, -53, -15, -30, 37,  -15};
    static int tank0pnum[] = {10, 0};
    static int tank0mnum[] = {6, 0};
    static struct drawMethod tank0methods[] = {16,  explosionPieceProject, NULL, 0, NULL,
                                               NULL};
    static Coord3d tank1[] = {-10, -50, 10,  -10, -18, 10,  10,  -18, 10,
                              10,  -50, 10,  25,  -55, -11, 25,  55,  -20,
                              10,  -18, 10,  -10, -18, 10,  -25, 55,  -20,
                              -25, -55, -11, -10, -50, 10,  10,  -50, 10};
    static int tank1pnum[] = {12, 0};
    static int tank1mnum[] = {0};
    static struct drawMethod tank1methods[] = {12,  explosionPieceProject, NULL, 0, NULL,
                                               NULL};
    static Coord3d tank2[] = {-3, 28, -3,  3,  28,  -3, 3,   28, 3,   -3,
                              28, 3,  -3,  28, -3,  3,  -28, 3,  3,   28,
                              3,  -3, -28, 3,  -3,  28, 3,   -3, -13, -3,
                              -3, 28, -3,  3,  -13, -3, 3,   28, -3};
    static int tank2pnum[] = {5, 0};
    static int tank2mnum[] = {8, 0};
    static struct drawMethod tank2methods[] = {13,  explosionPieceProject, NULL, 0, NULL,
                                               NULL};
    static StaticDC tankstaticdcs[] = {
        tank0, tank0pnum, tank0mnum, tank0methods, COLOR_TANK,
        tank1, tank1pnum, tank1mnum, tank1methods, COLOR_TANK,
        tank2, tank2pnum, tank2mnum, tank2methods, COLOR_TANK
        };
    static float *tankvars[] = {vars0, vars0, vars1};
    static float tankyoffsets[] = {0.0, 5.0, 32.0};
    static float tankzoffsets[] = {-25.0, 0.0, 0.0};

    static Coord3d super0[] = {15,  60,  -15, 30,  -60, -15, 30,  -60, 19,
                               15,  60,  -15, -15, 60,  -15, -30, -60, -15,
                               -30, -60, 19,  -15, 60,  -15, -30, -60, 19,
                               30,  -60, 19,  -30, -60, -15, 30,  -60, -15};
    static int super0pnum[] = {8, 0};
    static int super0mnum[] = {4, 0};
    static struct drawMethod super0methods[] = {12,  explosionPieceProject, NULL, 0, NULL,
                                                NULL};
    static Coord3d super1[] = {0,   47,  -18, 13, -48, 9,   11,  -48, 19,  11,
                               -13, 19,  0,   47, -18, -13, -48, 9,   -11, -48,
                               19,  -11, -13, 19, 0,   47,  -18, 11,  -48, 19,
                               -11, -48, 19,  11, -13, 19,  -11, -13, 19};
    static int super1pnum[] = {9, 0};
    static int super1mnum[] = {4, 0};
    static struct drawMethod super1methods[] = {13,  explosionPieceProject, NULL, 0, NULL,
                                                NULL};
    static Coord3d super2[] = {3,  -36, 0,  3,   36, 0,  -3, -36, 0,  -3,
                               36, 0,   3,  -27, -6, 3,  36, -6,  -3, -27,
                               -6, -3,  36, -6,  3,  36, -6, 3,   36, 0,
                               -3, 36,  0,  -3,  36, -6, 3,  36,  -6};
    static int super2pnum[] = {4, 0};
    static int super2mnum[] = {5, 0};
    static struct drawMethod super2methods[] = {9,   explosionPieceProject, NULL, 0, NULL,
                                                NULL};

    static StaticDC superstaticdcs[] = {
        super0, super0pnum, super0mnum, super0methods, COLOR_SUPER,
        super1, super1pnum, super1mnum, super1methods, COLOR_SUPER,
        super2, super2pnum, super2mnum, super2methods, COLOR_SUPER
        };
    static float superyoffsets[] = {0.0, -12.0, 19.0};
    static float superzoffsets[] = {-25.0, -15.0, 0.0};

    static Coord3d missile0[] = {15,  -30, -25, 25,  -30, 0,   0, -45, 0,
                                 15,  -30, -25, -15, -30, -25, 0, -45, 0,
                                 15,  -30, 25,  -15, -30, 25,  0, -45, 0,
                                 -25, -30, 0,   -15, -30, 25};
    static int missile0pnum[] = {11, 0};
    static int missile0mnum[] = {0};
    static struct drawMethod missile0methods[] = {
        11, explosionPieceProject, NULL, 0, NULL, NULL
        };
    static Coord3d missile1[] = {15,  -30, -25, 0, 50, 0, 25,  -30, 0,
                                 15,  -30, 25,  0, 50, 0, -15, -30, -25,
                                 -25, -30, 0,   0, 50, 0, -15, -30, 25};
    static int missile1pnum[] = {9, 0};
    static int missile1mnum[] = {0};
    static struct drawMethod missile1methods[] = {
        9, explosionPieceProject, NULL, 0, NULL, NULL
        };
    static Coord3d missile2[] = {13,  -17, 11, 15,  -30, 5,   23, -38,
                                 -10, 23,  0,  -10, 13,  -17, 11};
    static int missile2pnum[] = {5, 0};
    static int missile2mnum[] = {0};
    static struct drawMethod missile2methods[] = {
        5, explosionPieceProject, NULL, 0, NULL, NULL
        };
    static Coord3d missile3[] = {-13, -17, 11, -15, -30, 5,   -23, -38,
                                 -10, -23, 0,  -10, -13, -17, 11};
    static int missile3pnum[] = {5, 0};
    static int missile3mnum[] = {0};
    static struct drawMethod missile3methods[] = {
        5, explosionPieceProject, NULL, 0, NULL, NULL
        };

    static StaticDC missilestaticdcs[] = {
        missile0, missile0pnum, missile0mnum, missile0methods, COLOR_MISSILE,
        missile1, missile1pnum, missile1mnum, missile1methods, COLOR_MISSILE,
        missile2, missile2pnum, missile2mnum, missile2methods, COLOR_MISSILE,
        missile3, missile3pnum, missile3mnum, missile3methods, COLOR_MISSILE
        };
    static float *missilevars[] = {vars0, vars0, vars1, vars1};
    static float missileyoffsets[] = {0.0, 0.0, 0.0, 0.0};
    static float missilezoffsets[] = {0.0, 0.0, -30.0, -30.0};

    static Coord3d copter0[] = {6, 100,  0, 6,  100, 0, -6, -100, 0,
                                6, -100, 0, -6, 100, 0, 6,  100,  0};
    static int copter0pnum[] = {6, 0};
    static int copter0mnum[] = {0};
    static struct drawMethod copter0methods[] = {
        6, explosionCopterBladeProject, NULL, 0, NULL, NULL
        };
    static Coord3d copter1[] = {0,   -32, -10, 7, 52,  -34, 10, 48,  -14,
                                0,   -34, 0,   0, -52, 28,  0,  -62, 28,
                                0,   -48, -10, 0, -32, -10, -7, 52,  -34,
                                -10, 48,  -14, 0, -34, 0};
    static int copter1pnum[] = {11, 0};
    static int copter1mnum[] = {0};
    static struct drawMethod copter1methods[] = {11,  explosionPieceProject, NULL, 0, NULL,
                                                 NULL};
    static Coord3d copter2[] = {
        -14, 34,  -34, 14,  34,  -34, 0,   60,  -14, -14, 34,  -34, -7,
        -30, -34, 7,   -30, -34, 14,  34,  -34, 26,  34,  -14, 0,   60,
        -14, -26, 34,  -14, -10, -34, -14, 10,  -34, -14, 26,  34,  -14,
        4,   20,  16,  0,   22,  16,  -4,  20,  16,  -4,  -22, 16,  4,
        -22, 16,  4,   20,  16,  -10, -34, -14, -4,  -22, 16,  10,  -34,
        -14, 4,   -22, 16,  0,   22,  16,  0,   60,  -14, -14, 34,  -34,
        -26, 34,  -14, -26, 34,  -14, -4,  20,  16
        };
    static int copter2pnum[] = {19, 0};
    static int copter2mnum[] = {10, 0};
    static struct drawMethod copter2methods[] = {29,  explosionPieceProject, NULL, 0, NULL,
                                                 NULL};

    static StaticDC copterstaticdcs[] = {
        copter0, copter0pnum, copter0mnum, copter0methods, COLOR_COPTER,
        copter1, copter1pnum, copter1mnum, copter1methods, COLOR_COPTER,
        copter2, copter2pnum, copter2mnum, copter2methods, COLOR_COPTER
        };
    static float *coptervars[] = {vars2, vars0, vars1};
    static float copteryoffsets[] = {0.0, -82.0, 0.0};
    static float copterzoffsets[] = {30.0, 0.0, 0.0};

    static StaticDCp staticdcs[] = {
        NULL,           NULL, tankstaticdcs, superstaticdcs, missilestaticdcs,
        copterstaticdcs
        };
    static float *yoffsets[] = {
        NULL,          NULL, tankyoffsets, superyoffsets, missileyoffsets,
        copteryoffsets
        };
    static float *zoffsets[] = {
        NULL,          NULL, tankzoffsets, superzoffsets, missilezoffsets,
        copterzoffsets
        };
    static float **ppSpinParamsByType[] = {NULL,     NULL,        tankvars,
                                           tankvars, missilevars, coptervars};
    static float gravity = 1.0;

    int color, i, j, p;
    struct drawContext *pDc;
    struct drawMethod *methods;
    float yoffset, dx, dy, temp;
    static int threshold = 0.8;
    Float2d pro;
    float *pSpinParams;

    if (pObj->attr & IS_NEW)
        {
        if (pObj->type == IS_LANDER)
            audioEventEmit(CB_AUDIO_SAUCER_DESTROYED, 1.0f);
        audioEventEmit(CB_AUDIO_EXPLOSION,
                       pObj->type == IS_LANDER ? 0.85f : 1.0f);
        pObj->attr &= ~IS_NEW;
        }

    if (pObj->type == IS_LANDER)
        {
        if (pObj->attr & EXERASE || pObj->ecount >= 40)
            {
            pObj->dc[0].seen = FALSE;
            objDraw(pObj, pPlayer);
            pObj->attr = 0;
            return;
            }                  /* lander just blinks on every */
        if (pObj->dc[0].seen &&
            pObj->ccount % 3)  /* 3rd cycle                   */
            pObj->dc[0].seen = FALSE;
        else
            pObj->ccount = 0;
        objDraw(pObj, pPlayer);
        pObj->ccount++;
        return;
        }

    p = explosion_piece_count[pObj->lntype];
    if (pObj->attr & EXERASE || pObj->ecount >= 40)
        {
        pObj->attr = 0;
        return;
        }

    if (!(pObj->attr & HAS_DC))
        {
        pObj->attr |= HAS_DC;
        for (i = 0; i < p; i++)
            {
            pDc = &pObj->dc[i];
            pDc->s = staticdcs[pObj->lntype] + i;

            switch (pObj->type)
            {
            case IS_CUBE:
            case IS_PYRAMID:
            case IS_LANDER:
            case IS_MISSILE:
            case IS_COPTER:
            case IS_SUPER:
            case IS_TANK:
                pDc->fades = pOptions->fading_colors - 1;
                pDc->basecolor = pDc->s->basecolor;
                break;
            case IS_SALVO:
                pDc->fades = FALSE;
                if (pObj->pSalvo == pPlayer)
                    pDc->basecolor = COLOR_PSALVO;
                else
                    pDc->basecolor = COLOR_ESALVO;
                break;
            }

            pDc->cta = pObj->ca;
            pDc->sta = pObj->sa;
            pDc->ctp = 1.0;
            pDc->stp = 0.0;
            yoffset = *(yoffsets[pObj->lntype] + i);
            pDc->pos.x = -yoffset * pObj->sa;
            pDc->pos.y = yoffset * pObj->sa;
            pDc->pos.z = pObj->z + *(zoffsets[pObj->lntype] + i);
            pDc->vel.x = frand() * 20.0 - 10.0;
            pDc->vel.y = frand() * 20.0 - 10.0;
            pDc->vel.z = 12.5 + frand() * 7.5;
            }
        if (pObj->type == IS_COPTER)
            pObj->dc[0].vel.z += 6.0;
        }

    for (i = 0; i < p; i++)
        {
        pDc = &pObj->dc[i];
        dx = pObj->x + pDc->pos.x - pPlayer->x;
        dy = pObj->y + pDc->pos.y - pPlayer->y;
        if (sqrt(dx * dx + dy * dy) < 2000.0)
            {
            if (pDc->fades)
                {
                color = pObj->range / OUT_OF_DRAWING_RANGE * pOptions->fading_colors;
                if (color >= pOptions->fading_colors)
                    color = pOptions->fading_colors - 1;
                }
            else
                color = 0;
            gprsetdrawvalue(color + pOptions->cpi[pDc->basecolor]);

            pro.x = dx * pPlayer->ca + dy * pPlayer->sa;
            pro.y = -dx * pPlayer->sa + dy * pPlayer->ca;

            if (pro.y / fabs(pro.x + 1) > threshold)
                {
                methods = pDc->s->methods;
                for (j = 0; methods->num; methods++)
                    {
                    methods->calc(pDc, methods, j, pObj, pPlayer);
                    j += methods->num;
                    }

                objVectorsDraw(pDc);
                pDc->last = TRUE;
                }
            else
                pDc->last = FALSE;
            }
        else
            pDc->last = FALSE;

        pDc->pos.x += pDc->vel.x;
        pDc->pos.y += pDc->vel.y;
        pDc->vel.z -= gravity;
        pDc->pos.z += pDc->vel.z;
        if (pDc->pos.z < -40.0)
            {
            pDc->pos.z = -40.0;
            pDc->vel.z *= -0.2;
            }

        pSpinParams = ppSpinParamsByType[pObj->lntype][i];
        temp = pDc->cta;
        pDc->cta = pDc->cta * pSpinParams[0] - pDc->sta * pSpinParams[1];
        pDc->sta = pDc->sta * pSpinParams[0] + temp * pSpinParams[1];
        temp = pDc->ctp;
        pDc->ctp = pDc->ctp * pSpinParams[2] - pDc->stp * pSpinParams[3];
        pDc->stp = pDc->stp * pSpinParams[2] + temp * pSpinParams[3];
        }
    }

/*******************************************************************************
*
* explosionErase - erase the previously drawn explosion
*
* Erase the cached explosion representation before the horizon is restored.
* A newly exploding object still has its intact-object cache at this point.
*/

void explosionErase
    (
    struct obj *pObj           /* exploding object */
    )
    {
    int i;

    if (pObj->attr & IS_NEW || pObj->type == IS_LANDER)
        {
        objErase(pObj);
        return;
        }

    gprsetdrawvalue(pOptions->cpi[COLOR_BG]);
    if (pObj->type == IS_SALVO)
        {
        if (pObj->dc[0].last)
            {
#ifdef CBZONE_STEREO
            stereomultiline((XSegment *)pObj->dc[0].points,
                            (XSegment *)pObj->dc[0].leftpoints, 5);
#else
            multiline((XSegment *)pObj->dc[0].points, 5);
#endif
            pObj->dc[0].last = FALSE;
            }
        return;
        }

    for (i = 0; i < explosion_piece_count[pObj->lntype]; i++)
        if (pObj->dc[i].last)
            {
            objVectorsDraw(&pObj->dc[i]);
            pObj->dc[i].last = FALSE;
            }
    }

/*******************************************************************************
*
* salvoExplosionUpdate - advance the shell impact animation
*/

void salvoExplosionUpdate
    (
    struct obj *pObj,          /* exploding salvo */
    struct obj *pPlayer        /* player viewpoint */
    )
    {
    float mrx[5], mry[5];
    float mrz[5], xmoff[5], ymoff[5], zmoff[5];
    static float gravity = 1.0;
    int i, j;
    Coord2dp point, first;
#ifdef CBZONE_STEREO
    Coord2dp leftpoint, leftfirst;
#endif

    if (pObj->attr & EXERASE || pObj->ecount >= SALVO_EXPLOSION_TICKS)
        {
        pObj->attr = 0;
        return;
        }

    if (pObj->attr & IS_NEW)
        {
        pObj->ccount = 0;
        pObj->attr &= ~IS_NEW;
        for (j = 0; j < 5; j++)
            {
            pObj->dc[j].vel.x = frand() * 20.0 - 10.0;
            pObj->dc[j].vel.y = frand() * 20.0 - 10.0;
            pObj->dc[j].vel.z = -7.5 - frand() * 5.0;
            pObj->dc[j].pos.x = 0.0;
            pObj->dc[j].pos.y = 0.0;
            pObj->dc[j].pos.z = 0.0;
            }
        }
    if (pObj->dc[0].seen)
        {
        if (pObj->pSalvo == pPlayer)
            gprsetdrawvalue(pOptions->cpi[COLOR_PSALVO]);
        else
            gprsetdrawvalue(pOptions->cpi[COLOR_ESALVO]);
        for (i = 0; i < 5; i++)
            {
            pObj->dc[i].pos.x += pObj->dc[i].vel.x;
            pObj->dc[i].pos.y += pObj->dc[i].vel.y;
            pObj->dc[i].vel.z += gravity;
            pObj->dc[i].pos.z -= pObj->dc[i].vel.z;
            }
        point = pObj->dc[0].points;
        for (i = 0; i < 5; i++)
            {
            xmoff[i] = pObj->dc[i].pos.x + pObj->x - pPlayer->x;
            ymoff[i] = pObj->dc[i].pos.y + pObj->y - pPlayer->y;
            zmoff[i] = pObj->dc[i].pos.z;
            mrx[i] = xmoff[i] * pPlayer->ca + ymoff[i] * pPlayer->sa;
            mry[i] = -xmoff[i] * pPlayer->sa + ymoff[i] * pPlayer->ca;
            mrz[i] = zmoff[i];
            if (mry[i] < 10.0)
                mry[i] = 10.0;
            first = point++;
            point->x = first->x = 500 + mrx[i] / mry[i] * 450;
            first->y = 260 - mrz[i] / mry[i] * 450;
            point->y = first->y + 2;
#ifdef CBZONE_STEREO
            leftfirst = pObj->dc[0].leftpoints + (first - pObj->dc[0].points);
            leftpoint = pObj->dc[0].leftpoints + (point - pObj->dc[0].points);
            leftpoint->x = leftfirst->x =
                first->x + CB_STEREO_WORLD_DISPARITY(mry[i]);
            leftfirst->y = first->y;
            leftpoint->y = point->y;
#endif
            point++;
            }
#ifdef CBZONE_STEREO
        stereomultiline((XSegment *)pObj->dc[0].points,
                        (XSegment *)pObj->dc[0].leftpoints, 5);
#else
        multiline((XSegment *)pObj->dc[0].points, 5);
#endif
        pObj->dc[0].last = TRUE;
        }
    else
        pObj->dc[0].last = FALSE;
    pObj->ccount++;
    }
