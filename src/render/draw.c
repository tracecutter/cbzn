#include "private/common.h"
/*
 * c_draw.c
 * Todd W Mummert, CMU, January 1991
 *
 * This is an attempt at cleaning up the drawing routines.
 */

/*
 * this routine is for points which cannot change their bearing and have
 * no moving parts; i.e., blocks.
 */
void calcpointsI(dc, method, index, g, pl) DCp dc;
Methodp method;
int index;
Genericp g, pl;
    {
    int i;
    float xpoff, ypoff, prx, pry, prz, dx, dy;
    Coord2dp new;
    Coord3dp old;

    (void)g;

    old = dc->s->object + index;
    new = dc->points + index;
    dx = pl->x - dc->pos.x;
    dy = pl->y - dc->pos.y;
    for (i = 0; i < method->num; i++, old++, new++)
        {
        xpoff = old->x - dx;
        ypoff = old->y - dy;
        prx = xpoff * pl->ca + ypoff * pl->sa;
        pry = -xpoff * pl->sa + ypoff * pl->ca;
        if (pry < 10.0)
            pry = 10.0;
        prz = old->z + dc->pos.z;
        new->x = 500 + prx / pry * 450;
        new->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(dc, new, prx, pry);
#endif
        }
    }

/*
 * this routine is for points which may change their bearing, but do not
 * have moving parts.
 */
void calcpointsII(dc, method, index, g, pl) DCp dc;
Methodp method;
int index;
Genericp g, pl;
    {
    int i;
    float csa, ssa, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry;
    Coord2dp new;
    Coord3dp old;

    old = dc->s->object + index;
    new = dc->points + index;

    csa = cos(g->azm);
    ssa = sin(g->azm);
    dx = pl->x - dc->pos.x;
    dy = pl->y - dc->pos.y;
    xn = dx * csa + dy * ssa;
    yn = -dx * ssa + dy * csa;
    cn = pl->ca * csa + pl->sa * ssa;
    sn = pl->sa * csa - ssa * pl->ca;
    for (i = 0; i < method->num; i++, old++, new++)
        {
        rx = old->x - xn;
        ry = old->y - yn;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = old->z + dc->pos.z;
        new->x = 500 + prx / pry * 450;
        new->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(dc, new, prx, pry);
#endif
        }
    }

/* REX0..REX7: the Buzz Bomber's eight-frame expanding exhaust-dot ring.
 * This is visual state only; ecount already advances once per game frame. */
static void calc_missile_exhaust(dc, g, pl) DCp dc;
Genericp g, pl;
    {
    static const short cardinal[] = {13, 25, 38, 50, 63, 75, 88, 100};
    static const short diagonal[] = {9, 18, 27, 36, 44, 53, 66, 71};
    static const short height[] = {-45, -50, -55, -60, -65, -70, -75, -80};
    static const signed char unit[][2] = {{0, 1},  {1, 1},   {1, 0},  {1, -1},
                                          {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};
    int phase = g->ecount & 7;
    int i;
    float csa = cos(g->azm), ssa = sin(g->azm);
    float dx = pl->x - g->x, dy = pl->y - g->y;
    float xn = dx * csa + dy * ssa;
    float yn = -dx * ssa + dy * csa;
    float cn = pl->ca * csa + pl->sa * ssa;
    float sn = pl->sa * csa - ssa * pl->ca;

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
        /* The original math-box projection used twice the vertical scale that
     * this port's quarter-scale ground-plane coordinates require. */
        float prz = height[phase] / 2.0f + g->z;
        Coord2dp right = dc->points + i * 2;
        if (pry < 10.0f)
            pry = 10.0f;
        right[0].x = right[1].x = 500 + prx / pry * 450;
        right[0].y = right[1].y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
            {
            Coord2dp left = dc->leftpoints + i * 2;
            left[0].x = left[1].x = right[0].x + CB_STEREO_WORLD_DISPARITY(pry);
            left[0].y = left[1].y = right[0].y;
            }
#endif
        }
    }

/*
 * this routine is for points which do not change their bearing,
 * but have moving parts which rotate around the center of the
 * object.
 */
