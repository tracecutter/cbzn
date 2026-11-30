/* framebuffer.c - rasterize drawing primitives */

/*
DESCRIPTION
Draws lines, shapes, and text into the selected framebuffer and records
cabinet information for presentation backends.
*/

#include "cpkg.h"
#include "private/render/framebuffer.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "private/render/hershey_simplex.h"

CbFramebuffer cb_framebuffer;
CbFramebuffer cb_framebuffer_left;
static CbFramebuffer *pFbSelected = &cb_framebuffer;

/*
 * Keep the original implementation readable while allowing a stereo build to
 * direct the same drawing primitives at either eye.
 */
#define cb_framebuffer (*pFbSelected)

/*******************************************************************************
*
* fbSelect - select the framebuffer used by drawing operations
*/

void fbSelect
    (
    CbFramebuffer *pFb         /* framebuffer to select */
    )
    {
    pFbSelected = pFb;
    }

typedef struct
    {
    int glyph_width;
    int glyph_height;
    int advance;
    int ascent;
    } TextMetrics;

/*
 * Approximate the X11 bitmap fonts named in c_config.h.  In particular, the
 * 10-pixel "fixed" control font has a six-pixel cell; dashboard geometry was
 * laid out around that width.
 */
static const TextMetrics text_metrics[] = {
        {5, 8, 6, 8},          /* control */
        {7, 11, 9, 11},        /* title */
        {8, 13, 9, 13},        /* general */
        {13, 21, 15, 21} /* game over */
    };
static int current_text_font;

/*******************************************************************************
*
* forget_text_in_rectangle - discard recorded text overlapping a rectangle
*/

LOCAL void forget_text_in_rectangle
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height                 /* rectangle height in pixels */
    )
    {
    int i;
    int right = x + width;
    int bottom = y + height;
    for (i = 0; i < CB_FB_MAX_TEXT_RUNS; ++i)
        {
        CbTextRun *run = &cb_framebuffer.text_runs[i];
        int run_right;
        if (!run->active)
            continue;
        run_right = run->x + run->advance * run->length;
        if (run->x <= right && run_right >= x &&
            run->y - run->ascent <= bottom && run->y >= y)
            run->active = 0;
        }
    }

typedef struct
    {
    char character;
    uint8_t rows[7];
    } Glyph;

/*
 * A deliberately small portable 5x7 font. Lowercase text is rendered as
 * uppercase; the original game used fixed bitmap fonts in the same spirit.
 */
static const Glyph glyphs[] = {
        {' ', {0, 0, 0, 0, 0, 0, 0}},        {'!', {4, 4, 4, 4, 4, 0, 4}},
        {'"', {10, 10, 0, 0, 0, 0, 0}},      {'#', {10, 31, 10, 10, 31, 10, 0}},
        {'%', {17, 2, 4, 8, 17, 0, 0}},      {'&', {12, 18, 12, 21, 18, 13, 0}},
        {'\'', {4, 4, 0, 0, 0, 0, 0}},       {'(', {2, 4, 8, 8, 8, 4, 2}},
        {')', {8, 4, 2, 2, 2, 4, 8}},        {'*', {0, 21, 14, 31, 14, 21, 0}},
        {'+', {0, 4, 4, 31, 4, 4, 0}},       {',', {0, 0, 0, 0, 0, 4, 8}},
        {'-', {0, 0, 0, 31, 0, 0, 0}},       {'.', {0, 0, 0, 0, 0, 0, 4}},
        {'/', {1, 2, 4, 8, 16, 0, 0}},       {'0', {14, 17, 19, 21, 25, 17, 14}},
        {'1', {4, 12, 4, 4, 4, 4, 14}},      {'2', {14, 17, 1, 2, 4, 8, 31}},
        {'3', {30, 1, 1, 14, 1, 1, 30}},     {'4', {2, 6, 10, 18, 31, 2, 2}},
        {'5', {31, 16, 16, 30, 1, 1, 30}},   {'6', {14, 16, 16, 30, 17, 17, 14}},
        {'7', {31, 1, 2, 4, 8, 8, 8}},       {'8', {14, 17, 17, 14, 17, 17, 14}},
        {'9', {14, 17, 17, 15, 1, 1, 14}},   {':', {0, 4, 0, 0, 4, 0, 0}},
        {';', {0, 4, 0, 0, 4, 4, 8}},        {'<', {2, 4, 8, 16, 8, 4, 2}},
        {'=', {0, 0, 31, 0, 31, 0, 0}},      {'>', {8, 4, 2, 1, 2, 4, 8}},
        {'?', {14, 17, 1, 2, 4, 0, 4}},      {'@', {14, 17, 23, 21, 23, 16, 14}},
        {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}},
        {'C', {14, 17, 16, 16, 16, 17, 14}}, {'D', {30, 17, 17, 17, 17, 17, 30}},
        {'E', {31, 16, 16, 30, 16, 16, 31}}, {'F', {31, 16, 16, 30, 16, 16, 16}},
        {'G', {14, 17, 16, 23, 17, 17, 15}}, {'H', {17, 17, 17, 31, 17, 17, 17}},
        {'I', {14, 4, 4, 4, 4, 4, 14}},      {'J', {7, 2, 2, 2, 2, 18, 12}},
        {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
        {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 25, 21, 19, 17, 17, 17}},
        {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}},
        {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
        {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},
        {'U', {17, 17, 17, 17, 17, 17, 14}}, {'V', {17, 17, 17, 17, 17, 10, 4}},
        {'W', {17, 17, 17, 21, 21, 21, 10}}, {'X', {17, 17, 10, 4, 10, 17, 17}},
        {'Y', {17, 17, 10, 4, 4, 4, 4}},     {'Z', {31, 1, 2, 4, 8, 16, 31}},
        {'[', {14, 8, 8, 8, 8, 8, 14}},      {'\\', {16, 8, 4, 2, 1, 0, 0}},
        {']', {14, 2, 2, 2, 2, 2, 14}},      {'_', {0, 0, 0, 0, 0, 0, 31}}
    };

