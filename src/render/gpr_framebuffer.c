#include "private/common.h"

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
    {tank_width, tank_height, tank_bits, COLOR_TEXT}};

static Position_t cursor_position = {500, 355};
Bool paused = False;

#ifdef CBZONE_STEREO
static int stereo_flat_disparity = CB_STEREO_DASHBOARD_DISPARITY;
static void select_right_eye(void)
    {
    cb_fb_select(&cb_framebuffer);
    }
static void select_left_eye(void)
    {
    cb_fb_select(&cb_framebuffer_left);
    }
void gprsetstereodisparity(int disparity)
    {
    stereo_flat_disparity = disparity;
    }
#else
static void select_right_eye(void)
    {
    cb_fb_select(&cb_framebuffer);
    }
#endif

enum
    {
    FONT_CONTROL,
    FONT_TITLE,
    FONT_GENERAL,
    FONT_GAMEOVER
    };

void gprinqconfig(int *argc, char *argv[])
    {
    int i;
    opt->delay = DELAY;
    opt->mblocks = MBLOCKS;
    opt->mlanders = MLANDERS;
    opt->mtanks = MTANKS;
    opt->mmissiles = MMISSILES;
    opt->msalvos = MSALVOS;
    opt->original = True;
    opt->loud = True;
    opt->output = False;
    opt->fading_colors = 1;
    opt->max_colors = MAX_COLORS;
    for (i = 0; i < MAX_COLORS; ++i)
        opt->cpi[i] = i;
    parseopt(*argc, argv, True);
    audioParamSet(CB_AUDIO_ENABLED, opt->loud ? 1.0f : 0.0f);
    select_right_eye();
    cb_fb_clear();
    cb_fb_set_draw_color(COLOR_FG + 1);
    cb_fb_set_text_color(COLOR_TEXT + 1);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_clear();
    cb_fb_set_draw_color(COLOR_FG + 1);
    cb_fb_set_text_color(COLOR_TEXT + 1);
    select_right_eye();
#endif
    if (!cb_backend_start())
        {
        fprintf(stderr, "Unable to start display backend.\n");
        exit(1);
        }
    }

void gprsettextfont(Font font)
    {
    cb_fb_set_text_font(font);
    }
Font gprloadfontfile(char *name)
    {
    if (strstr(name, "--24-"))
        return FONT_GAMEOVER;
    if (strstr(name, "--15-"))
        return FONT_GENERAL;
    if (strstr(name, "--14-"))
        return FONT_TITLE;
    return FONT_CONTROL;
    }

void printstring(int x, int y, char *string, int nchars)
    {
    select_right_eye();
    cb_fb_text(x, y, string, nchars);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_text(x + stereo_flat_disparity, y, string, nchars);
    select_right_eye();
#endif
    }

void polyline(XPoint *points, int number)
    {
    int i;
    select_right_eye();
    for (i = 1; i < number; ++i)
        cb_fb_line(points[i - 1].x, points[i - 1].y, points[i].x, points[i].y);
#ifdef CBZONE_STEREO
    select_left_eye();
    for (i = 1; i < number; ++i)
        cb_fb_line(points[i - 1].x + stereo_flat_disparity, points[i - 1].y,
                   points[i].x + stereo_flat_disparity, points[i].y);
    select_right_eye();
#endif
    }

void multiline(XSegment *segments, int number)
    {
    int i;
    select_right_eye();
    for (i = 0; i < number; ++i)
        cb_fb_line(segments[i].x1, segments[i].y1, segments[i].x2,
                   segments[i].y2);
#ifdef CBZONE_STEREO
    select_left_eye();
    for (i = 0; i < number; ++i)
        cb_fb_line(segments[i].x1 + stereo_flat_disparity, segments[i].y1,
                   segments[i].x2 + stereo_flat_disparity, segments[i].y2);
    select_right_eye();
#endif
    }

