#include "private/cbzn.h"
/*
 * cbzone_graphics.c
 *  -- Todd W Mummert, December 1990, CMU
 *
 * RCS Info
 *  $Header: c_graphics.c,v 1.1 91/01/12 02:03:33 mummert Locked $
 */

Font controlfont, titlefont, generalfont;

/*******************************************************************************
*
* hudMessageUpdate - show or clear a dashboard message
*/

void hudMessageUpdate
    (
    number,                    /* positive message number to show, negative to clear */
    bell                       /* whether to sound the bell */
    ) int number;
Bool bell;
    {
    static int xpt = 70;
    static int ypt[] = {507, 567, 627};
    static char *messages[] = {"ENEMY TANK IN FIRING ARC",
                               "MOVEMENT BLOCKED BY OBJECT",
                               "SALVO FIRED BY ENEMY TANK"};
    int ind;
    char text[41];

    ind = abs(number) - 1;
    if (number < 0)
        sprintf(text, "%-40s", " ");
    else
        sprintf(text, "%-40s", messages[ind]);

    gprsetclippingactive(False);
    printstring(xpt, ypt[ind], text, 40);
    gprsetclippingactive(True);
    if (bell)
        tonetime();
    }

/*******************************************************************************
*
* cabinetInit - load cabinet fonts and draw the cabinet
*/

void cabinetInit
    ()
    {
    controlfont = gprloadfontfile(CONTROLFONT);
    titlefont = gprloadfontfile(TITLEFONT);
    generalfont = gprloadfontfile(GENERALFONT);
    cabinetDraw();
    }

/*******************************************************************************
*
* cabinetDraw - draw the cabinet frame and fixed dashboard labels
*/

void cabinetDraw
    ()
    {
    static int window[2][2] = {70, 75, 860, 350};
    int pt[2], radius;
    char text[30];
    static short line[] = {58,  66,  66,  58,  56,  438, 68,  438,
                           938, 56,  938, 68,  942, 442, 934, 434,
                           56,  472, 68,  472, 934, 468, 942, 476,
                           58,  644, 66,  652, 932, 648, 944, 648};
    static short scan[] = {500, 495, 500, 500, 500, 625, 500, 620,
                           435, 560, 440, 560, 565, 560, 560, 560};
    static short scrn[] = {75,  64, 925, 64, 936, 75, 936, 425, 925,
                           436, 75, 436, 64, 425, 64, 75,  75,  64};

    gprsetclippingactive(False);
    gprsettextbackgroundvalue(opt->cpi[COLOR_BG]);
    gprsetdrawvalue(opt->cpi[COLOR_FG]);
    gprsettextvalue(opt->cpi[COLOR_TEXT]);
    drawframerectangle(50, 50, 900, 400, FRAME_MAJOR);
    drawframerectangle(50, 460, 900, 200, FRAME_MAJOR);
    if (gprframehasdetails())
        {
        drawrectangle(53, 53, 894, 394); /* vector cabinet embellishment */
        drawrectangle(53, 463, 894, 194);
        polyline(scrn, 9);
        pt[0] = 62;
        pt[1] = 62;
        radius = 6;
        gprcircle(pt, radius); /* now let's draw some screws   */
        pt[0] = 938;
        gprcircle(pt, radius);
        pt[1] = 438;
        gprcircle(pt, radius);
        pt[0] = 62;
        gprcircle(pt, radius);
        pt[0] = 62;
        pt[1] = 472;
        gprcircle(pt, radius);
        pt[0] = 938;
        gprcircle(pt, radius);
        pt[1] = 648;
        gprcircle(pt, radius);
        pt[0] = 62;
        gprcircle(pt, radius);
        multiline(line, 8);    /*        now the slots         */
        }
    pt[0] = 500;
    pt[1] = 560;
    radius = 65;
    gprsetdrawvalue(opt->cpi[COLOR_SCANNER]);
    gprcircle(pt, radius);     /*      radar screen            */
    radius = 64;
    gprcircle(pt, radius);
    multiline(scan, 4);
    pt[0] = 855;
    pt[1] = 560;
    radius = 65;
    gprsetdrawvalue(opt->cpi[COLOR_JOYSTICK]);
    gprcircle(pt, radius);     /*      joystick screen         */
    radius = 64;
    gprcircle(pt, radius);
    gprsetdrawvalue(opt->cpi[COLOR_TEXT]);
    drawframerectangle(590, 570, 55, 30, FRAME_MINOR);
    drawframerectangle(655, 570, 55, 30, FRAME_MINOR);
    drawframerectangle(590, 520, 120, 30, FRAME_MINOR);
    gprsettextfont(titlefont);
    strcpy(text, "BATTLEZONE V2.0c");
    printstring(50, 45, text, strlen(text));
    gprsettextvalue(opt->cpi[COLOR_JOYSTICK]);
    strcpy(text, "F");         /* directions for the joystick  */
    printstring(850, 503, text, 1);
    strcpy(text, "B");
    printstring(850, 630, text, 1);
    strcpy(text, "R");
    printstring(913, 570, text, 1);
    strcpy(text, "L");
    printstring(785, 570, text, 1);
    gprsettextvalue(opt->cpi[COLOR_TEXT]);
    gprsettextfont(controlfont);
    strcpy(text, "Missile");   /*      warning messages        */
    printstring(595, 590, text, 7);
    strcpy(text, "Lander");
    printstring(664, 590, text, 6);
    strcpy(text, "H");         /*      switch positions        */
    printstring(920, 608, text, 1);
    strcpy(text, "L");
    printstring(920, 642, text, 1);
    gprsetclipwindow(window);  /* define the playing field     */
    gprsettextfont(generalfont);
    pt[0] = 500;
    pt[1] = 355;
    gprsetcursorposition(pt);
    gprsetclippingactive(True);
    }

