#ifndef MVE_NEON_H
#define MVE_NEON_H

#include <arm_neon.h>
#include "mve.h"

#define NEON_INLINE static inline __attribute__((always_inline))
#define NEON_BLOCK_MAX 64

/* Lines of one plane: width, size of an element and distance between the lines, in bytes. */
struct plane
{
    U8 *data;
    int pixel;
    int stride;
};

typedef void (*block_function)(const U8 *a, const U8 *b, U8 *out, const void *context);

/*
 * Runs a function on blocks of "step" elements. The last block of a line ends at its last element
 * and so overlaps the one before; a line that is shorter than a block goes through a copy.
 */
NEON_INLINE void each_block(struct plane a, struct plane b, struct plane out, int width, int height, int step,
                            block_function function, const void *context)
{
    int x, y;

    for (y = 0; y < height; y++)
    {
        if (width < step)
        {
            U8 copy_a[NEON_BLOCK_MAX] = {0}, copy_b[NEON_BLOCK_MAX] = {0}, copy_out[NEON_BLOCK_MAX];

            memcpy(copy_a, a.data, width * a.pixel);
            if (b.data)
                memcpy(copy_b, b.data, width * b.pixel);
            function(copy_a, copy_b, copy_out, context);
            memcpy(out.data, copy_out, width * out.pixel);
        }
        else
            for (x = 0; x < width; x += step)
            {
                int at = MIN(x, width - step);

                function(a.data + at * a.pixel, b.data + at * b.pixel, out.data + at * out.pixel, context);
            }
        a.data += a.stride;
        out.data += out.stride;
        if (b.data)
            b.data += b.stride;
    }
}

/* The first plane of an image whose lines are given in elements of this size. */
NEON_INLINE struct plane first_plane(const MVE_IMAGE_S *image, int pixel)
{
    struct plane plane = {image->pu8Addr[0], pixel, image->u16Stride[0] * pixel};

    return plane;
}

static const struct plane no_plane;

#define NEON_LINE_MAX 48

typedef void (*window_function)(const U8 *src, int stride, U8 *out1, U8 *out2, const void *context);

/*
 * Runs a function on blocks of "step" pixels, for all pixels that have margin_x bytes beside and margin_y lines
 * above and below them. "src" points to the first pixel of a block. Short lines are handled like in each_block().
 */
NEON_INLINE void each_window(struct plane src, struct plane out1, struct plane out2, int width, int height, int margin_x,
                             int margin_y, int step, window_function function, const void *context)
{
    int count = width - 2 * margin_x;
    int x, y, i;

    if (count <= 0)
        return;
    for (y = margin_y; y < height - margin_y; y++)
    {
        const U8 *from = src.data + y * src.stride + margin_x;
        U8 *to1 = out1.data + y * out1.stride + margin_x * out1.pixel;
        U8 *to2 = out2.data + y * out2.stride + margin_x * out2.pixel;

        if (count < step)
        {
            U8 lines[MVE_MASK_WIDTH][NEON_LINE_MAX] = {{0}}, copy1[NEON_BLOCK_MAX], copy2[NEON_BLOCK_MAX];

            for (i = -margin_y; i <= margin_y; i++)
                memcpy(lines[margin_y + i], from - margin_x + i * src.stride, width);
            function(lines[margin_y] + margin_x, NEON_LINE_MAX, copy1, copy2, context);
            memcpy(to1, copy1, count * out1.pixel);
            memcpy(to2, copy2, count * out2.pixel);
            continue;
        }
        for (x = 0; x < count; x += step)
        {
            int at = MIN(x, count - step);

            function(from + at, src.stride, to1 + at * out1.pixel, to2 + at * out2.pixel, context);
        }
    }
}

#endif
