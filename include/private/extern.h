/*
 * c_externs.h
 *  -- Todd W Mummert, December 1990, CMU
 *
 * Shared declarations for the game and its rendering adapter.
 */

/* now some externs from c_gpr.c */
extern Bool gprcondeventwait(char *key, Position_t *position);
extern void bitblt(Window_t *window);
extern void clearentirescreen(void);
extern void clearrectangle(Window_t *window, Position_t *destination);
extern void drawrectangle(int x, int y, int width, int height);
extern void drawframerectangle(int x, int y, int width, int height, int role);
extern Bool gprframehasdetails(void);
extern void gprsettanksremaining(int count);
#ifdef CBZONE_STEREO
extern void gprsetstereodisparity(int disparity);
#endif
extern void flushwindow(void);
extern void gprcircle(Position_t *center, int radius);
extern void gprcirclefilled(Position_t *center, int radius);
extern void gprinqconfig(int *argc, char *argv[]);
extern void gprinqcursor(Position_t *position);
extern Font gprloadfontfile(char *name);
extern void gprsetclippingactive(Bool flag);
extern void gprsetclipwindow(Window_t *window);
extern void gprsetcursorposition(Position_t *position);
extern void gprsetdrawvalue(int index);
extern void gprsettextbackgroundvalue(int index);
extern void gprsettextfont(Font font);
extern void gprsettextvalue(int index);
extern void multiline(XSegment *segments, int number);
extern void polyline(XPoint *points, int number);
#ifdef CBZONE_STEREO
extern void stereomultiline(XSegment *right, XSegment *left, int number);
extern void stereopolyline(XPoint *right, XPoint *left, int number);
#endif
extern void printstring(int x, int y, char *string, int nchars);
extern void putpixmap(int index, int *position);
extern void removepixmap(int index, int *position);
extern void timeclock(CbTime *value);
extern void tonetime(void);
extern void waitforkey(char c);

/* now some externs from c_graphics.c */
extern void viewportClear(void);
extern void windshieldCracksDraw(void);
extern void horizonDraw(float azm);
extern void joystickUpdate(Position_t *pPosition, Bool sens, Genericp pPlayer);
extern void hudMessageUpdate(int number, Bool bell);
extern void radarUpdate(Genericp pObjs);
extern void cabinetInit(void);
extern void cabinetDraw(void);
extern void hudUpdate(Bool missile, Bool lander, LONG score, int numleft, Bool sens, Bool reset);
extern void crosshairsUpdate(Bool aligned);

/* now some externs from c_explode.c */
extern void objExplosionUpdate(Genericp pObj, Genericp pPlayer);
extern void salvoExplosionUpdate(Genericp pObj, Genericp pPlayer);

/* now some externs from c_move.c */
extern void copterMove(Genericp pObj, Genericp pPlayer);
extern void saucerMove(Genericp pObj, Genericp pPlayer);
extern void missileMove(Genericp pObj, Genericp pPlayer, Bool first);
extern void supertankMove(Genericp pObj, Genericp pPlayer);
extern void tankMove(Genericp pObj, Genericp pPlayer);
extern void worldPopulate(Genericp pObjs, Bool missilerun, LONG score);

/* now some externs from c_draw.c */
extern void objDraw(Genericp pObj, Genericp pPlayer);
extern void objErase(Genericp pObj);
extern void explosionErase(Genericp pObj);
extern void objVectorsDraw(DCp pDc);

/* now some externs from c_scores.c */
extern LONG scoresProcess(LONG score);

/* now some externs from c_parseopts.c */
extern void optionsParse(int argc, char *argv[], Bool status);

/* let everybody know the options exist */
extern Optionp opt;

/* also need to know if the player is paused */
extern Bool paused;