/*******************************************************************************
*
* hudUpdate - update dashboard indicators, score, and lives
*/

void hudUpdate
    (
    missile,                   /* missile warning state */
    lander,                    /* lander warning state */
    score,                     /* current player score */
    numleft,                   /* remaining tank count */
    sens,                      /* high gear state */
    reset                      /* whether to reset cached indicators */
    ) Bool missile,
lander, sens, reset;
LONG score;                    // Eric Fogelin made this LONG from int
int numleft;
    {
    char text[11];
    static Bool flasher[] = {False, False};
    static int currentnumleft = 0;
    static int currentscore = -1;
    static int bswitch[] = {918, 612};
    static int blswitch[] = {918,
                             638}; // Eric Fogelin: added - orig did not work
    static int wind1[][2] = {591, 571, 54, 29};
    static int wind2[][2] = {656, 571, 54, 29};
    static int origin[][2] = {733, 493, 733, 533, 733, 573, 733, 613};
    static Bool currentsens = True;

    gprsetclippingactive(False);
    if (reset)
        {
        flasher[0] = flasher[1] = False;
        currentsens = True;
        }

    if ((flasher[0] && !missile) || /* change the missile warning */
        (!flasher[0] && missile))
        {
        flasher[0] = missile;
        bitblt(wind1);
        }
    if ((flasher[1] && !lander) || /* change the lander warning */
        (!flasher[1] && lander))
        {
        flasher[1] = lander;
        bitblt(wind2);
        }
    if (score != currentscore)
        {                              /*     change the score      */
        currentscore = score;
        sprintf(text, "%10ld", score); // Eric Fogelin changed this to ld from d
        printstring(608, 542, text, strlen(text));
        }
    if (numleft < currentnumleft && numleft >= 0) /* remove tank(s) */
        while (numleft != currentnumleft)
            removepixmap(4, origin[--currentnumleft]);
    if (numleft > currentnumleft) /*  add tank(s)   */
        while (numleft != currentnumleft && currentnumleft < 4)
            putpixmap(4, origin[currentnumleft++]);
    gprsettanksremaining(numleft);
    if (sens && !currentsens)
        {                          /* change to high gear       */
        removepixmap(3, blswitch); // Eric Fogelin: added - orig did not work
        putpixmap(2, bswitch);
        currentsens = sens;
        }
    else if (!sens && currentsens)
        {                         /* change to low gear        */
        removepixmap(2, bswitch); // Eric Fogelin: added - orig did not work
        putpixmap(3, blswitch);
        currentsens = sens;
        }
    gprsetclippingactive(True);
    }

