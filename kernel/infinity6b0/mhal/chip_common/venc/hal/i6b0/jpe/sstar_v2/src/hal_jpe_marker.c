#include "cam_os_wrapper.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_defs.h"
#include "../inc/hal_jpe_ios.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"
#include "../inc/hal_jpe_ops.h"
#include "../inc/hal_jpe_marker.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"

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
};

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

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define JPEG_HEADER_BUF_SIZE 1024

#define BIG_E_ASSIGN_U16(v) ((((v) << 8) & 0xFF00) | (((v) >> 8) & 0x00FF))

#define GET_MARKER(m) (((u16 *)((m)->data))[0])

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_ENC;

#pragma pack(push)
#pragma pack(1)

#pragma pack(pop)

static drv_jpegenc_marker *drv_jpegenc_marker_alloc(int size, const void *data, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_soi(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_app0(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_dqt(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_sof(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_dht(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_dri(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_com(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
static inline int drv_jpegenc_marker_baseline_add_sos(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
inline void drv_jpegenc_marker_init(struct CamOsListHead_t *head);
void drv_jpegenc_marker_release(struct CamOsListHead_t *head);
void *drv_jpegenc_marker_create_app_n(struct CamOsListHead_t *head, JPEG_MARKER_TYPE type, short unsigned int size, JpeOps_t *pJpeOps);
int drv_jpegenc_marker_size(struct CamOsListHead_t *head);
void *_memcpy_nonalign(void *dest, const void *src, size_t count);
int drv_jpegenc_marker_dump(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
int drv_jpegenc_marker_create_baseline(struct CamOsListHead_t *head, JpeOps_t *pJpeOps);
int drv_jpegenc_encoder_HwJpegMarkerInit(JpeOps_t *pJpeOps);

static const unsigned char zig_zag_idx[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21,
    28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61,
    54, 47, 55, 62, 63,
};

static drv_jpegenc_marker *drv_jpegenc_marker_alloc(int size, const void *data, JpeOps_t *pJpeOps)
{
    uint32 uVar1;
    drv_jpegenc_marker *pdVar2;
    u32 uVar3;

    uVar1 = pJpeOps->uHeaderOffset;
    uVar3 = (size + 0x13U & 0xfffffffc) + uVar1;
    pJpeOps->uHeaderOffset = uVar3;
    if (0x3ff < uVar3)
    {
        if (-1 < ven_log_filters[9].log_level)
        {
            CamOsPrintf("[ven-e][%s] Jpeg header len out of range",ven_log_filters[9].tag_str, __func__);
        }
        return NULL;
    }
    pdVar2 = (drv_jpegenc_marker *)((int)pJpeOps->pJpeHeader + uVar1);
    pdVar2->size = (u16)size;
    pdVar2->data = pdVar2 + 1;
    if (data != NULL)
    {
        memcpy(pdVar2 + 1,data,size);
    }
    return pdVar2;
}

static inline int drv_jpegenc_marker_baseline_add_soi(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_soi), NULL, pJpeOps);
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

static inline int drv_jpegenc_marker_baseline_add_app0(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_app0_jfif), &__drv_jpegenc_marker_app0_jfif, pJpeOps);

    if (marker == NULL)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static inline int drv_jpegenc_marker_baseline_add_dqt(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker;
    drv_jpegenc_marker_dqt_8 *dqt;
    u8 i, j;
    u16 *table = pJpeOps->tRCEncParam.uYQTable;

    for (i = 0; i < 2; i++, table = pJpeOps->tRCEncParam.uCQTable)
    {
        marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dqt_8), NULL, pJpeOps);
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

static inline int drv_jpegenc_marker_baseline_add_sof(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_sof0_yuv), &__drv_jpegenc_marker_sof0_yuv, pJpeOps);
    drv_jpegenc_marker_sof0_yuv *sof;

    if (marker == NULL)
        return 0;

    sof = (drv_jpegenc_marker_sof0_yuv *)marker->data;

    sof->height = BIG_E_ASSIGN_U16(pJpeOps->tRawDataCfg.uCropH);
    sof->width = BIG_E_ASSIGN_U16(pJpeOps->tRawDataCfg.uCropW);

    switch (pJpeOps->tRawDataCfg.eRawFormat)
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

static inline int drv_jpegenc_marker_baseline_add_dht(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker;

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_y,
                                      pJpeOps);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_y,
                                      pJpeOps);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_c,
                                      pJpeOps);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    marker = drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_c,
                                      pJpeOps);
    if (marker == NULL)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static const drv_jpegenc_marker_dri_baseline __drv_jpegenc_marker_dri_baseline = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DRI), .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dri_baseline) - 2), .interval = 0};

static inline int drv_jpegenc_marker_baseline_add_dri(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_dri_baseline), &__drv_jpegenc_marker_dri_baseline, pJpeOps);
    drv_jpegenc_marker_dri_baseline *dri;

    if (marker == NULL)
        return 0;

    dri = (drv_jpegenc_marker_dri_baseline *)marker->data;

    dri->interval = BIG_E_ASSIGN_U16(pJpeOps->tRstCfg.uRestartInterval);

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

static inline int drv_jpegenc_marker_baseline_add_com(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker;

    marker = drv_jpegenc_marker_alloc(0, NULL, pJpeOps);
    marker->size = pJpeOps->tUserDataCfg.uUserDataSize;
    marker->data = pJpeOps->tUserDataCfg.pUserData;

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

static inline int drv_jpegenc_marker_baseline_add_sos(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker =
        drv_jpegenc_marker_alloc(sizeof(drv_jpegenc_marker_sos_baseline), &__drv_jpegenc_marker_sos_baseline, pJpeOps);

    if (marker == NULL)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&marker->node, head);

    return 1;
}