void calcpointsIII(dc, method, index, g, pl) DCp dc;
Methodp method;
int index;
Genericp g, pl;
    {
    int i;
    float temp, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry;
    Coord2dp new;
    Coord3dp old;

    (void)g;

    old = dc->s->object + index;
    new = dc->points + index;
    temp = dc->cta;
    dc->cta = dc->cta * method->vars[0] - dc->sta * method->vars[1];
    dc->sta = dc->sta * method->vars[0] + temp * method->vars[1];
    dx = pl->x - dc->pos.x;
    dy = pl->y - dc->pos.y;
    xn = dx * dc->cta + dy * dc->sta;
    yn = -dx * dc->sta + dy * dc->cta;
    cn = pl->ca * dc->cta + pl->sa * dc->sta;
    sn = pl->sa * dc->cta - pl->ca * dc->sta;
    for (i = 0; i < method->num; i++, old++, new++)
        {
        rx = old->x - xn;
        ry = old->y - yn;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = old->z + dc->pos.z;
        new->x = 500 + prx / pry * 450;
        new->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(dc, new, prx, pry);
#endif
        }
    }

/*
 * this routine is for points which do change their bearing,
 * and have moving parts which do not rotate around the center of the
 * object.  an example is the offset radar dish of the normal tanks.
 */
void calcpointsIV(dc, method, index, g, pl) DCp dc;
Methodp method;
int index;
Genericp g, pl;
    {
    int i;
    float temp, dx, dy, xn, yn, cn, sn, prx, pry, prz, rx, ry, csa, ssa;
    Coord2dp new;
    Coord3dp old;
    Float2d pivot;

    old = dc->s->object + index;
    new = dc->points + index;
    temp = dc->cta;
    dc->cta = dc->cta * method->vars[0] - dc->sta * method->vars[1];
    dc->sta = dc->sta * method->vars[0] + temp * method->vars[1];
    csa = cos(g->azm);
    ssa = sin(g->azm);
    dx = pl->x - dc->pos.x;
    dy = pl->y - dc->pos.y;
    xn = dx * csa + dy * ssa;
    yn = -dx * ssa + dy * csa;
    cn = pl->ca * csa + pl->sa * ssa;
    sn = pl->sa * csa - ssa * pl->ca;
    pivot.x = method->vars[2] - xn;
    pivot.y = method->vars[3] - yn;
    for (i = 0; i < method->num; i++, old++, new++)
        {
        rx = old->x * dc->cta - old->y * dc->sta + pivot.x;
        ry = old->x * dc->sta + old->y * dc->cta + pivot.y;
        prx = rx * cn + ry * sn;
        pry = -rx * sn + ry * cn;
        if (pry < 10.0)
            pry = 10.0;
        prz = old->z + dc->pos.z;
        new->x = 500 + prx / pry * 450;
        new->y = 260 - prz / pry * 450;
#ifdef CBZONE_STEREO
        CB_STEREO_PROJECT_LEFT(dc, new, prx, pry);
#endif
        }
    }

/*
 * draw plines and mlines
 *
 */
void displayobject(dc) DCp dc;
    {
    Coord2dp point;
    int *i;

    point = dc->points;
    for (i = dc->s->pnum; *i; i++)
        {
#ifdef CBZONE_STEREO
        stereopolyline((XPoint *)point,
                       (XPoint *)(dc->leftpoints + (point - dc->points)), *i);
#else
        polyline(point, *i);
#endif
        point += *i;
        }
    for (i = dc->s->mnum; *i; i++)
        {
#ifdef CBZONE_STEREO
        stereomultiline((XSegment *)point,
                        (XSegment *)(dc->leftpoints + (point - dc->points)),
                        *i >> 1);
#else
        multiline(point, *i >> 1);
#endif
        point += *i;
        }
    }

/* Remove cached vectors without calculating or drawing replacements.  The
 * frame loop does this before restoring persistent background geometry. */
void eraseobject(g) Genericp g;
    {
    DCp dc = &g->dc[0];

    gprsetdrawvalue(opt->cpi[COLOR_BG]);
    if (dc->last)
        {
        displayobject(dc);
        dc->last = False;
        }
    if (g->type == IS_MISSILE && g->dc[1].last)
        {
        displayobject(&g->dc[1]);
        g->dc[1].last = False;
        }
    }