#ifdef CBZONE_STEREO
static void stereo_line(int x0, int y0, int x1, int y1, int d0, int d1)
    {
#ifdef CBZONE_ANAGLYPH
    int color = cb_framebuffer.draw_color;
    /* Half the dashboard disparity is the near-line threshold. */
    if (color && d0 >= CB_STEREO_DASHBOARD_DISPARITY / 2 &&
        d1 >= CB_STEREO_DASHBOARD_DISPARITY / 2)
        cb_fb_set_draw_color(color | CB_FB_ANAGLYPH_NEAR);
#else
    (void)d0;
    (void)d1;
#endif
    cb_fb_line(x0, y0, x1, y1);
#ifdef CBZONE_ANAGLYPH
    cb_fb_set_draw_color(color);
#endif
    }

void stereopolyline(XPoint *right, XPoint *left, int number)
    {
    int i;
    select_right_eye();
    for (i = 1; i < number; ++i)
        stereo_line(right[i - 1].x, right[i - 1].y, right[i].x, right[i].y,
                    left[i - 1].x - right[i - 1].x, left[i].x - right[i].x);
    select_left_eye();
    for (i = 1; i < number; ++i)
        stereo_line(left[i - 1].x, left[i - 1].y, left[i].x, left[i].y,
                    left[i - 1].x - right[i - 1].x, left[i].x - right[i].x);
    select_right_eye();
    }

void stereomultiline(XSegment *right, XSegment *left, int number)
    {
    int i;
    select_right_eye();
    for (i = 0; i < number; ++i)
        stereo_line(right[i].x1, right[i].y1, right[i].x2, right[i].y2,
                    left[i].x1 - right[i].x1, left[i].x2 - right[i].x2);
    select_left_eye();
    for (i = 0; i < number; ++i)
        stereo_line(left[i].x1, left[i].y1, left[i].x2, left[i].y2,
                    left[i].x1 - right[i].x1, left[i].x2 - right[i].x2);
    select_right_eye();
    }
#endif

void drawrectangle(int x, int y, int width, int height)
    {
    select_right_eye();
    cb_fb_rectangle(x, y, width, height);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_rectangle(x + stereo_flat_disparity, y, width, height);
    select_right_eye();
#endif
    }

void drawframerectangle(int x, int y, int width, int height, int role)
    {
    CbFrameStyle style = cb_backend_frame_style();
    select_right_eye();
    cb_fb_frame_rectangle(x, y, width, height, (CbFrameRole)role,
                          style == CB_FRAME_VECTOR);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_frame_rectangle(x + stereo_flat_disparity, y, width, height,
                          (CbFrameRole)role, style == CB_FRAME_VECTOR);
    select_right_eye();
#endif
    }

Bool gprframehasdetails(void)
    {
    return cb_backend_frame_style() == CB_FRAME_VECTOR;
    }

void gprsettanksremaining(int count)
    {
    CbFrameStyle style = cb_backend_frame_style();
    select_right_eye();
    cb_fb_set_tanks_remaining(count, COLOR_TEXT + 1,
                              style == CB_FRAME_SEMANTIC);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_tanks_remaining(count, COLOR_TEXT + 1,
                              style == CB_FRAME_SEMANTIC);
    select_right_eye();
#endif
    }

void bitblt(Window_t *window)
    {
    int old = cb_framebuffer.draw_color;
    select_right_eye();
    cb_fb_set_draw_color(COLOR_TEXT + 1);
    cb_fb_xor_rectangle(window->base.x, window->base.y, (int)window->size.x,
                        (int)window->size.y);
    cb_fb_set_draw_color(old);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_draw_color(COLOR_TEXT + 1);
    cb_fb_xor_rectangle(window->base.x + stereo_flat_disparity, window->base.y,
                        (int)window->size.x, (int)window->size.y);
    cb_fb_set_draw_color(old);
    select_right_eye();
#endif
    }

void clearrectangle(Window_t *window, Position_t *destination)
    {
    select_right_eye();
    cb_fb_fill_rectangle(destination->x, destination->y, (int)window->size.x,
                         (int)window->size.y, 0);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_fill_rectangle(destination->x + stereo_flat_disparity, destination->y,
                         (int)window->size.x, (int)window->size.y, 0);
    select_right_eye();
#endif
    }

void gprsetclippingactive(Bool flag)
    {
    select_right_eye();
    cb_fb_set_clip_active(flag);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_clip_active(flag);
    select_right_eye();
#endif
    }
void tonetime(void)
    {
    audioEventEmit(CB_AUDIO_ALERT, 1.0f);
    }

