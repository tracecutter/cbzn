#ifndef CBZONE_FRAMEBUFFER_H
#define CBZONE_FRAMEBUFFER_H

#include "cpkg.h"

#include <stdint.h>

#define CB_FB_WIDTH 1000
#define CB_FB_HEIGHT 700
#define CB_FB_MAX_TEXT_RUNS 64
#define CB_FB_MAX_TEXT_LENGTH 64
#define CB_FB_MAX_FRAME_RECTS 8

typedef enum
    {
    CB_FRAME_MAJOR,
    CB_FRAME_MINOR
    } CbFrameRole;

typedef struct
    {
    int x;
    int y;
    int width;
    int height;
    int color;
    CbFrameRole role;
    } CbFrameRect;

typedef struct
    {
    int active;
    int x;
    int y;
    int advance;
    int ascent;
    int color;
    int length;
    char text[CB_FB_MAX_TEXT_LENGTH];
    } CbTextRun;

typedef struct
    {
    uint8_t pixels[CB_FB_HEIGHT][CB_FB_WIDTH];
    int draw_color;
    int text_color;
    int clip_active;
    int clip_x;
    int clip_y;
    int clip_width;
    int clip_height;
    CbTextRun text_runs[CB_FB_MAX_TEXT_RUNS];
    CbFrameRect frame_rects[CB_FB_MAX_FRAME_RECTS];
    int frame_rect_count;
    int tanks_remaining;
    int tanks_remaining_active;
    int tanks_remaining_color;
    } CbFramebuffer;

IMPORT CbFramebuffer cb_framebuffer;
IMPORT CbFramebuffer cb_framebuffer_left;

void fbSelect
    (
    CbFramebuffer *pFb
    );
void fbClear
    (
    void
    );
void fbDrawColorSet
    (
    int color
    );
void fbTextColorSet
    (
    int color
    );
void cb_fb_set_text_font
    (
    int font
    );
void fbClipRectSet
    (
    int x,
    int y,
    int width,
    int height
    );
void fbClipActiveSet
    (
    int active
    );
void fbLineDraw
    (
    int x0,
    int y0,
    int x1,
    int y1
    );
#ifdef CBZONE_ANAGLYPH
#define CB_FB_ANAGLYPH_NEAR 0x80
#endif
void fbRectDraw
    (
    int x,
    int y,
    int width,
    int height
    );
void fbCabinetRectRecord
    (
    int x,
    int y,
    int width,
    int height,
    CbFrameRole role,
    int draw_pixels
    );
void cb_fb_set_tanks_remaining
    (
    int count,
    int color,
    int active
    );
void fbRectFill
    (
    int x,
    int y,
    int width,
    int height,
    int color
    );
void cb_fb_xor_rectangle
    (
    int x,
    int y,
    int width,
    int height
    );
void fbCircleDraw
    (
    int x,
    int y,
    int radius
    );
void fbCircleFill
    (
    int x,
    int y,
    int radius
    );
void fbTextDraw
    (
    int x,
    int y,
    const char *pText,
    int length
    );

#endif
