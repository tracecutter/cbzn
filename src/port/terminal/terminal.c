/* terminal.c - provide terminal presentation and input */

/*
DESCRIPTION [[guide.ports.terminal]]
The terminal port samples the framebuffer into Unicode Braille cells and
sends cells that changed. It recalculates sample boundaries on resize and
letterboxes the view to preserve its aspect ratio. A UTF-8 terminal of
120 columns by 42 rows gives a good level of detail.

The terminal infers tread release when key autorepeat stops. X centers
the controls immediately, and Control-L requests a redraw. The terminal
port has no audio output.
*/

#include "cpkg.h"
#include "private/port/presentation.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "private/render/colors.h"
#include "private/port/services.h"

#define MAX_COLS 320
#define MAX_ROWS 160
#define OUTPUT_CAPACITY (2 * 1024 * 1024)
#define TREAD_INITIAL_HOLD_US 600000
#define TREAD_REPEAT_HOLD_US 140000
#define TREAD_REPEAT_GAP_US 300000
IMPORT int paused;

static struct termios saved_termios;
static int saved_flags;
static int saved_stdout_flags;
static int terminal_active;
static int cols = 120, rows = 42;
static int canvas_cols = 120, canvas_rows = 42;
static int canvas_left, canvas_top;
static int control_x = 500, control_y = 355;
static int pending_key = -1;
static int resize_pending = 1;
static unsigned char old_glyph[MAX_ROWS][MAX_COLS];
static unsigned char old_color[MAX_ROWS][MAX_COLS];
static unsigned char old_ascii[MAX_ROWS][MAX_COLS];
static unsigned char new_glyph[MAX_ROWS][MAX_COLS];
static unsigned char new_color[MAX_ROWS][MAX_COLS];
static unsigned char new_ascii[MAX_ROWS][MAX_COLS];
static int sample_x[MAX_COLS * 2 + 1];
static int sample_y[MAX_ROWS * 4 + 1];
static char output_buffer[OUTPUT_CAPACITY];
static size_t output_length;
static size_t output_offset;
static int left_tread;
static int right_tread;
static int audio_enabled = 1;
static int digital_controls;
static CbTime left_tread_deadline;
static CbTime right_tread_deadline;
static CbTime left_tread_last_key;
static CbTime right_tread_last_key;

/*******************************************************************************
*
* press_tread - record a terminal tread key press
*/

LOCAL void press_tread
    (
    int *tread,                /* tread direction to update */
    CbTime *deadline,          /* tread release deadline to update */
    CbTime *last_key,          /* last key timestamp to update */
    int direction,             /* requested tread direction */
    CbTime now                 /* current monotonic time */
    )
    {
    CbTime hold = *last_key && now - *last_key < TREAD_REPEAT_GAP_US
                      ? TREAD_REPEAT_HOLD_US
                      : TREAD_INITIAL_HOLD_US;
    *tread = direction;
    *last_key = now;
    *deadline = now + hold;
    digital_controls = 1;
    }

/*******************************************************************************
*
* flush_pending_output - write buffered frame output to the terminal
*/

LOCAL void flush_pending_output
    (
    void
    )
    {
    while (output_offset < output_length)
        {
        ssize_t written = write(STDOUT_FILENO, output_buffer + output_offset,
                                output_length - output_offset);
        if (written > 0)
            output_offset += (size_t)written;
        else if (written < 0 && errno == EINTR)
            continue;
        else
            return;
        }
    output_length = output_offset = 0;
    }

/*******************************************************************************
*
* output_append - append bytes to the terminal output buffer
*/

LOCAL void output_append
    (
    const char *data,          /* bytes to append */
    size_t length              /* number of bytes to append */
    )
    {
    size_t available = OUTPUT_CAPACITY - output_length;
    if (length > available)
        length = available;
    memcpy(output_buffer + output_length, data, length);
    output_length += length;
    }

/*******************************************************************************
*
* output_printf - format and append terminal output
*/

LOCAL void output_printf
    (
    const char *format,        /* printf format string */
    ...                        /* values referenced by the format string */
    )
    {
    va_list arguments;
    int length;
    if (output_length >= OUTPUT_CAPACITY)
        return;
    va_start(arguments, format);
    length = vsnprintf(output_buffer + output_length,
                       OUTPUT_CAPACITY - output_length, format, arguments);
    va_end(arguments);
    if (length > 0)
        {
        size_t appended = (size_t)length;
        if (appended > OUTPUT_CAPACITY - output_length)
            appended = OUTPUT_CAPACITY - output_length;
        output_length += appended;
        }
    }

