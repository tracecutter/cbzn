/*
 * cbzone_structs.h
 *  -- Todd W Mummert, December 1990, CMU
 *
 * This file contains the two major structures that we use in
 * the game.  Every object is of type struct obj...while we have an
 * struct options in order to allow us to pass options easily and
 * quickly.
 *
 * The most hazardous piece of this code is assuming that
 * XSegments and XPoints continue to be made of shorts.  However,
 * I don't want to address the drawing elements by their
 * structure names, so I'm betting on them remaining shorts.
 */

struct options
    {
    int benchmarkFrames;       /* measured frames, zero for ordinary play */
    int delay;                 /* the true delay will be delay * 0.012 */
    int mblocks;
    int mlanders;
    int mmissiles;
    int msalvos;
    int mtanks;
    int menemies;
    int mobjects;
    int estart;                /* indices into the object array */
    int lstart;
    int sstart;
    int bstart;
    Bool copters;              /* just helicopters        */
    Bool loud;                 /* to beep, or not to beep */
    Bool practice;             /* valid score?            */
    Bool play;                 /* free-drive, invulnerable player */
    Bool output;               /* print messages to tty?  */
    Bool original;

    int cpi[MAX_COLORS];

    int fading_colors;
    int max_colors;
    };

typedef struct
    {
    short x, y, z;
    } Coord3d, *Coord3dp;

typedef XPoint Coord2d, *Coord2dp;

typedef struct
    {
    float x, y;
    } Float2d, *Float2dp;

typedef struct
    {
    float x, y, z;
    } Float3d, *Float3dp;

struct drawContext;
struct drawMethod;
struct obj;

struct drawMethod
    {
    int num;
    void (*calc)(struct drawContext *pDc, struct drawMethod *pMethod, int index, struct obj *pObj, struct obj *pPlayer);
    float *vars;
    };

typedef struct
    {                           /* in the drawing contexts */
    Coord3dp object;            /* this information will   */
    int *pnum, *mnum;           /* not change, therefore   */
    struct drawMethod *methods; /* we just need a pointer  */
    int basecolor;              /* to the correct info     */
    } StaticDC, *StaticDCp;

struct drawContext
    {                          /* the information in this */
    StaticDCp s;               /* block may change during */
    int basecolor;             /* a call to objDraw or */
    Bool fades;                /* explode object          */
    Coord2d points[60];
#ifdef CBZONE_STEREO
    Coord2d leftpoints[60];
#endif
    Float3d pos;
    Float3d vel;
    float cta, sta, ctp, stp;
    Bool seen;
    Bool last;
    };

struct obj
    {
    int type;                  /* uses the defines in */
    int lntype;
    int attr;                  /* cbzone_defs.h       */

    float x;                   /* coordinates in 3 space */
    float y;
    float z;
    float prox;                /* projection into player-centric */
    float proy;                /* coordinates                    */
    float azm;                 /* direction we are pointing      */
    float ca;                  /* typically the sin and cos of   */
    float sa;                  /* the object's azm               */
    float speed;               /* current speed                  */
    float rotate;              /* current rotational speed       */
    float range;               /* range from player */
    float criticalx;           /* critical distance */
    float criticaly;           /* critical distance */
    float orientation;

    int ecount;                /* explosion or existance count   */
    int ccount;                /* cycle count (lander explosion) */
    int pcount;                /* plan count for movement plans  */
    int bcount;                /* how long we've been blocked    */
    int fcount;                /* how long since we've fired     */

    int pieces;                /* # of pieces in the drawable    */
    struct drawContext dc[5];  /* the drawing context            */

    /* now we need a method for associating a salvo with an object */
    /* since a salvo is another generic item, we just create a     */
    /* pointer to the first salvo owned by this object             */
    struct obj *pSalvo;
    int nsalvos;               /* how many salvos do he have */
    };

typedef struct
    {
    int x, y;
    } Position_t;

typedef struct
    {
    unsigned int x, y;
    } Offset_t;

typedef struct
    {
    Position_t base;
    Offset_t size;
    } Window_t;
/* Now some useful globals */
