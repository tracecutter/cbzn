#ifndef CBZONE_BACKEND_H
#define CBZONE_BACKEND_H

#include "private/audio/audio.h"
#include "private/render/framebuffer.h"

typedef enum
    {
    CB_FRAME_VECTOR,
    CB_FRAME_SEMANTIC,
    CB_FRAME_OMIT
    } CbFrameStyle;

int cb_backend_start
    (
    void
    );
CbFrameStyle cb_backend_frame_style
    (
    void
    );
void cb_backend_present
    (
    const CbFramebuffer *framebuffer
    );
#ifdef CBZONE_STEREO
void cb_backend_present_stereo
    (
    const CbFramebuffer *left,
    const CbFramebuffer *right
    );
#endif
int cb_backend_poll
    (
    char *key,
    int *x,
    int *y
    );
void cb_backend_set_position
    (
    int x,
    int y
    );
void cb_backend_audio_event
    (
    CbAudioEvent event,
    float intensity
    );
void cb_backend_audio_set
    (
    CbAudioParameter parameter,
    float value
    );
void cb_backend_wait_for_key
    (
    char wanted
    );

#endif
