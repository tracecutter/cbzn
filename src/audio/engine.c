/* engine.c - synthesize and mix game audio */

/*
DESCRIPTION [[guide.audio]]
The game sends one-shot events and continuous controls through the
presentation interface. On macOS, the backend queues them for the audio
render callback. The callback drains the commands, synthesizes POKEY
sequences and discrete-board effects, and mixes stereo sample buffers
for AVFoundation.

Left and right tank treads drive separate engine voices. The engine
models the cabinet's rev ramp inside each voice. Missile and saucer
controls set their audible levels as the simulation runs. The synthesis
is generated at runtime from oscillator state and effect data.
*/

#include "cpkg.h"
#include "private/audio/engine.h"

#include <math.h>
#include <stddef.h>

#define AUDIO_QUEUE_SIZE 32
/*
 * BZONE calls MODSND from its 4 ms interrupt.  Keep the recovered scores on
 * this named clock; empirically verified exceptions are named alongside it.
 */
#define BATTLEZONE_SOUND_FRAME_SECONDS 0.004f
/*
 * The reusable BZSOUN module documents a nominal 16 ms sequencer frame, but
 * Battlezone integrates MODSND on its 4 ms interrupt.  The cabinet capture
 * confirms DS1's 12-step ramp takes about 50 ms, i.e. the same 4 ms clock.
 * DISINT replaces SAUSND on the POKEY channels; it is not an added voice.
 */
#define SAUCER_DESTROY_FRAME_SECONDS BATTLEZONE_SOUND_FRAME_SECONDS
typedef struct
    {
    int kind;
    int command;
    float value;
    } AudioCommand;

/* locals */

static AudioCommand commands[AUDIO_QUEUE_SIZE];
static unsigned int commandReadIx;
static unsigned int commandWriteIx;

typedef struct
    {
    float clock_phase;
    unsigned int counter12;
    unsigned int counter10;
    float dc_previous_input;
    float dc_previous_output;
    float rev;
    float speaker_body;
    float speaker_presence;
    } EngineVoice;

typedef struct
    {
    unsigned char start;
    unsigned char frames;
    signed char change;
    unsigned char count;
    } PokeySegment;

typedef struct
    {
    const PokeySegment *frequency[2];
    unsigned int frequency_count[2];
    const PokeySegment *control[2];
    unsigned int control_count[2];
    } PokeyScore;

typedef struct
    {
    float shell;
    float explosion;
    float destruction;
    float tread;
    float missile;
    float saucer;
    float pokey;
    float bass;
    float master;
    } AudioMix;

/*
 * Mixer calibration is deliberately separate from recovered synthesis data.
 * The Audio II schematic's final LM324 summer uses 100K inputs for shell and
 * explosion, 33K for ENGINE OUT, and 330K for POKEY/STUFF OUT.  Preserve
 * those approximate 1 : 3 : 0.3 relationships after normalizing the very
 * different procedural source amplitudes.
 */
