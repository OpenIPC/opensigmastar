#include "cpu.h"

#define LAST_INTERNAL_TYPE (E_MI_IVE_IMAGE_TYPE_MAX + 2)

struct plane_shape
{
    MI_U8 bytes;
    MI_U8 column_shift;
    MI_U8 row_shift;
};

struct image_shape
{
    MI_U8 planes;
    MI_U8 stride_bytes;
    struct plane_shape plane[3];
};

static const struct image_shape image_shapes[] = {
    [E_MI_IVE_IMAGE_TYPE_U8C1]          = {1, 1, {{1, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S8C1]          = {1, 1, {{1, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP]      = {2, 1, {{1, 0, 0}, {1, 0, 1}}},
    [E_MI_IVE_IMAGE_TYPE_YUV422SP]      = {2, 1, {{1, 0, 0}, {1, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_YUV420P]       = {3, 1, {{1, 0, 0}, {1, 1, 1}, {1, 1, 1}}},
    [E_MI_IVE_IMAGE_TYPE_YUV422P]       = {3, 1, {{1, 0, 0}, {1, 1, 0}, {1, 1, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE]  = {1, 2, {{2, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S8C2_PLANAR]   = {2, 1, {{1, 0, 0}, {1, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S16C1]         = {1, 2, {{2, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_U16C1]         = {1, 2, {{2, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE]  = {1, 3, {{3, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR]   = {3, 1, {{1, 0, 0}, {1, 0, 0}, {1, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S32C1]         = {1, 4, {{4, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_U32C1]         = {1, 4, {{4, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_S64C1]         = {1, 8, {{8, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_U64C1]         = {1, 8, {{8, 0, 0}}},
    [E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21] = {2, 1, {{1, 0, 0}, {1, 0, 1}}},
};

int cpu_image_planes(const MI_IVE_Image_t *image, struct cpu_plane planes[3])
{
    const struct image_shape *shape;
    MI_U32 gap;
    int i;

    if ((MI_U32)image->eType >= E_MI_IVE_IMAGE_TYPE_MAX)
        return 0;

    shape = &image_shapes[image->eType];
    gap = image->azu16Stride[0] > image->u16Width ? image->azu16Stride[0] - image->u16Width : 0;
    for (i = 0; i < shape->planes; i++)
    {
        const struct plane_shape *plane = &shape->plane[i];

        planes[i].data = image->apu8VirAddr[i];
        planes[i].row_bytes = (image->u16Width >> plane->column_shift) * plane->bytes;
        planes[i].rows = image->u16Height >> plane->row_shift;
        planes[i].stride = image->azu16Stride[i] * shape->stride_bytes;
        if (planes[i].stride < planes[i].row_bytes)
            planes[i].stride = planes[i].row_bytes + gap * shape->stride_bytes;
    }
    return shape->planes;
}

int cpu_image_has_memory(const MI_IVE_Image_t *image)
{
    struct cpu_plane planes[3];
    int count = cpu_image_planes(image, planes);
    int i;

    for (i = 0; i < count; i++)
        if (!planes[i].data)
            return 0;
    return 1;
}

int cpu_planes_overlap(const struct cpu_plane *a, const struct cpu_plane *b)
{
    const MI_U8 *a_end, *b_end;

    if (!a->rows || !b->rows || !a->row_bytes || !b->row_bytes)
        return 0;
    a_end = a->data + (a->rows - 1) * a->stride + a->row_bytes;
    b_end = b->data + (b->rows - 1) * b->stride + b->row_bytes;
    return a->data < b_end && b->data < a_end;
}

static int written_in_step(const struct cpu_plane *read, const struct cpu_plane *written)
{
    return read->data == written->data && read->stride == written->stride &&
        read->row_bytes == written->row_bytes && read->rows == written->rows;
}

MI_S32 cpu_image_detach(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image, const MI_IVE_Image_t *written, void **memory)
{
    struct cpu_plane from[3], over[3];
    int planes = cpu_image_planes(image, from);
    int written_planes = cpu_image_planes(written, over);
    MI_U32 size = 0;
    MI_U8 *to;
    int i, j, conflict = 0;

    *copy = *image;
    *memory = NULL;
    for (i = 0; i < planes; i++)
    {
        size += from[i].stride * from[i].rows;
        for (j = 0; j < written_planes; j++)
            if (cpu_planes_overlap(&from[i], &over[j]) && !(i == j && written_in_step(&from[i], &over[j])))
                conflict = 1;
    }
    if (!conflict)
        return MVE_OK;

    to = malloc(size);
    if (!to)
        return MVE_ERR_NO_MEMORY;
    *memory = to;
    for (i = 0; i < planes; i++)
    {
        MI_U32 whole_pairs = CPU_MIN((from[i].row_bytes + 1) & ~1u, from[i].stride);
        MI_U32 y;

        copy->apu8VirAddr[i] = to;
        for (y = 0; y < from[i].rows; y++)
            memcpy(to + y * from[i].stride, from[i].data + y * from[i].stride, whole_pairs);
        to += from[i].stride * from[i].rows;
    }
    return MVE_OK;
}

static MI_IVE_Image_t pixel_view(const MI_IVE_Image_t *image, int pixel_bytes)
{
    MI_IVE_Image_t view = *image;

    view.eType = pixel_bytes == 1 ? E_MI_IVE_IMAGE_TYPE_U8C1 : pixel_bytes == 2 ? E_MI_IVE_IMAGE_TYPE_U16C1 :
        pixel_bytes == 3 ? E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE :
        pixel_bytes == 4 ? E_MI_IVE_IMAGE_TYPE_U32C1 : E_MI_IVE_IMAGE_TYPE_U64C1;
    return view;
}

MI_S32 cpu_pixels_detach(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image, int pixel_bytes, const MI_IVE_Image_t *written, int written_bytes, void **memory)
{
    MI_IVE_Image_t from = pixel_view(image, pixel_bytes);
    MI_IVE_Image_t over = pixel_view(written, written_bytes);

    return cpu_image_detach(copy, &from, &over, memory);
}

static int packed_channels(MI_IVE_ImageType_e type)
{
    if (type == E_MI_IVE_IMAGE_TYPE_MAX || (MI_U32)type > LAST_INTERNAL_TYPE)
        return 0;
    return type == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE ? 3 : type == E_MI_IVE_IMAGE_TYPE_S8C2_PACKAGE ? 2 : 1;
}

struct cpu_plane cpu_pixel_plane(const MI_IVE_Image_t *image, int pixel_bytes)
{
    int gap = (image->azu16Stride[0] - image->u16Width) * packed_channels(image->eType);
    struct cpu_plane plane = {
        .data = image->apu8VirAddr[0],
        .stride = (image->u16Width + gap) * pixel_bytes,
        .row_bytes = image->u16Width * pixel_bytes,
        .rows = image->u16Height,
    };

    return plane;
}

MI_S32 cpu_plane_detach(struct cpu_plane *plane, const struct cpu_plane *written, int count, void **memory)
{
    int conflict = 0;
    MI_U8 *copy;
    MI_U32 y;
    int i;

    *memory = NULL;
    for (i = 0; i < count; i++)
        conflict |= cpu_planes_overlap(plane, &written[i]) && !written_in_step(plane, &written[i]);
    if (!conflict)
        return MVE_OK;

    copy = malloc(plane->row_bytes * plane->rows);
    if (!copy)
        return MVE_ERR_NO_MEMORY;
    for (y = 0; y < plane->rows; y++)
        memcpy(copy + y * plane->row_bytes, plane->data + y * plane->stride, plane->row_bytes);
    plane->data = copy;
    plane->stride = plane->row_bytes;
    *memory = copy;
    return MVE_OK;
}

static int nearest_line(int y, int height, int padding)
{
    if (padding == MVE_PADDING_REFLECT)
    {
        if (y < 0)
            y = -y;
        else if (y >= height)
            y = 2 * (height - 1) - y;
    }
    return y < 0 ? 0 : y >= height ? height - 1 : y;
}

MI_S32 cpu_lines_open(struct cpu_lines *lines, const MI_U8 *src, MI_U32 stride, int width, int height, int channels, int radius, int padding)
{
    MI_U32 slot_bytes = ((width + 2 * radius) * channels + 2 * CPU_VECTOR * channels + 15) & ~15u;
    int i;

    lines->src = src;
    lines->stride = stride;
    lines->width = width;
    lines->height = height;
    lines->channels = channels;
    lines->row_bytes = width * channels;
    lines->radius = radius;
    lines->padding = padding;
    lines->memory = calloc(CPU_MAX_LINES, slot_bytes);
    if (!lines->memory)
        return MVE_ERR_NO_MEMORY;
    for (i = 0; i < CPU_MAX_LINES; i++)
    {
        lines->slot[i] = lines->memory + i * slot_bytes + radius * channels;
        lines->held[i] = -1;
    }
    return MVE_OK;
}

const MI_U8 *cpu_lines_get(struct cpu_lines *lines, int y)
{
    int line = nearest_line(y, lines->height, lines->padding);
    int slot = line % CPU_MAX_LINES;
    int channels = lines->channels;
    int width = lines->width;
    MI_U8 *row = lines->slot[slot];
    int i, c;

    if (lines->held[slot] == line)
        return row;

    memcpy(row, lines->src + line * lines->stride, lines->row_bytes);
    for (i = lines->row_bytes; i < width * channels; i++)
        row[i] = row[i - channels];
    for (i = 1; i <= lines->radius; i++)
        for (c = 0; c < channels; c++)
        {
            row[-i * channels + c] = row[nearest_line(-i, width, lines->padding) * channels + c];
            row[(width - 1 + i) * channels + c] = row[nearest_line(width - 1 + i, width, lines->padding) * channels + c];
        }
    lines->held[slot] = line;
    return row;
}

void cpu_lines_close(struct cpu_lines *lines)
{
    free(lines->memory);
    lines->memory = NULL;
}

static void clear_frame(MI_U8 *data, MI_U32 stride, int row_bytes, int rows, int side_bytes, int edge_rows)
{
    int y;

    side_bytes = CPU_MIN(side_bytes, row_bytes);
    for (y = 0; y < rows; y++)
    {
        MI_U8 *row = data + y * stride;

        if (y < edge_rows || y >= rows - edge_rows)
        {
            memset(row, 0, row_bytes);
            continue;
        }
        memset(row, 0, side_bytes);
        memset(row + row_bytes - side_bytes, 0, side_bytes);
    }
}

static void extend_frame(MI_U8 *data, MI_U32 stride, int width, int rows, int pixel_bytes, int side_pixels, int edge_rows)
{
    int row_bytes = width * pixel_bytes;
    int side_bytes = side_pixels * pixel_bytes;
    int y, i;

    if (width > side_pixels)
        for (y = 0; y < rows; y++)
        {
            MI_U8 *row = data + y * stride;

            for (i = 0; i < side_bytes; i++)
                row[i] = row[side_bytes + i % pixel_bytes];
            for (i = 0; i < side_bytes; i++)
                row[row_bytes - side_bytes + i] = row[row_bytes - side_bytes - pixel_bytes + i % pixel_bytes];
        }
    if (rows > edge_rows)
        for (i = 0; i < edge_rows; i++)
        {
            memcpy(data + i * stride, data + edge_rows * stride, row_bytes);
            memcpy(data + (rows - edge_rows + i) * stride, data + (rows - edge_rows - 1) * stride, row_bytes);
        }
}

static void fill_frame(const struct cpu_plane *plane, int pixel_bytes, int side_pixels, int edge_rows, int padding)
{
    if (padding == MVE_PADDING_ZERO)
        clear_frame(plane->data, plane->stride, plane->row_bytes, plane->rows, side_pixels * pixel_bytes, edge_rows);
    else
        extend_frame(plane->data, plane->stride, plane->row_bytes / pixel_bytes, plane->rows, pixel_bytes, side_pixels, edge_rows);
}

MI_S32 mve_cpu_border(MI_IVE_Image_t *image, int kernel_size, int padding)
{
    struct cpu_plane planes[3];
    int radius = kernel_size / 2;
    int count, i;

    if (padding != MVE_PADDING_ZERO && padding != MVE_PADDING_COPY)
        return MVE_OK;

    switch (image->eType)
    {
    case E_MI_IVE_IMAGE_TYPE_YUV420P:
    case E_MI_IVE_IMAGE_TYPE_YUV422P:
    case E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21:
        return MVE_ERR_NOT_SUPPORTED;
    default:
        count = cpu_image_planes(image, planes);
        break;
    }
    if (!count)
        return MVE_ERR_NOT_SUPPORTED;
    if (!cpu_image_has_memory(image))
        return MVE_ERR_NULL_PTR;

    switch (image->eType)
    {
    case E_MI_IVE_IMAGE_TYPE_YUV420SP:
        fill_frame(&planes[0], 1, radius, radius, padding);
        if (radius == 2)
            fill_frame(&planes[1], 2, 1, 1, padding);
        break;
    case E_MI_IVE_IMAGE_TYPE_YUV422SP:
        fill_frame(&planes[0], 1, radius, radius, padding);
        fill_frame(&planes[1], 2, radius / 2, radius, padding);
        break;
    default:
        for (i = 0; i < count; i++)
            fill_frame(&planes[i], image_shapes[image->eType].plane[i].bytes, radius, radius, padding);
        break;
    }
    return MVE_OK;
}
