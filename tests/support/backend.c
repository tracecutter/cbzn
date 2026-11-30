#include "cpkg.h"
#include "private/port/presentation.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static unsigned int polls;
static unsigned int frames;
static struct timespec started;
static uint64_t audio_hash = UINT64_C(1469598103934665603);

/*******************************************************************************
*
* elapsed_us - measure the time since the test backend started
*
* RETURNS: Elapsed time in microseconds.
*/

LOCAL long long elapsed_us
    (
    void
    )
    {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)(now.tv_sec - started.tv_sec) * 1000000LL +
           (now.tv_nsec - started.tv_nsec) / 1000LL;
    }

/*******************************************************************************
*
* hash_byte - mix the low byte of a value into the checkpoint hash
*
* RETURNS: The updated hash.
*/

LOCAL uint64_t hash_byte
    (
    uint64_t hash,             /* current hash */
    unsigned int value         /* value whose low byte is mixed */
    )
    {
    hash ^= value & 0xffu;
    return hash * UINT64_C(1099511628211);
    }

/*******************************************************************************
*
* hash_int - mix four bytes of an integer into the checkpoint hash
*
* RETURNS: The updated hash.
*/

LOCAL uint64_t hash_int
    (
    uint64_t hash,             /* current hash */
    int value                  /* integer to mix */
    )
    {
    unsigned int v = (unsigned int)value;
    int i;
    for (i = 0; i < 4; ++i)
        {
        hash = hash_byte(hash, v);
        v >>= 8;
        }
    return hash;
    }

/*******************************************************************************
*
* pixel_hash - hash all framebuffer pixels
*
* RETURNS: The pixel checkpoint hash.
*/

LOCAL uint64_t pixel_hash
    (
    const CbFramebuffer *fb    /* framebuffer to inspect */
    )
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    int x, y;

    for (y = 0; y < CB_FB_HEIGHT; ++y)
        for (x = 0; x < CB_FB_WIDTH; ++x)
            hash = hash_byte(hash, fb->pixels[y][x]);
    return hash;
    }

/*******************************************************************************
*
* text_hash - hash the recorded text runs
*
* RETURNS: The text checkpoint hash.
*/

LOCAL uint64_t text_hash
    (
    const CbFramebuffer *fb    /* framebuffer to inspect */
    )
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    int i, j;

    for (i = 0; i < CB_FB_MAX_TEXT_RUNS; ++i)
        {
        const CbTextRun *run = &fb->text_runs[i];
        hash = hash_int(hash, run->active);
        if (!run->active)
            continue;
        hash = hash_int(hash, run->x);
        hash = hash_int(hash, run->y);
        hash = hash_int(hash, run->advance);
        hash = hash_int(hash, run->ascent);
        hash = hash_int(hash, run->color);
        hash = hash_int(hash, run->length);
        for (j = 0; j < run->length; ++j)
            hash = hash_byte(hash, (unsigned char)run->text[j]);
        }
    return hash;
    }

/*******************************************************************************
*
* frame_hash - hash the recorded cabinet rectangles
*
* RETURNS: The cabinet checkpoint hash.
*/

LOCAL uint64_t frame_hash
    (
    const CbFramebuffer *fb    /* framebuffer to inspect */
    )
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    int i;

    hash = hash_int(hash, fb->frame_rect_count);
    for (i = 0; i < fb->frame_rect_count; ++i)
        {
        const CbFrameRect *rect = &fb->frame_rects[i];
        hash = hash_int(hash, rect->x);
        hash = hash_int(hash, rect->y);
        hash = hash_int(hash, rect->width);
        hash = hash_int(hash, rect->height);
        hash = hash_int(hash, rect->color);
        hash = hash_int(hash, rect->role);
        }
    return hash;
    }

/*******************************************************************************
*
* tanks_hash - hash the remaining tank indicator state
*
* RETURNS: The tank indicator checkpoint hash.
*/

LOCAL uint64_t tanks_hash
    (
    const CbFramebuffer *fb    /* framebuffer to inspect */
    )
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    hash = hash_int(hash, fb->tanks_remaining);
    hash = hash_int(hash, fb->tanks_remaining_active);
    hash = hash_int(hash, fb->tanks_remaining_color);
    return hash;
    }

/*******************************************************************************
*
* print_checkpoint - print render and audio hashes for the current frame
*/

LOCAL void print_checkpoint
    (
    const CbFramebuffer *fb    /* framebuffer to inspect */
    )
    {
    printf("frame %u pixels %016llx\n", frames,
           (unsigned long long)pixel_hash(fb));
    printf("frame %u text %016llx\n", frames,
           (unsigned long long)text_hash(fb));
    printf("frame %u frame %016llx\n", frames,
           (unsigned long long)frame_hash(fb));
    printf("frame %u tanks %016llx\n", frames,
           (unsigned long long)tanks_hash(fb));
    printf("frame %u audio %016llx\n", frames, (unsigned long long)audio_hash);
    }

/*******************************************************************************
*
* check_horizon - verify the drawn horizon is continuous
*/

