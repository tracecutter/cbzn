#ifndef CBZONE_ENCOUNTER_H
#define CBZONE_ENCOUNTER_H

/* Atari-style encounter progression.  The legacy CBZone population
 * scheduler remains available when the user supplies population options. */
void cb_encounter_init(Bool arcade_mode, int delay);
Bool cb_encounter_is_arcade(void);
Bool cb_encounter_choose_missile(LONG score);
void cb_encounter_note_missile(void);
Bool cb_encounter_choose_super(void);
Bool cb_encounter_spawn_saucer(LONG score, Bool saucer_present);

#endif
