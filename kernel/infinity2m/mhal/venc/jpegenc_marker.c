#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ops.h"
#include "jpegenc_marker.h"
#include "mhve_def.h"

#define JPEG_HEADER_BUF_SIZE 1024

#define BIG_E_ASSIGN_U16(v) ((((v) << 8) & 0xFF00) | (((v) >> 8) & 0x00FF))

#define GET_MARKER(m) (((u16 *)((m)->data))[0])

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

struct drv_jpegenc_marker
{
    struct CamOsListHead_t node;
    u16 size;
    void *data;
};

typedef struct drv_jpegenc_marker drv_jpegenc_marker;

struct drv_jpegenc_marker_soi
{
    u16 marker;
} __attribute__((packed));

typedef struct drv_jpegenc_marker_soi drv_jpegenc_marker_soi;

struct drv_jpegenc_marker_app0_jfif
{
    u16 marker;
    u16 length;
    u8 identifier[5];
    u8 version[2];
    u8 density_unit;
    u16 density_x;
    u16 density_y;
    u8 thumbnail_wdith;
    u8 thumbnail_height;
};

typedef struct drv_jpegenc_marker_app0_jfif drv_jpegenc_marker_app0_jfif;

struct drv_jpegenc_marker_dqt_8
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 precision : 4;
    u8 dqt_data[64];
} __attribute__((packed));

typedef struct drv_jpegenc_marker_dqt_8 drv_jpegenc_marker_dqt_8;

struct drv_jpegenc_marker_sof0_yuv
{
    u16 marker;
    u16 length;
    u8 sample_precision;
    u16 height;
    u16 width;
    u8 num_components;
    struct
    {
        u8 index;
        u8 sampling_x : 4;
        u8 sampling_y : 4;
        u8 dqt_idx;
    } components[3];
} __attribute__((packed));

typedef struct drv_jpegenc_marker_sof0_yuv drv_jpegenc_marker_sof0_yuv;

struct drv_jpegenc_marker_dht_baseline_dc
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 code_length[16];
    u8 code_table[12];
} __attribute__((packed));

typedef struct drv_jpegenc_marker_dht_baseline_dc drv_jpegenc_marker_dht_baseline_dc;

struct drv_jpegenc_marker_dht_baseline_ac
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 code_length[16];
    u8 code_table[162];
} __attribute__((packed));

typedef struct drv_jpegenc_marker_dht_baseline_ac drv_jpegenc_marker_dht_baseline_ac;

struct drv_jpegenc_marker_dri_baseline
{
    u16 marker;
    u16 length;
    u16 interval;
};

typedef struct drv_jpegenc_marker_dri_baseline drv_jpegenc_marker_dri_baseline;

struct drv_jpegenc_marker_sos_baseline
{
    u16 marker;
    u16 length;
    u8 num_components;
    struct
    {
        u8 component_select;
        u8 ac_select : 4;
        u8 dc_select : 4;
    } select[3];
    u8 start_select;
    u8 end_select;
    u8 al : 4;
    u8 ah : 4;
};

typedef struct drv_jpegenc_marker_sos_baseline drv_jpegenc_marker_sos_baseline;

static drv_jpegenc_marker *drv_jpegenc_marker_alloc(int size, const void *data, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker;

    marker = (drv_jpegenc_marker *)((u8 *)pJpeHalHandle->pJpeHeader + pJpeHalHandle->nHeaderOffset);
    pJpeHalHandle->nHeaderOffset += (sizeof(drv_jpegenc_marker) + size + 3) & ~3;
    if (pJpeHalHandle->nHeaderOffset >= JPEG_HEADER_BUF_SIZE)
    {
        VEN_ERR("Jpeg header len out of range", __func__);
        return NULL;
    }

    marker->data = marker + 1;
    marker->size = size;

    if (data)
        memcpy(marker->data, data, size);

    return marker;
}

static int drv_jpegenc_marker_baseline_add_soi(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_soi), NULL, pJpeHalHandle);
    drv_jpegenc_marker_soi *soi;

    if (marker == NULL)
        return 0;

    soi = (drv_jpegenc_marker_soi *)marker->data;
    soi->marker = BIG_E_ASSIGN_U16(JPEG_MARKER_SOI);

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const drv_jpegenc_marker_app0_jfif __drv_jpegenc_marker_app0_jfif = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_APP0),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_app0_jfif) - 2),
    .identifier = "JFIF",
    .version = {1, 1},
    .density_unit = 2,
    .density_x = BIG_E_ASSIGN_U16(118),
    .density_y = BIG_E_ASSIGN_U16(118),
    .thumbnail_wdith = 0,
    .thumbnail_height = 0};

static int drv_jpegenc_marker_baseline_add_app0(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_app0_jfif), &__drv_jpegenc_marker_app0_jfif, pJpeHalHandle);

    if (marker == NULL)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const u8 zig_zag_idx[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21,
    28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61,
    54, 47, 55, 62, 63,
};