/*******************************************************************************
*
* restore_terminal - restore terminal settings on exit
*/

LOCAL void restore_terminal
    (
    void
    )
    {
    if (!terminal_active)
        return;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_termios);
    fcntl(STDIN_FILENO, F_SETFL, saved_flags);
    fcntl(STDOUT_FILENO, F_SETFL, saved_stdout_flags);
    flush_pending_output();
    fputs("\033[0m\033[?7h\033[?25h\033[?1049l", stdout);
    fflush(stdout);
    terminal_active = 0;
    }

/*******************************************************************************
*
* update_size - refresh the cached terminal dimensions
*
* RETURNS: 1 when the cached dimensions are refreshed, otherwise 0.
*/

LOCAL int update_size
    (
    void
    )
    {
    struct winsize size;
    int i, new_cols, new_rows;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) < 0 || !size.ws_col ||
        !size.ws_row)
        return 0;
    new_cols = size.ws_col > MAX_COLS ? MAX_COLS : size.ws_col;
    new_rows = size.ws_row > MAX_ROWS ? MAX_ROWS : size.ws_row;
    if (new_cols == cols && new_rows == rows && !resize_pending)
        return 0;
    cols = new_cols;
    rows = new_rows;
    canvas_cols = cols;
    canvas_rows = rows;
    if (canvas_cols * CB_FB_HEIGHT > canvas_rows * CB_FB_WIDTH * 2)
        canvas_cols = canvas_rows * CB_FB_WIDTH * 2 / CB_FB_HEIGHT;
    else
        canvas_rows = canvas_cols * CB_FB_HEIGHT / (CB_FB_WIDTH * 2);
    if (canvas_cols < 1)
        canvas_cols = 1;
    if (canvas_rows < 1)
        canvas_rows = 1;
    canvas_left = (cols - canvas_cols) / 2;
    canvas_top = (rows - canvas_rows) / 2;
    for (i = 0; i <= canvas_cols * 2; ++i)
        sample_x[i] = i * CB_FB_WIDTH / (canvas_cols * 2);
    for (i = 0; i <= canvas_rows * 4; ++i)
        sample_y[i] = i * CB_FB_HEIGHT / (canvas_rows * 4);
    memset(old_glyph, 0xff, sizeof(old_glyph));
    memset(old_color, 0xff, sizeof(old_color));
    memset(old_ascii, 0xff, sizeof(old_ascii));
    resize_pending = 1;
    return 1;
    }

/*******************************************************************************
*
* ansi_color - translate a framebuffer color into an ANSI foreground code
*
* RETURNS: The ANSI foreground color code.
*/

LOCAL int ansi_color
    (
    int value                  /* framebuffer color index */
    )
    {
    static const int colors[MAX_COLORS] = {30, 96, 96, 96, 96, 97, 90,
                                           97, 91, 91, 91, 92, 92, 92,
                                           91, 95, 93, 93, 93};
    return value ? colors[(value - 1) % MAX_COLORS] : 30;
    }

/*******************************************************************************
*
* emit_glyph - append the terminal encoding of a frame glyph
*/

LOCAL void emit_glyph
    (
    unsigned char glyph        /* frame glyph to encode */
    )
    {
    unsigned int codepoint = 0x2800u + glyph;
    char bytes[3];
    if (!glyph)
        {
        output_append(" ", 1);
        return;
        }
    bytes[0] = (char)(0xe0 | ((codepoint >> 12) & 0x0f));
    bytes[1] = (char)(0x80 | ((codepoint >> 6) & 0x3f));
    bytes[2] = (char)(0x80 | (codepoint & 0x3f));
    output_append(bytes, sizeof(bytes));
    }

/*******************************************************************************
*
* pixel_in_region - find a nonzero framebuffer pixel inside a region
*
* RETURNS: The first nonzero pixel value, or 0 when the region is empty.
*/

LOCAL int pixel_in_region
    (
    const CbFramebuffer *fb,   /* source framebuffer */
    int x0,                    /* left edge */
    int y0,                    /* top edge */
    int x1,                    /* right edge */
    int y1                     /* bottom edge */
    )
    {
    int x, y;
    for (y = y0; y < y1; ++y)
        for (x = x0; x < x1; ++x)
            if (fb->pixels[y][x])
                return fb->pixels[y][x];
    return 0;
    }

/*******************************************************************************
*
* put_frame_character - store a glyph and its color in the terminal frame
*/

