/*
 * vvector.h
 *
 * FUNCTION:
 * This file contains a number of utilities useful for handling
 * 3D vectors
 *
 * HISTORY:
 * Written by Linas Vepstas, August 1991
 * Added 2D code, March 1993
 * Added Outer products, C++ proofed, Linas Vepstas October 1993
 */
/* From ezSIFT; only the macros used here. */

#ifndef __GUTIL_VECTOR_H__
#define __GUTIL_VECTOR_H__

#define MAT_DOT_VEC_3X3(p, m, v)                                               \
    {                                                                          \
        p[0] = m[0][0] * v[0] + m[0][1] * v[1] + m[0][2] * v[2];               \
        p[1] = m[1][0] * v[0] + m[1][1] * v[1] + m[1][2] * v[2];               \
        p[2] = m[2][0] * v[0] + m[2][1] * v[1] + m[2][2] * v[2];               \
    }

#define DETERMINANT_3X3(d, m)                                                  \
    {                                                                          \
        d = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]);                 \
        d -= m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]);                \
        d += m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);                \
    }

#define SCALE_ADJOINT_3X3(a, s, m)                                             \
    {                                                                          \
        a[0][0] = (s) * (m[1][1] * m[2][2] - m[1][2] * m[2][1]);               \
        a[1][0] = (s) * (m[1][2] * m[2][0] - m[1][0] * m[2][2]);               \
        a[2][0] = (s) * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);               \
        a[0][1] = (s) * (m[0][2] * m[2][1] - m[0][1] * m[2][2]);               \
        a[1][1] = (s) * (m[0][0] * m[2][2] - m[0][2] * m[2][0]);               \
        a[2][1] = (s) * (m[0][1] * m[2][0] - m[0][0] * m[2][1]);               \
        a[0][2] = (s) * (m[0][1] * m[1][2] - m[0][2] * m[1][1]);               \
        a[1][2] = (s) * (m[0][2] * m[1][0] - m[0][0] * m[1][2]);               \
        a[2][2] = (s) * (m[0][0] * m[1][1] - m[0][1] * m[1][0]);               \
    }

#endif
