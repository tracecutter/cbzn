#include "c_audio.h"
#include "c_backend.h"

void cb_audio_event(CbAudioEvent event, float intensity)
    {
    cb_backend_audio_event(event, intensity);
    }

void cb_audio_set(CbAudioParameter parameter, float value)
    {
    cb_backend_audio_set(parameter, value);
    }
