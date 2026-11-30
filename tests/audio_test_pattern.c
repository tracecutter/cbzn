#include "cpkg.h"
#include "private/audio/engine.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SAMPLE_RATE 48000
#define BLOCK_FRAMES 256

static FILE *output;
static uint32_t frames_written;

/*******************************************************************************
*
* put_u16 - write a little-endian 16-bit field
*/

LOCAL void put_u16
    (
    uint16_t value             /* value to write */
    )
    {
    fputc(value & 0xff, output);
    fputc(value >> 8, output);
    }

/*******************************************************************************
*
* put_u32 - write a little-endian 32-bit field
*/

LOCAL void put_u32
    (
    uint32_t value             /* value to write */
    )
    {
    put_u16(value & 0xffff);
    put_u16(value >> 16);
    }

/*******************************************************************************
*
* write_header - write a stereo PCM WAV header at the current file position
*/

LOCAL void write_header
    (
    uint32_t frames            /* number of stereo sample frames */
    )
    {
    uint32_t data_size = frames * 2 * sizeof(int16_t);
    fwrite("RIFF", 1, 4, output);
    put_u32(36 + data_size);
    fwrite("WAVEfmt ", 1, 8, output);
    put_u32(16);
    put_u16(1);
    put_u16(2);
    put_u32(SAMPLE_RATE);
    put_u32(SAMPLE_RATE * 2 * sizeof(int16_t));
    put_u16(2 * sizeof(int16_t));
    put_u16(16);
    fwrite("data", 1, 4, output);
    put_u32(data_size);
    }

/*******************************************************************************
*
* pcm16 - clamp and convert a floating-point sample to PCM
*
* RETURNS: The signed 16-bit sample.
*/

LOCAL int16_t pcm16
    (
    float sample               /* sample to convert */
    )
    {
    if (sample > 1.0f)
        sample = 1.0f;
    if (sample < -1.0f)
        sample = -1.0f;
    return (int16_t)(sample * 32767.0f);
    }

/*******************************************************************************
*
* render - append synthesized audio to the test pattern
*/

LOCAL void render
    (
    float seconds              /* duration in seconds */
    )
    {
    float left[BLOCK_FRAMES], right[BLOCK_FRAMES];
    uint32_t remaining = (uint32_t)(seconds * SAMPLE_RATE + 0.5f);
    while (remaining)
        {
        unsigned int count =
            remaining > BLOCK_FRAMES ? BLOCK_FRAMES : remaining;
        unsigned int i;
        audioEngineRender(left, right, count, SAMPLE_RATE);
        for (i = 0; i < count; ++i)
            {
            put_u16((uint16_t)pcm16(left[i]));
            put_u16((uint16_t)pcm16(right[i]));
            }
        frames_written += count;
        remaining -= count;
        }
    }

/*******************************************************************************
*
* main - generate the audio listening pattern WAV
*
* RETURNS: 0 on completion, or 1 when the output file cannot be opened.
*/

int main
    (
    int argc,                  /* number of command-line arguments */
    char **argv                /* argument vector with optional output path */
    )
    {
    const char *path = argc > 1 ? argv[1] : "cbzone-audio-test-pattern.wav";
    output = fopen(path, "wb");
    if (!output)
        {
        perror(path);
        return 1;
        }
    write_header(0);

    render(1.0f);                                             /* 0.0 silence */
    audioEngineEventEnqueue(CB_AUDIO_SHELL_FIRE, 1.0f);       /* 1.0 cannon */
    render(2.0f);
    audioEngineEventEnqueue(CB_AUDIO_EXPLOSION, 1.0f);        /* 3.0 impact */
    render(2.0f);
    audioEngineEventEnqueue(CB_AUDIO_PLAYER_DESTROYED, 1.0f); /* 5.0 death */
    render(4.0f);

    audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 0.2f); /* 9.0 distant */
    render(1.0f);
    audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 0.5f); /* 10.0 closing */
    render(1.0f);
    audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 1.0f); /* 11.0 close */
    render(1.0f);
    audioEngineParamSet(CB_AUDIO_MISSILE_LEVEL, 0.0f);
    render(0.5f);

    audioEngineParamSet(CB_AUDIO_SAUCER_PRESENT, 1.0f);
    audioEngineParamSet(CB_AUDIO_SAUCER_LEVEL, 1.0f); /* 12.5 saucer */
    render(0.9f);
    audioEngineParamSet(CB_AUDIO_SAUCER_LEVEL, 0.0f);
    audioEngineEventEnqueue(CB_AUDIO_SAUCER_DESTROYED, 1.0f); /* 13.4 hit */
    render(2.1f);                                             /* blink to 15.45 */
    audioEngineParamSet(CB_AUDIO_SAUCER_PRESENT, 0.0f);       /* saucer removed */
    render(0.5f);

    audioEngineEventEnqueue(CB_AUDIO_WARNING, 1.0f);     /* 16.0 warning */
    render(3.0f);
    audioEngineEventEnqueue(CB_AUDIO_RADAR_BEEP, 1.0f);  /* 19.0 radar */
    render(1.0f);
    audioEngineEventEnqueue(CB_AUDIO_BLOCKED, 1.0f);     /* 20.0 block */
    render(1.0f);
    audioEngineEventEnqueue(CB_AUDIO_BUMP, 1.0f);        /* 21.0 bump */
    render(2.5f);
    audioEngineEventEnqueue(CB_AUDIO_BONUS, 1.0f);       /* 23.5 bonus */
    render(4.0f);
    audioEngineEventEnqueue(CB_AUDIO_SUPER_BONUS, 1.0f); /* 27.5 super bonus */
    render(3.5f);
    audioEngineEventEnqueue(CB_AUDIO_GAME_OVER, 1.0f);   /* 31.0 outro + blast */
    render(7.5f);

    fseek(output, 0, SEEK_SET);
    write_header(frames_written);
    fclose(output);
    printf("wrote %s (%.2f seconds, stereo 48 kHz)\n", path,
           frames_written / (float)SAMPLE_RATE);
    return 0;
    }
