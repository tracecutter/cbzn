/* gpr_framebuffer.c - adapt game drawing calls to framebuffer presentation */

/*
DESCRIPTION
Maps legacy GPR-shaped calls to framebuffer drawing and bridges game input
and frame presentation to the selected backend.
*/

#include "private/cbzn.h"

#include "private/audio/audio.h"
#include "private/port/presentation.h"
#include "private/render/framebuffer.h"

#include "bitmaps/moon.bit"
#include "bitmaps/joystick.bit"
#include "bitmaps/hswitch.bit"
#include "bitmaps/lswitch.bit"
#include "bitmaps/tank.bit"

typedef struct
    {
    int width;
    int height;
    const char *bits;
    int color;
    } Bitmap;

static const Bitmap bitmaps[] = {
        {moon_width, moon_height, moon_bits, COLOR_MOON},
        {joystick_width, joystick_height, joystick_bits, COLOR_JOYSTICK},
        {hswitch_width, hswitch_height, hswitch_bits, COLOR_TEXT},
        {lswitch_width, lswitch_height, lswitch_bits, COLOR_TEXT},
        {tank_width, tank_height, tank_bits, COLOR_TEXT}
    };

static Position_t cursor_position = {500, 355};
Bool paused = FALSE;

#ifdef CBZONE_STEREO
static int stereo_flat_disparity = CB_STEREO_DASHBOARD_DISPARITY;
/*******************************************************************************
*
* eyeRightSelect - select the primary framebuffer
*/

LOCAL void eyeRightSelect
    (
    void
    )
    {
    fbSelect(&cb_framebuffer);
    }
/*******************************************************************************
*
* eyeLeftSelect - select the left-eye framebuffer
*/

LOCAL void eyeLeftSelect
    (
    void
    )
    {
    fbSelect(&cb_framebuffer_left);
    }
/*******************************************************************************
*
* gprsetstereodisparity - set the disparity used for flat stereo geometry
*/

void gprsetstereodisparity
    (
    int disparity              /* left-eye horizontal offset in pixels */
    )
    {
    stereo_flat_disparity = disparity;
    }
#else
/*******************************************************************************
*
* eyeRightSelect - select the primary framebuffer
*/

LOCAL void eyeRightSelect
    (
    void
    )
    {
    fbSelect(&cb_framebuffer);
    }
#endif

enum
    {
    FONT_CONTROL,
    FONT_TITLE,
    FONT_GENERAL,
    FONT_GAMEOVER
    };

/*******************************************************************************
*
* gprinqconfig - apply command-line configuration and start the display
*/

void gprinqconfig
    (
    int *argc,                 /* pointer to the command-line argument count */
    char *argv[]               /* command-line argument vector */
    )
    {
    int i;
    opt->delay = DELAY;
    opt->mblocks = MBLOCKS;
    opt->mlanders = MLANDERS;
    opt->mtanks = MTANKS;
    opt->mmissiles = MMISSILES;
    opt->msalvos = MSALVOS;
    opt->original = TRUE;
    opt->loud = TRUE;
    opt->output = FALSE;
    opt->fading_colors = 1;
    opt->max_colors = MAX_COLORS;
    for (i = 0; i < MAX_COLORS; ++i)
        opt->cpi[i] = i;
    optionsParse(*argc, argv, TRUE);
    audioParamSet(CB_AUDIO_ENABLED, opt->loud ? 1.0f : 0.0f);
    eyeRightSelect();
    fbClear();
    fbDrawColorSet(COLOR_FG + 1);
    fbTextColorSet(COLOR_TEXT + 1);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbClear();
    fbDrawColorSet(COLOR_FG + 1);
    fbTextColorSet(COLOR_TEXT + 1);
    eyeRightSelect();
#endif
    if (!cb_backend_start())
        {
        fprintf(stderr, "Unable to start display backend.\n");
        exit(1);
        }
    }

/*******************************************************************************
*
* gprsettextfont - select the framebuffer text font
*/

void gprsettextfont
    (
    Font font                  /* font identifier */
    )
    {
    cb_fb_set_text_font(font);
    }
/*******************************************************************************
*
* gprloadfontfile - map a legacy font name to a framebuffer font
*
* RETURNS: The corresponding font identifier, or the control font by default.
*/

Font gprloadfontfile
    (
    char *name                 /* legacy font name */
    )
    {
    if (strstr(name, "--24-"))
        return FONT_GAMEOVER;
    if (strstr(name, "--15-"))
        return FONT_GENERAL;
    if (strstr(name, "--14-"))
        return FONT_TITLE;
    return FONT_CONTROL;
    }

