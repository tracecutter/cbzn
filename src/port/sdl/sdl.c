/* sdl.c - provide windowed presentation and keyboard input on Ubuntu */

/*
DESCRIPTION [[guide.ports.sdl]]
SDL presents mono, left/right side-by-side stereo, and red/cyan anaglyph
in a resizable window. Held keys drive the tank treads, and losing window
focus returns the controls to neutral. The SDL audio stream plays stereo
from the shared synthesizer.
*/

#include "private/audio/engine.h"
#include "private/port/presentation.h"
#include "private/render/colors.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

IMPORT int paused;

/* output geometry */

#if defined(CBZONE_STEREO) && !defined(CBZONE_ANAGLYPH)
#define SDL_FRAME_WIDTH (2 * CB_FB_WIDTH)
#define SDL_WINDOW_WIDTH (6 * CB_FB_WIDTH / 5)
#define SDL_WINDOW_HEIGHT (3 * CB_FB_HEIGHT / 5)
#else
#define SDL_FRAME_WIDTH CB_FB_WIDTH
#define SDL_WINDOW_WIDTH CB_FB_WIDTH
#define SDL_WINDOW_HEIGHT CB_FB_HEIGHT
#endif

#define SDL_AUDIO_RATE 48000
#define SDL_AUDIO_BLOCK 256

/* locals */

LOCAL SDL_Window *pWindow;
LOCAL SDL_Renderer *pRenderer;
LOCAL SDL_Texture *pTexture;
LOCAL SDL_AudioStream *pAudioStream;
LOCAL uint32_t pixels[CB_FB_HEIGHT][SDL_FRAME_WIDTH];
#ifndef CBZONE_ANAGLYPH
LOCAL uint32_t palette[UINT8_MAX + 1];
#endif
LOCAL bool leftForward, leftReverse, rightForward, rightReverse;
LOCAL bool quitRequested;
LOCAL char keyQueue[32];
LOCAL unsigned int readIndex, writeIndex;
LOCAL int controlX = 500, controlY = 355;

/*******************************************************************************
*
* sdlStop - release SDL audio and video resources
*/

LOCAL void sdlStop
    (
    void
    )
    {
    if (pAudioStream)
        SDL_DestroyAudioStream(pAudioStream);
    if (pTexture)
        SDL_DestroyTexture(pTexture);
    if (pRenderer)
        SDL_DestroyRenderer(pRenderer);
    if (pWindow)
        SDL_DestroyWindow(pWindow);
    SDL_Quit();
    }

/*******************************************************************************
*
* keyQueuePush - queue a key transition for the game loop
*/

LOCAL void keyQueuePush
    (
    char cKey                  /* game key or button transition */
    )
    {
    unsigned int next = (writeIndex + 1) % NELEMENTS(keyQueue);

    if (next != readIndex)
        {
        keyQueue[writeIndex] = cKey;
        writeIndex = next;
        }
    }

/*******************************************************************************
*
* treadReset - return both held tread controls to neutral
*/

LOCAL void treadReset
    (
    void
    )
    {
    leftForward = leftReverse = rightForward = rightReverse = FALSE;
    controlX = 500;
    controlY = 355;
    }

/*******************************************************************************
*
* sdlEventHandle - translate an SDL event into a game input action
*/

