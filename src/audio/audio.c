#include "private/audio/audio.h"
#include "private/port/presentation.h"

void audioEventEmit(CbAudioEvent event, float intensity)
    {
    cb_backend_audio_event(event, intensity);
    }

void audioParamSet(CbAudioParameter parameter, float value)
    {
    cb_backend_audio_set(parameter, value);
    }