/*******************************************************************************
*
* joystickUpdate - update movement and the dashboard joystick
*/

void joystickUpdate
    (
    pPosition,                 /* joystick position in screen coordinates */
    sens,                      /* high gear state */
    pPlayer                    /* player tank to update */
    ) int *pPosition;
Genericp pPlayer;
Bool sens;
    {
    static float sscale[] = {0.09, 0.06};
    static float rscale[] = {0.000195, 0.00013};
    static float speedlimit[] = {15.0, 10.0};
    static float rotatelimit[] = {0.045, 0.030};
    static int destorigin[] = {845, 550};
    static short stick[8] = {0};
    static Bool first = True;
    static Bool draw = True;
    int ixGear;
    float scrot, sctot, scale, xl, yl, tl, xoff, yoff;

    if (sens)
        ixGear = 0;
    else
        ixGear = 1;
    pPlayer->speed = -(pPosition[1] - 355.0) * sscale[ixGear];
    pPlayer->rotate = (pPosition[0] - 500.0) * rscale[ixGear];
    if (fabs(pPlayer->speed) > speedlimit[ixGear])
        pPlayer->speed = sign(speedlimit[ixGear], pPlayer->speed);
    if (fabs(pPlayer->rotate) > rotatelimit[ixGear])
        pPlayer->rotate = sign(rotatelimit[ixGear], pPlayer->rotate);
    scrot = pPlayer->rotate * speedlimit[ixGear] / rotatelimit[ixGear];
    sctot = sqrt(pPlayer->speed * pPlayer->speed + scrot * scrot);
    if (sctot > speedlimit[ixGear])
        {
        scale = speedlimit[ixGear] / sctot;
        pPlayer->speed *= scale;
        pPlayer->rotate *= scale;
        }
    if (draw)
        {
        gprsetclippingactive(False);
        if (!first)
            {
            gprsetdrawvalue(opt->cpi[COLOR_BG]);
            removepixmap(1, destorigin);
            multiline(stick, 2);
            }
        else
            first = False;
        destorigin[0] = 35.0 * (pPlayer->rotate / rotatelimit[ixGear]) + 845.0;
        destorigin[1] = -35.0 * (pPlayer->speed / speedlimit[ixGear]) + 550.0;
        putpixmap(1, destorigin);
        xl = pPlayer->rotate / rotatelimit[ixGear];
        yl = pPlayer->speed / speedlimit[ixGear];
        tl = sqrt(xl * xl + yl * yl);
        if (tl > 0.05)
            {
            yoff = xl / tl * 9.0;
            xoff = yl / tl * 9.0;
            }
        else
            {
            yoff = 0.0;
            xoff = 0.0;
            }
        stick[0] = stick[4] = 855;
        stick[2] = destorigin[0] + 10 + xoff / 2;
        stick[6] = destorigin[0] + 10 - xoff / 2;
        stick[1] = stick[5] = 560;
        stick[3] = destorigin[1] + 10 + yoff / 2;
        ;
        stick[7] = destorigin[1] + 10 - yoff / 2;
        gprsetdrawvalue(opt->cpi[COLOR_JOYSTICK]);
        multiline(stick, 2);
        gprsetclippingactive(True);
        }
    draw = !draw;
    pPlayer->rotate = -pPlayer->rotate;
    }

