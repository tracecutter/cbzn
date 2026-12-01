/* draw.c - project and draw world objects */

/*
DESCRIPTION
Transforms object models into screen coordinates and manages their cached
vectors for drawing and erasing.

Todd W Mummert, CMU, January 1991

This is an attempt at cleaning up the drawing routines.
*/

#include "private/cbzn.h"

/*******************************************************************************
*
* objFixedProject - project a fixed object into the view
*
* this routine is for points which cannot change their bearing and have
* no moving parts; i.e., blocks.
*/

void objFixedProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* object to project */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float xpoff, ypoff, prx, pry, prz, dx, dy;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;

    (void)pObj;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;
    dx = pPlayer->x - pDc->pos.x;
    dy = pPlayer->y - pDc->pos.y;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        xpoff = pModelPoint->x - dx;
        ypoff = pModelPoint->y - dy;
        prx = xpoff * pPlayer->ca + ypoff * pPlayer->sa;
        pry = -xpoff * pPlayer->sa + ypoff * pPlayer->ca;
        if (pry < 10.0)
            pry = 10.0;
        prz = pModelPoint->z + pDc->pos.z;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* objHeadingProject - project an object using its heading
*
* this routine is for points which may change their bearing, but do not
* have moving parts.
*/

void objHeadingProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* object to project */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float csa, ssa, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;

    csa = cos(pObj->azm);
    ssa = sin(pObj->azm);
    dx = pPlayer->x - pDc->pos.x;
    dy = pPlayer->y - pDc->pos.y;
    xn = dx * csa + dy * ssa;
    yn = -dx * ssa + dy * csa;
    cn = pPlayer->ca * csa + pPlayer->sa * ssa;
    sn = pPlayer->sa * csa - ssa * pPlayer->ca;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        rx = pModelPoint->x - xn;
        ry = pModelPoint->y - yn;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = pModelPoint->z + pDc->pos.z;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* missileExhaustProject - project the missile exhaust ring
*
* REX0..REX7: the Buzz Bomber's eight-frame expanding exhaust-dot ring.
* This is visual state only; ecount already advances once per game frame.
*/

