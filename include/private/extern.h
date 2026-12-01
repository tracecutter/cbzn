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
IMPORT void gprinqconfig(void);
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
IMPORT void joystickUpdate(Position_t *pPosition, Bool sens, struct obj *pPlayer);
IMPORT void hudMessageUpdate(int number, Bool bell);
IMPORT void radarUpdate(struct obj *pObjs);
IMPORT void cabinetInit(void);
IMPORT void cabinetDraw(void);
IMPORT void hudUpdate(Bool missile, Bool lander, LONG score, int numleft, Bool sens, Bool reset);
IMPORT void crosshairsUpdate(Bool aligned);

/* now some externs from c_explode.c */
IMPORT void objExplosionUpdate(struct obj *pObj, struct obj *pPlayer);
IMPORT void salvoExplosionUpdate(struct obj *pObj, struct obj *pPlayer);

/* now some externs from c_move.c */
IMPORT void copterMove(struct obj *pObj, struct obj *pPlayer);
IMPORT void saucerMove(struct obj *pObj, struct obj *pPlayer);
IMPORT void missileMove(struct obj *pObj, struct obj *pPlayer, Bool first);
IMPORT void supertankMove(struct obj *pObj, struct obj *pPlayer);
IMPORT void tankMove(struct obj *pObj, struct obj *pPlayer);
IMPORT void worldPopulate(struct obj *pObjs, Bool missilerun, LONG score);

/* now some externs from c_draw.c */
IMPORT void objDraw(struct obj *pObj, struct obj *pPlayer);
IMPORT void objErase(struct obj *pObj);
IMPORT void explosionErase(struct obj *pObj);
IMPORT void objVectorsDraw(struct drawContext *pDc);

/* now some externs from c_scores.c */
IMPORT LONG scoresProcess(LONG score);

/* now some externs from c_parseopts.c */
IMPORT void optionsParse(int argc, char *argv[]);

/* let everybody know the options exist */
IMPORT struct options *pOptions;

/* also need to know if the player is paused */
IMPORT Bool paused;
