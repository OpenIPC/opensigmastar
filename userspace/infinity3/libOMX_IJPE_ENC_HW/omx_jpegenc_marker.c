#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "omx_base_component.h"
#include "omx_jpegenc_marker.h"

#define SWAP16(x) ((__u16)((((x) & 0x00ff) << 8) | (((x) & 0xff00) >> 8)))

typedef struct
{
    struct list_head node;
    __u16 size;
    void *data;
} omx_jpegenc_marker;

typedef struct
{
    __u16 marker;
} __attribute__((packed)) omx_jpegenc_marker_soi;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 identifier[5];
    __u8 version[2];
    __u8 density_unit;
    __u16 density_x;
    __u16 density_y;
    __u8 thumbnail_width;
    __u8 thumbnail_height;
} __attribute__((packed)) omx_jpegenc_marker_app0_jfif;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 index : 4;
    __u8 precision : 4;
    __u8 dqt_data[64];
} __attribute__((packed)) omx_jpegenc_marker_dqt_8;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 sample_precision;
    __u16 height;
    __u16 width;
    __u8 num_components;
    struct
    {
        __u8 id;
        __u8 v_sample : 4;
        __u8 h_sample : 4;
        __u8 dqt_select;
    } __attribute__((packed)) components[3];
} __attribute__((packed)) omx_jpegenc_marker_sof0_yuv;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 index : 4;
    __u8 class : 4;
    __u8 code_length[16];
    __u8 code_table[12];
} __attribute__((packed)) omx_jpegenc_marker_dht_baseline_dc;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 index : 4;
    __u8 class : 4;
    __u8 code_length[16];
    __u8 code_table[162];
} __attribute__((packed)) omx_jpegenc_marker_dht_baseline_ac;

typedef struct
{
    __u16 marker;
    __u16 length;
    __u8 num_components;
    struct
    {
        __u8 component_select;
        __u8 ac_select : 4;
        __u8 dc_select : 4;
    } __attribute__((packed)) select[3];
    __u8 start_select;
    __u8 end_select;
    __u8 al : 4;
    __u8 ah : 4;
} __attribute__((packed)) omx_jpegenc_marker_sos_baseline;

static omx_jpegenc_marker *omx_jpegenc_marker_alloc(size_t size, const void *data)
{
    omx_jpegenc_marker *marker = malloc(sizeof(omx_jpegenc_marker) + size);

    if (marker)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d malloc: %p, size=%u\n", __func__, __LINE__, marker, sizeof(omx_jpegenc_marker) + size);
        marker->size = size;
        marker->data = (void *)(marker + 1);
        if (data)
            memcpy(marker->data, data, size);
    }
    return marker;
}

static bool omx_jpegenc_marker_baseline_add_soi(struct list_head *head)
{
    omx_jpegenc_marker *marker;
    omx_jpegenc_marker_soi *soi;

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_soi), NULL);
    if (!marker)
        return false;
    soi = marker->data;
    soi->marker = SWAP16(JPEG_MARKER_SOI);
    list_add_tail(&marker->node, head);
    return true;
}

static const omx_jpegenc_marker_app0_jfif __omx_jpegenc_marker_app0_jfif =
{
    .marker = SWAP16(JPEG_MARKER_APP0),
    .length = SWAP16(sizeof(omx_jpegenc_marker_app0_jfif) - 2),
    .identifier = "JFIF",
    .version = { 1, 1 },
    .density_unit = 2,
    .density_x = SWAP16(0x76),
    .density_y = SWAP16(0x76),
};

static bool omx_jpegenc_marker_baseline_add_app0(struct list_head *head)
{
    omx_jpegenc_marker *marker;

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_app0_jfif), &__omx_jpegenc_marker_app0_jfif);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);
    return true;
}

static const __u8 zig_zag_idx[64] =
{
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63,
};

