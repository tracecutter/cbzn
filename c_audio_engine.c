#include "c_audio_engine.h"

#include <math.h>
#include <stddef.h>

#define AUDIO_QUEUE_SIZE 32

typedef struct {
  int kind;
  int command;
  float value;
} AudioCommand;

static AudioCommand commands[AUDIO_QUEUE_SIZE];
static unsigned int command_read;
static unsigned int command_write;

typedef struct {
  float clock_phase;
  unsigned int counter12;
  unsigned int counter10;
  float dc_previous_input;
  float dc_previous_output;
} EngineVoice;

typedef struct {
  unsigned char start;
  unsigned char frames;
  signed char change;
  unsigned char count;
} PokeySegment;

typedef struct {
  const PokeySegment *frequency[2];
  unsigned int frequency_count[2];
  const PokeySegment *control[2];
  unsigned int control_count[2];
} PokeyScore;

typedef struct {
  float shell;
  float explosion;
  float destruction;
  float tread;
  float missile;
  float saucer;
  float saucer_destroyed;
  float pokey;
  float bass;
  float master;
} AudioMix;

/* Mixer calibration is deliberately separate from recovered synthesis data. */
static const AudioMix mix = {
  0.72f, 0.78f, 0.88f, 0.20f, 0.13f,
  0.010f, 0.09f, 0.42f, 0.85f, 0.68f
};

/* The following state belongs exclusively to the audio callback. */
static float shell_envelope;
static float shell_level;
static float shell_hold;
static float shell_filter;
static float explosion_envelope;
static float explosion_level;
static float explosion_hold;
static float explosion_filter;
static float destruction_envelope;
static float left_tread_level;
static float right_tread_level;
/* Normalized proximity of the closest buzz bomb. */
static float missile_level;
static float saucer_level;
static float collision_level;
static EngineVoice left_engine;
static EngineVoice right_engine = { 0.37f, 3, 6, 0.0f, 0.0f };
static float saucer_phase;
static float saucer_sequence_time;
static float missile_phase;
static float missile_pulse_phase;
static float saucer_destroy_time;
static float saucer_destroy_phase;
static int pokey_effect;
static float pokey_effect_time;
static float pokey_effect_phase[2];
static unsigned int noise_lfsr = 0x1u;
static float noise_clock_phase;
static int noise_bit;
static int previous_noise_bit;
static int shell_noise_bit;
static int previous_explosion_clock_bit;
static int explosion_noise_bit;
static float left_bass;
static float right_bass;
static int enabled = 1;

enum {
  POKEY_NONE,
  POKEY_WARNING,
  POKEY_RADAR,
  POKEY_BLOCK,
  POKEY_BUMP,
  POKEY_BONUS,
  POKEY_SUPER_BONUS
};

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define PS(start, frames, change, count) \
  { (start), (frames), (change), (count) }

/* Literal transcriptions of the AUDF/AUDC sequences in Atari BZSOUN.MAC.
 * All timing is in the original 16 ms sound frames. */