LOCAL void sdlEventHandle
    (
    const SDL_Event *pEvent    /* SDL input or window event */
    )
    {
    if (pEvent->type == SDL_EVENT_QUIT ||
        pEvent->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        {
        quitRequested = TRUE;
        return;
        }
    if (pEvent->type == SDL_EVENT_WINDOW_FOCUS_LOST)
        {
        treadReset();
        keyQueuePush('A');
        return;
        }
    if ((pEvent->type != SDL_EVENT_KEY_DOWN && pEvent->type != SDL_EVENT_KEY_UP) ||
        pEvent->key.repeat)
        return;

    bool down = pEvent->type == SDL_EVENT_KEY_DOWN;
    switch (pEvent->key.key)
    {
    case SDLK_R: leftForward = down; break;
    case SDLK_F: leftReverse = down; break;
    case SDLK_O: rightForward = down; break;
    case SDLK_K: rightReverse = down; break;
    case SDLK_SPACE: keyQueuePush(down ? 'a' : 'A'); break;
    case SDLK_X:
        if (down)
            {
            treadReset();
            keyQueuePush('b');
            keyQueuePush('B');
            }
        break;
    case SDLK_G:
        if (down)
            {
            keyQueuePush('c');
            keyQueuePush('C');
            }
        break;
    case SDLK_P:
        if (down)
            paused = !paused;
        break;
    case SDLK_Q:
    case SDLK_ESCAPE:
        if (down)
            quitRequested = TRUE;
        break;
    default:
        return;
    }

    int left = leftForward - leftReverse;
    int right = rightForward - rightReverse;
    controlX = 500 + (right - left) * 110;
    controlY = 355 - (right + left) * 110;
    }

/*******************************************************************************
*
* audioStreamFill - deliver synthesized stereo frames requested by SDL
*/

LOCAL void SDLCALL audioStreamFill
    (
    void *pContext,            /* unused callback context */
    SDL_AudioStream *pStream,  /* playback stream */
    int additionalBytes,       /* source bytes needed immediately */
    int totalBytes             /* total requested bytes */
    )
    {
    float left[SDL_AUDIO_BLOCK], right[SDL_AUDIO_BLOCK];
    float interleaved[SDL_AUDIO_BLOCK][2];
    const int frameBytes = sizeof(interleaved[0]);

    (void)pContext;
    (void)totalBytes;
    while (additionalBytes > 0)
        {
        int frames = (additionalBytes - 1) / frameBytes + 1;
        if (frames > SDL_AUDIO_BLOCK)
            frames = SDL_AUDIO_BLOCK;

        audioEngineRender(left, right, frames, SDL_AUDIO_RATE);
        for (int i = 0; i < frames; ++i)
            {
            interleaved[i][0] = left[i];
            interleaved[i][1] = right[i];
            }
        if (!SDL_PutAudioStreamData(pStream, interleaved, frames * frameBytes))
            return;
        additionalBytes -= frames * frameBytes;
        }
    }

/*******************************************************************************
*
* audioStart - open playback while allowing the game to run without a device
*/

LOCAL void audioStart
    (
    void
    )
    {
    const SDL_AudioSpec format = {
        .format = SDL_AUDIO_F32,
        .channels = 2,
        .freq = SDL_AUDIO_RATE
        };

    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
        pAudioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                                 &format, audioStreamFill, NULL);
        if (pAudioStream && SDL_ResumeAudioStreamDevice(pAudioStream))
            return;
        }

    fprintf(stderr, "Unable to start SDL audio: %s\n", SDL_GetError());
    if (pAudioStream)
        SDL_DestroyAudioStream(pAudioStream);
    pAudioStream = NULL;
    }

/*******************************************************************************
*
* cb_backend_start - initialize the SDL window and texture
*
* RETURNS: TRUE on success, otherwise FALSE.
*/

int cb_backend_start
    (
    void
    )
    {
#ifndef CBZONE_ANAGLYPH
    static const uint32_t rgb[MAX_COLORS] = {
        0x000000, 0x55ddff, 0x55ddff, 0x55ddff, 0x55ddff, 0xffffff, 0x888888,
        0xdddddd, 0xff3333, 0xff3333, 0xff3333, 0x33dd55, 0x33dd55, 0x33dd55,
        0xff3333, 0xdd55ff, 0xffff33, 0xffff33, 0xffff33
        };
#endif

    if (SDL_Init(SDL_INIT_VIDEO) &&
        SDL_CreateWindowAndRenderer("cbzn", SDL_WINDOW_WIDTH, SDL_WINDOW_HEIGHT,
                                    SDL_WINDOW_RESIZABLE, &pWindow, &pRenderer) &&
        SDL_SetRenderLogicalPresentation(pRenderer, SDL_FRAME_WIDTH, CB_FB_HEIGHT,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX))
        {
        pTexture = SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     SDL_FRAME_WIDTH, CB_FB_HEIGHT);
        if (pTexture && SDL_SetTextureScaleMode(pTexture, SDL_SCALEMODE_NEAREST))
            {
            if (atexit(sdlStop) != 0)
                {
                fprintf(stderr, "Unable to register SDL cleanup.\n");
                sdlStop();
                return FALSE;
                }
#ifndef CBZONE_ANAGLYPH
            palette[0] = 0xff000000u | rgb[COLOR_BG];
            for (unsigned int i = 1; i < NELEMENTS(palette); ++i)
                palette[i] = 0xff000000u | rgb[(i - 1) % MAX_COLORS];
#endif
            audioStart();
            return TRUE;
            }
        }

    fprintf(stderr, "Unable to start SDL video: %s\n", SDL_GetError());
    sdlStop();
    return FALSE;
    }

/*******************************************************************************
*
* cb_backend_frame_style - select vector cabinet rendering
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

#ifdef CBZONE_ANAGLYPH
/*******************************************************************************
*
* anaglyphFringe - compute the soft edge intensity of an anaglyph pixel
*
* RETURNS: The fringe intensity, or zero for a background pixel.
*/

LOCAL unsigned int anaglyphFringe
    (
    uint8_t pixel,             /* encoded framebuffer pixel */
    int y                      /* framebuffer row */
    )
    {
    if (!pixel)
        return 0;
    return (y >= 450 || (pixel & CB_FB_ANAGLYPH_NEAR)) ? 192 : 96;
    }

/*******************************************************************************
*
* anaglyphCoverage - compute coverage at one eye's pixel
*
* RETURNS: The pixel coverage from 0 to 255.
*/