/*******************************************************************************
*
* radarUpdate - advance the radar sweep and redraw target blips
*/

void radarUpdate
    (
    pObjs                      /* world object array */
    ) Genericp pObjs;
    {
    static float scale = 0.03;
    static XSegment scanline[] = {500, 560, 500, 560};
    static Bool init = True;
    static XSegment *pDots;
    static float ca = 1.0;     /* keep track of where the scanner line */
    static float sa = 0.0;     /* is currently positioned */
    static float sda = 0.087156;
    static float cda = 0.996195;
    static int dotSegmentCount = 0; /* number of enemies last on scanner */
    float temp;
    Genericp pObj;
    XSegment *pDotNext;
    XSegment *pDot;

    if (init)
        {
        pDots = (XSegment *)malloc(sizeof(XSegment) * 2 * opt->mobjects);
        if (pDots == NULL)
            {
            printf("Malloc failed...too many objects?\n");
            exit(1);
            }
        init = False;
        }

    gprsetclippingactive(False);
    gprsetdrawvalue(opt->cpi[COLOR_BG]);
    multiline(scanline, 1);    /*       erase scan line       */
    if (dotSegmentCount)       /* erase enemies, if necessary */
        multiline(pDots, dotSegmentCount);
    temp = ca;
    ca = ca * cda - sa * sda;
    sa = sa * cda + sda * temp;
    scanline->x2 = 60.0 * ca + 500;
    scanline->y2 = 60.0 * sa + 560;
    gprsetdrawvalue(opt->cpi[COLOR_SCANNER]);
    multiline(scanline, 1);    /*     draw scanline           */
    dotSegmentCount = 0;
    pDot = pDots;
    for (pObj = pObjs + opt->estart; pObj < pObjs + opt->lstart; pObj++)
        if (pObj->attr & IS_ALIVE && pObj->range <= 2000.0 &&
            pObj->range != 0.0)
            {
            pDotNext = pDot + 1;
            pDotNext->x1 = pDot->x1 = 500 + pObj->prox * scale - 1;
            pDotNext->y2 = pDot->y1 = 560 - pObj->proy * scale + 1;
            pDotNext->x2 = pDot->x2 = pDot->x1 + 2;
            pDotNext->y1 = pDot->y2 = pDot->y1 - 2;
            dotSegmentCount += 2;
            pDot += 2;
            }
    if (dotSegmentCount)
        multiline(pDots, dotSegmentCount);  /* draw enemies, if necessary  */
    gprsetclippingactive(True);
    }

/*******************************************************************************
*
* crosshairsUpdate - update sight alignment marks
*/

void crosshairsUpdate
    (
    aligned                    /* whether the sight is aligned on a target */
    ) Bool aligned;
    {
    static Bool last = False;
    static short pt1[] = {500, 215, 500, 235, 500, 285, 500, 305, 475, 240, 475,
                          235, 475, 235, 525, 235, 525, 235, 525, 240, 475, 280,
                          475, 285, 475, 285, 525, 285, 525, 285, 525, 280};
    static short pt2[] = {500, 215, 500, 235, 500, 285, 500, 305,
                          475, 245, 500, 235, 500, 235, 525, 245,
                          475, 275, 500, 285, 500, 285, 525, 275};
    static Bool draw = True;
    if (draw)
        {
        if (aligned)
            {
            if (!last)
                {
                gprsetdrawvalue(opt->cpi[COLOR_BG]); /* erase the old */
                multiline(pt1, 8);
                last = True;
                }
            gprsetdrawvalue(opt->cpi[COLOR_XHAIR]); /* draw the new */
            multiline(pt2, 6);
            }
        else
            {
            if (last)
                {
                gprsetdrawvalue(opt->cpi[COLOR_BG]); /* erase the old */
                multiline(pt2, 6);
                last = False;
                }
            gprsetdrawvalue(opt->cpi[COLOR_XHAIR]); /* draw the new */
            multiline(pt1, 8);
            }
        }
    draw = !draw;
    }