static bool omx_jpegenc_marker_baseline_add_dqt(struct list_head *head, __u16 *y_table, __u16 *c_table, __u16 scale)
{
    omx_jpegenc_marker *marker;
    omx_jpegenc_marker_dqt_8 *dqt;
    __u8 i, j;
    __u16 *table = y_table;

    for (i = 0; i < 2; i++)
    {
        marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_dqt_8), NULL);
        if (!marker)
            return false;
        dqt = marker->data;
        dqt->marker = SWAP16(JPEG_MARKER_DQT);
        dqt->length = SWAP16(sizeof(omx_jpegenc_marker_dqt_8) - 2);
        dqt->index = i;
        dqt->precision = 0;
        for (j = 0; j < 64; j++)
        {
            dqt->dqt_data[j] = (table[zig_zag_idx[j]] * scale + 50) / 100U;
            if (dqt->dqt_data[j] == 0)
                dqt->dqt_data[j] = 1;
        }
        list_add_tail(&marker->node, head);
        table = c_table;
    }
    return true;
}

static const omx_jpegenc_marker_sof0_yuv __omx_jpegenc_marker_sof0_yuv =
{
    .marker = SWAP16(JPEG_MARKER_SOF0),
    .length = SWAP16(sizeof(omx_jpegenc_marker_sof0_yuv) - 2),
    .sample_precision = 8,
    .num_components = 3,
    .components =
    {
        { .id = 1, .h_sample = 2, .v_sample = 1, .dqt_select = 0 },
        { .id = 2, .h_sample = 1, .v_sample = 1, .dqt_select = 1 },
        { .id = 3, .h_sample = 1, .v_sample = 1, .dqt_select = 1 },
    },
};

static bool omx_jpegenc_marker_baseline_add_sof(struct list_head *head, bool yuv422, __u16 width, __u16 height)
{
    omx_jpegenc_marker *marker;
    omx_jpegenc_marker_sof0_yuv *sof;

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_sof0_yuv), &__omx_jpegenc_marker_sof0_yuv);
    if (!marker)
        return false;
    sof = marker->data;
    sof->height = SWAP16(height);
    sof->width = SWAP16(width);
    if (yuv422)
        sof->components[0].v_sample = 1;
    else
        sof->components[0].v_sample = 2;
    list_add_tail(&marker->node, head);
    return true;
}

static const omx_jpegenc_marker_dht_baseline_dc __omx_jpegenc_marker_dht_baseline_dc_y =
{
    .marker = SWAP16(JPEG_MARKER_DHT),
    .length = SWAP16(sizeof(omx_jpegenc_marker_dht_baseline_dc) - 2),
    .index = 0,
    .class = 0,
    .code_length =
    {
        0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    .code_table =
    {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b,
    },
};

static const omx_jpegenc_marker_dht_baseline_ac __omx_jpegenc_marker_dht_baseline_ac_y =
{
    .marker = SWAP16(JPEG_MARKER_DHT),
    .length = SWAP16(sizeof(omx_jpegenc_marker_dht_baseline_ac) - 2),
    .index = 0,
    .class = 1,
    .code_length =
    {
        0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05, 0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7d,
    },
    .code_table =
    {
        0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71,
        0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72,
        0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37,
        0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
        0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x83,
        0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3,
        0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3,
        0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2,
        0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa,
    },
};

static const omx_jpegenc_marker_dht_baseline_dc __omx_jpegenc_marker_dht_baseline_dc_c =
{
    .marker = SWAP16(JPEG_MARKER_DHT),
    .length = SWAP16(sizeof(omx_jpegenc_marker_dht_baseline_dc) - 2),
    .index = 1,
    .class = 0,
    .code_length =
    {
        0x00, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    },
    .code_table =
    {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b,
    },
};

static const omx_jpegenc_marker_dht_baseline_ac __omx_jpegenc_marker_dht_baseline_ac_c =
{
    .marker = SWAP16(JPEG_MARKER_DHT),
    .length = SWAP16(sizeof(omx_jpegenc_marker_dht_baseline_ac) - 2),
    .index = 1,
    .class = 1,
    .code_length =
    {
        0x00, 0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77,
    },
    .code_table =
    {
        0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22,
        0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1,
        0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36,
        0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
        0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a,
        0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a,
        0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba,
        0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda,
        0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa,
    },
};

static bool omx_jpegenc_marker_baseline_add_dht(struct list_head *head)
{
    omx_jpegenc_marker *marker;

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_dht_baseline_dc), &__omx_jpegenc_marker_dht_baseline_dc_y);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_dht_baseline_ac), &__omx_jpegenc_marker_dht_baseline_ac_y);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_dht_baseline_dc), &__omx_jpegenc_marker_dht_baseline_dc_c);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_dht_baseline_ac), &__omx_jpegenc_marker_dht_baseline_ac_c);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);
    return true;
}

