#include "cpkg.h"
#include "private/audio/engine.h"

#include <math.h>
#include <stdio.h>

/*******************************************************************************
*
* buffer_is_silent - check a rendered sample buffer for silence
*
* RETURNS: 1 when every sample is zero, otherwise 0.
*/

LOCAL int buffer_is_silent
    (
    const float *samples,      /* samples to inspect */
    unsigned int count         /* number of samples */
    )
    {
    unsigned int i;
    for (i = 0; i < count; ++i)
        if (samples[i] != 0.0f)
            return 0;
    return 1;
    }

/*******************************************************************************
*
* main - run audio engine regression checks
*
* RETURNS: Zero when the audio checks pass, otherwise nonzero.
*/

int main
    (
    void
    )
    {
    static const CbAudioEvent pokey_events[] = {
        CB_AUDIO_WARNING,  CB_AUDIO_RADAR_BEEP, CB_AUDIO_BLOCKED,
        CB_AUDIO_BUMP,     CB_AUDIO_BONUS,      CB_AUDIO_SUPER_BONUS,
        CB_AUDIO_GAME_OVER
        };
    float samples[2048];
    float right[2048];
    float peak = 0.0f;
    float idlePeak = 0.0f;
    unsigned int i;

    audioEngineParamSet(CB_AUDIO_ENABLED, 0.0f);
    audioEngineRender(samples, right, 2048, 48000.0f);
    if (!buffer_is_silent(samples, 2048) || !buffer_is_silent(right, 2048))
        {
        fprintf(stderr,
                "audio engine test failed: disabled engine was audible\n");
        return 1;
        }

    audioEngineParamSet(CB_AUDIO_ENABLED, 1.0f);
    for (unsigned int side = 0; side < 2; ++side)
        {
        float activeEnergy = 0.0f;
        float idleEnergy = 0.0f;
        float treadPeak = 0.0f;
        const float *pActive = side == 0 ? samples : right;
        const float *pIdle = side == 0 ? right : samples;

        audioEngineParamSet(CB_AUDIO_LEFT_TREAD, side == 0 ? 1.0f : 0.0f);
        audioEngineParamSet(CB_AUDIO_RIGHT_TREAD, side == 1 ? 1.0f : 0.0f);
        for (unsigned int block = 0; block < 48; ++block)
            {
            audioEngineRender(samples, right, 2048, 48000.0f);
            if (block < 36)
                continue;
            for (i = 0; i < 2048; ++i)
                {
                activeEnergy += pActive[i] * pActive[i];
                idleEnergy += pIdle[i] * pIdle[i];
                treadPeak = fmaxf(treadPeak, fabsf(pActive[i]));
                idlePeak = fmaxf(idlePeak, fabsf(pIdle[i]));
                }
            }
        if (activeEnergy <= 2.0f * idleEnergy || treadPeak < 0.01f ||
            treadPeak > 0.20f)
            {
            fprintf(stderr,
                    "audio engine test failed: tread %u stereo balance or level "
                    "(active %.6f, idle %.6f, peak %.6f)\n",
                    side, activeEnergy, idleEnergy, treadPeak);
            return 1;
            }
        }
    audioEngineParamSet(CB_AUDIO_LEFT_TREAD, 0.0f);
    audioEngineParamSet(CB_AUDIO_RIGHT_TREAD, 0.0f);


        {
        float distant_energy = 0.0f;
        float close_energy = 0.0f;
        unsigned int block;
        audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 0.2f);
        for (block = 0; block < 24; ++block)
            {
            audioEngineRender(samples, right, 2048, 48000.0f);
            for (i = 0; i < 2048; ++i)
                distant_energy += samples[i] * samples[i] + right[i] * right[i];
            }
        audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 1.0f);
        for (block = 0; block < 24; ++block)
            {
            audioEngineRender(samples, right, 2048, 48000.0f);
            for (i = 0; i < 2048; ++i)
                close_energy += samples[i] * samples[i] + right[i] * right[i];
            }
        if (distant_energy <= 0.0f || close_energy <= distant_energy)
            {
            fprintf(
                    stderr,
                    "audio engine test failed: missile did not grow with proximity "
                    "(distant energy %.6f, close energy %.6f)\n",
                    distant_energy, close_energy);
            return 1;
            }
        audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 0.0f);
        }

    audioEngineEventEnqueue(CB_AUDIO_SHELL_FIRE, 1.0f);
    audioEngineRender(samples, right, 2048, 48000.0f);
    for (i = 0; i < 2048; ++i)
        if (fabsf(samples[i]) > peak)
            peak = fabsf(samples[i]);
    if (peak < 0.01f)
        {
        fprintf(
                stderr,
                "audio engine test failed: shell event produced no audible PCM\n");
        return 1;
        }

    audioEngineParamSet(CB_AUDIO_SAUCER_PRESENT, 1.0f);
    audioEngineParamSet(CB_AUDIO_SAUCER_LEVEL, 1.0f);
    audioEngineRender(samples, right, 256, 48000.0f);
    peak = 0.0f;
    for (i = 0; i < 256; ++i)
        {
        if (fabsf(samples[i]) > peak)
            peak = fabsf(samples[i]);
        }
    if (peak < 0.01f)
        {
        fprintf(stderr, "audio engine test failed: saucer flight produced no "
                "audible PCM\n");
        return 1;
        }
    audioEngineParamSet(CB_AUDIO_SAUCER_LEVEL, 0.0f);

    audioEngineEventEnqueue(CB_AUDIO_SAUCER_DESTROYED, 1.0f);
    audioEngineRender(samples, right, 256, 48000.0f);
    peak = 0.0f;
    for (i = 0; i < 256; ++i)
        if (fabsf(samples[i]) > peak)
            peak = fabsf(samples[i]);
    if (peak < 0.01f)
        {
        fprintf(
                stderr,
                "audio engine test failed: saucer destruction produced no PCM\n");
        return 1;
        }
        {
        unsigned int block;
        /*
         * Cross the old fixed 2.05 s cutoff.  DISINT must remain active for as
         * long as gameplay retains the destroyed saucer.
         */
        for (block = 0; block < 50; ++block)
            audioEngineRender(samples, right, 2048, 48000.0f);
        peak = 0.0f;
        for (i = 0; i < 2048; ++i)
            if (fabsf(samples[i]) > peak)
                peak = fabsf(samples[i]);
        if (peak < 0.01f)
            {
            fprintf(stderr,
                    "audio engine test failed: saucer destruction ended before "
                    "gameplay removed the saucer\n");
            return 1;
            }
        audioEngineParamSet(CB_AUDIO_SAUCER_PRESENT, 0.0f);
        for (block = 0; block < 20; ++block)
            audioEngineRender(samples, right, 2048, 48000.0f);
        peak = 0.0f;
        for (i = 0; i < 2048; ++i)
            if (fabsf(samples[i]) > peak)
                peak = fabsf(samples[i]);
        if (peak > idlePeak * 1.1f)
            {
            fprintf(
                    stderr,
                    "audio engine test failed: saucer destruction continued after "
                    "gameplay removed the saucer\n");
            return 1;
            }
        }

    for (i = 0; i < sizeof(pokey_events) / sizeof(pokey_events[0]); ++i)
        {
        unsigned int j;
        peak = 0.0f;
        audioEngineEventEnqueue(pokey_events[i], 1.0f);
        audioEngineRender(samples, right, 256, 48000.0f);
        for (j = 0; j < 256; ++j)
            if (fabsf(samples[j]) > peak)
                peak = fabsf(samples[j]);
        if (peak < 0.01f)
            {
            fprintf(stderr,
                    "audio engine test failed: POKEY event %d was inaudible\n",
                    (int)pokey_events[i]);
            return 1;
            }
        }

    audioEngineParamSet(CB_AUDIO_COLLISION_LEVEL, 1.0f);
    audioEngineRender(samples, right, 256, 48000.0f);
    if (buffer_is_silent(samples, 256) || buffer_is_silent(right, 256))
        {
        fprintf(stderr,
                "audio engine test failed: collision did not start boing\n");
        return 1;
        }
    audioEngineParamSet(CB_AUDIO_COLLISION_LEVEL, 0.0f);

    audioEngineParamSet(CB_AUDIO_ENABLED, 0.0f);
    audioEngineRender(samples, right, 256, 48000.0f);
    if (!buffer_is_silent(samples, 256) || !buffer_is_silent(right, 256))
        {
        fprintf(stderr,
                "audio engine test failed: muted engine was not silent\n");
        return 1;
        }

    puts("audio engine test passed");
    return 0;
    }