typedef struct
    {
    short dx;
    short dy;
    unsigned char intensity;
    } AtariVector;

#define AV(dx, dy, intensity) {dx, dy, intensity}

/*
 * The original BZMTNS.MAC beam programs.  These are deliberately retained
 * as relative AVG coordinates: intensity zero moves the beam and a non-zero
 * intensity draws it.  Do not turn the routines into independent polygons;
 * the end position of one MTN routine is the start position of the next.
 */
static const AtariVector atari_mtn0[] = {
    AV(0, 0x40, 0),      AV(0x20, -0x20, 3),  AV(-0x10, -0x08, 0),
    AV(0x50, 0x28, 3),   AV(0x20, 0, 3),      AV(0x20, -0x20, 3),
    AV(-0x40, 0x20, 3),  AV(0, -0x40, 0),     AV(0x80, 0x40, 3),
    AV(0x40, -0x40, 3),  AV(0x20, 0, 0),      AV(-0x40, 0x20, 3),
    AV(-0x20, 0x20, 0),  AV(0x40, -0x20, 3),  AV(0x40, -0x10, 3),
    AV(0x60, -0x10, 3),  AV(0x30, 0x0a0, 0),  AV(0x05, -0x0c, 7),
    AV(0, -0x0c, 7),     AV(-0x08, -0x0c, 7), AV(-0x0c, -0x0c, 7),
    AV(-0x0c, -0x03, 7), AV(-0x0c, 0x03, 7),  AV(0x0c, -0x09, 7),
    AV(0x0c, -0x03, 7),  AV(0x0c, 0x03, 7),   AV(0x0c, 0x09, 7),
    AV(0x06, 0x0c, 7),   AV(0, 0x0c, 7),      AV(-0x04, 0x0c, 7),
    AV(-0x0b, 0x0c, 7),  AV(-0x0d, 0x03, 2),  AV(-0x0f, -0x04, 2),
    AV(-0x0a, -0x08, 2), AV(-0x05, -0x0b, 2), AV(-0x02, -0x0d, 2),
    AV(0x06, -0x0f, 2),  AV(0x1b, 0x03, 0),   AV(0, -0x04, 5),
    AV(0x06, -0x01, 5),  AV(0x06, 0x0b, 5),   AV(-0x04, -0x01, 5),
    AV(-0x01, 0x02, 5),  AV(0x12, 0x14, 0),   AV(-0x03, -0x03, 5),
    AV(0x01, 0x03, 5),   AV(-0x03, 0x01, 5),  AV(0, 0x06, 5),
    AV(0x01, 0x01, 2),   AV(0x07, -0x96, 0)
    };
static const AtariVector atari_mtn1[] = {
    AV(0x20, 0, 0),      AV(0x40, 0x30, 3),  AV(0x20, -0x30, 3),
    AV(-0x20, 0x30, 0),  AV(0x20, -0x10, 3), AV(0x40, 0x20, 3),
    AV(0x0a0, -0x40, 3), AV(-0x80, 0x20, 3), AV(-0x20, 0x20, 3),
    AV(-0x40, -0x20, 0), AV(0x60, -0x20, 3), AV(0x80, 0, 0),
    AV(0x0a0, 0x20, 3),  AV(0, -0x20, 0)
    };