LOCAL void put_frame_character
    (
    int row,                   /* terminal row */
    int col,                   /* terminal column */
    int character,             /* glyph to store */
    int color                  /* glyph color */
    )
    {
    if (row < 0 || row >= rows || col < 0 || col >= cols)
        return;
    new_glyph[row][col] = (unsigned char)character;
    new_color[row][col] = (unsigned char)color;
    new_ascii[row][col] = 1;
    }

/*******************************************************************************
*
* overlay_frame_rectangle - overlay a recorded cabinet rectangle on the terminal frame
*/

LOCAL void overlay_frame_rectangle
    (
    const CbFramebuffer *fb,   /* source framebuffer */
    const CbFrameRect *rect    /* recorded cabinet rectangle */
    )
    {
    int left =
        canvas_left + (rect->x * canvas_cols + CB_FB_WIDTH / 2) / CB_FB_WIDTH;
    int right =
        canvas_left +
        ((rect->x + rect->width) * canvas_cols + CB_FB_WIDTH / 2) / CB_FB_WIDTH;
    int top =
        canvas_top + (rect->y * canvas_rows + CB_FB_HEIGHT / 2) / CB_FB_HEIGHT;
    int bottom = canvas_top +
                 ((rect->y + rect->height) * canvas_rows + CB_FB_HEIGHT / 2) /
                 CB_FB_HEIGHT;
    int horizontal = rect->role == CB_FRAME_MAJOR ? '=' : '-';
    int row, col;

    /*
     * Below this width the dashboard labels themselves are still useful, but
     * three bordered control boxes cannot remain distinct.
     */
    if (rect->role == CB_FRAME_MINOR && canvas_cols < 100)
        return;

    /*
     * Minor dashboard boxes are laid out around their semantic characters,
     * not their downsampled pixel dimensions.  This guarantees one cell of
     * breathing room even when a seven-character label occupies more columns
     * than its original 55-pixel box would after scaling.
     */
    if (rect->role == CB_FRAME_MINOR)
        {
        int found_text = 0;
        for (row = 0; row < CB_FB_MAX_TEXT_RUNS; ++row)
            {
            const CbTextRun *run = &fb->text_runs[row];
            int text_col, text_row, text_right;
            if (!run->active || run->x < rect->x ||
                run->x > rect->x + rect->width || run->y < rect->y ||
                run->y > rect->y + rect->height)
                continue;
            text_col = canvas_left + run->x * canvas_cols / CB_FB_WIDTH;
            text_row = canvas_top +
                       (run->y - run->ascent / 2) * canvas_rows / CB_FB_HEIGHT;
            text_right = text_col + run->length - 1;
            if (!found_text)
                {
                left = text_col - 1;
                right = text_right + 1;
                top = text_row - 1;
                bottom = text_row + 1;
                found_text = 1;
                }
            else
                {
                if (text_col - 1 < left)
                    left = text_col - 1;
                if (text_right + 1 > right)
                    right = text_right + 1;
                if (text_row - 1 < top)
                    top = text_row - 1;
                if (text_row + 1 > bottom)
                    bottom = text_row + 1;
                }
            }
        }

    if (right >= canvas_left + canvas_cols)
        right = canvas_left + canvas_cols - 1;
    if (bottom >= canvas_top + canvas_rows)
        bottom = canvas_top + canvas_rows - 1;
    if (right < left || bottom < top)
        return;

    for (col = left + 1; col < right; ++col)
        {
        put_frame_character(top, col, horizontal, rect->color);
        put_frame_character(bottom, col, horizontal, rect->color);
        }
    for (row = top + 1; row < bottom; ++row)
        {
        put_frame_character(row, left, '|', rect->color);
        put_frame_character(row, right, '|', rect->color);
        }
    put_frame_character(top, left, '+', rect->color);
    put_frame_character(top, right, '+', rect->color);
    put_frame_character(bottom, left, '+', rect->color);
    put_frame_character(bottom, right, '+', rect->color);
    }

/*******************************************************************************
*
* cb_backend_start - initialize terminal presentation and input
*
* RETURNS: 1 on success, otherwise 0.
*/

int cb_backend_start
    (
    void
    )
    {
    struct termios raw;
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
        return 0;
    if (tcgetattr(STDIN_FILENO, &saved_termios) < 0)
        return 0;
    raw = saved_termios;
    raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
        return 0;
    saved_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, saved_flags | O_NONBLOCK);
    terminal_active = 1;
    atexit(restore_terminal);
    setvbuf(stdout, NULL, _IOFBF, 65536);
    update_size();
    fputs("\033[?1049h\033[?7l\033[2J\033[H\033[?25l", stdout);
    fflush(stdout);
    saved_stdout_flags = fcntl(STDOUT_FILENO, F_GETFL, 0);
    fcntl(STDOUT_FILENO, F_SETFL, saved_stdout_flags | O_NONBLOCK);
    return 1;
    }

