#include "c_audio_engine.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SAMPLE_RATE 48000
#define BLOCK_FRAMES 256

static FILE *output;
static uint32_t frames_written;

static void put_u16(uint16_t value)
{
  fputc(value & 0xff, output);
  fputc(value >> 8, output);
}

static void put_u32(uint32_t value)
{
  put_u16(value & 0xffff);
  put_u16(value >> 16);
}

static void write_header(uint32_t frames)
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

static int16_t pcm16(float sample)
{
  if (sample > 1.0f) sample = 1.0f;
  if (sample < -1.0f) sample = -1.0f;
  return (int16_t) (sample * 32767.0f);
}

static void render(float seconds)
{
  float left[BLOCK_FRAMES], right[BLOCK_FRAMES];
  uint32_t remaining = (uint32_t) (seconds * SAMPLE_RATE + 0.5f);
  while (remaining) {
    unsigned int count = remaining > BLOCK_FRAMES ? BLOCK_FRAMES : remaining;
    unsigned int i;
    cb_audio_engine_render(left, right, count, SAMPLE_RATE);
    for (i = 0; i < count; ++i) {
      put_u16((uint16_t) pcm16(left[i]));
      put_u16((uint16_t) pcm16(right[i]));
    }
    frames_written += count;
    remaining -= count;
  }
}

int main(int argc, char **argv)
{
  const char *path = argc > 1 ? argv[1] : "cbzone-audio-test-pattern.wav";
  output = fopen(path, "wb");
  if (!output) {
    perror(path);
    return 1;
  }
  write_header(0);

  render(1.0f);                                      /* silence */
  cb_audio_engine_event(CB_AUDIO_SHELL_FIRE, 1.0f); /* 1.0 cannon */
  render(2.0f);
  cb_audio_engine_event(CB_AUDIO_EXPLOSION, 1.0f);  /* 3.0 impact */
  render(2.0f);
  cb_audio_engine_event(CB_AUDIO_PLAYER_DESTROYED, 1.0f); /* 5.0 death */
  render(3.0f);

  cb_audio_engine_set(CB_AUDIO_LEFT_TREAD, 1.0f);   /* 8.0 left */
  render(1.5f);
  cb_audio_engine_set(CB_AUDIO_LEFT_TREAD, 0.0f);
  render(0.75f);
  cb_audio_engine_set(CB_AUDIO_RIGHT_TREAD, 1.0f);  /* 10.25 right */
  render(1.5f);
  cb_audio_engine_set(CB_AUDIO_RIGHT_TREAD, 0.0f);
  render(0.75f);
  cb_audio_engine_set(CB_AUDIO_LEFT_TREAD, 1.0f);   /* 12.5 both */
  cb_audio_engine_set(CB_AUDIO_RIGHT_TREAD, 1.0f);
  render(2.0f);
  cb_audio_engine_set(CB_AUDIO_LEFT_TREAD, 0.0f);
  cb_audio_engine_set(CB_AUDIO_RIGHT_TREAD, 0.0f);
  render(0.75f);

  cb_audio_engine_set(CB_AUDIO_MISSILE_LEVEL, 0.2f); /* 15.25 distant */
  render(1.0f);
  cb_audio_engine_set(CB_AUDIO_MISSILE_LEVEL, 0.5f); /* 16.25 closing */
  render(1.0f);
  cb_audio_engine_set(CB_AUDIO_MISSILE_LEVEL, 1.0f); /* 17.25 close */
  render(1.0f);
  cb_audio_engine_set(CB_AUDIO_MISSILE_LEVEL, 0.0f);
  render(0.5f);

  cb_audio_engine_set(CB_AUDIO_SAUCER_LEVEL, 1.0f); /* 18.75 saucer */
  render(2.0f);
  cb_audio_engine_set(CB_AUDIO_SAUCER_LEVEL, 0.0f);
  render(0.5f);
  cb_audio_engine_event(CB_AUDIO_SAUCER_DESTROYED, 1.0f); /* 21.25 */
  render(1.0f);

  cb_audio_engine_event(CB_AUDIO_WARNING, 1.0f);       /* 22.25 warning */
  render(3.0f);
  cb_audio_engine_event(CB_AUDIO_RADAR_BEEP, 1.0f);    /* 25.25 radar */
  render(1.0f);
  cb_audio_engine_event(CB_AUDIO_BLOCKED, 1.0f);       /* 26.25 block */
  render(1.0f);
  cb_audio_engine_event(CB_AUDIO_BUMP, 1.0f);          /* 27.25 bump */
  render(2.5f);
  cb_audio_engine_event(CB_AUDIO_BONUS, 1.0f);         /* 29.75 bonus */
  render(4.0f);
  cb_audio_engine_event(CB_AUDIO_SUPER_BONUS, 1.0f);   /* 33.75 high score */
  render(10.5f);

  fseek(output, 0, SEEK_SET);
  write_header(frames_written);
  fclose(output);
  printf("wrote %s (%.2f seconds, stereo 48 kHz)\n",
         path, frames_written / (float) SAMPLE_RATE);
  return 0;
}