static int drv_jpegenc_marker_baseline_add_dqt(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker;
    drv_jpegenc_marker_dqt_8 *dqt;
    u8 i, j;
    u16 *table = pJpeHalHandle->tRCCfg.YQTable;

    for (i = 0; i < 2; i++, table = pJpeHalHandle->tRCCfg.CQTable)
    {
        marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dqt_8), NULL, pJpeHalHandle);
        if (marker == NULL)
            return 0;
        dqt = (drv_jpegenc_marker_dqt_8 *)marker->data;

        dqt->marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DQT);
        dqt->length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dqt_8) - 2);
        dqt->index = i;
        dqt->precision = 0;

        for (j = 0; j < 64; j++)
        {
            dqt->dqt_data[j] = table[zig_zag_idx[j]];
            dqt->dqt_data[j] = dqt->dqt_data[j] ? dqt->dqt_data[j] : 1;
        }

        CAM_OS_LIST_ADD_TAIL(&marker->node, head);
    }

    return 1;
}

static const drv_jpegenc_marker_sof0_yuv __drv_jpegenc_marker_sof0_yuv = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_SOF0),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_sof0_yuv) - 2),
    .sample_precision = 8,
    .width = 0,
    .height = 0,
    .num_components = 3,
    .components = {{1, 1, 2, 0}, {2, 1, 1, 1}, {3, 1, 1, 1}}};

static int drv_jpegenc_marker_baseline_add_sof(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_sof0_yuv), &__drv_jpegenc_marker_sof0_yuv, pJpeHalHandle);
    drv_jpegenc_marker_sof0_yuv *sof;

    if (marker == NULL)
        return 0;

    sof = (drv_jpegenc_marker_sof0_yuv *)marker->data;

    sof->height = BIG_E_ASSIGN_U16(pJpeHalHandle->nHeight);
    sof->width = BIG_E_ASSIGN_U16(pJpeHalHandle->nWidth);

    switch (pJpeHalHandle->nRawFormat)
    {
        case JPE_RAW_YUYV:
        case JPE_RAW_YVYU:
            sof->components[0].sampling_x = 1;
            break;
        case JPE_RAW_NV12:
        case JPE_RAW_NV21:
            sof->components[0].sampling_x = 2;
            break;
        default:
            break;
    }

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const drv_jpegenc_marker_dht_baseline_dc __drv_jpegenc_marker_dht_baseline_dc_y = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dht_baseline_dc) - 2),
    .index = 0,
    .class = 0,
    .code_length = {0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    .code_table = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B}};

static const drv_jpegenc_marker_dht_baseline_ac __drv_jpegenc_marker_dht_baseline_ac_y = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dht_baseline_ac) - 2),
    .index = 0,
    .class = 1,
    .code_length = {0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05, 0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7D},
    .code_table = {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
                   0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
                   0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
                   0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
                   0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
                   0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
                   0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
                   0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
                   0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
                   0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
                   0xF9, 0xFA}};

static const drv_jpegenc_marker_dht_baseline_dc __drv_jpegenc_marker_dht_baseline_dc_c = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dht_baseline_dc) - 2),
    .index = 1,
    .class = 0,
    .code_length = {0x00, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00},
    .code_table = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B}};

static const drv_jpegenc_marker_dht_baseline_ac __drv_jpegenc_marker_dht_baseline_ac_c = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dht_baseline_ac) - 2),
    .index = 1,
    .class = 1,
    .code_length = {0x00, 0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77},
    .code_table = {0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
                   0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
                   0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
                   0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
                   0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
                   0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
                   0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5,
                   0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
                   0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
                   0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
                   0xF9, 0xFA}};

static int drv_jpegenc_marker_baseline_add_dht(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker;

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_y,
                                      pJpeHalHandle);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_y,
                                      pJpeHalHandle);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_c,
                                      pJpeHalHandle);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_c,
                                      pJpeHalHandle);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const drv_jpegenc_marker_dri_baseline __drv_jpegenc_marker_dri_baseline = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DRI), .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dri_baseline) - 2), .interval = 0};

static int drv_jpegenc_marker_baseline_add_dri(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dri_baseline), &__drv_jpegenc_marker_dri_baseline, pJpeHalHandle);
    drv_jpegenc_marker_dri_baseline *dri;

    if (marker == NULL)
        return 0;

    dri = (drv_jpegenc_marker_dri_baseline *)marker->data;

    dri->interval = BIG_E_ASSIGN_U16(pJpeHalHandle->nRestartInterval);

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const drv_jpegenc_marker_sos_baseline __drv_jpegenc_marker_sos_baseline = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_SOS),
    .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_sos_baseline) - 2),
    .num_components = 3,
    .select = {{1, 0, 0}, {2, 1, 1}, {3, 1, 1}},
    .start_select = 0,
    .end_select = 0x3F,
    .al = 0,
    .ah = 0};

static int drv_jpegenc_marker_baseline_add_sos(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_sos_baseline), &__drv_jpegenc_marker_sos_baseline, pJpeHalHandle);

    if (marker == NULL)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

