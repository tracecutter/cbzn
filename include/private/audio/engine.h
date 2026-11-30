#ifndef CBZONE_AUDIO_ENGINE_H
#define CBZONE_AUDIO_ENGINE_H

#include "private/audio/audio.h"

void cb_audio_engine_event(CbAudioEvent event, float intensity);
void cb_audio_engine_set(CbAudioParameter parameter, float value);
void cb_audio_engine_render(float *left, float *right, unsigned int frames,
                            float sample_rate);

#endif
