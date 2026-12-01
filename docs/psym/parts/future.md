## Bugs/Features

Tanks still pass through each other. Missiles/copters don't collide with one another
unless below 80 ft. Consider these features for now.

## Enhancement Ideas

- Convert the graphics routines to general purpose routines... The graphics are either
multiline(segments) or polyline(connected). Polyline lines can either be open or closed.
This could all be done in a single routine with the number of mlines and plines passed
in...maybe too much bookkeeping involved.

- Have the ability to have both tanks and missiles on the screen at the same time. Never
bothered to do it, for I initially thought it would be unplayable. Not so sure now.

- Make this multiplayer...two basic approaches. The first is one program controlling two
displays. The second is running on different machines, passing the necessary objects
back/forth. Since you wouldn't need to pass graphics information, this is not a lot of
information to update. Instead of a call to move<enemy> you would get back the changes
made by your opponent.

- If you make any interesting changes, please send them to me and I'll incorporate them
into the next release.