void drv_jpegenc_marker_init(struct CamOsListHead_t *head)
{
    CAM_OS_INIT_LIST_HEAD(head);
}

void drv_jpegenc_marker_release(struct CamOsListHead_t *head)
{
    drv_jpegenc_marker *marker, *temp;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(marker, temp, head, node)
    {
        CAM_OS_LIST_DEL(&marker->node);
    }
}

void *drv_jpegenc_marker_create_app_n(struct CamOsListHead_t *head, JPEG_MARKER_TYPE type, u16 size, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *mk;
    drv_jpegenc_marker *marker = drv_jpegenc_marker_alloc(size + 4, NULL, pJpeHalHandle);

    if (marker == NULL)
        return NULL;

    ((u16 *)(marker->data))[0] = BIG_E_ASSIGN_U16(type);
    ((u16 *)(marker->data))[1] = BIG_E_ASSIGN_U16(size + 2);

    CAM_OS_LIST_FOR_EACH_ENTRY(mk, head, node)
    {
        if (GET_MARKER(mk) == BIG_E_ASSIGN_U16(JPEG_MARKER_APP0))
        {
            CAM_OS_LIST_ADD(&marker->node, &mk->node);
            break;
        }
    }

    return (u8 *)marker->data + 4;
}

int drv_jpegenc_marker_size(struct CamOsListHead_t *head)
{
    drv_jpegenc_marker *marker;
    int size = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(marker, head, node)
    {
        size += marker->size;
    }

    return size;
}

void *_memcpy_nonalign(void *dest, const void *src, size_t count)
{
    char *tmp = dest;
    const char *s = src;

    while (count--)
        *tmp++ = *s++;

    return dest;
}

int drv_jpegenc_marker_dump(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    drv_jpegenc_marker *marker;
    int size = 0;
    u8 *data = (u8 *)pJpeHalHandle->tJpeHalOutBufCfg.nOutBufVirAddr;

    CAM_OS_LIST_FOR_EACH_ENTRY(marker, head, node)
    {
        _memcpy_nonalign(data + size, marker->data, marker->size);
        size += marker->size;
    }

    return size;
}

int drv_jpegenc_marker_create_baseline(struct CamOsListHead_t *head, JpeHalHandle_t *pJpeHalHandle)
{
    if (!drv_jpegenc_marker_baseline_add_soi(head, pJpeHalHandle))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_app0(head, pJpeHalHandle))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_dqt(head, pJpeHalHandle))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_sof(head, pJpeHalHandle))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_dht(head, pJpeHalHandle))
        return 0;
    if (pJpeHalHandle->nRestartInterval)
    {
        if (!drv_jpegenc_marker_baseline_add_dri(head, pJpeHalHandle))
            return 0;
    }
    if (!drv_jpegenc_marker_baseline_add_sos(head, pJpeHalHandle))
        return 0;

    return 1;
}

int drv_jpegenc_encoder_HwJpegMarkerInit(JpeHalHandle_t *pJpeHalHandle)
{
    struct CamOsListHead_t head;
    u32 size;
    void *data;

    drv_jpegenc_marker_init(&head);
    pJpeHalHandle->nHeaderOffset = 0;
    if (!drv_jpegenc_marker_create_baseline(&head, pJpeHalHandle))
        return JPE_IOC_RET_FAIL;

    size = (pJpeHalHandle->tJpeHalOutBufCfg.nOutBufVirAddr + drv_jpegenc_marker_size(&head)) & 0xF;
    size = 16 - size;
    if (size < 4)
        size = size + 16 - 4;
    else
        size = size - 4;
    VEN_DBG("In %s() Dummy app 15 size is %ld\n", __func__, size);

    data = drv_jpegenc_marker_create_app_n(&head, JPEG_MARKER_APP15, size, pJpeHalHandle);
    if (!data)
        return JPE_IOC_RET_FAIL;
    memset(data, 0, size);

    size = drv_jpegenc_marker_size(&head);
    if (size >= pJpeHalHandle->tJpeHalOutBufCfg.nOutBufSize)
    {
        VEN_ERR("no enough outbuf for jpeg header; header size:%d; outbug size:%d \n", __func__, size,
                pJpeHalHandle->tJpeHalOutBufCfg.nOutBufSize);
        return JPE_IOC_RET_BAD_OUTBUF;
    }

    size = drv_jpegenc_marker_dump(&head, pJpeHalHandle);
    pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen = size;
    drv_jpegenc_marker_release(&head);
    if (pJpeHalHandle->pFlushCache)
        pJpeHalHandle->pFlushCache((void *)pJpeHalHandle->tJpeHalOutBufCfg.nOutBufVirAddr, pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen);
    else
        CamOsMemFlush((void *)pJpeHalHandle->tJpeHalOutBufCfg.nOutBufVirAddr, pJpeHalHandle->tJpeHalOutBufCfg.nHeaderLen);
    VEN_DBG("Out %s() Total header size is %ld\n", __func__, size);

    return JPE_IOC_RET_SUCCESS;
}