static const PokeySegment warning_f[] = {
  PS(0x40, 2, -1, 0x18), PS(0x40, 2, -1, 0x18),
  PS(0x40, 2, -1, 0x18)
};
static const PokeySegment warning_c[] = { PS(0xa3, 0x30, 0, 3) };
static const PokeySegment radar_f[] = { PS(0x23, 0x10, 0, 1) };
static const PokeySegment radar_c[] = { PS(0xa3, 0x10, 0, 1) };
static const PokeySegment block_f[] = { PS(0x10, 1, 0, 0x20) };
static const PokeySegment block_c[] = { PS(0xc1, 0x10, -1, 2) };
static const PokeySegment bump_f[] = {
  PS(0xc0, 1, -10, 6), PS(0x84, 1, 9, 0x0c),
  PS(0xf0, 1, -8, 0x0c), PS(0x90, 1, 7, 0x0c),
  PS(0xe4, 1, -6, 0x0c), PS(0x9c, 1, 5, 0x0c),
  PS(0xd8, 1, -4, 0x0c), PS(0xa8, 1, 3, 0x0c),
  PS(0xcc, 1, -2, 0x0c), PS(0xb4, 1, 1, 0x0c)
};
static const PokeySegment bump_c[] = {
  PS(0xab, 4, -1, 9), PS(0xa2, 0x27, -1, 2)
};
static const PokeySegment bonus_f[] = { PS(0x10, 0x70, 0, 2) };
static const PokeySegment bonus_c[] = {
  PS(0xa2, 0x20, 0, 1), PS(0xa0, 0x20, 0, 1),
  PS(0xa2, 0x20, 0, 1), PS(0xa0, 0x20, 0, 1),
  PS(0xa2, 0x20, 0, 1), PS(0xa0, 0x20, 0, 1),
  PS(0xa2, 0x20, 0, 1)
};
static const PokeySegment super_f0[] = {
  PS(0xd9, 0x30, 0, 1), PS(0xa2, 0x30, 0, 1),
  PS(0x90, 0x30, 0, 1), PS(0x80, 0x30, 0, 1),
  PS(0x90, 0x30, 0, 1), PS(0xa2, 0x30, 0, 1),
  PS(0x90, 0x30, 0, 1), PS(0x80, 0x30, 0, 2),
  PS(0xa2, 0x30, 0, 4)
};
static const PokeySegment super_f1[] = {
  PS(0x6c, 0x30, 0, 1), PS(0x51, 0x30, 0, 1),
  PS(0x48, 0x30, 0, 1), PS(0x40, 0x30, 0, 1),
  PS(0x48, 0x30, 0, 1), PS(0x51, 0x30, 0, 1),
  PS(0x48, 0x30, 0, 1), PS(0x40, 0x30, 0, 2),
  PS(0x51, 0x30, 0, 4)
};
static const PokeySegment super_c[] = { PS(0xa7, 0x30, 0, 0x0d) };

static const PokeyScore pokey_scores[] = {
  {{NULL, NULL}, {0, 0}, {NULL, NULL}, {0, 0}},
  {{warning_f, NULL}, {ARRAY_COUNT(warning_f), 0},
   {warning_c, NULL}, {ARRAY_COUNT(warning_c), 0}},
  {{radar_f, NULL}, {ARRAY_COUNT(radar_f), 0},
   {radar_c, NULL}, {ARRAY_COUNT(radar_c), 0}},
  {{block_f, NULL}, {ARRAY_COUNT(block_f), 0},
   {block_c, NULL}, {ARRAY_COUNT(block_c), 0}},
  {{bump_f, NULL}, {ARRAY_COUNT(bump_f), 0},
   {bump_c, NULL}, {ARRAY_COUNT(bump_c), 0}},
  {{bonus_f, NULL}, {ARRAY_COUNT(bonus_f), 0},
   {bonus_c, NULL}, {ARRAY_COUNT(bonus_c), 0}},
  {{super_f0, super_f1}, {ARRAY_COUNT(super_f0), ARRAY_COUNT(super_f1)},
   {super_c, super_c}, {ARRAY_COUNT(super_c), ARRAY_COUNT(super_c)}}
};

/* Output balance only; the recovered register scores above remain literal.
 * The long two-channel tunes otherwise dominate the cabinet effects. */
static const float pokey_effect_gain[] = {
  0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.45f, 0.30f
};

/* Battlezone's discrete board clocks a 16-bit LFSR at 6 kHz.  The taps and
 * inversion are taken from the Atari circuit model preserved by MAME.  The
 * shell uses the first divide-by-two output; the explosion uses the slower,
 * irregular NAND-of-bits-11..14 clock path. */
