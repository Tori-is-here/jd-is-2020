#ifndef LIBC_MATH_CONST_H
#define LIBC_MATH_CONST_H

/*
 * Included before every libvorbis file with -include.
 *
 * The game's code keeps values in registers across calls to atan, pow and floor, so the compiler
 * must have known that these functions have no side effects. mwcc ignores the attribute when the
 * first declaration comes from a file named math.h, or from a file that math.h includes.
 */
double atan(double) __attribute__((const));
double floor(double) __attribute__((const));
double pow(double, double) __attribute__((const));

#endif
