#ifndef CBZONE_AUDIO_H
#define CBZONE_AUDIO_H

/*
 * Semantic audio commands emitted by the game.  Platform backends decide
 * how to render them; the game loop never waits for audio.
 */
typedef enum
    {
    CB_AUDIO_ALERT,
    CB_AUDIO_SHELL_FIRE,
    CB_AUDIO_EXPLOSION,
    CB_AUDIO_PLAYER_DESTROYED,
    CB_AUDIO_SAUCER_DESTROYED,
    CB_AUDIO_WARNING,
    CB_AUDIO_RADAR_BEEP,
    CB_AUDIO_BLOCKED,
    CB_AUDIO_BUMP,
    CB_AUDIO_BONUS,
    CB_AUDIO_SUPER_BONUS,
    CB_AUDIO_GAME_OVER
    } CbAudioEvent;

typedef enum
    {
    CB_AUDIO_ENABLED,
    CB_AUDIO_LEFT_TREAD,
    CB_AUDIO_RIGHT_TREAD,
    CB_AUDIO_MISSILE_LEVEL,
    CB_AUDIO_SAUCER_LEVEL,
    CB_AUDIO_SAUCER_PRESENT,
    CB_AUDIO_COLLISION_LEVEL
    } CbAudioParameter;

void audioEventEmit
    (
    CbAudioEvent event,
    float intensity
    );
void audioParamSet
    (
    CbAudioParameter parameter,
    float value
    );

#endif