static void advance_noise(float sample_rate)
{
  noise_clock_phase += 6000.0f / sample_rate;
  while (noise_clock_phase >= 1.0f) {
    unsigned int feedback;
    int explosion_clock;
    noise_clock_phase -= 1.0f;
    feedback = 1u ^ (((noise_lfsr >> 3) ^ (noise_lfsr >> 14)) & 1u);
    noise_lfsr = ((noise_lfsr << 1) | feedback) & 0xffffu;
    noise_bit = (noise_lfsr >> 15) & 1u;
    if (noise_bit && !previous_noise_bit)
      shell_noise_bit = !shell_noise_bit;
    previous_noise_bit = noise_bit;

    explosion_clock = !((noise_lfsr >> 11) & (noise_lfsr >> 12) &
                         (noise_lfsr >> 13) & (noise_lfsr >> 14) & 1u);
    if (explosion_clock && !previous_explosion_clock_bit)
      explosion_noise_bit = !explosion_noise_bit;
    previous_explosion_clock_bit = explosion_clock;
  }
}

static float rc_step(float current, float target, float seconds,
                     float sample_rate)
{
  float coefficient = 1.0f - expf(-1.0f / (seconds * sample_rate));
  return current + coefficient * (target - current);
}

/* The original motor is a 555 clock feeding modulo-12 and modulo-10 counter
 * chains, not a recording of an engine.  This reproduces that topology.  The
 * exact component values yield roughly a 485 Hz clock at the board's nominal
 * adjustment; speed raises it as the original ENGINE REV control did. */
static float engine_sample(EngineVoice *voice, float level, float sample_rate)
{
  float clock = 485.0f + 115.0f * level;
  float mixed;
  float high_passed;

  voice->clock_phase += clock / sample_rate;
  while (voice->clock_phase >= 1.0f) {
    voice->clock_phase -= 1.0f;
    voice->counter12 = (voice->counter12 + 1) % 12;
    voice->counter10 = (voice->counter10 + 1) % 10;
  }
  mixed = ((voice->counter12 & 4u) ? 1.0f : -1.0f) +
          ((voice->counter12 & 8u) ? 1.0f : -1.0f) +
          ((voice->counter10 & 4u) ? 1.0f : -1.0f) +
          ((voice->counter10 & 8u) ? 1.0f : -1.0f);
  mixed *= 0.25f;

  /* C29 AC-couples the four counter taps into the final mixer. */
  high_passed = mixed - voice->dc_previous_input +
                0.995f * voice->dc_previous_output;
  voice->dc_previous_input = mixed;
  voice->dc_previous_output = high_passed;
  return high_passed;
}

/* POKEY's nominal 64 kHz audio clock.  AUDC $A1/$A3 selects a pure square
 * wave at volume 1/3; AUDF is the divisor. */
static float pokey_pure_tone(float *phase, int divisor, float sample_rate)
{
  float frequency = 63920.0f / (2.0f * (divisor + 1));
  float sample = *phase < 0.5f ? 1.0f : -1.0f;
  *phase += frequency / sample_rate;
  if (*phase >= 1.0f) *phase -= 1.0f;
  return sample;
}

static int pokey_sequence_value(const PokeySegment *segments,
                                unsigned int segment_count, int frame,
                                int *value)
{
  unsigned int i;
  for (i = 0; i < segment_count; ++i) {
    int duration = segments[i].frames * segments[i].count;
    if (frame < duration) {
      int change = segments[i].frames ? frame / segments[i].frames : 0;
      *value = (segments[i].start + segments[i].change * change) & 0xff;
      return 1;
    }
    frame -= duration;
  }
  return 0;
}

static void start_pokey_effect(int effect);

