/* sdl.c - provide windowed presentation and keyboard input on Ubuntu */

/*
DESCRIPTION [[guide.ports.sdl]]
SDL presents the mono framebuffer in a resizable window. Held keys drive
the tank treads, and losing window focus returns the controls to neutral.
*/

#include "private/port/presentation.h"
#include "private/render/colors.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

IMPORT int paused;

/* locals */

LOCAL SDL_Window *pWindow;
LOCAL SDL_Renderer *pRenderer;
LOCAL SDL_Texture *pTexture;
LOCAL uint32_t pixels[CB_FB_HEIGHT][CB_FB_WIDTH];
LOCAL uint32_t palette[UINT8_MAX + 1];
LOCAL bool leftForward, leftReverse, rightForward, rightReverse;
LOCAL bool quitRequested;
LOCAL char keyQueue[32];
LOCAL unsigned int readIndex, writeIndex;
LOCAL int controlX = 500, controlY = 355;

/*******************************************************************************
*
* sdlStop - release the SDL window and rendering resources
*/

LOCAL void sdlStop
    (
    void
    )
    {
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
* cb_backend_start - initialize the SDL mono window and texture
*
* RETURNS: TRUE on success, otherwise FALSE.
*/

int cb_backend_start
    (
    void
    )
    {
    static const uint32_t rgb[MAX_COLORS] = {
        0x000000, 0x55ddff, 0x55ddff, 0x55ddff, 0x55ddff, 0xffffff, 0x888888,
        0xdddddd, 0xff3333, 0xff3333, 0xff3333, 0x33dd55, 0x33dd55, 0x33dd55,
        0xff3333, 0xdd55ff, 0xffff33, 0xffff33, 0xffff33
        };

    if (SDL_Init(SDL_INIT_VIDEO) &&
        SDL_CreateWindowAndRenderer("CBZN", CB_FB_WIDTH, CB_FB_HEIGHT,
                                    SDL_WINDOW_RESIZABLE, &pWindow, &pRenderer) &&
        SDL_SetRenderLogicalPresentation(pRenderer, CB_FB_WIDTH, CB_FB_HEIGHT,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX))
        {
        pTexture = SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     CB_FB_WIDTH, CB_FB_HEIGHT);
        if (pTexture && SDL_SetTextureScaleMode(pTexture, SDL_SCALEMODE_NEAREST))
            {
            if (atexit(sdlStop) != 0)
                {
                fprintf(stderr, "Unable to register SDL cleanup.\n");
                sdlStop();
                return FALSE;
                }
            palette[0] = 0xff000000u | rgb[COLOR_BG];
            for (unsigned int i = 1; i < NELEMENTS(palette); ++i)
                palette[i] = 0xff000000u | rgb[(i - 1) % MAX_COLORS];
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

/*******************************************************************************
*
* cb_backend_present - display the indexed framebuffer in the SDL window
*/

void cb_backend_present
    (
    const CbFramebuffer *pFb   /* framebuffer to present */
    )
    {
    for (int y = 0; y < CB_FB_HEIGHT; ++y)
        for (int x = 0; x < CB_FB_WIDTH; ++x)
            pixels[y][x] = palette[pFb->pixels[y][x]];

    if (!SDL_UpdateTexture(pTexture, NULL, pixels, sizeof(pixels[0])) ||
        !SDL_RenderClear(pRenderer) ||
        !SDL_RenderTexture(pRenderer, pTexture, NULL, NULL) ||
        !SDL_RenderPresent(pRenderer))
        {
        fprintf(stderr, "Unable to present SDL frame: %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
        }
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
* cb_backend_audio_event - accept a sound event in the silent mono port
*/

void cb_backend_audio_event
    (
    CbAudioEvent event,        /* gameplay sound event */
    float intensity            /* requested event intensity */
    )
    {
    (void)event;
    (void)intensity;
    }

/*******************************************************************************
*
* cb_backend_audio_set - accept a sound control in the silent mono port
*/

void cb_backend_audio_set
    (
    CbAudioParameter parameter, /* gameplay sound control */
    float value                 /* requested control value */
    )
    {
    (void)parameter;
    (void)value;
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
