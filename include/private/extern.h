/*
 * c_externs.h
 *  -- Todd W Mummert, December 1990, CMU
 *
 * Mostly a garbage file.  If all the world would get
 * ANSI compilers, this file could actually be useful
 * as we could then do argument checking.  Actually, I should
 * #ifdef the arguments, but haven't gotten around to it yet.
 */

#ifndef FunctionPrototypes
#define FunctionPrototypes 0
#endif

/* now some externs from c_gpr.c */
extern Bool gprcondeventwait
    (
#if FunctionPrototypes
    char * /* key */,
    Position_t *               /* posn */
#endif
    );
extern void bitblt
    (
#if FunctionPrototypes
    Window_t *                 /* window */
#endif
    );
extern void clearentirescreen
    (
#if FunctionPrototypes
#endif
    );
extern void clearrectangle
    (
#if FunctionPrototypes
    Window_t * /* window */,
    Position_t *               /* dsto */
#endif
    );
extern void drawrectangle
    (
#if FunctionPrototypes
    int /* x */,
    int /* y */,
    int /* width */,
    int                        /* height */
#endif
    );
extern void drawframerectangle
    (
    int,
    int,
    int,
    int,
    int
    );
extern Bool gprframehasdetails
    (
    void
    );
extern void gprsettanksremaining
    (
    int
    );
#ifdef CBZONE_STEREO
extern void gprsetstereodisparity
    (
    int
    );
#endif
extern void flushwindow
    (
#if FunctionPrototypes
#endif
    );
extern void gprcircle
    (
#if FunctionPrototypes
    Position_t * /* center */,
    int                        /* radius */
#endif
    );
extern void gprcirclefilled
    (
#if FunctionPrototypes
    Position_t * /* center */,
    int                        /* radius */
#endif
    );
extern void gprinqconfig
    (
#if FunctionPrototypes
    int * /* argc */,
    char **                    /* argv */
#endif
    );
extern void gprinqcursor
    (
#if FunctionPrototypes
    Position_t *               /* posn */
#endif
    );
extern Font gprloadfontfile
    (
#if FunctionPrototypes
    char *                     /* name */
#endif
    );
extern void gprsetclippingactive
    (
#if FunctionPrototypes
    Bool                       /* flag */
#endif
    );
extern void gprsetclipwindow
    (
#if FunctionPrototypes
    Window_t *                 /* window */
#endif
    );
extern void gprsetcursorposition
    (
#if FunctionPrototypes
    Position_t *               /* posn */
#endif
    );
extern void gprsetdrawvalue
    (
#if FunctionPrototypes
    int                        /* index */
#endif
    );
extern void gprsettextbackgroundvalue
    (
#if FunctionPrototypes
    int                        /* index */
#endif
    );
extern void gprsettextfont
    (
#if FunctionPrototypes
    Font                       /* font */
#endif
    );
extern void gprsettextvalue
    (
#if FunctionPrototypes
    int                        /* index */
#endif
    );
extern void multiline
    (
#if FunctionPrototypes
    XSegment * /* segments */,
    int                        /* number */
#endif
    );
extern void polyline
    (
#if FunctionPrototypes
    XPoint * /* points */,
    int                        /* number */
#endif
    );
#ifdef CBZONE_STEREO
extern void stereomultiline
    (
    XSegment *,
    XSegment *,
    int
    );
extern void stereopolyline
    (
    XPoint *,
    XPoint *,
    int
    );
#endif
extern void printstring
    (
#if FunctionPrototypes
    int /* x */,
    int /* y */,
    char * /* string */,
    int                        /* nchars */
#endif
    );
extern void putpixmap
    (
#if FunctionPrototypes
    int /* i */,
    int *                      /* p */
#endif
    );
extern void removepixmap
    (
#if FunctionPrototypes
    int /* i */,
    int *                      /* p */
#endif
    );
extern void timeclock
    (
#if FunctionPrototypes
    CbTime *                   /* time */
#endif
    );
extern void tonetime
    (
#if FunctionPrototypes
#endif
    );
extern void waitforkey
    (
#if FunctionPrototypes
    char                       /* c */
#endif
    );

/* now some externs from c_graphics.c */
extern void viewportClear
    (
#if FunctionPrototypes
#endif
    );
extern void windshieldCracksDraw
    (
#if FunctionPrototypes
#endif
    );
extern void horizonDraw
    (
#if FunctionPrototypes
    float                      /* azm */
#endif
    );
extern void joystickUpdate
    (
#if FunctionPrototypes
    int * /* pPosition */,
    Bool /* sens */,
    Genericp                   /* pPlayer */
#endif
    );
extern void hudMessageUpdate
    (
#if FunctionPrototypes
    int /* number */,
    Bool                       /* bell */
#endif
    );
extern void radarUpdate
    (
#if FunctionPrototypes
    Genericp                   /* pObjs */
#endif
    );
extern void cabinetInit
    (
#if FunctionPrototypes
#endif
    );
extern void cabinetDraw
    (
#if FunctionPrototypes
#endif
    );
extern void hudUpdate
    (
#if FunctionPrototypes
    Bool /* missile */,
    Bool /* lander */,
    LONG /* score */,
    int /* numleft */,
    Bool /* sens */,
    Bool                       /* reset */
#endif
    );
extern void crosshairsUpdate
    (
#if FunctionPrototypes
    Bool                       /* aligned */
#endif
    );

/* now some externs from c_explode.c */
extern void objExplosionUpdate
    (
#if FunctionPrototypes
#endif
    );
extern void salvoExplosionUpdate
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );

/* now some externs from c_move.c */
extern void copterMove
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void saucerMove
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void missileMove
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void supertankMove
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void tankMove
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void worldPopulate
    (
#if FunctionPrototypes
    Genericp /* o */,
    Bool /* missilerun */,
    LONG                       /* score */
#endif
    );

/* now some externs from c_draw.c */
extern void objDraw
    (
#if FunctionPrototypes
    Genericp /* g */,
    Genericp                   /* pl */
#endif
    );
extern void objErase
    (
#if FunctionPrototypes
    Genericp                   /* g */
#endif
    );
extern void explosionErase
    (
#if FunctionPrototypes
    Genericp                   /* g */
#endif
    );
extern void objVectorsDraw
    (
#if FunctionPrototypes
    DCp                        /* dc */
#endif
    );

/* now some externs from c_scores.c */
extern LONG scoresProcess
    (
#if FunctionPrototypes
    LONG                       /* score */
#endif
    );

/* now some externs from c_parseopts.c */
extern void optionsParse
    (
#if FunctionPrototypes
    int /* argc */,
    char ** /* argv */,
    Bool                       /* status */
#endif
    );

/* let everybody know the options exist */
extern Optionp opt;

/* also need to know if the player is paused */
extern Bool paused;
