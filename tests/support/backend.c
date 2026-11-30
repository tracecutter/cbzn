#include "private/port/presentation.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static unsigned int polls;
static unsigned int frames;
static struct timespec started;
static uint64_t audio_hash = UINT64_C(1469598103934665603);

static long long elapsed_us(void)
    {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)(now.tv_sec - started.tv_sec) * 1000000LL +
           (now.tv_nsec - started.tv_nsec) / 1000LL;
    }

static uint64_t hash_byte(uint64_t hash, unsigned int value)
    {
    hash ^= value & 0xffu;
    return hash * UINT64_C(1099511628211);
    }

static uint64_t hash_int(uint64_t hash, int value)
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

static uint64_t pixel_hash(const CbFramebuffer *fb)
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    int x, y;

    for (y = 0; y < CB_FB_HEIGHT; ++y)
        for (x = 0; x < CB_FB_WIDTH; ++x)
            hash = hash_byte(hash, fb->pixels[y][x]);
    return hash;
    }

static uint64_t text_hash(const CbFramebuffer *fb)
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

static uint64_t frame_hash(const CbFramebuffer *fb)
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

static uint64_t tanks_hash(const CbFramebuffer *fb)
    {
    uint64_t hash = UINT64_C(1469598103934665603);
    hash = hash_int(hash, fb->tanks_remaining);
    hash = hash_int(hash, fb->tanks_remaining_active);
    hash = hash_int(hash, fb->tanks_remaining_color);
    return hash;
    }

static void print_checkpoint(const CbFramebuffer *fb)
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

static void check_horizon(const CbFramebuffer *fb, const char *eye)
    {
    int x;
    /* Reset/death transitions may intentionally present a cleared viewport.
   * Once both ends of the horizon are present, its interior must be intact. */
    if (!fb->pixels[260][70] || !fb->pixels[260][929])
        return;
    /* The raster line primitive includes its first endpoint and excludes the
   * final endpoint, matching the vector segment joining convention. */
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

int cb_backend_start(void)
    {
    clock_gettime(CLOCK_MONOTONIC, &started);
    return 1;
    }
CbFrameStyle cb_backend_frame_style(void)
    {
    return CB_FRAME_VECTOR;
    }

static void present_frame(const CbFramebuffer *right, const CbFramebuffer *left)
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

void cb_backend_present(const CbFramebuffer *framebuffer)
    {
    present_frame(framebuffer, NULL);
    }

#ifdef CBZONE_STEREO
void cb_backend_present_stereo(const CbFramebuffer *left,
                               const CbFramebuffer *right)
    {
    present_frame(right, left);
    }
#endif

int cb_backend_poll(char *key, int *x, int *y)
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

void cb_backend_set_position(int x, int y)
    {
    (void)x;
    (void)y;
    }
void cb_backend_audio_event(CbAudioEvent event, float intensity)
    {
    audio_hash = hash_int(audio_hash, 1);
    audio_hash = hash_int(audio_hash, event);
    audio_hash = hash_int(audio_hash, (int)(intensity * 1000.0f));
    }

void cb_backend_audio_set(CbAudioParameter parameter, float value)
    {
    audio_hash = hash_int(audio_hash, 2);
    audio_hash = hash_int(audio_hash, parameter);
    audio_hash = hash_int(audio_hash, (int)(value * 1000.0f));
    }
void cb_backend_wait_for_key(char wanted)
    {
    (void)wanted;
    }