static float pokey_score_sample(float sample_rate)
{
  const PokeyScore *score;
  int frame;
  float result = 0.0f;
  int active = 0;
  int channel;

  if (pokey_effect <= 0 ||
      pokey_effect >= (int) (sizeof(pokey_scores) / sizeof(pokey_scores[0])))
    return 0.0f;
  score = &pokey_scores[pokey_effect];
  frame = (int) (pokey_effect_time / 0.016f);
  for (channel = 0; channel < 2; ++channel) {
    int divisor, control;
    int frequency_active = pokey_sequence_value(score->frequency[channel],
      score->frequency_count[channel], frame, &divisor);
    int control_active = pokey_sequence_value(score->control[channel],
      score->control_count[channel], frame, &control);
    if (frequency_active && control_active) {
      int distortion = control & 0xf0;
      float volume = (control & 0x0f) / 15.0f;
      float wave;
      active = 1;
      if (distortion == 0xa0)
        wave = pokey_pure_tone(&pokey_effect_phase[channel], divisor,
                               sample_rate);
      else
        /* $C uses POKEY polynomial noise.  The recovered 6 kHz board LFSR
         * gives the same intentionally rough character at this fidelity. */
        wave = shell_noise_bit ? 1.0f : -1.0f;
      result += wave * volume * mix.pokey;
    }
  }
  if (active)
    pokey_effect_time += 1.0f / sample_rate;
  else {
    if (collision_level > 0.0f)
      start_pokey_effect(POKEY_BLOCK);
    else {
      pokey_effect = POKEY_NONE;
      pokey_effect_time = 0.0f;
    }
  }
  return result * pokey_effect_gain[pokey_effect];
}

static void start_pokey_effect(int effect)
{
  pokey_effect = effect;
  pokey_effect_time = 0.000001f;
  pokey_effect_phase[0] = 0.0f;
  pokey_effect_phase[1] = 0.0f;
}

static int saucer_divisor(float seconds)
{
  int step = ((int) (seconds / 0.016f)) & 31;
  return step < 16 ? 0x40 - step * 2 : 0x20 + (step - 16) * 2;
}

static int saucer_destroy_divisor(float seconds)
{
  int step = (int) (seconds / 0.016f);
  if (step >= 24) return -1;
  return 0x30 - (step % 12) * 4;
}

/* The buzz bomb is not a POKEY score.  The cabinet recording has a rough,
 * pulsed low tone which becomes both faster and louder during the approach.
 * Keep it procedural: two phases and the board LFSR are cheap enough for the
 * small embedded targets this backend is intended to support. */
static float missile_sample(float level, float sample_rate)
{
  float carrier_frequency = 58.0f + 54.0f * level;
  float pulse_frequency = 3.6f + 3.2f * level;
  float carrier;
  float pulse;

  missile_phase += carrier_frequency / sample_rate;
  if (missile_phase >= 1.0f) missile_phase -= 1.0f;
  missile_pulse_phase += pulse_frequency / sample_rate;
  if (missile_pulse_phase >= 1.0f) missile_pulse_phase -= 1.0f;

  carrier = missile_phase < 0.46f ? 1.0f : -1.0f;
  pulse = missile_pulse_phase < 0.62f ? 1.0f : 0.28f;
  return (0.82f * carrier + 0.18f * (noise_bit ? 1.0f : -1.0f)) * pulse;
}

static void queue_command(int kind, int command, float value)
{
  unsigned int write = __atomic_load_n(&command_write, __ATOMIC_RELAXED);
  unsigned int next = (write + 1) % AUDIO_QUEUE_SIZE;
  if (next == __atomic_load_n(&command_read, __ATOMIC_ACQUIRE))
    return;
  commands[write].kind = kind;
  commands[write].command = command;
  commands[write].value = value;
  __atomic_store_n(&command_write, next, __ATOMIC_RELEASE);
}

void cb_audio_engine_event(CbAudioEvent event, float intensity)
{
  queue_command(1, event, intensity);
}

void cb_audio_engine_set(CbAudioParameter parameter, float value)
{
  if (parameter == CB_AUDIO_ENABLED)
    __atomic_store_n(&enabled, value != 0.0f, __ATOMIC_RELEASE);
  else
    queue_command(2, parameter, value);
}

