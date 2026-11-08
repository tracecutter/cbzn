#include "c_includ.h"

#include "c_backend.h"
#include "c_framebuffer.h"

#include "bitmaps/moon.bit"
#include "bitmaps/joystick.bit"
#include "bitmaps/hswitch.bit"
#include "bitmaps/lswitch.bit"
#include "bitmaps/tank.bit"

typedef struct {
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
Bool paused = False;

enum {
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
  cb_fb_clear();
  cb_fb_set_draw_color(COLOR_FG + 1);
  cb_fb_set_text_color(COLOR_TEXT + 1);
  if (!cb_backend_start()) {
    fprintf(stderr, "Unable to start display backend.\n");
    exit(1);
  }
}

void gprsettextfont(Font font) { cb_fb_set_text_font(font); }
Font gprloadfontfile(char *name)
{
  if (strstr(name, "--24-")) return FONT_GAMEOVER;
  if (strstr(name, "--15-")) return FONT_GENERAL;
  if (strstr(name, "--14-")) return FONT_TITLE;
  return FONT_CONTROL;
}

void printstring(int x, int y, char *string, int nchars)
{
  cb_fb_text(x, y, string, nchars);
}

void polyline(XPoint *points, int number)
{
  int i;
  for (i = 1; i < number; ++i)
    cb_fb_line(points[i-1].x, points[i-1].y, points[i].x, points[i].y);
}

void multiline(XSegment *segments, int number)
{
  int i;
  for (i = 0; i < number; ++i)
    cb_fb_line(segments[i].x1, segments[i].y1,
               segments[i].x2, segments[i].y2);
}

void drawrectangle(int x, int y, int width, int height)
{
  cb_fb_rectangle(x, y, width, height);
}

void drawframerectangle(int x, int y, int width, int height, int role)
{
  CbFrameStyle style = cb_backend_frame_style();
  cb_fb_frame_rectangle(x, y, width, height, (CbFrameRole) role,
                        style == CB_FRAME_VECTOR);
}

Bool gprframehasdetails(void)
{
  return cb_backend_frame_style() == CB_FRAME_VECTOR;
}

void gprsettanksremaining(int count)
{
  CbFrameStyle style = cb_backend_frame_style();
  cb_fb_set_tanks_remaining(count, COLOR_TEXT + 1,
                            style == CB_FRAME_SEMANTIC);
}

void bitblt(Window_t *window)
{
  int old = cb_framebuffer.draw_color;
  cb_fb_set_draw_color(COLOR_TEXT + 1);
  cb_fb_xor_rectangle(window->base.x, window->base.y,
                      (int) window->size.x, (int) window->size.y);
  cb_fb_set_draw_color(old);
}

void clearrectangle(Window_t *window, Position_t *destination)
{
  cb_fb_fill_rectangle(destination->x, destination->y,
                       (int) window->size.x, (int) window->size.y, 0);
}

void gprsetclippingactive(Bool flag) { cb_fb_set_clip_active(flag); }
void tonetime(void) { if (opt->loud) cb_backend_beep(); }

void timeclock(CbTime *value)
{
  cb_backend_present(&cb_framebuffer);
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

void gprsettextvalue(int index) { cb_fb_set_text_color(index + 1); }
void gprsettextbackgroundvalue(int index) { (void) index; }
void gprsetdrawvalue(int index)
{
  cb_fb_set_draw_color(index == opt->cpi[COLOR_BG] ? 0 : index + 1);
}

void gprcircle(Position_t *center, int radius)
{
  cb_fb_circle(center->x, center->y, radius);
}

void gprcirclefilled(Position_t *center, int radius)
{
  cb_fb_fill_circle(center->x, center->y, radius);
}

void gprsetclipwindow(Window_t *window)
{
  cb_fb_set_clip(window->base.x, window->base.y,
                 (int) window->size.x, (int) window->size.y);
}

void clearentirescreen(void) { cb_fb_clear(); }
void flushwindow(void) { cb_backend_present(&cb_framebuffer); }
void waitforkey(c) char c; { cb_backend_wait_for_key(c); }

void putpixmap(int index, int *position)
{
  const Bitmap *bitmap = &bitmaps[index];
  int x, y, stride = (bitmap->width + 7) / 8;
  int old = cb_framebuffer.draw_color;
  if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR) return;
  cb_fb_set_draw_color(bitmap->color + 1);
  for (y = 0; y < bitmap->height; ++y)
    for (x = 0; x < bitmap->width; ++x)
      if (((unsigned char) bitmap->bits[y * stride + x / 8]) &
          (1u << (x % 8)))
        cb_fb_line(position[0] + x, position[1] + y,
                   position[0] + x, position[1] + y);
  cb_fb_set_draw_color(old);
}

void removepixmap(int index, int *position)
{
  if (index == 4 && cb_backend_frame_style() != CB_FRAME_VECTOR) return;
  cb_fb_fill_rectangle(position[0], position[1],
                       bitmaps[index].width, bitmaps[index].height, 0);
}
