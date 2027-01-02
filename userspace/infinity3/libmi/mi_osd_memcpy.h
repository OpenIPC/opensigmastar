#ifndef _MI_OSD_MEMCPY_H_
#define _MI_OSD_MEMCPY_H_

#include "mi_common.h"

#define COPY_1(n) _dest[n] = _src[n]
#define COPY_2(n) COPY_1(n); COPY_1((n) + 1)
#define COPY_4(n) COPY_2(n); COPY_2((n) + 2)
#define COPY_8(n) COPY_4(n); COPY_4((n) + 4)

/* inlined, and a function of the library as well */
#define EXPORT_INLINE inline __attribute__((gnu_inline))

/* copies of a fixed size: whole words, then the last 0 to 3 bytes */
#define MEMCPY_FUNC(size, words)                                                                   \
    EXPORT_INLINE void memcpy_##size(void *dest, const void *src)                                  \
    {                                                                                              \
        const U32 *_src = src;                                                                     \
        U32 *_dest = dest;                                                                         \
                                                                                                   \
        words;                                                                                     \
        if ((size) & 2)                                                                            \
            *(U16 *)&_dest[(size) / 4] = *(const U16 *)&_src[(size) / 4];                          \
        if ((size) & 1)                                                                            \
            ((U8 *)dest)[(size) - 1] = ((const U8 *)src)[(size) - 1];                              \
    }

MEMCPY_FUNC(1, (void)_src; (void)_dest)
MEMCPY_FUNC(2, (void)_src; (void)_dest)
MEMCPY_FUNC(3, (void)_src; (void)_dest)
MEMCPY_FUNC(4, COPY_1(0))
MEMCPY_FUNC(5, COPY_1(0))
MEMCPY_FUNC(6, COPY_1(0))
MEMCPY_FUNC(7, COPY_1(0))
MEMCPY_FUNC(8, COPY_2(0))
MEMCPY_FUNC(9, COPY_2(0))
MEMCPY_FUNC(10, COPY_2(0))
MEMCPY_FUNC(11, COPY_2(0))
MEMCPY_FUNC(12, COPY_2(0); COPY_1(2))
MEMCPY_FUNC(13, COPY_2(0); COPY_1(2))
MEMCPY_FUNC(14, COPY_2(0); COPY_1(2))
MEMCPY_FUNC(15, COPY_2(0); COPY_1(2))
MEMCPY_FUNC(16, COPY_4(0))
MEMCPY_FUNC(17, COPY_4(0))
MEMCPY_FUNC(18, COPY_4(0))
MEMCPY_FUNC(19, COPY_4(0))
MEMCPY_FUNC(20, COPY_4(0); COPY_1(4))
MEMCPY_FUNC(21, COPY_4(0); COPY_1(4))
MEMCPY_FUNC(22, COPY_4(0); COPY_1(4))
MEMCPY_FUNC(23, COPY_4(0); COPY_1(4))
MEMCPY_FUNC(24, COPY_4(0); COPY_2(4))
MEMCPY_FUNC(25, COPY_4(0); COPY_2(4))
MEMCPY_FUNC(26, COPY_4(0); COPY_2(4))
MEMCPY_FUNC(27, COPY_4(0); COPY_2(4))
MEMCPY_FUNC(28, COPY_4(0); COPY_2(4); COPY_1(6))
MEMCPY_FUNC(29, COPY_4(0); COPY_2(4); COPY_1(6))
MEMCPY_FUNC(30, COPY_4(0); COPY_2(4); COPY_1(6))
MEMCPY_FUNC(31, COPY_4(0); COPY_2(4); COPY_1(6))
MEMCPY_FUNC(32, COPY_8(0))
MEMCPY_FUNC(33, COPY_8(0))
MEMCPY_FUNC(34, COPY_8(0))
MEMCPY_FUNC(35, COPY_8(0))
MEMCPY_FUNC(36, COPY_8(0); COPY_1(8))
MEMCPY_FUNC(37, COPY_8(0); COPY_1(8))
MEMCPY_FUNC(38, COPY_8(0); COPY_1(8))
MEMCPY_FUNC(39, COPY_8(0); COPY_1(8))
MEMCPY_FUNC(40, COPY_8(0); COPY_2(8))
MEMCPY_FUNC(41, COPY_8(0); COPY_2(8))
MEMCPY_FUNC(42, COPY_8(0); COPY_2(8))
MEMCPY_FUNC(43, COPY_8(0); COPY_2(8))
MEMCPY_FUNC(44, COPY_8(0); COPY_2(8); COPY_1(10))
MEMCPY_FUNC(45, COPY_8(0); COPY_2(8); COPY_1(10))
MEMCPY_FUNC(46, COPY_8(0); COPY_2(8); COPY_1(10))
MEMCPY_FUNC(47, COPY_8(0); COPY_2(8); COPY_1(10))
MEMCPY_FUNC(48, COPY_8(0); COPY_4(8))
MEMCPY_FUNC(49, COPY_8(0); COPY_4(8))
MEMCPY_FUNC(50, COPY_8(0); COPY_4(8))
MEMCPY_FUNC(51, COPY_8(0); COPY_4(8))
MEMCPY_FUNC(52, COPY_8(0); COPY_4(8); COPY_1(12))
MEMCPY_FUNC(53, COPY_8(0); COPY_4(8); COPY_1(12))
MEMCPY_FUNC(54, COPY_8(0); COPY_4(8); COPY_1(12))
MEMCPY_FUNC(55, COPY_8(0); COPY_4(8); COPY_1(12))
MEMCPY_FUNC(56, COPY_8(0); COPY_4(8); COPY_2(12))
MEMCPY_FUNC(57, COPY_8(0); COPY_4(8); COPY_2(12))
MEMCPY_FUNC(58, COPY_8(0); COPY_4(8); COPY_2(12))
MEMCPY_FUNC(59, COPY_8(0); COPY_4(8); COPY_2(12))
MEMCPY_FUNC(60, COPY_8(0); COPY_4(8); COPY_2(12); COPY_1(14))
MEMCPY_FUNC(61, COPY_8(0); COPY_4(8); COPY_2(12); COPY_1(14))
MEMCPY_FUNC(62, COPY_8(0); COPY_4(8); COPY_2(12); COPY_1(14))
MEMCPY_FUNC(63, COPY_8(0); COPY_4(8); COPY_2(12); COPY_1(14))

#endif
