#include <stdint.h>
#include <stdio.h>

#include "fbc_decode.h"

#define BLOCK_PIXELS 8
#define BLOCK_BYTES  8
#define PIXEL_BITS   12
#define PIXEL_MAX    ((1 << PIXEL_BITS) - 1)

/* iford's library ignores the extra bits of truncated blocks */
#ifdef CHIP_IFORD
#define HAS_EXTRA_BITS 0
#else
#define HAS_EXTRA_BITS 1
#endif

struct edge_layout
{
    int near_pixels;
    int near_bits;
    int base_shift;
    int far_shift[BLOCK_PIXELS - 2];
};

static const struct edge_layout edge_layouts[] = {
    {2, 3, 3, {5, 5, 5, 5, 5, 5}},
    {3, 3, 2, {5, 4, 4, 4, 5}},
    {4, 3, 2, {4, 3, 3, 4}},
    {5, 3, 2, {2, 2, 2}},
    {6, 4, 2, {2, 2}},
    {7, 4, 2, {2}},
};

static const int8_t hadamard[BLOCK_PIXELS][BLOCK_PIXELS] = {
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, -1, -1, -1, -1},
    {1, 1, -1, -1, -1, -1, 1, 1},
    {1, 1, -1, -1, 1, 1, -1, -1},
    {1, -1, -1, 1, 1, -1, -1, 1},
    {1, -1, -1, 1, -1, 1, 1, -1},
    {1, -1, 1, -1, -1, 1, -1, 1},
    {1, -1, 1, -1, 1, -1, 1, -1},
};

static int field(uint64_t block, int start, int count)
{
    return (int)(block >> start & ((1u << count) - 1));
}

static int limit(int value)
{
    return value < 0 ? 0 : value > PIXEL_MAX ? PIXEL_MAX : value;
}

static int widen(int value, int shift)
{
    return (value << shift) + (1 << (shift - 1));
}

static void decode_hadamard(uint64_t block, int *pixels)
{
    int shift = 5 - field(block, 61, 2);
    int coefficient[BLOCK_PIXELS];
    int i, k;

    coefficient[0] = field(block, 49, PIXEL_BITS);
    for (i = 1; i < BLOCK_PIXELS; i++)
    {
        int value = field(block, (BLOCK_PIXELS - 1 - i) * 7, 7);

        coefficient[i] = (value < 64 ? value : value - 128) * (1 << shift);
    }
    for (i = 0; i < BLOCK_PIXELS; i++)
    {
        int sum = 0;

        for (k = 0; k < BLOCK_PIXELS; k++)
            sum += hadamard[i][k] * coefficient[k];
        pixels[i] = limit(sum);
    }
}

static void decode_min_max(uint64_t block, int *pixels)
{
    int max = field(block, 16, PIXEL_BITS);
    int min = field(block, 28, PIXEL_BITS);
    int i;

    for (i = 0; i < BLOCK_PIXELS; i++)
    {
        switch (field(block, (BLOCK_PIXELS - 1 - i) * 2, 2))
        {
            case 0:
                pixels[i] = (min + max) >> 1;
                break;
            case 1:
                pixels[i] = min;
                break;
            default:
                pixels[i] = max;
                break;
        }
    }
}

static void decode_offsets(uint64_t block, int *pixels)
{
    int shift  = field(block, 0, 3);
    int lowest = field(block, 3, 3);
    int base   = field(block, 48, PIXEL_BITS);
    int start  = 6;
    int i;

    for (i = BLOCK_PIXELS - 1; i >= 0; i--)
    {
        if (i == lowest)
        {
            pixels[i] = base;
            continue;
        }
        pixels[i] = limit((field(block, start, 6) << shift) + base);
        start += 6;
    }
}

static void decode_truncated(uint64_t block, int *pixels)
{
    static const uint8_t extra_bit[] = {59, 58, 8, 7};
    int                  odd         = !field(block, 60, 1);
    int                  i;

    for (i = 0; i < BLOCK_PIXELS; i++)
    {
        int value = field(block, i == BLOCK_PIXELS - 1 ? 0 : (BLOCK_PIXELS - 1 - i) * 7 + 2, 7);

        if (HAS_EXTRA_BITS && (i & 1) == odd)
            pixels[i] = widen(value << 1 | field(block, extra_bit[i / 2], 1), 4);
        else
            pixels[i] = widen(value, 5);
    }
}

static void decode_edge(uint64_t block, const struct edge_layout *layout, int tag_end, int *pixels)
{
    int near_first = field(block, tag_end, 1);
    int shift      = field(block, tag_end + 1, 2);
    int start      = layout->near_pixels * layout->near_bits;
    int base       = field(block, start, PIXEL_BITS - layout->base_shift) << layout->base_shift;
    int i, value;

    start += PIXEL_BITS - layout->base_shift;
    for (i = 0; i < BLOCK_PIXELS; i++)
    {
        if (i < layout->near_pixels)
        {
            value = limit((field(block, i * layout->near_bits, layout->near_bits) << shift) + base);
        }
        else
        {
            int far_shift = layout->far_shift[i - layout->near_pixels];

            value = widen(field(block, start, PIXEL_BITS - far_shift), far_shift);
            start += PIXEL_BITS - far_shift;
        }
        pixels[near_first ? i : BLOCK_PIXELS - 1 - i] = value;
    }
}

static void decode_block(uint64_t block, int *pixels)
{
    if (!field(block, 63, 1))
        decode_hadamard(block, pixels);
    else if (field(block, 62, 1))
        decode_truncated(block, pixels);
    else if (field(block, 60, 2) == 1)
        decode_offsets(block, pixels);
    else if (field(block, 60, 2) == 0)
        decode_edge(block, &edge_layouts[1], 57, pixels);
    else if (field(block, 60, 2) == 2)
        decode_edge(block, &edge_layouts[0], 57, pixels);
    else if (!field(block, 59, 1))
        decode_edge(block, &edge_layouts[2], 56, pixels);
    else if (!field(block, 58, 1))
        decode_edge(block, &edge_layouts[3], 55, pixels);
    else if (!field(block, 57, 1))
        decode_edge(block, &edge_layouts[4], 54, pixels);
    else if (!field(block, 56, 1))
        decode_edge(block, &edge_layouts[5], 53, pixels);
    else
        decode_min_max(block, pixels);
}

static uint64_t read_block(const unsigned char *in, size_t position, size_t size)
{
    uint64_t block = 0;
    int      i;

    for (i = 0; i < BLOCK_BYTES && position + i < size; i++)
        block |= (uint64_t)in[position + i] << (8 * i);
    return block;
}

int FBD_Execute(unsigned char *in, unsigned short *out, int width, int height)
{
    int    pixels[BLOCK_PIXELS];
    size_t size;
    int    x, y, i;

    if (!in || !out)
        return 0;
    puts("FBD start... i7_m6_v1.6");
    puts("FBD in process...");
    if (width > 0 && height > 0)
    {
        size = (size_t)width * height;
        for (y = 0; y < height; y++, out += width)
            for (x = 0; x < width; x += BLOCK_PIXELS)
            {
                decode_block(read_block(in, (size_t)y * width + x, size), pixels);
                for (i = 0; i < BLOCK_PIXELS && x + i < width; i++)
                    out[x + i] = (unsigned short)(pixels[i] << (16 - PIXEL_BITS));
            }
    }
    puts("FBD end!");
    return 1;
}