LOCAL void check_horizon
    (
    const CbFramebuffer *fb,   /* framebuffer to inspect */
    const char *eye            /* eye label for diagnostics */
    )
    {
    int x;
    /*
     * Reset/death transitions may intentionally present a cleared viewport.
     * Once both ends of the horizon are present, its interior must be intact.
     */
    if (!fb->pixels[260][70] || !fb->pixels[260][929])
        return;
    /*
     * The raster line primitive includes its first endpoint and excludes the
     * final endpoint, matching the vector segment joining convention.
     */
    for (x = 70; x < 930; ++x)
        if (!fb->pixels[260][x])
            {
            fprintf(
                    stderr,
                    "render smoke test failed: frame %u %s horizon has a gap at "
                    "x=%d\n",
                    frames, eye, x);
            exit(1);
            }
    }

/*******************************************************************************
*
* cb_backend_start - start the render test timer
*
* RETURNS: 1 to report successful backend startup.
*/

int cb_backend_start
    (
    void
    )
    {
    clock_gettime(CLOCK_MONOTONIC, &started);
    return 1;
    }
/*******************************************************************************
*
* cb_backend_frame_style - select vector cabinet frames for the render test
*
* RETURNS: CB_FRAME_VECTOR.
*/

CbFrameStyle cb_backend_frame_style
    (
    void
    )
    {
    return CB_FRAME_VECTOR;
    }

/*******************************************************************************
*
* present_frame - check a frame and emit scheduled checkpoints
*/

LOCAL void present_frame
    (
    const CbFramebuffer *right, /* primary framebuffer */
    const CbFramebuffer *left   /* left framebuffer, or NULL for mono */
    )
    {
    frames++;
    check_horizon(right, "right-eye");
    if (left)
        check_horizon(left, "left-eye");
    if (frames == 1 || frames == 30 || frames == 120 || frames == 300)
        {
        print_checkpoint(right);
        if (left)
            printf("frame %u left-pixels %016llx\n", frames,
                   (unsigned long long)pixel_hash(left));
        }
    if (frames == 300)
        {
        long long duration = elapsed_us();
        if (duration > 2000000LL)
            {
            fprintf(stderr,
                    "render smoke test failed: 300-frame run took %.2f seconds "
                    "(noticeable-slowdown limit is 2.00 seconds)\n",
                    duration / 1000000.0);
            exit(1);
            }
        exit(0);
        }
    }

/*******************************************************************************
*
* cb_backend_present - check a mono render test frame
*/

void cb_backend_present
    (
    const CbFramebuffer *framebuffer /* framebuffer to inspect */
    )
    {
    present_frame(framebuffer, NULL);
    }

#ifdef CBZONE_STEREO
/*******************************************************************************
*
* cb_backend_present_stereo - check both eye buffers for a render test frame
*/

void cb_backend_present_stereo
    (
    const CbFramebuffer *left, /* left-eye framebuffer */
    const CbFramebuffer *right /* right-eye framebuffer */
    )
    {
    present_frame(right, left);
    }
#endif

/*******************************************************************************
*
* cb_backend_poll - supply scripted input to the render test
*
* RETURNS: 1 when a test key event was written, otherwise 0.
*/

int cb_backend_poll
    (
    char *key,                 /* output key for the scripted event */
    int *x,                    /* output joystick x coordinate */
    int *y                     /* output joystick y coordinate */
    )
    {
    polls++;
    if (polls > 1)
        {
        *x = 565;
        *y = 325;
        }
    if (polls == 12)
        {
        *key = 'a';
        return 1;
        }
    if (polls == 13)
        {
        *key = 'A';
        return 1;
        }
    return 0;
    }

/*******************************************************************************
*
* cb_backend_set_position - accept an unused cursor position in the test backend
*/

void cb_backend_set_position
    (
    int x,                     /* requested cursor x coordinate */
    int y                      /* requested cursor y coordinate */
    )
    {
    (void)x;
    (void)y;
    }
/*******************************************************************************
*
* cb_backend_audio_event - add a sound event to the audio checkpoint
*/

void cb_backend_audio_event
    (
    CbAudioEvent event,        /* sound event */
    float intensity            /* event intensity */
    )
    {
    audio_hash = hash_int(audio_hash, 1);
    audio_hash = hash_int(audio_hash, event);
    audio_hash = hash_int(audio_hash, (int)(intensity * 1000.0f));
    }

/*******************************************************************************
*
* cb_backend_audio_set - add an audio parameter update to the checkpoint
*/

void cb_backend_audio_set
    (
    CbAudioParameter parameter, /* audio control */
    float value                 /* control value */
    )
    {
    audio_hash = hash_int(audio_hash, 2);
    audio_hash = hash_int(audio_hash, parameter);
    audio_hash = hash_int(audio_hash, (int)(value * 1000.0f));
    }
/*******************************************************************************
*
* cb_backend_wait_for_key - skip interactive key waits in the render test
*/

void cb_backend_wait_for_key
    (
    char wanted                /* requested key */
    )
    {
    (void)wanted;
    }