static const AtariVector atari_mtn2[] = {
    AV(0, 0x20, 0),      AV(0x40, 0, 3),     AV(0, -0x20, 0),
    AV(-0x40, 0x20, 3),  AV(0x40, 0, 0),     AV(0x40, 0x20, 3),
    AV(-0x40, -0x20, 0), AV(0x60, -0x20, 3), AV(0x20, 0x20, 3),
    AV(-0x40, 0x20, 3),  AV(0x20, 0, 3),     AV(0x20, -0x20, 3),
    AV(0x20, 0x10, 3),   AV(0x20, -0x10, 3), AV(-0x60, -0x20, 3),
    AV(0x60, 0x20, 0),   AV(0x40, 0x20, 3),  AV(0x40, -0x20, 3),
    AV(-0x60, 0x10, 0),  AV(0x20, -0x10, 3), AV(0x20, 0x10, 3),
    AV(0, -0x30, 0),     AV(0x60, 0x08, 3),  AV(-0x40, 0x18, 3),
    AV(0x20, 0x10, 3),   AV(0x40, -0x10, 3), AV(-0x20, -0x18, 3),
    AV(-0x20, 0x28, 3),  AV(0x40, -0x10, 0), AV(0x20, 0, 3),
    AV(0, -0x20, 0)
    };
static const AtariVector atari_mtn3[] = {
    AV(0, 0x20, 0),     AV(0x40, -0x20, 3), AV(-0x40, 0x20, 0),
    AV(0x80, -0x20, 3), AV(0x0a0, 0, 0),    AV(0x60, 0x20, 3),
    AV(0x20, -0x20, 3), AV(-0x20, 0x20, 0), AV(0x20, 0x20, 3),
    AV(0x20, -0x40, 3), AV(0x20, 0, 0),     AV(-0x40, 0x40, 3),
    AV(0x20, -0x20, 0), AV(0x20, 0x20, 3),  AV(0x20, -0x20, 3),
    AV(0, -0x20, 0)
    };
static const AtariVector atari_mtn4[] = {
    AV(0, 0x20, 0),     AV(0x40, 0x20, 3),  AV(0x20, -0x40, 3),
    AV(0x20, 0, 0),     AV(-0x40, 0x40, 3), AV(0x20, -0x20, 0),
    AV(0x20, 0x10, 3),  AV(0x60, -0x30, 3), AV(0x80, 0, 0),
    AV(0x0a0, 0x20, 3), AV(0, -0x20, 0)
    };
static const AtariVector atari_mtn5[] = {
    AV(0, 0x20, 0),     AV(0x40, 0, 3),      AV(0x0e0, -0x20, 3),
    AV(-0x20, 0x30, 3), AV(-0x40, -0x20, 3), AV(0x60, -0x10, 0),
    AV(0x60, 0x40, 3),  AV(0x40, -0x28, 3),  AV(-0x10, -0x18, 0),
    AV(0x40, 0x60, 3),  AV(0x03, -0x07, 3),  AV(0x05, 0x05, 3),
    AV(0x03, -0x06, 3), AV(0x05, 0x08, 3),   AV(0, -0x60, 0)
    };
static const AtariVector atari_mtn6[] = {
    AV(0, 0x60, 0),     AV(0x40, -0x60, 3), AV(0x60, 0x40, 3),
    AV(0x40, -0x40, 3), AV(0x40, 0, 0),     AV(-0x80, 0x40, 3),
    AV(0x40, -0x20, 0), AV(0x40, 0x20, 3),  AV(0x80, -0x40, 3),
    AV(-0x40, 0x20, 0), AV(0x40, 0x10, 3),  AV(0x20, -0x30, 3),
    AV(-0x20, 0x30, 0), AV(0x60, -0x30, 3)
    };
static const AtariVector atari_mtn7[] = {AV(0x0c0, 0, 0),    AV(0x0e0, 0x20, 3),
                                         AV(0x40, -0x20, 3), AV(-0x20, 0x10, 0),
                                         AV(0x40, 0x30, 3),  AV(0, -0x40, 0)};

#define ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const AtariVector *const atari_mountains[] = {
    atari_mtn0, atari_mtn1, atari_mtn2, atari_mtn3,
    atari_mtn4, atari_mtn5, atari_mtn6, atari_mtn7
    };