static void consume_commands(void)
{
  unsigned int read = __atomic_load_n(&command_read, __ATOMIC_RELAXED);
  unsigned int write = __atomic_load_n(&command_write, __ATOMIC_ACQUIRE);
  while (read != write) {
    AudioCommand command = commands[read];
    if (command.kind == 1) {
      if (command.command == CB_AUDIO_ALERT ||
          command.command == CB_AUDIO_RADAR_BEEP)
        start_pokey_effect(2);
      else if (command.command == CB_AUDIO_WARNING)
        start_pokey_effect(1);
      else if (command.command == CB_AUDIO_BLOCKED)
        start_pokey_effect(3);
      else if (command.command == CB_AUDIO_BUMP)
        start_pokey_effect(4);
      else if (command.command == CB_AUDIO_BONUS)
        start_pokey_effect(5);
      else if (command.command == CB_AUDIO_SUPER_BONUS)
        start_pokey_effect(6);
      else if (command.command == CB_AUDIO_SHELL_FIRE) {
        shell_level = command.value;
        if (shell_level > 1.0f) shell_level = 1.0f;
        shell_hold = 0.075f;
      }
      else if (command.command == CB_AUDIO_EXPLOSION) {
        explosion_level = command.value;
        if (explosion_level > 1.0f) explosion_level = 1.0f;
        explosion_hold = 0.18f;
      }
      else if (command.command == CB_AUDIO_PLAYER_DESTROYED) {
        destruction_envelope = command.value;
        if (destruction_envelope > 1.0f) destruction_envelope = 1.0f;
      }
      else if (command.command == CB_AUDIO_SAUCER_DESTROYED) {
        saucer_destroy_time = 0.000001f;
        saucer_destroy_phase = 0.0f;
      }
    }
    else if (command.kind == 2) {
      if (command.command == CB_AUDIO_LEFT_TREAD)
        left_tread_level = fabsf(command.value);
      else if (command.command == CB_AUDIO_RIGHT_TREAD)
        right_tread_level = fabsf(command.value);
      else if (command.command == CB_AUDIO_MISSILE_LEVEL)
        missile_level = command.value;
      else if (command.command == CB_AUDIO_SAUCER_LEVEL)
        saucer_level = command.value;
      else if (command.command == CB_AUDIO_COLLISION_LEVEL) {
        if (command.value > 0.0f && collision_level <= 0.0f)
          start_pokey_effect(POKEY_BUMP);
        collision_level = command.value;
      }
    }
    read = (read + 1) % AUDIO_QUEUE_SIZE;
  }
  __atomic_store_n(&command_read, read, __ATOMIC_RELEASE);
}

