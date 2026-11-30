/* audio.c - dispatch gameplay audio commands */

/*
DESCRIPTION
Forwards sound events and continuous audio controls from the game to the
active presentation backend.
*/

#include "private/audio/audio.h"
#include "private/port/presentation.h"

/*******************************************************************************
*
* audioEventEmit - send a one-shot sound event to the active backend
*/

void audioEventEmit
    (
    CbAudioEvent event,        /* sound event */
    float intensity            /* event intensity */
    )
    {
    cb_backend_audio_event(event, intensity);
    }

/*******************************************************************************
*
* audioParamSet - send a continuous audio control to the active backend
*/

void audioParamSet
    (
    CbAudioParameter parameter, /* audio control */
    float value                 /* control value */
    )
    {
    cb_backend_audio_set(parameter, value);
    }
