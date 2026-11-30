#ifndef CBZONE_ENCOUNTER_H
#define CBZONE_ENCOUNTER_H

/*
 * Atari-style encounter progression.  The legacy CBZone population
 * scheduler remains available when the user supplies population options.
 */
void encounterInit
    (
    Bool arcadeEnabled,
    int delay
    );
Bool encounterArcadeIsEnabled
    (
    void
    );
Bool encounterMissileShouldStart
    (
    LONG score
    );
void encounterMissileRecord
    (
    void
    );
Bool encounterSupertankShouldUse
    (
    void
    );
/* Advance the saucer timer and report whether the caller should spawn one. */
Bool encounterSaucerSpawnDueUpdate
    (
    LONG score,
    Bool saucerPresent
    );

#endif
