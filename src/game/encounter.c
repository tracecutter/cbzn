#include "private/common.h"
#include "private/game/encounter.h"

/* The production cabinet allowed missiles to begin at 5K, 10K, 20K or
 * 30K.  Use 20K for the default profile; this can become a named option
 * when we expose the original DIP switches. */
#define ARCADE_MISSILE_SCORE 20000L
#define ARCADE_SAUCER_SCORE 2000L
#define ARCADE_SAUCER_MAX_DELAY_US 17000000L

typedef struct
    {
    Bool arcade;
    Bool saucer_was_present;
    long tick_us;
    int saucer_delay;
    unsigned int missile_count;
    } CbEncounterState;

static CbEncounterState encounter;

static int random_saucer_delay(void)
    {
    long max_ticks;

    if (encounter.tick_us <= 0)
        return 0;
    max_ticks = ARCADE_SAUCER_MAX_DELAY_US / encounter.tick_us;
    if (max_ticks < 1)
        max_ticks = 1;
    return (int)(frand() * (max_ticks + 1));
    }

void cb_encounter_init(Bool arcade_mode, int delay)
    {
    encounter.arcade = arcade_mode;
    encounter.saucer_was_present = False;
    encounter.tick_us = (long)delay * 12000L;
    encounter.saucer_delay = 0;
    encounter.missile_count = 0;
    }

Bool cb_encounter_is_arcade(void)
    {
    return encounter.arcade;
    }

Bool cb_encounter_choose_missile(LONG score)
    {
    if (!encounter.arcade || score < ARCADE_MISSILE_SCORE)
        return False;
    return frand() >= 0.5;
    }

void cb_encounter_note_missile(void)
    {
    encounter.missile_count++;
    }

Bool cb_encounter_choose_super(void)
    {
    /* The byte-sized original counter selects supertanks for 5..127 and
   * returns to slow tanks for 128..255. */
    unsigned int count = encounter.missile_count & 0xff;
    return encounter.arcade && count >= 5 && count < 128;
    }

Bool cb_encounter_spawn_saucer(LONG score, Bool saucer_present)
    {
    if (!encounter.arcade)
        return False;

    if (saucer_present)
        {
        encounter.saucer_was_present = True;
        return False;
        }

    if (encounter.saucer_was_present)
        {
        encounter.saucer_was_present = False;
        encounter.saucer_delay = random_saucer_delay();
        }

    if (score < ARCADE_SAUCER_SCORE)
        return False;
    if (encounter.saucer_delay > 0)
        {
        encounter.saucer_delay--;
        return False;
        }

    encounter.saucer_was_present = True;
    return True;
    }
