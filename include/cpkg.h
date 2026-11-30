/* cpkg.h - common C conventions */

#ifndef CPKG_H
#define CPKG_H

#include <stdint.h>

#define FALSE 0
#define TRUE 1

#define OK 0
#define ERROR (-1)

#define IMPORT extern
#define LOCAL static
#define FOREVER for (;;)

/* Extract the high or low byte of the low 16 bits, independent of byte order. */
#define MSB(x) (((uint16_t)(x) >> 8) & 0xffu)
#define LSB(x) ((uint16_t)(x) & 0xffu)

/* The argument must be an array. */
#define NELEMENTS(array) (sizeof(array) / sizeof((array)[0]))

#endif /* CPKG_H */