void timeclock(CbTime *value)
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(&cb_framebuffer_left, &cb_framebuffer);
#else
    cb_backend_present(&cb_framebuffer);
#endif
    *value = cb_os_now_us();
    }

void gprinqcursor(Position_t *position)
    {
    *position = cursor_position;
    }

Bool gprcondeventwait(char *key, Position_t *position)
    {
    int x = cursor_position.x, y = cursor_position.y;
    int event = cb_backend_poll(key, &x, &y);
    cursor_position.x = x;
    cursor_position.y = y;
    *position = cursor_position;
    return event;
    }

void gprsetcursorposition(Position_t *position)
    {
    cursor_position = *position;
    cb_backend_set_position(position->x, position->y);
    }

void gprsettextvalue(int index)
    {
    select_right_eye();
    cb_fb_set_text_color(index + 1);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_text_color(index + 1);
    select_right_eye();
#endif
    }
void gprsettextbackgroundvalue(int index)
    {
    (void)index;
    }
void gprsetdrawvalue(int index)
    {
    select_right_eye();
    cb_fb_set_draw_color(index == opt->cpi[COLOR_BG] ? 0 : index + 1);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_draw_color(index == opt->cpi[COLOR_BG] ? 0 : index + 1);
    select_right_eye();
#endif
    }

void gprcircle(Position_t *center, int radius)
    {
    select_right_eye();
    cb_fb_circle(center->x, center->y, radius);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_circle(center->x + stereo_flat_disparity, center->y, radius);
    select_right_eye();
#endif
    }

void gprcirclefilled(Position_t *center, int radius)
    {
    select_right_eye();
    cb_fb_fill_circle(center->x, center->y, radius);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_fill_circle(center->x + stereo_flat_disparity, center->y, radius);
    select_right_eye();
#endif
    }

void gprsetclipwindow(Window_t *window)
    {
    select_right_eye();
    cb_fb_set_clip(window->base.x, window->base.y, (int)window->size.x,
                   (int)window->size.y);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_clip(window->base.x + stereo_flat_disparity, window->base.y,
                   (int)window->size.x, (int)window->size.y);
    select_right_eye();
#endif
    }

void clearentirescreen(void)
    {
    select_right_eye();
    cb_fb_clear();
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_clear();
    select_right_eye();
#endif
    }
void flushwindow(void)
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(&cb_framebuffer_left, &cb_framebuffer);
#else
    cb_backend_present(&cb_framebuffer);
#endif
    }
void waitforkey(c) char c;
    {
    cb_backend_wait_for_key(c);
    }

void putpixmap(int index, int *position)
    {
    const Bitmap *bitmap = &bitmaps[index];
    int x, y, stride = (bitmap->width + 7) / 8;
    int old = cb_framebuffer.draw_color;
    if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR)
        return;
    select_right_eye();
    cb_fb_set_draw_color(bitmap->color + 1);
    for (y = 0; y < bitmap->height; ++y)
        for (x = 0; x < bitmap->width; ++x)
            if (((unsigned char)bitmap->bits[y * stride + x / 8]) &
                (1u << (x % 8)))
                cb_fb_line(position[0] + x, position[1] + y, position[0] + x,
                           position[1] + y);
    cb_fb_set_draw_color(old);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_set_draw_color(bitmap->color + 1);
    for (y = 0; y < bitmap->height; ++y)
        for (x = 0; x < bitmap->width; ++x)
            if (((unsigned char)bitmap->bits[y * stride + x / 8]) &
                (1u << (x % 8)))
                cb_fb_line(
                    position[0] + stereo_flat_disparity + x, position[1] + y,
                    position[0] + stereo_flat_disparity + x, position[1] + y);
    cb_fb_set_draw_color(old);
    select_right_eye();
#endif
    }

void removepixmap(int index, int *position)
    {
    if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR)
        return;
    select_right_eye();
    cb_fb_fill_rectangle(position[0], position[1], bitmaps[index].width,
                         bitmaps[index].height, 0);
#ifdef CBZONE_STEREO
    select_left_eye();
    cb_fb_fill_rectangle(position[0] + stereo_flat_disparity, position[1],
                         bitmaps[index].width, bitmaps[index].height, 0);
    select_right_eye();
#endif
    }