static const omx_jpegenc_marker_sos_baseline __omx_jpegenc_marker_sos_baseline =
{
    .marker = SWAP16(JPEG_MARKER_SOS),
    .length = SWAP16(sizeof(omx_jpegenc_marker_sos_baseline) - 2),
    .num_components = 3,
    .select =
    {
        { .component_select = 1, .dc_select = 0, .ac_select = 0 },
        { .component_select = 2, .dc_select = 1, .ac_select = 1 },
        { .component_select = 3, .dc_select = 1, .ac_select = 1 },
    },
    .start_select = 0,
    .end_select = 63,
};

static bool omx_jpegenc_marker_baseline_add_sos(struct list_head *head)
{
    omx_jpegenc_marker *marker;

    marker = omx_jpegenc_marker_alloc(sizeof(omx_jpegenc_marker_sos_baseline), &__omx_jpegenc_marker_sos_baseline);
    if (!marker)
        return false;
    list_add_tail(&marker->node, head);
    return true;
}

void omx_jpegenc_marker_init(struct list_head *head)
{
    INIT_LIST_HEAD(head);
}

void omx_jpegenc_marker_release(struct list_head *head)
{
    omx_jpegenc_marker *marker, *temp;

    list_for_each_entry_safe(marker, temp, head, node)
    {
        list_del(&marker->node);
        free(marker);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, marker);
    }
}

void *omx_jpegenc_marker_create_app_n(struct list_head *head, JPEG_MARKER_TYPE type, __u16 size)
{
    omx_jpegenc_marker *mk, *marker;

    mk = omx_jpegenc_marker_alloc(size + 4, NULL);
    if (!mk)
        return NULL;
    ((__u16 *)mk->data)[0] = SWAP16(type);
    ((__u16 *)mk->data)[1] = SWAP16(size + 2);

    list_for_each_entry(marker, head, node)
    {
        if (*(__u16 *)marker->data == SWAP16(JPEG_MARKER_APP0))
        {
            list_add(&mk->node, &marker->node);
            break;
        }
    }
    return (__u16 *)mk->data + 2;
}

int omx_jpegenc_marker_size(struct list_head *head)
{
    omx_jpegenc_marker *marker;
    int size = 0;

    list_for_each_entry(marker, head, node)
        size += marker->size;
    return size;
}

int omx_jpegenc_marker_dump(struct list_head *head, __u8 *data)
{
    omx_jpegenc_marker *marker;
    int size = 0;

    list_for_each_entry(marker, head, node)
    {
        memcpy(data + size, marker->data, marker->size);
        size += marker->size;
    }
    return size;
}

bool omx_jpegenc_marker_create_baseline(struct list_head *head, bool yuv422, __u16 width, __u16 height,
                                        __u16 *dqt_table_y, __u16 *dqt_table_c, __u16 dqt_scale)
{
    if (!omx_jpegenc_marker_baseline_add_soi(head))
        return false;
    if (!omx_jpegenc_marker_baseline_add_app0(head))
        return false;
    if (!omx_jpegenc_marker_baseline_add_dqt(head, dqt_table_y, dqt_table_c, dqt_scale))
        return false;
    if (!omx_jpegenc_marker_baseline_add_sof(head, yuv422, width, height))
        return false;
    if (!omx_jpegenc_marker_baseline_add_dht(head))
        return false;
    if (!omx_jpegenc_marker_baseline_add_sos(head))
        return false;
    return true;
}
