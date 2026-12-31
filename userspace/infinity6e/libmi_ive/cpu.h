#ifndef _MVE_CPU_H_
#define _MVE_CPU_H_

#include <arm_neon.h>
#include <stdlib.h>
#include <string.h>

#include "mve.h"

#define CPU_MAX_RADIUS 2
#define CPU_MAX_LINES  (2 * CPU_MAX_RADIUS + 1)
#define CPU_VECTOR     16

#define CPU_INLINE static inline __attribute__((always_inline))
#define CPU_MIN(a, b) ((a) < (b) ? (a) : (b))
#define CPU_MAX(a, b) ((a) > (b) ? (a) : (b))

struct cpu_plane
{
    MI_U8 *data;
    MI_U32 stride;
    MI_U32 row_bytes;
    MI_U32 rows;
};

struct cpu_lines
{
    const MI_U8 *src;
    MI_U32 stride;
    int     width;
    int     height;
    int     channels;
    int     row_bytes;
    int     radius;
    int     padding;
    MI_U8  *memory;
    MI_U8  *slot[CPU_MAX_LINES];
    int     held[CPU_MAX_LINES];
};

MI_S32 mve_cpu_border(MI_IVE_Image_t *image, int kernel_size, int padding);

int cpu_image_planes(const MI_IVE_Image_t *image, struct cpu_plane planes[3]);
int cpu_image_has_memory(const MI_IVE_Image_t *image);
MI_S32 cpu_image_detach(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image, const MI_IVE_Image_t *written, void **memory);
struct cpu_plane cpu_pixel_plane(const MI_IVE_Image_t *image, int pixel_bytes);
MI_S32 cpu_plane_detach(struct cpu_plane *plane, const struct cpu_plane *written, int count, void **memory);
MI_S32 cpu_pixels_detach(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image, int pixel_bytes, const MI_IVE_Image_t *written, int written_bytes, void **memory);
int cpu_planes_overlap(const struct cpu_plane *a, const struct cpu_plane *b);

MI_S32 cpu_lines_open(struct cpu_lines *lines, const MI_U8 *src, MI_U32 stride, int width, int height, int channels, int radius, int padding);
const MI_U8 *cpu_lines_get(struct cpu_lines *lines, int y);
void cpu_lines_close(struct cpu_lines *lines);

CPU_INLINE int cpu_pads_input(int padding)
{
    return padding == MVE_PADDING_REFLECT || padding == MVE_PADDING_REPLICATE;
}

CPU_INLINE int cpu_same_size(const MI_IVE_Image_t *a, const MI_IVE_Image_t *b)
{
    return a && b && a->u16Width == b->u16Width && a->u16Height == b->u16Height;
}

CPU_INLINE int cpu_fits_in(const MI_IVE_Image_t *image, const MI_IVE_Image_t *outer)
{
    return image && outer && image->u16Width <= outer->u16Width && image->u16Height <= outer->u16Height;
}

#define CPU_FOR_BLOCKS(x, first, end, block, ...)                  \
    do                                                             \
    {                                                              \
        for (x = (first); x + CPU_VECTOR <= (end); x += CPU_VECTOR) \
            block(__VA_ARGS__, x, CPU_VECTOR);                     \
        if (x < (end))                                             \
            block(__VA_ARGS__, x, (end) - x);                      \
    } while (0)

CPU_INLINE uint8x16_t cpu_load_u8(const MI_U8 *src, int count)
{
    MI_U8 block[16] = {0};

    if (count >= 16)
        return vld1q_u8(src);
    memcpy(block, src, count);
    return vld1q_u8(block);
}

CPU_INLINE void cpu_store_u8(MI_U8 *dst, uint8x16_t value, int count)
{
    MI_U8 block[16];

    if (count >= 16)
    {
        vst1q_u8(dst, value);
        return;
    }
    vst1q_u8(block, value);
    memcpy(dst, block, count);
}

CPU_INLINE void cpu_store_u16(void *dst, uint16x8x2_t value, int count)
{
    MI_U16 block[16];

    if (count >= 16)
    {
        vst1q_u8((MI_U8 *)dst, vreinterpretq_u8_u16(value.val[0]));
        vst1q_u8((MI_U8 *)dst + 16, vreinterpretq_u8_u16(value.val[1]));
        return;
    }
    vst1q_u16(block, value.val[0]);
    vst1q_u16(block + 8, value.val[1]);
    memcpy(dst, block, count * sizeof(MI_U16));
}

#endif