void drawobject(g, pl) Genericp g, pl;
    {
    static Coord3d cube[] = {-40, 40,  -40, -40, 40,  40,  40,  40,  40,  40,
                             40,  -40, -40, 40,  -40, -40, -40, -40, 40,  -40,
                             -40, 40,  -40, 40,  -40, -40, 40,  -40, -40, -40,
                             -40, -40, 40,  -40, 40,  40,  40,  -40, 40,  40,
                             40,  40,  40,  -40, -40, 40,  40,  -40};
    static int cubepnum[] = {10, 0};
    static int cubemnum[] = {6, 0};
    static Method cubemethods[] = {16, calcpointsI, NULL, 0, NULL, NULL};

    static Coord3d pyramid[] = {-40, 40,  -40, 40, 40, -40, 40,  -40, -40, 40,
                                40,  -40, 0,   0,  40, -40, 40,  -40, -40, -40,
                                -40, 0,   0,   40, 40, -40, -40, -40, -40, -40};
    static int pyramidpnum[] = {10, 0};
    static int pyramidmnum[] = {0};
    static Method pyramidmethods[] = {10, calcpointsI, NULL, 0, NULL, NULL};

    /* BZMTNS.MAC ROCK1 and ROCK2 reuse the pyramid/cube connectivity with
   * different point tables.  Relative to the port's 80-unit standard
   * obstacle, ROCK1 has a 125-unit base and ROCK2 is a 100 x 100 x 35 slab. */
    static Coord3d rock1[] = {-63, 63,  -40, 63, 63, -40, 63,  -63, -40, 63,
                              63,  -40, 0,   0,  50, -63, 63,  -40, -63, -63,
                              -40, 0,   0,   50, 63, -63, -40, -63, -63, -40};
    static int rock1pnum[] = {10, 0};
    static int rock1mnum[] = {0};
    static Method rock1methods[] = {10, calcpointsI, NULL, 0, NULL, NULL};

    static Coord3d rock2[] = {-50, 50,  -40, -50, 50,  -5,  50,  50,  -5,  50,
                              50,  -40, -50, 50,  -40, -50, -50, -40, 50,  -50,
                              -40, 50,  -50, -5,  -50, -50, -5,  -50, -50, -40,
                              -50, -50, -5,  -50, 50,  -5,  50,  -50, -5,  50,
                              50,  -5,  50,  -50, -40, 50,  50,  -40};
    static int rock2pnum[] = {10, 0};
    static int rock2mnum[] = {6, 0};
    static Method rock2methods[] = {16, calcpointsI, NULL, 0, NULL, NULL};

    static Coord3d salvo[] = {0,   -10, -8, 8,  -10, 0,   0,   -10, 8,   8,
                              -10, 0,   0,  10, 0,   0,   -10, 8,   -8,  -10,
                              0,   0,   10, 0,  0,   -10, -8,  -8,  -10, 0};
    static int salvopnum[] = {10, 0};
    static int salvomnum[] = {0};
    static Method salvomethods[] = {10, calcpointsII, NULL, 0, NULL, NULL};

    static Coord3d lander[] = {
        0,   0,   20,  80,  0,   -20, 40, 0,   -40, -40, 0,   -40, -80,
        0,   -20, 0,   0,   20,  0,   80, -20, 0,   40,  -40, 0,   -40,
        -40, 0,   -80, -20, 0,   0,   20, -57, -57, -20, -28, -28, -40,
        28,  28,  -40, 57,  57,  -20, 0,  0,   20,  57,  -57, -20, 28,
        -28, -40, -28, 28,  -40, -57, 57, -20, 0,   0,   20};
    static int landerpnum[] = {21, 0};
    static int landermnum[] = {0};
    static float landervars[] = {0.996195, 0.087156};
    static Method landermethods[] = {21, calcpointsIII, landervars,
                                     0,  NULL,          NULL};

    /* Exact R2D3TB/R2DOBJ topology from the Atari source.  The source's long
   * X axis is our forward Y axis.  Ground-plane coordinates use quarter
   * scale and Z uses half scale, matching the port's established projection.
   * Repeated coordinates preserve every original blank-vector restart. */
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
        -21, -3, 3, -11};
    static int missilepnum[] = {23, 6, 10, 0};
    static int missilemnum[] = {14, 0};
    static Method missilemethods[] = {53, calcpointsII, NULL, 0, NULL, NULL};
    static int missileexhaustpnum[] = {0};
    static int missileexhaustmnum[] = {16, 0};
    static StaticDC missileexhaustdc = {
        NULL, missileexhaustpnum, missileexhaustmnum, NULL, COLOR_MISSILE};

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
        -26, 34,  -14,  -26,  34,   -14,  -4,  20,   16};
    static int copterpnum[] = {5, 11, 19, 0};
    static int coptermnum[] = {10, 10, 0};
    static float coptervars[] = {0.819152, 0.573576};
    static Method coptermethods[] = {
        5, calcpointsIII, coptervars, 50, calcpointsII, NULL, 0, NULL, NULL};

    static Coord3d super[] = {
        3,   55,  -6,  3,   55,  0,   -3,  55,  0,   -3,  55,  -6,  3,   55,
        -6,  0,   35,  -33, 13,  -60, -6,  11,  -60, 4,   11,  -25, 4,   0,
        35,  -33, -13, -60, -6,  -11, -60, 4,   -11, -25, 4,   0,   35,  -33,
        15,  60,  -40, 30,  -60, -40, 30,  -60, -6,  15,  60,  -40, -15, 60,
        -40, -30, -60, -40, -30, -60, -6,  -15, 60,  -40, 22,  -52, -8,  22,
        -52, 28,  3,   -17, 0,   3,   55,  0,   -3,  -17, 0,   -3,  55,  0,
        3,   -8,  -6,  3,   55,  -6,  -3,  -8,  -6,  -3,  55,  -6,  11,  -60,
        4,   -11, -60, 4,   11,  -25, 4,   -11, -25, 4,   -30, -60, -6,  30,
        -60, -6,  -30, -60, -40, 30,  -60, -40};
    static int superpnum[] = {5, 9, 8, 0};
    static int supermnum[] = {2, 8, 4, 4, 0};
    static Method supermethods[] = {40, calcpointsII, NULL, 0, NULL, NULL};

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
        -10, 35,  60,  -20, -35, 60,  -20, -30, -53, -40, -30, 37,  -40};
    static int tankpnum[] = {9, 5, 12, 10, 0};
    static int tankmnum[] = {2, 8, 6, 0};
    static float tankvars[] = {0.996195, 0.087156, 5, -40};
    static Method tankmethods[] = {
        9, calcpointsIV, tankvars, 43, calcpointsII, NULL, 0, NULL, NULL};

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
        rock2,   rock2pnum,   rock2mnum,   rock2methods,   COLOR_CUBE};

    int color, i;
    DCp dc;
    Methodp methods;

    dc = &g->dc[0];
    if (g->attr & ERASE)
        return;

    if (!(g->attr & HAS_DC))
        {
        g->attr |= HAS_DC;
        dc->s = staticdcs + g->lntype;
        if (g->type == IS_MISSILE)
            {
            g->dc[1].s = &missileexhaustdc;
            g->dc[1].basecolor = COLOR_MISSILE;
            g->dc[1].fades = opt->fading_colors - 1;
            }

        switch (g->type)
            {
        case IS_CUBE:
        case IS_PYRAMID:
        case IS_LANDER:
        case IS_MISSILE:
        case IS_COPTER:
        case IS_SUPER:
        case IS_TANK:
            dc->fades = opt->fading_colors - 1;
            dc->basecolor = dc->s->basecolor;
            break;
        case IS_SALVO:
            dc->fades = False;
            if (g->salvo == pl)
                dc->basecolor = COLOR_PSALVO;
            else
                dc->basecolor = COLOR_ESALVO;
            break;
            }
        }

    if (dc->seen)
        {
        if (dc->fades)
            {
            color = g->range / OUT_OF_DRAWING_RANGE * opt->fading_colors;
            if (color >= opt->fading_colors)
                color = opt->fading_colors - 1;
            }
        else
            color = 0;
        gprsetdrawvalue(color + opt->cpi[dc->basecolor]);

        dc->pos.x = g->x;
        dc->pos.y = g->y;
        dc->pos.z = g->z;

        methods = dc->s->methods;
        for (i = 0; methods->num; methods++)
            {
            methods->calc(dc, methods, i, g, pl);
            i += methods->num;
            }

        displayobject(dc);
        dc->last = True;
        if (g->type == IS_MISSILE)
            {
            gprsetdrawvalue(color + opt->cpi[COLOR_MISSILE]);
            calc_missile_exhaust(&g->dc[1], g, pl);
            displayobject(&g->dc[1]);
            g->dc[1].last = True;
            }
        }
    else
        {
        dc->last = False;
        if (g->type == IS_MISSILE)
            g->dc[1].last = False;
        }
    }
