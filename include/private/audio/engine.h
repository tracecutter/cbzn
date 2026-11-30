#ifndef CBZONE_AUDIO_ENGINE_H
#define CBZONE_AUDIO_ENGINE_H

#include "private/audio/audio.h"

void audioEngineEventEnqueue
    (
    CbAudioEvent event,
    float intensity
    );
void audioEngineParamSet
    (
    CbAudioParameter parameter,
    float value
    );
void audioEngineRender
    (
    float *pLeft,
    float *pRight,
    unsigned int frames,
    float sample_rate
    );

#endif