static const int atari_mountain_counts[] = {
    ARRAY_COUNT(atari_mtn0), ARRAY_COUNT(atari_mtn1), ARRAY_COUNT(atari_mtn2),
    ARRAY_COUNT(atari_mtn3), ARRAY_COUNT(atari_mtn4), ARRAY_COUNT(atari_mtn5),
    ARRAY_COUNT(atari_mtn6), ARRAY_COUNT(atari_mtn7)
    };

typedef struct
    {
    int active;
    int age;
    int vx;
    int vy;
    } VolcanoRock;

/*******************************************************************************
*
* volcanoRocksUpdate - advance the volcano plume and emit visible rock segments
*
* BZONE's VOLCNO launches at most five point-vectors, gives each a small
* horizontal velocity, and subtracts one unit of vertical velocity per
* frame.  A private generator avoids perturbing gameplay randomness.
*
* RETURNS: The number of rock segments written.
*/

LOCAL int volcanoRocksUpdate
    (
    XSegment *pRocks,          /* output array for rock segments */
    int anchor_x,              /* screen x coordinate of the crater */
    int anchor_y               /* screen y coordinate of the crater */
    )
    {
    static VolcanoRock state[5];
    static unsigned int random_state = 0x16703u;
    int i, count = 0;
    for (i = 0; i < 5; ++i)
        {
        if (!state[i].active)
            {
            random_state = random_state * 1103515245u + 12345u;
            if ((random_state & 7u) == 0)
                {
                int speed;
                state[i].active = 1;
                state[i].age = 0;
                speed = 1 + (int)((random_state >> 8) & 3u);
                state[i].vx = (random_state & 0x4000u) ? speed : -speed;
                /*
                 * Original positions are fixed-point vector coordinates; mapping
                 * them one-for-one to framebuffer pixels sent the rocks much too
                 * high.  This range matches the cabinet's compact plume.
                 */
                state[i].vy = 5 + (int)((random_state >> 16) & 3u);
                }
            }
        if (state[i].active)
            {
            int x = anchor_x + state[i].vx * state[i].age;
            int y = anchor_y - state[i].vy * state[i].age +
                    state[i].age * (state[i].age - 1) / 2;
            if (++state[i].age >= 31 || y >= anchor_y + 2)
                state[i].active = 0;
            else
                {
                /*
                 * The original vector dots bloomed on a CRT.  A three-pixel dash
                 * preserves that apparent size on a sharp LCD/TV.
                 */
                pRocks[count].x1 = x - 1;
                pRocks[count].x2 = x + 1;
                pRocks[count].y1 = pRocks[count].y2 = y;
                ++count;
                }
            }
        }
    return count;
    }

/*******************************************************************************
*
* horizonDraw - redraw the horizon for the player's heading
*/