inline void drv_jpegenc_marker_init(struct CamOsListHead_t *head)
{
    CAM_OS_INIT_LIST_HEAD(head);
}

void drv_jpegenc_marker_release(struct CamOsListHead_t *head)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;

    pCVar1 = head->pNext->pNext;
    pCVar3 = head->pNext;
    while (pCVar2 = pCVar1, pCVar3 != head)
    {
        pCVar1 = pCVar3->pPrev;
        pCVar4 = pCVar3->pNext;
        pCVar4->pPrev = pCVar1;
        pCVar1->pNext = pCVar4;
        pCVar3->pNext = (struct CamOsListHead_t *)0x100100;
        pCVar3->pPrev = (struct CamOsListHead_t *)0x200200;
        pCVar1 = pCVar2->pNext;
        pCVar3 = pCVar2;
    }
}

void *drv_jpegenc_marker_create_app_n(struct CamOsListHead_t *head, JPEG_MARKER_TYPE type, short unsigned int size, JpeOps_t *pJpeOps)
{
    struct drv_jpegenc_marker *mk;
    drv_jpegenc_marker *marker = drv_jpegenc_marker_alloc(size + 4, NULL, pJpeOps);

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

int drv_jpegenc_marker_dump(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    drv_jpegenc_marker *marker;
    int size = 0;
    u8 *data = pJpeOps->tOutBufCfg.tOutBuf.pVirAddr;

    CAM_OS_LIST_FOR_EACH_ENTRY(marker, head, node)
    {
        _memcpy_nonalign(data + size, marker->data, marker->size);
        size += marker->size;
    }

    return size;
}

int drv_jpegenc_marker_create_baseline(struct CamOsListHead_t *head, JpeOps_t *pJpeOps)
{
    if (!drv_jpegenc_marker_baseline_add_soi(head, pJpeOps))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_app0(head, pJpeOps))
        return 0;
    if (pJpeOps->tUserDataCfg.uUserDataSize)
    {
        if (!drv_jpegenc_marker_baseline_add_com(head, pJpeOps))
            return 0;
    }
    if (!drv_jpegenc_marker_baseline_add_dqt(head, pJpeOps))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_sof(head, pJpeOps))
        return 0;
    if (!drv_jpegenc_marker_baseline_add_dht(head, pJpeOps))
        return 0;
    if (pJpeOps->tRstCfg.uRestartInterval)
    {
        if (!drv_jpegenc_marker_baseline_add_dri(head, pJpeOps))
            return 0;
    }
    if (drv_jpegenc_marker_baseline_add_sos(head, pJpeOps))
        return 1;
    return 0;
}

int drv_jpegenc_encoder_HwJpegMarkerInit(JpeOps_t *pJpeOps)
{
    int iVar1;
    void *p0;
    uint32 uVar2;
    u8 *p0_00;
    u32 uVar3;
    int (*p_Var4)();
    u32 uVar5;
    JpeOps_t *pJVar6;
    struct CamOsListHead_t head;

    head.pNext = &head;
    pJVar6 = pJpeOps;
    head.pPrev = head.pNext;
    drv_jpegenc_marker_create_baseline(head.pNext,pJpeOps);
    iVar1 = drv_jpegenc_marker_size(&head);
    uVar5 = (u32)((pJpeOps->tOutBufCfg).tOutBuf.pVirAddr + iVar1) & 0xf;
    if (0x10 - uVar5 < 4)
    {
        uVar5 = 0x1c - uVar5;
    }
    else
        uVar5 = 0xc - uVar5;
    if (3 < ven_log_filters[9].log_level)
        CamOsPrintf("[ven-d][%s] In %s() Dummy app 15 size is %ld\n",ven_log_filters[9].tag_str, __FUNCTION__,uVar5);
    p0 = drv_jpegenc_marker_create_app_n(&head,JPEG_MARKER_APP15,(u16)uVar5,pJpeOps);
    memset(p0,0,uVar5);
    uVar5 = drv_jpegenc_marker_size(&head);
    uVar3 = (pJpeOps->tOutBufCfg).tOutBuf.uBufSize;
    if (uVar3 < uVar5)
    {
        if (-1 < ven_log_filters[9].log_level)
            CamOsPrintf("[ven-e][%s] no enough outbuf for jpeg header; header size:%d; outbug size:%d \n", ven_log_filters[9].tag_str,__FUNCTION__,uVar5);
        iVar1 = -1;
    }
    else
    {
        uVar2 = drv_jpegenc_marker_dump(&head,pJpeOps);
        pJpeOps->uHeaderLen = uVar2;
        pJpeOps->uHeaderOffset = 0;
        drv_jpegenc_marker_release(&head);
        p_Var4 = (pJpeOps->tFlushCfg).pJpeFlushFunc;
        p0_00 = (pJpeOps->tOutBufCfg).tOutBuf.pVirAddr;
        if (p_Var4 == NULL)
        {
            CamOsMemFlush(p0_00,pJpeOps->uHeaderLen);
        }
        else
            (*p_Var4)(p0_00,pJpeOps->uHeaderLen);
        if (3 < ven_log_filters[9].log_level)
            CamOsPrintf("[ven-d][%s] Out %s() Total header size is %ld\n",ven_log_filters[9].tag_str, __FUNCTION__,uVar2);
        iVar1 = 0;
    }
    return iVar1;
}