/*******************************************************************************
*
* in_clip - check whether a pixel can be drawn
*
* RETURNS: 1 for a pixel inside the framebuffer and active clip, otherwise 0.
*/

LOCAL int in_clip
    (
    int x,                     /* pixel x coordinate */
    int y                      /* pixel y coordinate */
    )
    {
    if (x < 0 || x >= CB_FB_WIDTH || y < 0 || y >= CB_FB_HEIGHT)
        return 0;
    if (!cb_framebuffer.clip_active)
        return 1;
    return x >= cb_framebuffer.clip_x && y >= cb_framebuffer.clip_y &&
           x < cb_framebuffer.clip_x + cb_framebuffer.clip_width &&
           y < cb_framebuffer.clip_y + cb_framebuffer.clip_height;
    }

/*******************************************************************************
*
* plot - write a pixel if it lies inside the clip
*/

LOCAL void plot
    (
    int x,                     /* pixel x coordinate */
    int y                      /* pixel y coordinate */
    )
    {
    if (in_clip(x, y))
        cb_framebuffer.pixels[y][x] = (uint8_t)cb_framebuffer.draw_color;
    }

/*******************************************************************************
*
* glyph_for - look up a bitmap text glyph
*
* RETURNS: The glyph rows, or the fallback glyph rows.
*/

LOCAL const uint8_t *glyph_for
    (
    char character             /* character to look up */
    )
    {
    size_t i;
    character = (char)toupper((unsigned char)character);
    for (i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); ++i)
        if (glyphs[i].character == character)
            return glyphs[i].rows;
    return glyphs[31].rows;    /* question mark */
    }

/*******************************************************************************
*
* hershey_for - look up a vector text glyph
*
* RETURNS: The glyph description, or NULL outside the supported character range.
*/

LOCAL const char *hershey_for
    (
    char character             /* character to look up */
    )
    {
    unsigned char value = (unsigned char)toupper((unsigned char)character);
    return value >= 32 && value <= 127 ? cb_hershey_simplex[value - 32] : NULL;
    }

/*******************************************************************************
*
* fbClear - clear the pixel buffer of the selected framebuffer
*/

void fbClear
    (
    void
    )
    {
    memset(cb_framebuffer.pixels, 0, sizeof(cb_framebuffer.pixels));
    }

/*******************************************************************************
*
* fbDrawColorSet - set the drawing color
*/

void fbDrawColorSet
    (
    int color                  /* framebuffer color index */
    )
    {
    cb_framebuffer.draw_color = color;
    }
/*******************************************************************************
*
* fbTextColorSet - set the text color
*/

void fbTextColorSet
    (
    int color                  /* framebuffer color index */
    )
    {
    cb_framebuffer.text_color = color;
    }
/*******************************************************************************
*
* cb_fb_set_text_font - select the font used for drawing text
*/

void cb_fb_set_text_font
    (
    int font                   /* framebuffer font identifier */
    )
    {
    if (font >= 0 &&
        font < (int)(sizeof(text_metrics) / sizeof(text_metrics[0])))
        current_text_font = font;
    }