void cb_audio_engine_render(float *left, float *right,
                            unsigned int frames, float sample_rate)
{
  unsigned int i;
  float destruction_decay = powf(0.001f, 1.0f / (sample_rate * 1.7f));
  float bass_alpha = 1.0f - expf(-6.28318530718f * 180.0f / sample_rate);

  consume_commands();
  if (!__atomic_load_n(&enabled, __ATOMIC_ACQUIRE)) {
    for (i = 0; i < frames; ++i) left[i] = right[i] = 0.0f;
    return;
  }

  for (i = 0; i < frames; ++i) {
    float shell_noise;
    float explosion_noise;
    float center;
    float left_output;
    float right_output;
    advance_noise(sample_rate);
    shell_noise = shell_noise_bit ? 1.0f : -1.0f;
    explosion_noise = explosion_noise_bit ? 1.0f : -1.0f;

    /* Atari C9: (R14 + R15) * 4.7 uF = 108 ms shell decay.  C21 and
     * R32 form the much faster spectral filter around that envelope. */
    shell_envelope = rc_step(shell_envelope,
      shell_hold > 0.0f ? shell_level : 0.0f,
      shell_hold > 0.0f ? 0.008f : 0.1081f, sample_rate);
    shell_filter = rc_step(shell_filter, shell_noise, 0.00155f, sample_rate);
    center = shell_filter * shell_envelope * mix.shell;

    /* Explosion C14: (R17 + R16) * 10 uF = 230 ms.  Its divided noise
     * accounts for the distinct, coarser blast texture. */
    explosion_envelope = rc_step(explosion_envelope,
      explosion_hold > 0.0f ? explosion_level : 0.0f,
      explosion_hold > 0.0f ? 0.015f : 0.23f, sample_rate);
    explosion_filter = rc_step(explosion_filter, explosion_noise,
                               0.00155f, sample_rate);
    center += explosion_filter * explosion_envelope * mix.explosion;
    center += explosion_filter * destruction_envelope * mix.destruction;

    left_output = right_output = center;
    if (left_tread_level > 0.001f) {
      left_output += engine_sample(&left_engine, left_tread_level,
                                   sample_rate) * left_tread_level * mix.tread;
    }
    if (right_tread_level > 0.001f) {
      right_output += engine_sample(&right_engine, right_tread_level,
                                    sample_rate) * right_tread_level * mix.tread;
    }
    if (missile_level > 0.001f) {
      float gain = missile_level * missile_level;
      center = missile_sample(missile_level, sample_rate) * gain * mix.missile;
      left_output += center;
      right_output += center;
    }
    else {
      missile_phase = 0.0f;
      missile_pulse_phase = 0.0f;
    }
    if (saucer_level > 0.001f) {
      /* Atari BZSOUN SA1: $40 down by 2 for 16 frames, then $20 up by 2
       * for 16 frames.  The game refreshed the sound while the saucer was
       * present; looping the 512 ms score is equivalent here. */
      center = pokey_pure_tone(&saucer_phase,
        saucer_divisor(saucer_sequence_time), sample_rate) *
        saucer_level * mix.saucer;
      left_output += center;
      right_output += center;
      saucer_sequence_time += 1.0f / sample_rate;
    }
    else {
      saucer_sequence_time = 0.0f;
      saucer_phase = 0.0f;
    }
    if (saucer_destroy_time > 0.0f) {
      int divisor = saucer_destroy_divisor(saucer_destroy_time);
      if (divisor >= 0) {
        /* BZSOUN DS1: $30 down by 4 for 12 frames, repeated once; DS2
         * selects pure-tone distortion $A at volume 3. */
        center = pokey_pure_tone(&saucer_destroy_phase, divisor,
                                 sample_rate) * mix.saucer_destroyed;
        left_output += center;
        right_output += center;
        saucer_destroy_time += 1.0f / sample_rate;
      }
      else
        saucer_destroy_time = 0.0f;
    }
    center = pokey_score_sample(sample_rate);
    left_output += center;
    right_output += center;

    /* One-pole 180 Hz low shelf: cheap enough for a small MCU, state-only,
     * and applied after the authentic voices so their timing stays intact.
     * Master attenuation provides headroom for overlapping effects. */
    left_bass += bass_alpha * (left_output - left_bass);
    right_bass += bass_alpha * (right_output - right_bass);
    left_output = (left_output + mix.bass * left_bass) * mix.master;
    right_output = (right_output + mix.bass * right_bass) * mix.master;

    if (left_output > 0.95f) left_output = 0.95f;
    if (left_output < -0.95f) left_output = -0.95f;
    if (right_output > 0.95f) right_output = 0.95f;
    if (right_output < -0.95f) right_output = -0.95f;
    left[i] = left_output;
    right[i] = right_output;
    if (shell_hold > 0.0f) {
      shell_hold -= 1.0f / sample_rate;
      if (shell_hold < 0.0f) shell_hold = 0.0f;
    }
    if (explosion_hold > 0.0f) {
      explosion_hold -= 1.0f / sample_rate;
      if (explosion_hold < 0.0f) explosion_hold = 0.0f;
    }
    destruction_envelope *= destruction_decay;
    if (shell_envelope < 0.0001f) shell_envelope = 0.0f;
    if (explosion_envelope < 0.0001f) explosion_envelope = 0.0f;
    if (destruction_envelope < 0.0001f) destruction_envelope = 0.0f;
  }
}
