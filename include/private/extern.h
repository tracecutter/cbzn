/*
 * c_externs.h
 *  -- Todd W Mummert, December 1990, CMU
 *
 * Shared declarations for the game and its rendering adapter.
 */

/* now some externs from c_gpr.c */
IMPORT Bool gprcondeventwait(char *key, Position_t *position);
IMPORT void bitblt(Window_t *window);
IMPORT void clearentirescreen(void);
IMPORT void clearrectangle(Window_t *window, Position_t *destination);
IMPORT void drawrectangle(int x, int y, int width, int height);
IMPORT void drawframerectangle(int x, int y, int width, int height, int role);
IMPORT Bool gprframehasdetails(void);
IMPORT void gprsettanksremaining(int count);
#ifdef CBZONE_STEREO
IMPORT void gprsetstereodisparity(int disparity);
#endif
IMPORT void flushwindow(void);
IMPORT void gprcircle(Position_t *center, int radius);
IMPORT void gprcirclefilled(Position_t *center, int radius);
IMPORT void gprinqconfig(int *argc, char *argv[]);
IMPORT void gprinqcursor(Position_t *position);
IMPORT Font gprloadfontfile(char *name);
IMPORT void gprsetclippingactive(Bool flag);
IMPORT void gprsetclipwindow(Window_t *window);
IMPORT void gprsetcursorposition(Position_t *position);
IMPORT void gprsetdrawvalue(int index);
IMPORT void gprsettextbackgroundvalue(int index);
IMPORT void gprsettextfont(Font font);
IMPORT void gprsettextvalue(int index);
IMPORT void multiline(XSegment *segments, int number);
IMPORT void polyline(XPoint *points, int number);
#ifdef CBZONE_STEREO
IMPORT void stereomultiline(XSegment *right, XSegment *left, int number);
IMPORT void stereopolyline(XPoint *right, XPoint *left, int number);
#endif
IMPORT void printstring(int x, int y, char *string, int nchars);
IMPORT void putpixmap(int index, int *position);
IMPORT void removepixmap(int index, int *position);
IMPORT void timeclock(CbTime *value);
IMPORT void tonetime(void);
IMPORT void waitforkey(char c);

/* now some externs from c_graphics.c */
IMPORT void viewportClear(void);
IMPORT void windshieldCracksDraw(void);
IMPORT void horizonDraw(float azm);
IMPORT void joystickUpdate(Position_t *pPosition, Bool sens, Genericp pPlayer);
IMPORT void hudMessageUpdate(int number, Bool bell);
IMPORT void radarUpdate(Genericp pObjs);
IMPORT void cabinetInit(void);
IMPORT void cabinetDraw(void);
IMPORT void hudUpdate(Bool missile, Bool lander, LONG score, int numleft, Bool sens, Bool reset);
IMPORT void crosshairsUpdate(Bool aligned);

/* now some externs from c_explode.c */
IMPORT void objExplosionUpdate(Genericp pObj, Genericp pPlayer);
IMPORT void salvoExplosionUpdate(Genericp pObj, Genericp pPlayer);

/* now some externs from c_move.c */
IMPORT void copterMove(Genericp pObj, Genericp pPlayer);
IMPORT void saucerMove(Genericp pObj, Genericp pPlayer);
IMPORT void missileMove(Genericp pObj, Genericp pPlayer, Bool first);
IMPORT void supertankMove(Genericp pObj, Genericp pPlayer);
IMPORT void tankMove(Genericp pObj, Genericp pPlayer);
IMPORT void worldPopulate(Genericp pObjs, Bool missilerun, LONG score);

/* now some externs from c_draw.c */
IMPORT void objDraw(Genericp pObj, Genericp pPlayer);
IMPORT void objErase(Genericp pObj);
IMPORT void explosionErase(Genericp pObj);
IMPORT void objVectorsDraw(DCp pDc);

/* now some externs from c_scores.c */
IMPORT LONG scoresProcess(LONG score);

/* now some externs from c_parseopts.c */
IMPORT void optionsParse(int argc, char *argv[], Bool status);

/* let everybody know the options exist */
IMPORT Optionp opt;

/* also need to know if the player is paused */
IMPORT Bool paused;