/*******************************************************************************
*
* fbClipRectSet - set the drawing clip rectangle
*/

void fbClipRectSet
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height                 /* rectangle height in pixels */
    )
    {
    cb_framebuffer.clip_x = x;
    cb_framebuffer.clip_y = y;
    cb_framebuffer.clip_width = width;
    cb_framebuffer.clip_height = height;
    }

/*******************************************************************************
*
* fbClipActiveSet - enable or disable clip rectangle enforcement
*/

void fbClipActiveSet
    (
    int active                 /* nonzero to enable the clip */
    )
    {
    cb_framebuffer.clip_active = active;
    }

/*******************************************************************************
*
* fbLineDraw - rasterize a line between two points
*/

void fbLineDraw
    (
    int x0,                    /* start x coordinate */
    int y0,                    /* start y coordinate */
    int x1,                    /* end x coordinate */
    int y1                     /* end y coordinate */
    )
    {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;)
        {
        int twice;
        plot(x0, y0);
        if (x0 == x1 && y0 == y1)
            break;
        twice = 2 * error;
        if (twice >= dy)
            {
            error += dy;
            x0 += sx;
            }
        if (twice <= dx)
            {
            error += dx;
            y0 += sy;
            }
        }
    }

/*******************************************************************************
*
* fbRectDraw - draw a rectangle outline
*/

void fbRectDraw
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height                 /* rectangle height in pixels */
    )
    {
    fbLineDraw(x, y, x + width, y);
    fbLineDraw(x + width, y, x + width, y + height);
    fbLineDraw(x + width, y + height, x, y + height);
    fbLineDraw(x, y + height, x, y);
    }

/*******************************************************************************
*
* fbCabinetRectRecord - record a cabinet rectangle and optionally rasterize it
*/

void fbCabinetRectRecord
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height,                /* rectangle height in pixels */
    CbFrameRole role,          /* cabinet role of the rectangle */
    int draw_pixels            /* nonzero to draw the outline in the pixel buffer */
    )
    {
    int i;
    for (i = 0; i < cb_framebuffer.frame_rect_count; ++i)
        {
        CbFrameRect *pRect = &cb_framebuffer.frame_rects[i];
        if (pRect->x == x && pRect->y == y && pRect->width == width &&
            pRect->height == height && pRect->role == role)
            break;
        }
    if (i == cb_framebuffer.frame_rect_count && i < CB_FB_MAX_FRAME_RECTS)
        {
        CbFrameRect *pRect = &cb_framebuffer.frame_rects[i];
        pRect->x = x;
        pRect->y = y;
        pRect->width = width;
        pRect->height = height;
        pRect->color = cb_framebuffer.draw_color;
        pRect->role = role;
        cb_framebuffer.frame_rect_count++;
        }
    if (draw_pixels)
        fbRectDraw(x, y, width, height);
    }

/*******************************************************************************
*
* cb_fb_set_tanks_remaining - record the state of the remaining tank indicators
*/

void cb_fb_set_tanks_remaining
    (
    int count,                 /* remaining tank count */
    int color,                 /* indicator color */
    int active                 /* whether to enable the indicators */
    )
    {
    cb_framebuffer.tanks_remaining = count;
    cb_framebuffer.tanks_remaining_color = color;
    cb_framebuffer.tanks_remaining_active = active;
    }

/*******************************************************************************
*
* fbRectFill - fill a rectangle with the supplied color
*/

void fbRectFill
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height,                /* rectangle height in pixels */
    int color                  /* fill color index */
    )
    {
    int old = cb_framebuffer.draw_color;
    int iy;
    if (!color)
        forget_text_in_rectangle(x, y, width, height);
    cb_framebuffer.draw_color = color;
    for (iy = y; iy <= y + height; ++iy)
        fbLineDraw(x, iy, x + width, iy);
    cb_framebuffer.draw_color = old;
    }

/*******************************************************************************
*
* cb_fb_xor_rectangle - toggle pixels inside a rectangle
*/

void cb_fb_xor_rectangle
    (
    int x,                     /* left edge */
    int y,                     /* top edge */
    int width,                 /* rectangle width in pixels */
    int height                 /* rectangle height in pixels */
    )
    {
    int ix, iy;
    for (iy = y; iy <= y + height; ++iy)
        for (ix = x; ix <= x + width; ++ix)
            if (in_clip(ix, iy))
                cb_framebuffer.pixels[iy][ix] =
                    cb_framebuffer.pixels[iy][ix]
                        ? 0
                        : (uint8_t)cb_framebuffer.draw_color;
    }