LOCAL void missileExhaustProject
    (
    struct drawContext *pDc,   /* drawing context */
    struct obj *pObj,          /* missile to project */
    struct obj *pPlayer        /* player viewpoint */
    )
    {
    static const short cardinal[] = {13, 25, 38, 50, 63, 75, 88, 100};
    static const short diagonal[] = {9, 18, 27, 36, 44, 53, 66, 71};
    static const short height[] = {-45, -50, -55, -60, -65, -70, -75, -80};
    static const signed char unit[][2] = {{0, 1},  {1, 1},   {1, 0},  {1, -1},
                                              {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};
    int phase = pObj->ecount & 7;
    int i;
    float csa = cos(pObj->azm), ssa = sin(pObj->azm);
    float dx = pPlayer->x - pObj->x, dy = pPlayer->y - pObj->y;
    float xn = dx * csa + dy * ssa;
    float yn = -dx * ssa + dy * csa;
    float cn = pPlayer->ca * csa + pPlayer->sa * ssa;
    float sn = pPlayer->sa * csa - ssa * pPlayer->ca;

    for (i = 0; i < 8; ++i)
        {
        float source_x = unit[i][0] && unit[i][1]
                             ? diagonal[phase] * unit[i][0]
                             : cardinal[phase] * unit[i][0];
        float source_y = unit[i][0] && unit[i][1]
                             ? diagonal[phase] * unit[i][1]
                             : cardinal[phase] * unit[i][1];
        float rx = source_y / 4.0f - xn;
        float ry = source_x / 4.0f - yn;
        float prx = rx * cn + ry * sn;
        float pry = -rx * sn + ry * cn;
        /*
         * The original math-box projection used twice the vertical scale that
         * this port's quarter-scale ground-plane coordinates require.
         */
        float prz = height[phase] / 2.0f + pObj->z;
        Coord2dp right = pDc->points + i * 2;
        if (pry < 10.0f)
            pry = 10.0f;
        right[0].x = right[1].x = 500 + prx / pry * 450;
        right[0].y = right[1].y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
            {
            Coord2dp left = pDc->leftpoints + i * 2;
            left[0].x = left[1].x = right[0].x + CB_STEREO_WORLD_DISPARITY(pry);
            left[0].y = left[1].y = right[0].y;
            }
#endif
        }
    }

/*******************************************************************************
*
* objSpinProject - project a rotating object part
*
* this routine is for points which do not change their bearing,
* but have moving parts which rotate around the center of the
* object.
*/

void objSpinProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* object to project */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float temp, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;

    (void)pObj;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;
    temp = pDc->cta;
    pDc->cta = pDc->cta * pMethod->vars[0] - pDc->sta * pMethod->vars[1];
    pDc->sta = pDc->sta * pMethod->vars[0] + temp * pMethod->vars[1];
    dx = pPlayer->x - pDc->pos.x;
    dy = pPlayer->y - pDc->pos.y;
    xn = dx * pDc->cta + dy * pDc->sta;
    yn = -dx * pDc->sta + dy * pDc->cta;
    cn = pPlayer->ca * pDc->cta + pPlayer->sa * pDc->sta;
    sn = pPlayer->sa * pDc->cta - pPlayer->ca * pDc->sta;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        rx = pModelPoint->x - xn;
        ry = pModelPoint->y - yn;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = pModelPoint->z + pDc->pos.z;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* objOffsetPartProject - project a part with its own position offset
*
* this routine is for points which do change their bearing,
* and have moving parts which do not rotate around the center of the
* object.  an example is the offset radar dish of the normal tanks.
*/

void objOffsetPartProject
    (
    struct drawContext *pDc,    /* drawing context */
    struct drawMethod *pMethod, /* vector drawing method */
    int index,                  /* first model point */
    struct obj *pObj,           /* object to project */
    struct obj *pPlayer         /* player viewpoint */
    )
    {
    int i;
    float temp, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry, csa, ssa;
    Coord2dp pScreenPoint;
    Coord3dp pModelPoint;
    Float2d pivot;

    pModelPoint = pDc->s->object + index;
    pScreenPoint = pDc->points + index;
    temp = pDc->cta;
    pDc->cta = pDc->cta * pMethod->vars[0] - pDc->sta * pMethod->vars[1];
    pDc->sta = pDc->sta * pMethod->vars[0] + temp * pMethod->vars[1];
    csa = cos(pObj->azm);
    ssa = sin(pObj->azm);
    dx = pPlayer->x - pDc->pos.x;
    dy = pPlayer->y - pDc->pos.y;
    xn = dx * csa + dy * ssa;
    yn = -dx * ssa + dy * csa;
    cn = pPlayer->ca * csa + pPlayer->sa * ssa;
    sn = pPlayer->sa * csa - ssa * pPlayer->ca;
    pivot.x = pMethod->vars[2] - xn;
    pivot.y = pMethod->vars[3] - yn;
    for (i = 0; i < pMethod->num; i++, pModelPoint++, pScreenPoint++)
        {
        rx = pModelPoint->x * pDc->cta - pModelPoint->y * pDc->sta + pivot.x;
        ry = pModelPoint->x * pDc->sta + pModelPoint->y * pDc->cta + pivot.y;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = pModelPoint->z + pDc->pos.z;
        pScreenPoint->x = 500 + prx / pry * 450;
        pScreenPoint->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(pDc, pScreenPoint, prx, pry);
#endif
        }
    }

/*******************************************************************************
*
* objVectorsDraw - draw projected object vectors
*/

void objVectorsDraw
    (
    struct drawContext *pDc    /* drawing context with projected points */
    )
    {
    Coord2dp point;
    int *i;

    point = pDc->points;
    for (i = pDc->s->pnum; *i; i++)
        {
#ifdef CBZONE_STEREO
        stereopolyline((XPoint *)point,
                       (XPoint *)(pDc->leftpoints + (point - pDc->points)), *i);
#else
        polyline(point, *i);
#endif
        point += *i;
        }
    for (i = pDc->s->mnum; *i; i++)
        {
#ifdef CBZONE_STEREO
        stereomultiline((XSegment *)point,
                        (XSegment *)(pDc->leftpoints + (point - pDc->points)),
                        *i >> 1);
#else
        multiline((XSegment *)point, *i >> 1);
#endif
        point += *i;
        }
    }

/*******************************************************************************
*
* objErase - erase an object's previous drawing
*
* Remove cached vectors without calculating or drawing replacements.  The
* frame loop does this before restoring persistent background geometry.
*/

void objErase
    (
    struct obj *pObj           /* object to erase */
    )
    {
    struct drawContext *pDc = &pObj->dc[0];

    gprsetdrawvalue(pOptions->cpi[COLOR_BG]);
    if (pDc->last)
        {
        objVectorsDraw(pDc);
        pDc->last = FALSE;
        }
    if (pObj->type == IS_MISSILE && pObj->dc[1].last)
        {
        objVectorsDraw(&pObj->dc[1]);
        pObj->dc[1].last = FALSE;
        }
    }

/*******************************************************************************
*
* objDraw - project and draw an object
*/

void objDraw
    (
    struct obj *pObj,          /* object to draw */
    struct obj *pPlayer        /* player viewpoint */
    )
    {
    static Coord3d cube[] = {-40, 40,  -40, -40, 40,  40,  40,  40,  40,  40,
                             40,  -40, -40, 40,  -40, -40, -40, -40, 40,  -40,
                             -40, 40,  -40, 40,  -40, -40, 40,  -40, -40, -40,
                             -40, -40, 40,  -40, 40,  40,  40,  -40, 40,  40,
                             40,  40,  40,  -40, -40, 40,  40,  -40};
    static int cubepnum[] = {10, 0};
    static int cubemnum[] = {6, 0};
    static struct drawMethod cubemethods[] = {16, objFixedProject, NULL, 0, NULL, NULL};

    static Coord3d pyramid[] = {-40, 40,  -40, 40, 40, -40, 40,  -40, -40, 40,
                                40,  -40, 0,   0,  40, -40, 40,  -40, -40, -40,
                                -40, 0,   0,   40, 40, -40, -40, -40, -40, -40};
    static int pyramidpnum[] = {10, 0};
    static int pyramidmnum[] = {0};
    static struct drawMethod pyramidmethods[] = {10, objFixedProject, NULL, 0, NULL, NULL};

    /*
     * BZMTNS.MAC ROCK1 and ROCK2 reuse the pyramid/cube connectivity with
     * different point tables.  Relative to the port's 80-unit standard
     * obstacle, ROCK1 has a 125-unit base and ROCK2 is a 100 x 100 x 35 slab.
     */
    static Coord3d rock1[] = {-63, 63,  -40, 63, 63, -40, 63,  -63, -40, 63,
                              63,  -40, 0,   0,  50, -63, 63,  -40, -63, -63,
                              -40, 0,   0,   50, 63, -63, -40, -63, -63, -40};
    static int rock1pnum[] = {10, 0};
    static int rock1mnum[] = {0};
    static struct drawMethod rock1methods[] = {10, objFixedProject, NULL, 0, NULL, NULL};

    static Coord3d rock2[] = {-50, 50,  -40, -50, 50,  -5,  50,  50,  -5,  50,
                              50,  -40, -50, 50,  -40, -50, -50, -40, 50,  -50,
                              -40, 50,  -50, -5,  -50, -50, -5,  -50, -50, -40,
                              -50, -50, -5,  -50, 50,  -5,  50,  -50, -5,  50,
                              50,  -5,  50,  -50, -40, 50,  50,  -40};
    static int rock2pnum[] = {10, 0};
    static int rock2mnum[] = {6, 0};
    static struct drawMethod rock2methods[] = {16, objFixedProject, NULL, 0, NULL, NULL};

    static Coord3d salvo[] = {0,   -10, -8, 8,  -10, 0,   0,   -10, 8,   8,
                              -10, 0,   0,  10, 0,   0,   -10, 8,   -8,  -10,
                              0,   0,   10, 0,  0,   -10, -8,  -8,  -10, 0};
    static int salvopnum[] = {10, 0};
    static int salvomnum[] = {0};
    static struct drawMethod salvomethods[] = {10, objHeadingProject, NULL, 0, NULL, NULL};

    static Coord3d lander[] = {
        0,   0,   20,  80,  0,   -20, 40, 0,   -40, -40, 0,   -40, -80,
        0,   -20, 0,   0,   20,  0,   80, -20, 0,   40,  -40, 0,   -40,
        -40, 0,   -80, -20, 0,   0,   20, -57, -57, -20, -28, -28, -40,
        28,  28,  -40, 57,  57,  -20, 0,  0,   20,  57,  -57, -20, 28,
        -28, -40, -28, 28,  -40, -57, 57, -20, 0,   0,   20
        };
    static int landerpnum[] = {21, 0};
    static int landermnum[] = {0};
    static float landervars[] = {0.996195, 0.087156};
    static struct drawMethod landermethods[] = {21, objSpinProject, landervars,
                                                0,  NULL,           NULL};

    /*
     * Exact R2D3TB/R2DOBJ topology from the Atari source.  The source's long
     * X axis is our forward Y axis.  Ground-plane coordinates use quarter
     * scale and Z uses half scale, matching the port's established projection.
     * Repeated coordinates preserve every original blank-vector restart.
     */
    static Coord3d missile[] = {
        /* Main body: TLABS 0D through the first TLABS 18. */
        0, 87, 0, 0, 72, 0, 18, -6, 0, 9, -24, 0, 5, -24, 6, 12, -6, 12, -12,
        -6, 12, -18, -6, 0, -12, -6, -12, 12, -6, -12, 18, -6, 0, 12, -6, 12, 0,
        72, 0, -12, -6, 12, -5, -24, 6, -9, -24, 0, -18, -6, 0, 0, 72, 0, -12,
        -6, -12, -5, -24, -6, 5, -24, -6, 12, -6, -12, 0, 72, 0,

        /* Atari's brighter nose/exhaust detail group. */
        -5, 33, 6, 5, 33, 6, 0, -6, 12, -5, 33, 6, 0, 3, 18, 5, 33, 6,

        /* Forward box section. */
        -3, -3, -12, 3, -3, -12, 3, 3, -11, -3, 3, -11, -3, -3, -12, -9, -9,
        -21, 9, -9, -21, 9, 9, -21, -9, 9, -21, -9, -9, -21,

        /* Seven blank-vector restarts, represented as independent segments. */
        0, 3, 18, 0, -6, 12, 5, -24, 6, -5, -24, 6, -9, -24, 0, -5, -24, -6, 5,
        -24, -6, 9, -24, 0, 9, -9, -21, 3, -3, -12, 3, 3, -11, 9, 9, -21, -9, 9,
        -21, -3, 3, -11
        };
    static int missilepnum[] = {23, 6, 10, 0};
    static int missilemnum[] = {14, 0};
    static struct drawMethod missilemethods[] = {53,  objHeadingProject, NULL, 0, NULL,
                                                 NULL};
    static int missileexhaustpnum[] = {0};
    static int missileexhaustmnum[] = {16, 0};
    static StaticDC missileexhaustdc = {
        NULL, missileexhaustpnum, missileexhaustmnum, NULL, COLOR_MISSILE
        };

    static Coord3d copter[] = {
        6,   100, 30,   -6,   -100, 30,   6,   -100, 30,   -6,  100, 30,   6,
        100, 30,  0,    -114, -10,  7,    -30, -34,  10,   -34, -14, 0,    -116,
        0,   0,   -134, 28,   0,    -144, 28,  0,    -130, -10, 0,   -114, -10,
        -7,  -30, -34,  -10,  -34,  -14,  0,   -116, 0,    -14, 34,  -34,  14,
        34,  -34, 0,    60,   -14,  -14,  34,  -34,  -7,   -30, -34, 7,    -30,
        -34, 14,  34,   -34,  26,   34,   -14, 0,    60,   -14, -26, 34,   -14,
        -10, -34, -14,  10,   -34,  -14,  26,  34,   -14,  4,   20,  16,   0,
        22,  16,  -4,   20,   16,   -4,   -22, 16,   4,    -22, 16,  4,    20,
        16,  0,   0,    16,   0,    0,    36,  -14,  -30,  -40, -14, 40,   -40,
        -14, 40,  -40,  -14,  44,   -36,  14,  -30,  -40,  14,  40,  -40,  14,
        40,  -40, 14,   44,   -36,  -10,  -34, -14,  -4,   -22, 16,  10,   -34,
        -14, 4,   -22,  16,   0,    22,   16,  0,    60,   -14, -14, 34,   -34,
        -26, 34,  -14,  -26,  34,   -14,  -4,  20,   16
        };
    static int copterpnum[] = {5, 11, 19, 0};
    static int coptermnum[] = {10, 10, 0};
    static float coptervars[] = {0.819152, 0.573576};
    static struct drawMethod coptermethods[] = {
        5, objSpinProject, coptervars, 50, objHeadingProject, NULL,
        0, NULL,           NULL
        };

    static Coord3d super[] = {
        3,   55,  -6,  3,   55,  0,   -3,  55,  0,   -3,  55,  -6,  3,   55,
        -6,  0,   35,  -33, 13,  -60, -6,  11,  -60, 4,   11,  -25, 4,   0,
        35,  -33, -13, -60, -6,  -11, -60, 4,   -11, -25, 4,   0,   35,  -33,
        15,  60,  -40, 30,  -60, -40, 30,  -60, -6,  15,  60,  -40, -15, 60,
        -40, -30, -60, -40, -30, -60, -6,  -15, 60,  -40, 22,  -52, -8,  22,
        -52, 28,  3,   -17, 0,   3,   55,  0,   -3,  -17, 0,   -3,  55,  0,
        3,   -8,  -6,  3,   55,  -6,  -3,  -8,  -6,  -3,  55,  -6,  11,  -60,
        4,   -11, -60, 4,   11,  -25, 4,   -11, -25, 4,   -30, -60, -6,  30,
        -60, -6,  -30, -60, -40, 30,  -60, -40
        };
    static int superpnum[] = {5, 9, 8, 0};
    static int supermnum[] = {2, 8, 4, 4, 0};
    static struct drawMethod supermethods[] = {40, objHeadingProject, NULL, 0, NULL, NULL};

    static Coord3d tank[] = {
        3,   0,   13,  5,   3,   15,  5,   3,   19,  3,   0,   21,  -3,
        0,   21,  -5,  3,   19,  -5,  3,   15,  -3,  0,   13,  3,   0,
        13,  -3,  60,  -3,  3,   60,  -3,  3,   60,  3,   -3,  60,  3,
        -3,  60,  -3,  -10, -45, 10,  -10, -13, 10,  10,  -13, 10,  10,
        -45, 10,  25,  -50, -11, 25,  60,  -20, 10,  -13, 10,  -10, -13,
        10,  -25, 60,  -20, -25, -50, -11, -10, -45, 10,  10,  -45, 10,
        30,  -53, -40, 35,  -60, -10, 35,  60,  -20, 30,  37,  -40, -30,
        37,  -40, -35, 60,  -20, -35, -60, -10, -30, -53, -40, 30,  -53,
        -40, 30,  37,  -40, 5,   -40, 10,  5,   -40, 13,  3,   4,   3,
        3,   60,  3,   -3,  4,   3,   -3,  60,  3,   -3,  19,  -3,  -3,
        60,  -3,  3,   19,  -3,  3,   60,  -3,  35,  -60, -10, -35, -60,
        -10, 35,  60,  -20, -35, 60,  -20, -30, -53, -40, -30, 37,  -40
        };
    static int tankpnum[] = {9, 5, 12, 10, 0};
    static int tankmnum[] = {2, 8, 6, 0};
    static float tankvars[] = {0.996195, 0.087156, 5, -40};
    static struct drawMethod tankmethods[] = {9,
                                              objOffsetPartProject,
                                              tankvars,
                                              43,
                                              objHeadingProject,
                                              NULL,
                                              0,
                                              NULL,
                                              NULL};

    static StaticDC staticdcs[] = {
        pyramid, pyramidpnum, pyramidmnum, pyramidmethods, COLOR_PYRAMID,
        cube,    cubepnum,    cubemnum,    cubemethods,    COLOR_CUBE,
        tank,    tankpnum,    tankmnum,    tankmethods,    COLOR_TANK,
        super,   superpnum,   supermnum,   supermethods,   COLOR_SUPER,
        missile, missilepnum, missilemnum, missilemethods, COLOR_MISSILE,
        copter,  copterpnum,  coptermnum,  coptermethods,  COLOR_COPTER,
        lander,  landerpnum,  landermnum,  landermethods,  COLOR_LANDER,
        salvo,   salvopnum,   salvomnum,   salvomethods,   COLOR_ESALVO,
        rock1,   rock1pnum,   rock1mnum,   rock1methods,   COLOR_PYRAMID,
        rock2,   rock2pnum,   rock2mnum,   rock2methods,   COLOR_CUBE
        };

    int color, i;
    struct drawContext *pDc;
    struct drawMethod *methods;

    pDc = &pObj->dc[0];
    if (pObj->attr & ERASE)
        return;

    if (!(pObj->attr & HAS_DC))
        {
        pObj->attr |= HAS_DC;
        pDc->s = staticdcs + pObj->lntype;
        if (pObj->type == IS_MISSILE)
            {
            pObj->dc[1].s = &missileexhaustdc;
            pObj->dc[1].basecolor = COLOR_MISSILE;
            pObj->dc[1].fades = pOptions->fading_colors - 1;
            }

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
        }

    if (pDc->seen)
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

        pDc->pos.x = pObj->x;
        pDc->pos.y = pObj->y;
        pDc->pos.z = pObj->z;

        methods = pDc->s->methods;
        for (i = 0; methods->num; methods++)
            {
            methods->calc(pDc, methods, i, pObj, pPlayer);
            i += methods->num;
            }

        objVectorsDraw(pDc);
        pDc->last = TRUE;
        if (pObj->type == IS_MISSILE)
            {
            gprsetdrawvalue(color + pOptions->cpi[COLOR_MISSILE]);
            missileExhaustProject(&pObj->dc[1], pObj, pPlayer);
            objVectorsDraw(&pObj->dc[1]);
            pObj->dc[1].last = TRUE;
            }
        }
    else
        {
        pDc->last = FALSE;
        if (pObj->type == IS_MISSILE)
            pObj->dc[1].last = FALSE;
        }
    }