/*******************************************************************************
*
* printstring - draw text at a screen position
*/

void printstring
    (
    int x,                     /* text origin x coordinate */
    int y,                     /* text origin y coordinate */
    char *string,              /* text to draw */
    int nchars                 /* number of characters to draw */
    )
    {
    eyeRightSelect();
    fbTextDraw(x, y, string, nchars);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbTextDraw(x + stereo_flat_disparity, y, string, nchars);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* polyline - draw a sequence of connected points
*/

void polyline
    (
    XPoint *points,            /* array of points */
    int number                 /* number of points */
    )
    {
    int i;
    eyeRightSelect();
    for (i = 1; i < number; ++i)
        fbLineDraw(points[i - 1].x, points[i - 1].y, points[i].x, points[i].y);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    for (i = 1; i < number; ++i)
        fbLineDraw(points[i - 1].x + stereo_flat_disparity, points[i - 1].y,
                   points[i].x + stereo_flat_disparity, points[i].y);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* multiline - draw independent vector segments
*/

void multiline
    (
    XSegment *segments,        /* array of segments */
    int number                 /* number of segments */
    )
    {
    int i;
    eyeRightSelect();
    for (i = 0; i < number; ++i)
        fbLineDraw(segments[i].x1, segments[i].y1, segments[i].x2,
                   segments[i].y2);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    for (i = 0; i < number; ++i)
        fbLineDraw(segments[i].x1 + stereo_flat_disparity, segments[i].y1,
                   segments[i].x2 + stereo_flat_disparity, segments[i].y2);
    eyeRightSelect();
#endif
    }

#ifdef CBZONE_STEREO
/*******************************************************************************
*
* stereo_line - draw a line and classify its near-field intensity
*/

LOCAL void stereo_line
    (
    int x0,                    /* start x coordinate */
    int y0,                    /* start y coordinate */
    int x1,                    /* end x coordinate */
    int y1,                    /* end y coordinate */
    int d0,                    /* start disparity in pixels */
    int d1                     /* end disparity in pixels */
    )
    {
#ifdef CBZONE_ANAGLYPH
    int color = cb_framebuffer.draw_color;
    /* Half the dashboard disparity is the near-line threshold. */
    if (color && d0 >= CB_STEREO_DASHBOARD_DISPARITY / 2 &&
        d1 >= CB_STEREO_DASHBOARD_DISPARITY / 2)
        fbDrawColorSet(color | CB_FB_ANAGLYPH_NEAR);
#else
    (void)d0;
    (void)d1;
#endif
    fbLineDraw(x0, y0, x1, y1);
#ifdef CBZONE_ANAGLYPH
    fbDrawColorSet(color);
#endif
    }

/*******************************************************************************
*
* stereopolyline - draw connected points in both stereo views
*/

void stereopolyline
    (
    XPoint *right,             /* right-eye points */
    XPoint *left,              /* left-eye points */
    int number                 /* number of points per eye */
    )
    {
    int i;
    eyeRightSelect();
    for (i = 1; i < number; ++i)
        stereo_line(right[i - 1].x, right[i - 1].y, right[i].x, right[i].y,
                    left[i - 1].x - right[i - 1].x, left[i].x - right[i].x);
    eyeLeftSelect();
    for (i = 1; i < number; ++i)
        stereo_line(left[i - 1].x, left[i - 1].y, left[i].x, left[i].y,
                    left[i - 1].x - right[i - 1].x, left[i].x - right[i].x);
    eyeRightSelect();
    }

/*******************************************************************************
*
* stereomultiline - draw independent segments in both stereo views
*/

void stereomultiline
    (
    XSegment *right,           /* right-eye segments */
    XSegment *left,            /* left-eye segments */
    int number                 /* number of segments per eye */
    )
    {
    int i;
    eyeRightSelect();
    for (i = 0; i < number; ++i)
        stereo_line(right[i].x1, right[i].y1, right[i].x2, right[i].y2,
                    left[i].x1 - right[i].x1, left[i].x2 - right[i].x2);
    eyeLeftSelect();
    for (i = 0; i < number; ++i)
        stereo_line(left[i].x1, left[i].y1, left[i].x2, left[i].y2,
                    left[i].x1 - right[i].x1, left[i].x2 - right[i].x2);
    eyeRightSelect();
    }
#endif

/*******************************************************************************
*
* drawrectangle - draw a rectangle outline
*/

void drawrectangle
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height                 /* rectangle height in pixels */
    )
    {
    eyeRightSelect();
    fbRectDraw(x, y, width, height);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbRectDraw(x + stereo_flat_disparity, y, width, height);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* drawframerectangle - record and draw a cabinet rectangle
*/

void drawframerectangle
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height,                /* rectangle height in pixels */
    int role                   /* cabinet role of the rectangle */
    )
    {
    CbFrameStyle style = cb_backend_frame_style();
    eyeRightSelect();
    fbCabinetRectRecord(x, y, width, height, (CbFrameRole)role,
                        style == CB_FRAME_VECTOR);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbCabinetRectRecord(x + stereo_flat_disparity, y, width, height,
                        (CbFrameRole)role, style == CB_FRAME_VECTOR);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* gprframehasdetails - query whether the backend uses vector cabinet details
*
* RETURNS: TRUE for the vector frame style, otherwise FALSE.
*/

Bool gprframehasdetails
    (
    void
    )
    {
    return cb_backend_frame_style() == CB_FRAME_VECTOR;
    }

/*******************************************************************************
*
* gprsettanksremaining - update the backend representation of remaining tanks
*/

void gprsettanksremaining
    (
    int count                  /* remaining tank count */
    )
    {
    CbFrameStyle style = cb_backend_frame_style();
    eyeRightSelect();
    cb_fb_set_tanks_remaining(count, COLOR_TEXT + 1,
                              style == CB_FRAME_SEMANTIC);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    cb_fb_set_tanks_remaining(count, COLOR_TEXT + 1,
                              style == CB_FRAME_SEMANTIC);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* bitblt - toggle a rectangular region
*/

void bitblt
    (
    Window_t *window           /* rectangle to toggle */
    )
    {
    int old = cb_framebuffer.draw_color;
    eyeRightSelect();
    fbDrawColorSet(COLOR_TEXT + 1);
    cb_fb_xor_rectangle(window->base.x, window->base.y, (int)window->size.x,
                        (int)window->size.y);
    fbDrawColorSet(old);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbDrawColorSet(COLOR_TEXT + 1);
    cb_fb_xor_rectangle(window->base.x + stereo_flat_disparity, window->base.y,
                        (int)window->size.x, (int)window->size.y);
    fbDrawColorSet(old);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* clearrectangle - clear a rectangular region at a destination
*/

void clearrectangle
    (
    Window_t *window,          /* source of the rectangle dimensions */
    Position_t *destination    /* destination origin */
    )
    {
    eyeRightSelect();
    fbRectFill(destination->x, destination->y, (int)window->size.x,
               (int)window->size.y, 0);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbRectFill(destination->x + stereo_flat_disparity, destination->y,
               (int)window->size.x, (int)window->size.y, 0);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* gprsetclippingactive - enable or disable framebuffer clipping
*/

void gprsetclippingactive
    (
    Bool flag                  /* whether clipping is enabled */
    )
    {
    eyeRightSelect();
    fbClipActiveSet(flag);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbClipActiveSet(flag);
    eyeRightSelect();
#endif
    }
/*******************************************************************************
*
* tonetime - emit the warning bell
*/

void tonetime
    (
    void
    )
    {
    audioEventEmit(CB_AUDIO_ALERT, 1.0f);
    }

/*******************************************************************************
*
* timeclock - read the monotonic game clock
*/

void timeclock
    (
    CbTime *value              /* output timestamp in microseconds */
    )
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(&cb_framebuffer_left, &cb_framebuffer);
#else
    cb_backend_present(&cb_framebuffer);
#endif
    *value = cb_os_now_us();
    }

/*******************************************************************************
*
* gprinqcursor - read the current joystick cursor position
*/

void gprinqcursor
    (
    Position_t *position       /* output cursor coordinates */
    )
    {
    *position = cursor_position;
    }

/*******************************************************************************
*
* gprcondeventwait - poll for input and read the joystick cursor
*
* RETURNS: TRUE when a key event was received, otherwise FALSE.
*/

Bool gprcondeventwait
    (
    char *key,                 /* output key for a received event */
    Position_t *position       /* output cursor coordinates */
    )
    {
    int x = cursor_position.x, y = cursor_position.y;
    int event = cb_backend_poll(key, &x, &y);
    cursor_position.x = x;
    cursor_position.y = y;
    *position = cursor_position;
    return event;
    }

/*******************************************************************************
*
* gprsetcursorposition - set the joystick cursor position
*/

void gprsetcursorposition
    (
    Position_t *position       /* cursor coordinates to set */
    )
    {
    cursor_position = *position;
    cb_backend_set_position(position->x, position->y);
    }

/*******************************************************************************
*
* gprsettextvalue - set the text palette index
*/

void gprsettextvalue
    (
    int index                  /* text palette index */
    )
    {
    eyeRightSelect();
    fbTextColorSet(index + 1);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbTextColorSet(index + 1);
    eyeRightSelect();
#endif
    }
/*******************************************************************************
*
* gprsettextbackgroundvalue - accept the legacy text background setting
*/

void gprsettextbackgroundvalue
    (
    int index                  /* requested background palette index */
    )
    {
    (void)index;
    }
/*******************************************************************************
*
* gprsetdrawvalue - set the drawing palette index
*/

void gprsetdrawvalue
    (
    int index                  /* drawing palette index */
    )
    {
    eyeRightSelect();
    fbDrawColorSet(index == opt->cpi[COLOR_BG] ? 0 : index + 1);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbDrawColorSet(index == opt->cpi[COLOR_BG] ? 0 : index + 1);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* gprcircle - draw a circle outline
*/

void gprcircle
    (
    Position_t *center,        /* center coordinates */
    int radius                 /* radius in pixels */
    )
    {
    eyeRightSelect();
    fbCircleDraw(center->x, center->y, radius);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbCircleDraw(center->x + stereo_flat_disparity, center->y, radius);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* gprcirclefilled - draw a filled circle
*/

void gprcirclefilled
    (
    Position_t *center,        /* center coordinates */
    int radius                 /* radius in pixels */
    )
    {
    eyeRightSelect();
    fbCircleFill(center->x, center->y, radius);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbCircleFill(center->x + stereo_flat_disparity, center->y, radius);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* gprsetclipwindow - set the drawing clip rectangle
*/

void gprsetclipwindow
    (
    Window_t *window           /* clip origin and dimensions */
    )
    {
    eyeRightSelect();
    fbClipRectSet(window->base.x, window->base.y, (int)window->size.x,
                  (int)window->size.y);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbClipRectSet(window->base.x + stereo_flat_disparity, window->base.y,
                  (int)window->size.x, (int)window->size.y);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* clearentirescreen - clear the entire framebuffer
*/

void clearentirescreen
    (
    void
    )
    {
    eyeRightSelect();
    fbClear();
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbClear();
    eyeRightSelect();
#endif
    }
/*******************************************************************************
*
* flushwindow - present the current frame
*/

void flushwindow
    (
    void
    )
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(&cb_framebuffer_left, &cb_framebuffer);
#else
    cb_backend_present(&cb_framebuffer);
#endif
    }
/*******************************************************************************
*
* waitforkey - wait for a matching key through the active backend
*/

void waitforkey
    (
    char c                     /* requested key, or zero for any key */
    )
    {
    cb_backend_wait_for_key(c);
    }

/*******************************************************************************
*
* putpixmap - draw a cabinet icon
*/

void putpixmap
    (
    int index,                 /* bitmap table index */
    int *position              /* icon origin */
    )
    {
    const Bitmap *bitmap = &bitmaps[index];
    int x, y, stride = (bitmap->width + 7) / 8;
    int old = cb_framebuffer.draw_color;
    if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR)
        return;
    eyeRightSelect();
    fbDrawColorSet(bitmap->color + 1);
    for (y = 0; y < bitmap->height; ++y)
        for (x = 0; x < bitmap->width; ++x)
            if (((unsigned char)bitmap->bits[y * stride + x / 8]) &
                (1u << (x % 8)))
                fbLineDraw(position[0] + x, position[1] + y, position[0] + x,
                           position[1] + y);
    fbDrawColorSet(old);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbDrawColorSet(bitmap->color + 1);
    for (y = 0; y < bitmap->height; ++y)
        for (x = 0; x < bitmap->width; ++x)
            if (((unsigned char)bitmap->bits[y * stride + x / 8]) &
                (1u << (x % 8)))
                fbLineDraw(
                           position[0] + stereo_flat_disparity + x, position[1] + y,
                           position[0] + stereo_flat_disparity + x, position[1] + y);
    fbDrawColorSet(old);
    eyeRightSelect();
#endif
    }

/*******************************************************************************
*
* removepixmap - erase a cabinet icon
*/

void removepixmap
    (
    int index,                 /* bitmap table index */
    int *position              /* icon origin */
    )
    {
    if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR)
        return;
    eyeRightSelect();
    fbRectFill(position[0], position[1], bitmaps[index].width,
               bitmaps[index].height, 0);
#ifdef CBZONE_STEREO
    eyeLeftSelect();
    fbRectFill(position[0] + stereo_flat_disparity, position[1],
               bitmaps[index].width, bitmaps[index].height, 0);
    eyeRightSelect();
#endif
    }