/*******************************************************************************
*
* cb_backend_frame_style - report the terminal cabinet frame style
*
* RETURNS: CB_FRAME_SEMANTIC.
*/

CbFrameStyle cb_backend_frame_style
    (
    void
    )
    {
    return CB_FRAME_SEMANTIC;
    }

/*******************************************************************************
*
* cb_backend_present - convert a framebuffer into terminal output
*/

void cb_backend_present
    (
    const CbFramebuffer *fb    /* framebuffer to present */
    )
    {
    static const unsigned char bits[4][2] = {
            {1, 8}, {2, 16}, {4, 32}, {64, 128}
        };
    int row, col, dx, dy, current_color = -1;
    flush_pending_output();
    if (output_length)
        return;                /* terminal is behind; preserve input latency */
    update_size();
    output_append("\033[?2026h", 8);
    if (resize_pending)
        {
        output_append("\033[2J", 4);
        resize_pending = 0;
        }
    /*
     * Build the terminal image before writing anything.  This keeps terminal
     * I/O out of the relatively expensive framebuffer sampling loop.
     */
    for (row = 0; row < rows; ++row)
        for (col = 0; col < cols; ++col)
            {
            unsigned char glyph = 0, color = 0;
            if (row >= canvas_top && row < canvas_top + canvas_rows &&
                col >= canvas_left && col < canvas_left + canvas_cols)
                {
                int local_col = col - canvas_left;
                int local_row = row - canvas_top;
                for (dy = 0; dy < 4; ++dy)
                    for (dx = 0; dx < 2; ++dx)
                        {
                        int dot_x = local_col * 2 + dx;
                        int dot_y = local_row * 4 + dy;
                        int x0 = sample_x[dot_x];
                        int x1 = sample_x[dot_x + 1];
                        int y0 = sample_y[dot_y];
                        int y1 = sample_y[dot_y + 1];
                        int value;
                        if (x1 <= x0)
                            x1 = x0 + 1;
                        if (y1 <= y0)
                            y1 = y0 + 1;
                        value = pixel_in_region(fb, x0, y0, x1, y1);
                        if (value)
                            {
                            glyph |= bits[dy][dx];
                            if (!color)
                                color = (unsigned char)value;
                            }
                        }
                }
            new_glyph[row][col] = glyph;
            new_color[row][col] = color;
            new_ascii[row][col] = 0;
            }

    /*
     * Text remains semantic in the shared framebuffer.  Overlay the original
     * characters instead of asking a terminal to display sampled font pixels.
     */
    for (row = 0; row < CB_FB_MAX_TEXT_RUNS; ++row)
        {
        const CbTextRun *run = &fb->text_runs[row];
        int text_row, text_col, first_row, last_row, first_col, last_col, i, j;
        if (!run->active)
            continue;
        text_col = canvas_left + run->x * canvas_cols / CB_FB_WIDTH;
        text_row = canvas_top +
                   (run->y - run->ascent / 2) * canvas_rows / CB_FB_HEIGHT;

        /*
         * Remove the raster fallback glyphs from every Braille cell touched by
         * this text run.  Rounding outward matters: a partial edge cell is where
         * the otherwise mysterious dots beside labels came from.
         */
        first_col = canvas_left + run->x * canvas_cols / CB_FB_WIDTH;
        last_col = canvas_left +
                   ((run->x + run->advance * run->length) * canvas_cols +
                    CB_FB_WIDTH - 1) /
                   CB_FB_WIDTH -
                   1;
        first_row =
            canvas_top + (run->y - run->ascent) * canvas_rows / CB_FB_HEIGHT;
        last_row =
            canvas_top +
            ((run->y + 1) * canvas_rows + CB_FB_HEIGHT - 1) / CB_FB_HEIGHT - 1;
        for (j = first_row; j <= last_row; ++j)
            for (i = first_col; i <= last_col; ++i)
                if (j >= 0 && j < rows && i >= 0 && i < cols)
                    {
                    new_glyph[j][i] = 0;
                    new_color[j][i] = 0;
                    new_ascii[j][i] = 0;
                    }

        if (text_row < 0 || text_row >= rows)
            continue;
        for (i = 0; i < run->length && text_col + i < cols; ++i)
            {
            if (text_col + i < 0)
                continue;
            new_glyph[text_row][text_col + i] = (unsigned char)run->text[i];
            new_color[text_row][text_col + i] = (unsigned char)run->color;
            new_ascii[text_row][text_col + i] = 1;
            }
        }

    /*
     * Apply semantic chrome after text has removed its raster fallback.  The
     * minor rectangles were sized around the text rows, so this restores their
     * borders without overwriting their labels.
     */
    for (row = 0; row < fb->frame_rect_count; ++row)
        overlay_frame_rectangle(fb, &fb->frame_rects[row]);

    if (fb->tanks_remaining_active)
        {
        int label_col = canvas_left + 700 * canvas_cols / CB_FB_WIDTH;
        int label_row = canvas_top + 490 * canvas_rows / CB_FB_HEIGHT;
        int i;
        if (canvas_cols >= 100 && label_row + 2 < rows)
            {
            char hull[] = "[_0_]  ";
            static const char *tank[] = {" ___   ", "/___\\=="};
            hull[2] =
                (char)('0' +
                       (fb->tanks_remaining > 9 ? 9 : fb->tanks_remaining));
            for (i = 0; tank[0][i]; ++i)
                put_frame_character(label_row, label_col + i, tank[0][i],
                                    fb->tanks_remaining_color);
            for (i = 0; tank[1][i]; ++i)
                put_frame_character(label_row + 1, label_col + i, tank[1][i],
                                    fb->tanks_remaining_color);
            for (i = 0; hull[i]; ++i)
                put_frame_character(label_row + 2, label_col + i, hull[i],
                                    fb->tanks_remaining_color);
            }
        else
            {
            char label[16];
            int length =
                snprintf(label, sizeof(label), "TANKS %d", fb->tanks_remaining);
            for (i = 0; i < length; ++i)
                put_frame_character(label_row, label_col + i, label[i],
                                    fb->tanks_remaining_color);
            }
        }

    /*
     * Emit contiguous runs rather than positioning the cursor for every cell.
     * A full redraw now needs one cursor move per row instead of rows*columns.
     */
    for (row = 0; row < rows; ++row)
        {
        col = 0;
        while (col < cols)
            {
            int start;
            while (col < cols && old_glyph[row][col] == new_glyph[row][col] &&
                   old_color[row][col] == new_color[row][col] &&
                   old_ascii[row][col] == new_ascii[row][col])
                ++col;
            if (col == cols)
                break;
            start = col;
            while (col < cols && (old_glyph[row][col] != new_glyph[row][col] ||
                                  old_color[row][col] != new_color[row][col] ||
                                  old_ascii[row][col] != new_ascii[row][col]))
                ++col;
            output_printf("\033[%d;%dH", row + 1, start + 1);
            while (start < col)
                {
                if (current_color != new_color[row][start])
                    {
                    output_printf("\033[%dm",
                                  ansi_color(new_color[row][start]));
                    current_color = new_color[row][start];
                    }
                if (new_ascii[row][start])
                    output_append((const char *)&new_glyph[row][start], 1);
                else
                    emit_glyph(new_glyph[row][start]);
                old_glyph[row][start] = new_glyph[row][start];
                old_color[row][start] = new_color[row][start];
                old_ascii[row][start] = new_ascii[row][start];
                ++start;
                }
            }
        }
    output_append("\033[0m\033[?2026l", 12);
    flush_pending_output();
    }