/*******************************************************************************
*
* fbCircleDraw - draw a circle outline
*/

void fbCircleDraw
    (
    int cx,                    /* center x coordinate */
    int cy,                    /* center y coordinate */
    int radius                 /* radius in pixels */
    )
    {
    int x = radius, y = 0, error = 0;
    while (x >= y)
        {
        plot(cx + x, cy + y);
        plot(cx + y, cy + x);
        plot(cx - y, cy + x);
        plot(cx - x, cy + y);
        plot(cx - x, cy - y);
        plot(cx - y, cy - x);
        plot(cx + y, cy - x);
        plot(cx + x, cy - y);
        if (error <= 0)
            error += 2 * ++y + 1;
        if (error > 0)
            error -= 2 * --x + 1;
        }
    }

/*******************************************************************************
*
* fbCircleFill - draw a filled circle
*/

void fbCircleFill
    (
    int cx,                    /* center x coordinate */
    int cy,                    /* center y coordinate */
    int radius                 /* radius in pixels */
    )
    {
    int y;
    for (y = -radius; y <= radius; ++y)
        {
        int half = (int)sqrt((double)radius * radius - (double)y * y);
        fbLineDraw(cx - half, cy + y, cx + half, cy + y);
        }
    }

/*******************************************************************************
*
* fbTextDraw - render text and record it for presentation
*/

void fbTextDraw
    (
    int x,                     /* text origin x coordinate */
    int y,                     /* text origin y coordinate */
    const char *pText,         /* text to draw */
    int length                 /* number of characters to read */
    )
    {
    const TextMetrics *pMetrics = &text_metrics[current_text_font];
    int i, row, col, slot = -1;
    int old = cb_framebuffer.draw_color;
    cb_framebuffer.draw_color = cb_framebuffer.text_color;
    for (i = 0; i < length; ++i)
        {
        const uint8_t *pGlyph = glyph_for(pText[i]);
        const char *pStroke = hershey_for(pText[i]);
        int left = x + i * pMetrics->advance;
        int top = y - pMetrics->ascent;
        fbRectFill(left, top, pMetrics->advance - 1, pMetrics->ascent, 0);
        cb_framebuffer.draw_color = cb_framebuffer.text_color;
        if (pStroke)
            {
            int bearing_left = pStroke[0] - 'R';
            int bearing_right = pStroke[1] - 'R';
            int previous_x = 0, previous_y = 0, pen_down = 0;
            pStroke += 2;
            while (*pStroke)
                {
                int point_x, point_y;
                if (pStroke[0] == ' ' && pStroke[1] == 'R')
                    {
                    pen_down = 0;
                    pStroke += 2;
                    continue;
                    }
                point_x = left + (pStroke[0] - 'R' - bearing_left) *
                          (pMetrics->glyph_width - 1) /
                          (bearing_right - bearing_left);
                point_y = top + (pStroke[1] - 'R' + 12) *
                          (pMetrics->glyph_height - 1) / 21;
                if (pen_down)
                    fbLineDraw(previous_x, previous_y, point_x, point_y);
                previous_x = point_x;
                previous_y = point_y;
                pen_down = 1;
                pStroke += 2;
                }
            }
        else
            {
            for (row = 0; row < pMetrics->glyph_height; ++row)
                {
                int source_row = row * 7 / pMetrics->glyph_height;
                for (col = 0; col < pMetrics->glyph_width; ++col)
                    {
                    int source_col = col * 5 / pMetrics->glyph_width;
                    if (pGlyph[source_row] & (1u << (4 - source_col)))
                        plot(left + col, top + row);
                    }
                }
            }
        }
    if (length > CB_FB_MAX_TEXT_LENGTH)
        length = CB_FB_MAX_TEXT_LENGTH;
    for (i = 0; i < CB_FB_MAX_TEXT_RUNS; ++i)
        {
        if (cb_framebuffer.text_runs[i].active &&
            cb_framebuffer.text_runs[i].x == x &&
            cb_framebuffer.text_runs[i].y == y)
            {
            slot = i;
            break;
            }
        if (slot < 0 && !cb_framebuffer.text_runs[i].active)
            slot = i;
        }
    if (slot >= 0)
        {
        CbTextRun *run = &cb_framebuffer.text_runs[slot];
        run->active = 1;
        run->x = x;
        run->y = y;
        run->advance = pMetrics->advance;
        run->ascent = pMetrics->ascent;
        run->color = cb_framebuffer.text_color;
        run->length = length;
        memcpy(run->text, pText, (size_t)length);
        }
    cb_framebuffer.draw_color = old;
    }
