#ifndef CBZONE_PLATFORM_H
#define CBZONE_PLATFORM_H

/*
 * Types used by the original Apollo GPR-shaped drawing interface.
 * They deliberately do not expose a native window-system type.
 */
typedef int Bool;
typedef int Font;

#ifndef False
#define False 0
#endif
#ifndef True
#define True 1
#endif

typedef struct
    {
    short x1, y1, x2, y2;
    } XSegment;

typedef struct
    {
    short x, y;
    } XPoint;

#endif