LOCAL unsigned int anaglyphCoverage
    (
    const CbFramebuffer *pEye, /* eye framebuffer */
    int x,                     /* pixel x coordinate */
    int y                      /* pixel y coordinate */
    )
    {
    unsigned int fringe = 0;
    if (pEye->pixels[y][x])
        return 255;
    if (x > 0)
        fringe = SDL_max(fringe, anaglyphFringe(pEye->pixels[y][x - 1], y));
    if (x + 1 < CB_FB_WIDTH)
        fringe = SDL_max(fringe, anaglyphFringe(pEye->pixels[y][x + 1], y));
    if (y > 0)
        fringe = SDL_max(fringe, anaglyphFringe(pEye->pixels[y - 1][x], y - 1));
    if (y + 1 < CB_FB_HEIGHT)
        fringe = SDL_max(fringe, anaglyphFringe(pEye->pixels[y + 1][x], y + 1));
    return fringe;
    }

#endif

/*******************************************************************************
*
* framePresent - upload the composed pixels and present them in the window
*/

LOCAL void framePresent
    (
    void
    )
    {
    if (!SDL_UpdateTexture(pTexture, NULL, pixels, sizeof(pixels[0])) ||
        !SDL_RenderClear(pRenderer) ||
        !SDL_RenderTexture(pRenderer, pTexture, NULL, NULL) ||
        !SDL_RenderPresent(pRenderer))
        {
        fprintf(stderr, "Unable to present SDL frame: %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
        }
    }

#ifdef CBZONE_STEREO
/*******************************************************************************
*
* cb_backend_present_stereo - compose and display the two eye buffers
*/

void cb_backend_present_stereo
    (
    const CbFramebuffer *pFbLeft, /* left eye */
    const CbFramebuffer *pFbRight /* right eye */
    )
    {
    for (int y = 0; y < CB_FB_HEIGHT; ++y)
        for (int x = 0; x < CB_FB_WIDTH; ++x)
            {
#ifdef CBZONE_ANAGLYPH
            unsigned int red = anaglyphCoverage(pFbLeft, x, y);
            unsigned int cyan = anaglyphCoverage(pFbRight, x, y);
            unsigned int green = (cyan * 0xc0 + 127) / 255;
            pixels[y][x] = 0xff000000u | (red << 16) | (green << 8) | cyan;
#else
            pixels[y][x] = palette[pFbLeft->pixels[y][x]];
            pixels[y][CB_FB_WIDTH + x] = palette[pFbRight->pixels[y][x]];
#endif
            }
    framePresent();
    }
#endif

/*******************************************************************************
*
* cb_backend_present - display a single framebuffer in the SDL window
*/

void cb_backend_present
    (
    const CbFramebuffer *pFb   /* framebuffer to present */
    )
    {
#ifdef CBZONE_STEREO
    cb_backend_present_stereo(pFb, pFb);
#else
    for (int y = 0; y < CB_FB_HEIGHT; ++y)
        for (int x = 0; x < CB_FB_WIDTH; ++x)
            pixels[y][x] = palette[pFb->pixels[y][x]];
    framePresent();
#endif
    }

/*******************************************************************************
*
* cb_backend_poll - collect SDL events and report the current joystick position
*
* RETURNS: TRUE when a game key is available, otherwise FALSE.
*/

int cb_backend_poll
    (
    char *pKey,                /* output key, if requested */
    int *pX,                   /* output joystick x coordinate */
    int *pY                    /* output joystick y coordinate */
    )
    {
    SDL_Event event;

    while (SDL_PollEvent(&event))
        sdlEventHandle(&event);
    *pX = controlX;
    *pY = controlY;
    if (quitRequested)
        {
        if (pKey)
            *pKey = 'Q';
        return TRUE;
        }
    if (readIndex == writeIndex)
        return FALSE;
    if (pKey)
        *pKey = keyQueue[readIndex];
    readIndex = (readIndex + 1) % NELEMENTS(keyQueue);
    return TRUE;
    }

/*******************************************************************************
*
* cb_backend_set_position - set the SDL joystick position
*/

void cb_backend_set_position
    (
    int x,                     /* joystick x coordinate */
    int y                      /* joystick y coordinate */
    )
    {
    controlX = x;
    controlY = y;
    }

/*******************************************************************************
*
* cb_backend_audio_event - queue a sound event for the synthesizer
*/

void cb_backend_audio_event
    (
    CbAudioEvent event,        /* gameplay sound event */
    float intensity            /* requested event intensity */
    )
    {
    if (pAudioStream)
        audioEngineEventEnqueue(event, intensity);
    }

/*******************************************************************************
*
* cb_backend_audio_set - apply a sound control to the synthesizer
*/

void cb_backend_audio_set
    (
    CbAudioParameter parameter, /* gameplay sound control */
    float value                 /* requested control value */
    )
    {
    if (pAudioStream)
        audioEngineParamSet(parameter, value);
    }

/*******************************************************************************
*
* cb_backend_wait_for_key - wait for input while keeping the SDL window responsive
*/

void cb_backend_wait_for_key
    (
    char wanted                /* requested game key, or zero for any key */
    )
    {
    FOREVER
        {
        char cKey;
        if (cb_backend_poll(&cKey, &controlX, &controlY))
            {
            if (cKey == 'Q')
                exit(EXIT_SUCCESS);
            if (!wanted || cKey == wanted)
                return;
            }
        SDL_Delay(10);
        }
    }