/*******************************************************************************
*
* read_key - read and decode pending terminal input
*
* RETURNS: A key code, or -1 when input is unavailable.
*/

LOCAL int read_key
    (
    void
    )
    {
    static int escape_state;
    unsigned char key;
    while (read(STDIN_FILENO, &key, 1) == 1)
        {
        if (!escape_state)
            {
            if (key == 27)
                {
                escape_state = 1;
                continue;
                }
            return key;
            }
        if (escape_state == 1)
            {
            if (key == '[')
                {
                escape_state = 2;
                continue;
                }
            escape_state = 0;
            return key;
            }
        escape_state = 0;
        return key >= 'A' && key <= 'D' ? 0x100 + key : key;
        }
    return -1;
    }

/*******************************************************************************
*
* cb_backend_poll - poll terminal input and update the joystick position
*
* RETURNS: Nonzero when a key event was reported, otherwise zero.
*/

int cb_backend_poll
    (
    char *key,                 /* output key for a reported event */
    int *x,                    /* output joystick x coordinate */
    int *y                     /* output joystick y coordinate */
    )
    {
    int input;
    int event_found = 0;
    char event_key = 0;
    CbTime now = cb_os_now_us();
    update_size();
    if (left_tread && now >= left_tread_deadline)
        left_tread = 0;
    if (right_tread && now >= right_tread_deadline)
        right_tread = 0;
    if (pending_key >= 0)
        {
        event_key = (char)pending_key;
        event_found = 1;
        pending_key = -1;
        }
    while ((input = read_key()) >= 0)
        switch (input)
        {
        case 0x141:
            left_tread = right_tread = digital_controls = 0;
            control_y -= 22;
            break;
        case 0x142:
        case 'j':
        case 'J':
            left_tread = right_tread = digital_controls = 0;
            control_y += 22;
            break;
        case 0x143:
        case 'l':
        case 'L':
            left_tread = right_tread = digital_controls = 0;
            control_x += 22;
            break;
        case 0x144:
        case 'h':
        case 'H':
            left_tread = right_tread = digital_controls = 0;
            control_x -= 22;
            break;
        case 'r':
        case 'R':
            press_tread(&left_tread, &left_tread_deadline, &left_tread_last_key,
                        1, now);
            break;
        case 'f':
        case 'F':
            press_tread(&left_tread, &left_tread_deadline, &left_tread_last_key,
                        -1, now);
            break;
        case 'o':
        case 'O':
            press_tread(&right_tread, &right_tread_deadline,
                        &right_tread_last_key, 1, now);
            break;
        case 'k':
        case 'K':
            press_tread(&right_tread, &right_tread_deadline,
                        &right_tread_last_key, -1, now);
            break;
        case 'x':
        case 'X':
            left_tread = right_tread = digital_controls = 0;
            control_x = 500;
            control_y = 355;
            event_key = 'b';
            event_found = 1;
            pending_key = 'B';
            break;
        case 'g':
        case 'G':
            event_key = 'c';
            event_found = 1;
            pending_key = 'C';
            break;
        case ' ':
            event_key = 'a';
            event_found = 1;
            pending_key = 'A';
            break;
        case 'p':
        case 'P':
            paused = !paused;
            break;
        case '\f':
            event_key = 'R';
            event_found = 1;
            break;
        case 'q':
        case 'Q':
            event_key = 'Q';
            event_found = 1;
            break;
        default:
            break;
        }
    if (digital_controls)
        {
        control_x = 500 + (right_tread - left_tread) * 110;
        control_y = 355 - (right_tread + left_tread) * 110;
        }
    if (control_x < 260)
        control_x = 260;
    if (control_x > 740)
        control_x = 740;
    if (control_y < 135)
        control_y = 135;
    if (control_y > 575)
        control_y = 575;
    *x = control_x;
    *y = control_y;
    if (event_found && key)
        *key = event_key;
    return event_found;
    }

