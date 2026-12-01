# Gameplay

The launcher selects a named build target and forwards the remaining arguments.
The game processes those arguments before starting the presentation backend.
The executable's --help output owns the option list and control bindings.

The default game uses arcade encounter progression. Supplying --tanks,
--missiles, --landers, or --coptersonly selects custom population rules.
Use --original after those options to return to arcade progression. In
free-drive mode (-p or --play), enemies still move and fire. Their attacks
cannot cost the player a tank, and the player's own controls and firing
remain available.

## Encounters

The arcade profile schedules one main enemy at a time. A flying saucer can
appear alongside it after 2,000 points. The scheduler allows one saucer at a
time and starts a random delay when it disappears.

From 20,000 points, each eligible encounter has an even chance of becoming
a missile run. The low byte of the missile count controls supertank
eligibility. Counts 5 through 127 select supertanks when a tank is due.
The game loop decides when to ask for a new encounter, and move.c populates
the world and updates the active objects.

## Original cabinet player instructions

The original upright printed these instructions on its periscope housing and
bezel. They are retained as cabinet reference material rather than displayed
over the game.

- **Tank movement (dual flight sticks).** Push both control handles forward to move straight ahead, and pull both back to reverse. Push one stick forward and pull the other back to pivot your tank left or right in place.
- **Firing.** Press the red thumb button on top of the right-hand control stick to fire a shell. Only one shell can be in flight at a time, so wait for a shot to hit a target or obstacle before firing again.
- **Radar and status warnings.** Use the circular radar at the top centre of the display to locate enemy blips. Watch the top-left text display for ENEMY TO LEFT, ENEMY TO RIGHT, ENEMY TO REAR, and ENEMY IN RANGE warnings.
- **Cover and obstacles.** Maneuver behind geometric pyramids and cubes to block incoming enemy shells. Tank movement can also be blocked if you reverse into an obstacle.
- **Scoring and bonus tanks.** The original cabinet awards 1,000 points for a Slow Tank, 3,000 for a Supertank, 2,000 for a Guided Missile, and 5,000 for a Flying Saucer. With the factory DIP-switch settings, extra tanks are awarded at 15,000 and 100,000 points.