static const AudioMix mix = {0.30f,  0.30f, 0.88f, 0.04f, 0.13f,
                             0.006f, 0.09f, 0.30f, 2.50f};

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
static float missile_smoothed_level;
static float saucer_level;
static int saucer_present;
static float collision_level;
static EngineVoice left_engine;
static EngineVoice right_engine = {0.37f, 3, 6, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
static float saucer_phase;
static float saucer_sequence_time;
static float saucer_blink_time;
static int saucer_destroyed_latched;
static float missile_phase;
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
static float compressor_envelope;
static float compressor_gain = 1.0f;
static int game_over_explosion_pending;
static int outro_silence;
static int enabled = 1;

enum
    {
    POKEY_NONE,
    POKEY_WARNING,
    POKEY_RADAR,
    POKEY_BLOCK,
    POKEY_BUMP,
    POKEY_BONUS,
    POKEY_SUPER_BONUS
    };

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define PS(start, frames, change, count) {(start), (frames), (change), (count)}

/*
 * Literal transcriptions of the AUDF/AUDC sequences in Atari BZSOUN.MAC.
 * Segment timing is in Battlezone's 4 ms sound-interrupt frames.
 */
static const PokeySegment warning_f[] = {
    PS(0x40, 2, -1, 0x18), PS(0x40, 2, -1, 0x18), PS(0x40, 2, -1, 0x18)
    };
static const PokeySegment warning_c[] = {PS(0xa3, 0x30, 0, 3)};
static const PokeySegment radar_f[] = {PS(0x23, 0x10, 0, 1)};
static const PokeySegment radar_c[] = {PS(0xa3, 0x10, 0, 1)};
static const PokeySegment block_f[] = {PS(0x10, 1, 0, 0x20)};
static const PokeySegment block_c[] = {PS(0xc1, 0x10, -1, 2)};
static const PokeySegment bump_f[] = {
    PS(0xc0, 1, -10, 6),   PS(0x84, 1, 9, 0x0c),  PS(0xf0, 1, -8, 0x0c),
    PS(0x90, 1, 7, 0x0c),  PS(0xe4, 1, -6, 0x0c), PS(0x9c, 1, 5, 0x0c),
    PS(0xd8, 1, -4, 0x0c), PS(0xa8, 1, 3, 0x0c),  PS(0xcc, 1, -2, 0x0c),
    PS(0xb4, 1, 1, 0x0c)
    };
static const PokeySegment bump_c[] = {PS(0xab, 4, -1, 9),
                                      PS(0xa2, 0x27, -1, 2)};
static const PokeySegment bonus_f[] = {PS(0x10, 0x70, 0, 2)};
static const PokeySegment bonus_c[] = {
    PS(0xa2, 0x20, 0, 1), PS(0xa0, 0x20, 0, 1), PS(0xa2, 0x20, 0, 1),
    PS(0xa0, 0x20, 0, 1), PS(0xa2, 0x20, 0, 1), PS(0xa0, 0x20, 0, 1),
    PS(0xa2, 0x20, 0, 1)
    };
static const PokeySegment super_f0[] = {
    PS(0xd9, 0x30, 0, 1), PS(0xa2, 0x30, 0, 1), PS(0x90, 0x30, 0, 1),
    PS(0x80, 0x30, 0, 1), PS(0x90, 0x30, 0, 1), PS(0xa2, 0x30, 0, 1),
    PS(0x90, 0x30, 0, 1), PS(0x80, 0x30, 0, 2), PS(0xa2, 0x30, 0, 4)
    };
static const PokeySegment super_f1[] = {
    PS(0x6c, 0x30, 0, 1), PS(0x51, 0x30, 0, 1), PS(0x48, 0x30, 0, 1),
    PS(0x40, 0x30, 0, 1), PS(0x48, 0x30, 0, 1), PS(0x51, 0x30, 0, 1),
    PS(0x48, 0x30, 0, 1), PS(0x40, 0x30, 0, 2), PS(0x51, 0x30, 0, 4)
    };
static const PokeySegment super_c[] = {PS(0xa7, 0x30, 0, 0x0d)};

static const PokeyScore pokey_scores[] = {
        {
            {NULL, NULL}, {0, 0}, {NULL, NULL}, {0, 0}
        },
        {
            {warning_f, NULL},
            {ARRAY_COUNT(warning_f), 0},
            {warning_c, NULL},
            {ARRAY_COUNT(warning_c), 0}
        },
        {
            {radar_f, NULL},
            {ARRAY_COUNT(radar_f), 0},
            {radar_c, NULL},
            {ARRAY_COUNT(radar_c), 0}
        },
        {
            {block_f, NULL},
            {ARRAY_COUNT(block_f), 0},
            {block_c, NULL},
            {ARRAY_COUNT(block_c), 0}
        },
        {
            {bump_f, NULL},
            {ARRAY_COUNT(bump_f), 0},
            {bump_c, NULL},
            {ARRAY_COUNT(bump_c), 0}
        },
        {
            {bonus_f, NULL},
            {ARRAY_COUNT(bonus_f), 0},
            {bonus_c, NULL},
            {ARRAY_COUNT(bonus_c), 0}
        },
        {
            {super_f0, super_f1},
            {ARRAY_COUNT(super_f0), ARRAY_COUNT(super_f1)},
            {super_c, super_c},
            {ARRAY_COUNT(super_c), ARRAY_COUNT(super_c)}
        }
    };

/*
 * Output balance only; the recovered register scores above remain literal.
 * The long two-channel tunes otherwise dominate the cabinet effects.
 */
static const float pokey_effect_gain[] = {0.0f, 1.0f,  1.0f, 1.0f,
                                          1.0f, 0.45f, 0.30f};

/* forward declarations */

static void pokeyEffectStart(int effect);

/*******************************************************************************
*
* noiseAdvance - advance the discrete-board noise generator
*
* Battlezone's discrete board clocks a 16-bit LFSR at 6 kHz.  The taps and
* inversion are taken from the Atari circuit model preserved by MAME.  The
* shell uses the first divide-by-two output; the explosion uses the slower,
* irregular NAND-of-bits-11..14 clock path.
*/

LOCAL void noiseAdvance
    (
    float sample_rate          /* output sample rate in Hz */
    )
    {
    noise_clock_phase += 6000.0f / sample_rate;
    while (noise_clock_phase >= 1.0f)
        {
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

/*******************************************************************************
*
* rc_step - advance a first-order RC filter by one sample
*
* RETURNS: The next filtered value.
*/

LOCAL float rc_step
    (
    float current,             /* previous filtered value */
    float target,              /* input value */
    float seconds,             /* time constant in seconds */
    float sample_rate          /* output sample rate in Hz */
    )
    {
    float coefficient = 1.0f - expf(-1.0f / (seconds * sample_rate));
    return current + coefficient * (target - current);
    }

/*******************************************************************************
*
* engine_sample - synthesize one sample of the tank engine
*
* The game writes one bit: LIDLE while stopped and HIDLE for every moving
* tread state.  The cabinet does not jump acoustically between those states;
* its analogue ENGINE REV voltage slews the 555 clock and output level.  Keep
* that inertia inside the voice so the simulation remains four-switch/binary.
* The attack measured from the cabinet reference takes roughly a second to
* settle; release is slightly more leisurely.
*
* RETURNS: The filtered engine sample.
*/

LOCAL float engine_sample
    (
    EngineVoice *pVoice,       /* engine voice and filter state */
    float high_idle,           /* amount of high idle */
    float sample_rate          /* output sample rate in Hz */
    )
    {
    float target = high_idle > 0.01f ? 1.0f : 0.0f;
    float time_constant = target > pVoice->rev ? 0.30f : 0.42f;
    float clock;
    float mixed;
    float high_passed;
    float body_alpha;
    float presence_alpha;

    pVoice->rev = rc_step(pVoice->rev, target, time_constant, sample_rate);
    clock = 485.0f + 115.0f * pVoice->rev;

    pVoice->clock_phase += clock / sample_rate;
    while (pVoice->clock_phase >= 1.0f)
        {
        pVoice->clock_phase -= 1.0f;
        pVoice->counter12 = (pVoice->counter12 + 1) % 12;
        pVoice->counter10 = (pVoice->counter10 + 1) % 10;
        }
    mixed = ((pVoice->counter12 & 4u) ? 1.0f : -1.0f) +
            ((pVoice->counter12 & 8u) ? 1.0f : -1.0f) +
            ((pVoice->counter10 & 4u) ? 1.0f : -1.0f) +
            ((pVoice->counter10 & 8u) ? 1.0f : -1.0f);
    mixed *= 0.25f;

    /*
     * C29 AC-couples the four counter taps into the final mixer.  Keep its
     * corner below the counter chains' 10 Hz common cycle.  The earlier 0.995
     * coefficient put the corner near 38 Hz at 48 kHz and stripped away the
     * cabinet recording's characteristic low, throaty beat.
     */
    high_passed = mixed - pVoice->dc_previous_input +
                  0.9995f * pVoice->dc_previous_output;
    pVoice->dc_previous_input = mixed;
    pVoice->dc_previous_output = high_passed;

    /*
     * ENGINE OUT drove its own cabinet speaker path rather than sharing the
     * small-signal response of the POKEY/effects mix.  Approximate that woofer
     * and enclosure with two inexpensive one-pole paths: a strong 180 Hz body
     * and a quieter 700 Hz presence path.  This preserves the counter waveform
     * while giving its 10/50/60/100/120 Hz components the physical weight heard
     * in cabinet recordings.
     */
    body_alpha = 1.0f - expf(-6.28318530718f * 180.0f / sample_rate);
    presence_alpha = 1.0f - expf(-6.28318530718f * 700.0f / sample_rate);
    pVoice->speaker_body += body_alpha * (high_passed - pVoice->speaker_body);
    pVoice->speaker_presence +=
        presence_alpha * (high_passed - pVoice->speaker_presence);
    return 1.60f * pVoice->speaker_body + 0.45f * pVoice->speaker_presence;
    }

/*******************************************************************************
*
* pokey_pure_tone_clock - advance a POKEY tone at the supplied clock rate
*
* POKEY's nominal 64 kHz audio clock.  AUDC $A1/$A3 selects a pure square
* wave at volume 1/3; AUDF is the divisor.
*
* RETURNS: The bipolar tone sample.
*/

LOCAL float pokey_pure_tone_clock
    (
    float *pPhase,             /* oscillator phase to update */
    int divisor,               /* frequency divisor */
    float clock,               /* POKEY clock rate in Hz */
    float sample_rate          /* output sample rate in Hz */
    )
    {
    float frequency = clock / (2.0f * (divisor + 1));
    float sample = *pPhase < 0.5f ? 1.0f : -1.0f;
    *pPhase += frequency / sample_rate;
    if (*pPhase >= 1.0f)
        *pPhase -= 1.0f;
    return sample;
    }

/*******************************************************************************
*
* pokey_pure_tone - advance a tone using the default POKEY clock
*
* RETURNS: The bipolar tone sample.
*/

LOCAL float pokey_pure_tone
    (
    float *pPhase,             /* oscillator phase to update */
    int divisor,               /* frequency divisor */
    float sample_rate          /* output sample rate in Hz */
    )
    {
    return pokey_pure_tone_clock(pPhase, divisor, 63920.0f, sample_rate);
    }

/*******************************************************************************
*
* pokey_sequence_value - look up a register value for an effect frame
*
* RETURNS: 1 when a value was written, otherwise 0.
*/

LOCAL int pokey_sequence_value
    (
    const PokeySegment *pSegments, /* sequence of register segments */
    unsigned int segment_count,    /* number of sequence segments */
    int frame,                     /* frame index in the sequence */
    int *pValue                    /* output register value */
    )
    {
    unsigned int i;
    for (i = 0; i < segment_count; ++i)
        {
        int duration = pSegments[i].frames * pSegments[i].count;
        if (frame < duration)
            {
            int change = pSegments[i].frames ? frame / pSegments[i].frames : 0;
            *pValue =
                (pSegments[i].start + pSegments[i].change * change) & 0xff;
            return 1;
            }
        frame -= duration;
        }
    return 0;
    }

/*******************************************************************************
*
* pokey_score_sample - render the active POKEY effect sequence
*
* RETURNS: The scaled effect sample, or zero when the effect is inactive or ends.
*/

LOCAL float pokey_score_sample
    (
    float sample_rate          /* output sample rate in Hz */
    )
    {
    const PokeyScore *pScore;
    int frame;
    float result = 0.0f;
    int active = 0;
    int channel;

    if (pokey_effect <= 0 ||
        pokey_effect >= (int)(sizeof(pokey_scores) / sizeof(pokey_scores[0])))
        return 0.0f;
    pScore = &pokey_scores[pokey_effect];
    /*
     * Battlezone services MODSND from its 4 ms interrupt.  BZSOUN.MAC's
     * generic 16 ms comment does not describe this game's integration.
     */
    frame = (int)(pokey_effect_time / BATTLEZONE_SOUND_FRAME_SECONDS);
    for (channel = 0; channel < 2; ++channel)
        {
        int divisor, control;
        int frequency_active = pokey_sequence_value(
                                                    pScore->frequency[channel], pScore->frequency_count[channel], frame,
                                                    &divisor);
        int control_active = pokey_sequence_value(
                                                  pScore->control[channel], pScore->control_count[channel], frame,
                                                  &control);
        if (frequency_active && control_active)
            {
            int distortion = control & 0xf0;
            float volume = (control & 0x0f) / 15.0f;
            float wave;
            active = 1;
            if (distortion == 0xa0)
                wave = pokey_pure_tone(&pokey_effect_phase[channel], divisor,
                                       sample_rate);
            else
                /*
                 * $C uses POKEY polynomial noise.  The recovered 6 kHz board LFSR
                 * gives the same intentionally rough character at this fidelity.
                 */
                wave = shell_noise_bit ? 1.0f : -1.0f;
            result += wave * volume * mix.pokey;
            }
        }
    if (active)
        pokey_effect_time += 1.0f / sample_rate;
    else
        {
        if (game_over_explosion_pending)
            {
            destruction_envelope = 1.0f;
            game_over_explosion_pending = 0;
            }
        if (collision_level > 0.0f)
            pokeyEffectStart(POKEY_BLOCK);
        else
            {
            pokey_effect = POKEY_NONE;
            pokey_effect_time = 0.0f;
            }
        }
    return result * pokey_effect_gain[pokey_effect];
    }

/*******************************************************************************
*
* pokeyEffectStart - start a POKEY effect sequence
*/

LOCAL void pokeyEffectStart
    (
    int effect                 /* effect index */
    )
    {
    pokey_effect = effect;
    pokey_effect_time = 0.000001f;
    pokey_effect_phase[0] = 0.0f;
    pokey_effect_phase[1] = 0.0f;
    }

/*******************************************************************************
*
* saucer_divisor - select the flight tone divisor
*
* RETURNS: The POKEY frequency divisor for this point in flight.
*/

LOCAL int saucer_divisor
    (
    float seconds              /* elapsed effect time in seconds */
    )
    {
    int step = ((int)(seconds / BATTLEZONE_SOUND_FRAME_SECONDS)) & 63;
    int half_step = step & 15;
    return ((step >> 4) & 1) == 0 ? 0x40 - half_step * 2 : 0x20 + half_step * 2;
    }

/*******************************************************************************
*
* saucer_destroy_divisor - select the saucer hit tone divisor
*
* RETURNS: The POKEY frequency divisor for this point in the hit sequence.
*/

LOCAL int saucer_destroy_divisor
    (
    float seconds              /* elapsed effect time in seconds */
    )
    {
    int step = (int)(seconds / SAUCER_DESTROY_FRAME_SECONDS);
    /*
     * Atari DS1: $30, decrement 4 for 12 changes; repeat once.  Repeating the
     * 24-frame program while the destroyed saucer blinks models the repeated
     * DISINT retrigger visible and audible in the cabinet capture.
     */
    step %= 24;
    return 0x30 - (step % 12) * 4;
    }

/*******************************************************************************
*
* missile_sample - render one sample of the missile tone
*
* The original initializes POKEY channels 3 and 4 to AUDF $FE, then writes
* the same AUDC $A0..$AF to both according to distance.  Thus proximity
* changes volume only: pitch and distortion remain fixed.  One oscillator
* is sufficient here because the two digital channels are identical and
* their summed level is accounted for by the mixer calibration.
*
* RETURNS: The missile oscillator sample.
*/

LOCAL float missile_sample
    (
    float sample_rate          /* output sample rate in Hz */
    )
    {
    return pokey_pure_tone(&missile_phase, 0xfe, sample_rate);
    }

/*******************************************************************************
*
* commandQueuePush - enqueue an audio command for the render thread
*/

LOCAL void commandQueuePush
    (
    int kind,                  /* command kind */
    int command,               /* event or parameter identifier */
    float value                /* command payload */
    )
    {
    unsigned int write = __atomic_load_n(&commandWriteIx, __ATOMIC_RELAXED);
    unsigned int next = (write + 1) % AUDIO_QUEUE_SIZE;
    if (next == __atomic_load_n(&commandReadIx, __ATOMIC_ACQUIRE))
        return;
    commands[write].kind = kind;
    commands[write].command = command;
    commands[write].value = value;
    __atomic_store_n(&commandWriteIx, next, __ATOMIC_RELEASE);
    }

/*******************************************************************************
*
* audioEngineEventEnqueue - queue a one-shot sound event
*/

void audioEngineEventEnqueue
    (
    CbAudioEvent event,        /* sound event */
    float intensity            /* event intensity */
    )
    {
    commandQueuePush(1, event, intensity);
    }

/*******************************************************************************
*
* audioEngineParamSet - queue a change to a continuous audio control
*/

void audioEngineParamSet
    (
    CbAudioParameter parameter, /* audio control */
    float value                 /* control value */
    )
    {
    if (parameter == CB_AUDIO_ENABLED)
        __atomic_store_n(&enabled, value != 0.0f, __ATOMIC_RELEASE);
    else
        commandQueuePush(2, parameter, value);
    }

/*******************************************************************************
*
* commandQueueDrain - apply commands available at the captured producer position
*/

LOCAL void commandQueueDrain
    (
    void
    )
    {
    unsigned int read = __atomic_load_n(&commandReadIx, __ATOMIC_RELAXED);
    unsigned int write = __atomic_load_n(&commandWriteIx, __ATOMIC_ACQUIRE);
    while (read != write)
        {
        AudioCommand command = commands[read];
        if (command.kind == 1)
            {
            if (command.command == CB_AUDIO_ALERT ||
                command.command == CB_AUDIO_RADAR_BEEP)
                pokeyEffectStart(2);
            else if (command.command == CB_AUDIO_WARNING)
                pokeyEffectStart(1);
            else if (command.command == CB_AUDIO_BLOCKED)
                pokeyEffectStart(3);
            else if (command.command == CB_AUDIO_BUMP)
                pokeyEffectStart(4);
            else if (command.command == CB_AUDIO_BONUS)
                pokeyEffectStart(5);
            else if (command.command == CB_AUDIO_SUPER_BONUS)
                {
                pokeyEffectStart(6);
                outro_silence = 1;
                }
            else if (command.command == CB_AUDIO_GAME_OVER)
                {
                pokeyEffectStart(POKEY_SUPER_BONUS);
                game_over_explosion_pending = 1;
                outro_silence = 1;
                }
            else if (command.command == CB_AUDIO_SHELL_FIRE)
                {
                shell_level = command.value;
                if (shell_level > 1.0f)
                    shell_level = 1.0f;
                shell_hold = 0.075f;
                }
            else if (command.command == CB_AUDIO_EXPLOSION)
                {
                explosion_level = command.value;
                if (explosion_level > 1.0f)
                    explosion_level = 1.0f;
                explosion_hold = 0.18f;
                }
            else if (command.command == CB_AUDIO_PLAYER_DESTROYED)
                {
                destruction_envelope = command.value;
                if (destruction_envelope > 1.0f)
                    destruction_envelope = 1.0f;
                }
            else if (command.command == CB_AUDIO_SAUCER_DESTROYED)
                {
                saucer_blink_time = 0.000001f;
                saucer_destroyed_latched = 1;
                }
            }
        else if (command.kind == 2)
            {
            if (command.command == CB_AUDIO_LEFT_TREAD)
                left_tread_level = fabsf(command.value);
            else if (command.command == CB_AUDIO_RIGHT_TREAD)
                right_tread_level = fabsf(command.value);
            else if (command.command == CB_AUDIO_MISSILE_LEVEL)
                missile_level = command.value;
            else if (command.command == CB_AUDIO_SAUCER_LEVEL)
                {
                saucer_level = command.value;
                }
            else if (command.command == CB_AUDIO_SAUCER_PRESENT)
                {
                saucer_present = command.value > 0.0f;
                /*
                 * Audible level is view-dependent, so only object removal—not an
                 * off-screen transition—may terminate the destruction latch.
                 */
                if (!saucer_present)
                    {
                    saucer_destroyed_latched = 0;
                    saucer_blink_time = 0.0f;
                    }
                }
            else if (command.command == CB_AUDIO_COLLISION_LEVEL)
                {
                if (command.value > 0.0f && collision_level <= 0.0f)
                    pokeyEffectStart(POKEY_BUMP);
                collision_level = command.value;
                }
            }
        read = (read + 1) % AUDIO_QUEUE_SIZE;
        }
    __atomic_store_n(&commandReadIx, read, __ATOMIC_RELEASE);
    }

/*******************************************************************************
*
* audioEngineRender - render a block of stereo audio
*/

void audioEngineRender
    (
    float *pLeft,              /* left output buffer */
    float *pRight,             /* right output buffer */
    unsigned int frames,       /* number of sample frames */
    float sample_rate          /* output sample rate in Hz */
    )
    {
    unsigned int i;
    float destruction_decay = powf(0.001f, 1.0f / (sample_rate * 1.7f));
    float bass_alpha = 1.0f - expf(-6.28318530718f * 180.0f / sample_rate);

    commandQueueDrain();
    if (!__atomic_load_n(&enabled, __ATOMIC_ACQUIRE))
        {
        for (i = 0; i < frames; ++i)
            pLeft[i] = pRight[i] = 0.0f;
        return;
        }

    for (i = 0; i < frames; ++i)
        {
        float shell_noise;
        float explosion_noise;
        float center;
        float left_output;
        float right_output;
        noiseAdvance(sample_rate);
        shell_noise = shell_noise_bit ? 1.0f : -1.0f;
        explosion_noise = explosion_noise_bit ? 1.0f : -1.0f;

        /*
         * Atari C9: (R14 + R15) * 4.7 uF = 108 ms shell decay.  C21 and
         * R32 form the much faster spectral filter around that envelope.
         */
        shell_envelope =
            rc_step(shell_envelope, shell_hold > 0.0f ? shell_level : 0.0f,
                    shell_hold > 0.0f ? 0.008f : 0.1081f, sample_rate);
        shell_filter =
            rc_step(shell_filter, shell_noise, 0.00155f, sample_rate);
        center = shell_filter * shell_envelope * mix.shell;

        /*
         * Explosion C14: (R17 + R16) * 10 uF = 230 ms.  Its divided noise
         * accounts for the distinct, coarser blast texture.
         */
        explosion_envelope = rc_step(
                                     explosion_envelope, explosion_hold > 0.0f ? explosion_level : 0.0f,
                                     explosion_hold > 0.0f ? 0.015f : 0.23f, sample_rate);
        explosion_filter =
            rc_step(explosion_filter, explosion_noise, 0.00155f, sample_rate);
        center += explosion_filter * explosion_envelope * mix.explosion;
        center += explosion_filter * destruction_envelope * mix.destruction;

        left_output = right_output = center;
        if (!outro_silence)
            {
            float sample =
                engine_sample(&left_engine, left_tread_level, sample_rate);
            float gain = 0.32f + 0.68f * left_engine.rev;
            left_output += sample * gain * mix.tread;
            }
        if (!outro_silence)
            {
            float sample =
                engine_sample(&right_engine, right_tread_level, sample_rate);
            float gain = 0.32f + 0.68f * right_engine.rev;
            right_output += sample * gain * mix.tread;
            }
        /*
         * The game updates a four-bit distance volume, but the cabinet path and
         * moving source do not produce hard acoustic steps.  A short asymmetric
         * slew joins successive values without changing the recovered waveform.
         */
        missile_smoothed_level =
            rc_step(missile_smoothed_level, missile_level,
                    missile_level > missile_smoothed_level ? 0.055f : 0.085f,
                    sample_rate);
        if (missile_smoothed_level > 0.001f)
            {
            center = missile_sample(sample_rate) * missile_smoothed_level *
                     mix.missile;
            left_output += center;
            right_output += center;
            }
        else if (missile_level <= 0.0f)
            {
            missile_phase = 0.0f;
            missile_smoothed_level = 0.0f;
            }
        if (saucer_level > 0.001f ||
            (saucer_destroyed_latched && saucer_present))
            {
            float flight_gain = saucer_level;
            int divisor;
            /*
             * Atari BZSOUN SA1 has four 16-step half-sweeps clocked by Battlezone's
             * 4 ms sound interrupt, giving the recovered 256 ms cycle.  The cabinet
             * capture places this POKEY about 6% below the nominal clock model.
             */
            if (saucer_destroyed_latched)
                {
                /*
                 * DS2 changes AUDC from $A1 to $A3, but the cabinet capture's
                 * complete POKEY/STUFF path measures only about a 3.4 dB peak
                 * lift at impact, not the 9.5 dB implied by a linear 3:1 model.
                 * Continue DISINT until gameplay removes the saucer; a fixed audio
                 * timer can otherwise expose a short, incorrect return to SAUSND.
                 */
                flight_gain = 1.45f;
                divisor = saucer_destroy_divisor(saucer_blink_time);
                }
            else
                divisor = saucer_divisor(saucer_sequence_time);
            center = pokey_pure_tone_clock(&saucer_phase, divisor, 60000.0f,
                                           sample_rate) *
                     flight_gain * mix.saucer;
            left_output += center;
            right_output += center;
            saucer_sequence_time += 1.0f / sample_rate;
            if (saucer_destroyed_latched)
                saucer_blink_time += 1.0f / sample_rate;
            }
        else
            {
            saucer_sequence_time = 0.0f;
            saucer_phase = 0.0f;
            }
        center = pokey_score_sample(sample_rate);
        left_output += center;
        right_output += center;

        /*
         * One-pole 180 Hz low shelf: cheap enough for a small MCU, state-only,
         * and applied after the authentic voices so their timing stays intact.
         * Master attenuation provides headroom for overlapping effects.
         */
        left_bass += bass_alpha * (left_output - left_bass);
        right_bass += bass_alpha * (right_output - right_bass);
        left_output += mix.bass * left_bass;
        right_output += mix.bass * right_bass;

        /*
         * The two 8 W cabinet amplifiers and speakers had far less usable
         * headroom than a floating-point mix.  A linked detector preserves the
         * stereo tread position while reproducing the compact dynamics heard in
         * cabinet recordings.  Fast attack catches POKEY and explosion peaks;
         * the slower release lets the engine bed rise back naturally.
         */
            {
            float detector = fmaxf(fabsf(left_output), fabsf(right_output));
            float target_gain = 1.0f;
            float detector_time =
                detector > compressor_envelope ? 0.004f : 0.18f;
            float gain_time;
            compressor_envelope = rc_step(compressor_envelope, detector,
                                          detector_time, sample_rate);
            if (compressor_envelope > 0.22f)
                target_gain = powf(0.22f / compressor_envelope, 2.0f / 3.0f);
            gain_time = target_gain < compressor_gain ? 0.004f : 0.18f;
            compressor_gain =
                rc_step(compressor_gain, target_gain, gain_time, sample_rate);
            left_output *= compressor_gain * mix.master;
            right_output *= compressor_gain * mix.master;
            }

        /*
         * A linked peak limiter is transparent below full scale.  Unlike the
         * previous always-on tanh stage it preserves the blast's crest factor and
         * high-frequency texture while preventing isolated sample clipping.
         */
            {
            float peak = fmaxf(fabsf(left_output), fabsf(right_output));
            if (peak > 0.87f)
                {
                float limit_gain = 0.87f / peak;
                left_output *= limit_gain;
                right_output *= limit_gain;
                }
            }
        pLeft[i] = left_output;
        pRight[i] = right_output;
        if (shell_hold > 0.0f)
            {
            shell_hold -= 1.0f / sample_rate;
            if (shell_hold < 0.0f)
                shell_hold = 0.0f;
            }
        if (explosion_hold > 0.0f)
            {
            explosion_hold -= 1.0f / sample_rate;
            if (explosion_hold < 0.0f)
                explosion_hold = 0.0f;
            }
        destruction_envelope *= destruction_decay;
        if (shell_envelope < 0.0001f)
            shell_envelope = 0.0f;
        if (explosion_envelope < 0.0001f)
            explosion_envelope = 0.0f;
        if (destruction_envelope < 0.0001f)
            destruction_envelope = 0.0f;
        if (outro_silence && pokey_effect == POKEY_NONE &&
            !game_over_explosion_pending && destruction_envelope == 0.0f)
            outro_silence = 0;
        }
    }