/*******************************************************************************
*
* cb_backend_set_position - set the terminal joystick coordinates
*/

void cb_backend_set_position
    (
    int x,                     /* joystick x coordinate */
    int y                      /* joystick y coordinate */
    )
    {
    control_x = x;
    control_y = y;
    left_tread = right_tread = digital_controls = 0;
    left_tread_deadline = right_tread_deadline = 0;
    left_tread_last_key = right_tread_last_key = 0;
    }
/*******************************************************************************
*
* cb_backend_audio_event - accept a sound event on the silent terminal backend
*/

void cb_backend_audio_event
    (
    CbAudioEvent event,        /* requested sound event */
    float intensity            /* requested intensity */
    )
    {
    (void)intensity;
    if (audio_enabled && event == CB_AUDIO_ALERT && terminal_active)
        (void)write(STDOUT_FILENO, "\a", 1);
    }

/*******************************************************************************
*
* cb_backend_audio_set - accept a control value on the silent terminal backend
*/

void cb_backend_audio_set
    (
    CbAudioParameter parameter, /* requested audio control */
    float value                 /* requested value */
    )
    {
    if (parameter == CB_AUDIO_ENABLED)
        audio_enabled = value != 0.0f;
    }

/*******************************************************************************
*
* cb_backend_wait_for_key - wait for matching terminal input
*/

void cb_backend_wait_for_key
    (
    char wanted                /* requested key, or zero for any key */
    )
    {
    for (;;)
        {
        int key = read_key();
        if (key >= 0 && (!wanted || key == wanted))
            return;
        usleep(10000);
        }
    }