void horizonDraw
    (
    azm                        /* player azimuth in radians */
    ) float azm;
    {
#ifdef CBZONE_STEREO
    gprsetstereodisparity(0);
#endif
    /* MOUNTS draws three 512-unit sectors across 3/2 of the aperture. */
    static const float vector_scale = 860.0f / 1024.0f;
    static const float radians_to_degrees = 57.2957795131f;
    static XSegment horizon_line = {70, 260, 930, 260};
    static XSegment mountain_lines[160];
    static int mountain_line_count;
    static XSegment moon_lines[40];
    static int moon_line_count;
    static XSegment volcano_rocks[5];
    static int volcano_rock_count;
    float degrees, sector_fraction, beam_x, beam_y;
    int first_sector, sector, routine, command_index;
    int volcano_anchor_x = 0;
    int volcano_anchor_y = 0;

    gprsetdrawvalue(opt->cpi[COLOR_BG]);
    multiline(mountain_lines, mountain_line_count);
    multiline(&horizon_line, 1);
    multiline(moon_lines, moon_line_count);
    multiline(volcano_rocks, volcano_rock_count);

    degrees = azm * radians_to_degrees;
    while (degrees >= 360.0f)
        degrees -= 360.0f;
    while (degrees < 0.0f)
        degrees += 360.0f;
    first_sector = 7 - (int)(degrees / 45.0f);
    sector_fraction = (degrees - (int)(degrees / 45.0f) * 45.0f) / 45.0f;

    /*
     * Atari centers the beam, positions it 0x200..0x3ff units right, then
     * HORIZN moves it 0x600 units left before these three calls.
     */
    beam_x = 500.0f + (-1024.0f + sector_fraction * 512.0f) * vector_scale;
    beam_y = 260.0f;
    mountain_line_count = 0;
    moon_line_count = 0;
    for (sector = 0; sector < 3; ++sector)
        {
        const AtariVector *pCommands;
        int command_count;
        routine = (first_sector + sector) & 7;
        pCommands = atari_mountains[routine];
        command_count = atari_mountain_counts[routine];
        for (command_index = 0; command_index < command_count; ++command_index)
            {
            const AtariVector *pCommand = &pCommands[command_index];
            float next_x = beam_x + pCommand->dx * vector_scale;
            float next_y = beam_y - pCommand->dy * vector_scale;
            if (pCommand->intensity)
                {
                XSegment *pLine;
                /* MTN0 commands 17..48 are the original moon program. */
                if (routine == 0 && command_index >= 17 && command_index <= 48)
                    pLine = &moon_lines[moon_line_count++];
                else
                    pLine = &mountain_lines[mountain_line_count++];
                pLine->x1 = (short)beam_x;
                pLine->y1 = (short)beam_y;
                pLine->x2 = (short)next_x;
                pLine->y2 = (short)next_y;
                }
            beam_x = next_x;
            beam_y = next_y;
            /* MTN5 command 9 reaches the volcanic crater lip. */
            if (routine == 5 && command_index == 9)
                {
                volcano_anchor_x = (int)beam_x;
                volcano_anchor_y = (int)beam_y;
                }
            }
        }

    gprsetdrawvalue(opt->cpi[COLOR_HORIZON]);
    multiline(&horizon_line, 1);
    multiline(mountain_lines, mountain_line_count);
    if (moon_line_count)
        {
        gprsetdrawvalue(opt->cpi[COLOR_MOON]);
        multiline(moon_lines, moon_line_count);
        }
    volcano_rock_count = 0;
    if (volcano_anchor_x > 0 && volcano_anchor_x < 1000)
        {
        volcano_rock_count = volcanoRocksUpdate(volcano_rocks, volcano_anchor_x,
                                                volcano_anchor_y);
        gprsetdrawvalue(opt->cpi[COLOR_HORIZON]);
        multiline(volcano_rocks, volcano_rock_count);
        }
#ifdef CBZONE_STEREO
    gprsetstereodisparity(CB_STEREO_DASHBOARD_DISPARITY);
#endif
    }

/*******************************************************************************
*
* windshieldCracksDraw - draw the shattered windshield overlay
*/

void windshieldCracksDraw
    ()
    {
    static short pt[] = {190, 75,  270, 175, 270, 175, 230, 265, 240, 243, 330,
                         290, 310, 280, 390, 235, 370, 246, 380, 195, 200, 425,
                         290, 365, 270, 378, 300, 325, 630, 425, 560, 335, 580,
                         361, 626, 295, 570, 348, 510, 355, 520, 354, 490, 275,
                         500, 301, 440, 290, 810, 75,  720, 125, 720, 125, 695,
                         205, 700, 200, 590, 210, 630, 206, 620, 256, 710, 157,
                         780, 245, 770, 232, 730, 305, 740, 287, 760, 315};

    gprsetdrawvalue(opt->cpi[COLOR_CRACKS]);
    multiline(pt, 19);         /* draw cracks */
    }

/*******************************************************************************
*
* viewportClear - clear the main view inside the cabinet
*/

void viewportClear
    ()
    {
    static int destorigin[] = {70, 75};
    static int window[][2] = {70, 75, 860, 350};

    clearrectangle(window, destorigin); /* erase the main viewscreen */
    }
