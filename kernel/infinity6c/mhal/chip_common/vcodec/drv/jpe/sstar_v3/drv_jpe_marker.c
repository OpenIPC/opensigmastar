#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/jpe/inc/hal_jpe_defs.h"
#include "inc/drv_jpe_marker.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define JPEG_HEADER_BUF_SIZE 1536

#define BIG_E_ASSIGN_U16(v) ((((v) << 8) & 0xFF00) | (((v) >> 8) & 0x00FF))

#define GET_MARKER(m) (((u16 *)((m)->data))[0])

extern int g_s32VenMemAllcReleaseCnt;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_ENC;

struct drv_jpegenc_marker
{
    struct CamOsListHead_t node;
    u16 size;
    void *data;
};

typedef struct drv_jpegenc_marker drv_jpegenc_marker;

#pragma pack(push)
#pragma pack(1)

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
};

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
};

typedef struct drv_jpegenc_marker_sof0_yuv drv_jpegenc_marker_sof0_yuv;

struct drv_jpegenc_marker_dht_baseline_dc
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 code_length[16];
    u8 code_table[12];
};

typedef struct drv_jpegenc_marker_dht_baseline_dc drv_jpegenc_marker_dht_baseline_dc;

struct drv_jpegenc_marker_dht_baseline_ac
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 code_length[16];
    u8 code_table[162];
};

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

#pragma pack(pop)

static inline drv_jpegenc_marker *_DrvJpeMarkerAlloc(u32 u32Size, const void *pData, ST_JpeHeaderMarker *pstHeaderObj)
{
    drv_jpegenc_marker *pstMarker;

    pstMarker = (drv_jpegenc_marker *)((u8 *)pstHeaderObj->pJpeHeader + pstHeaderObj->u32HeaderOffset);
    pstHeaderObj->u32HeaderOffset += (sizeof(drv_jpegenc_marker) + u32Size + 3) & ~3;
    if (pstHeaderObj->u32HeaderOffset >= JPEG_HEADER_BUF_SIZE)
    {
        VEN_ERR("Jpeg header len out of range", __func__);
        return NULL;
    }

    pstMarker->data = (void *)(&pstMarker[1]);
    pstMarker->size = u32Size;

    if (pData)
        memcpy(pstMarker->data, pData, u32Size);

    return pstMarker;
}

static inline int _DrvJpeMarkerAddSOI(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj)
{
    drv_jpegenc_marker *    pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_soi), NULL, pstHeaderObj);
    drv_jpegenc_marker_soi *pstSoi;

    if (!pstMarker)
        return 0;

    pstSoi         = (drv_jpegenc_marker_soi *)pstMarker->data;
    pstSoi->marker = BIG_E_ASSIGN_U16(JPEG_MARKER_SOI);

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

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

static inline int _DrvJpeMarkerAddAPP0(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj)
{
    drv_jpegenc_marker *pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_app0_jfif), &__drv_jpegenc_marker_app0_jfif, pstHeaderObj);

    if (!pstMarker)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static inline int _DrvJpeMarkerAddDQT(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj, u8 *pu8YQTable,
                                      u8 *pu8CQTable)
{
    drv_jpegenc_marker *      pstMarker;
    drv_jpegenc_marker_dqt_8 *dqt;
    u8                        i;
    u8 *                      pu8Table = pu8YQTable;

    for (i = 0; i < 2; i++, pu8Table = pu8CQTable)
    {
        pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dqt_8), NULL, pstHeaderObj);
        if (!pstMarker)
            return 0;

        dqt            = (drv_jpegenc_marker_dqt_8 *)pstMarker->data;
        dqt->marker    = BIG_E_ASSIGN_U16(JPEG_MARKER_DQT);
        dqt->length    = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dqt_8) - 2);
        dqt->index     = i;
        dqt->precision = 0;
        memcpy(dqt->dqt_data, pu8Table, sizeof(dqt->dqt_data));

        CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);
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

static inline int _DrvJpeMarkerBaselineAddSOF(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj,
                                              u32 u32Width, u32 u32Height, u8 fmt)
{
    drv_jpegenc_marker *pstMarker =
        _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_sof0_yuv), &__drv_jpegenc_marker_sof0_yuv, pstHeaderObj);
    drv_jpegenc_marker_sof0_yuv *pstSof;

    if (!pstMarker)
        return 0;

    pstSof = (drv_jpegenc_marker_sof0_yuv *)pstMarker->data;

    pstSof->height = BIG_E_ASSIGN_U16(u32Height);
    pstSof->width  = BIG_E_ASSIGN_U16(u32Width);

    switch (fmt)
    {
        case JPE_RAW_YUYV:
        case JPE_RAW_YVYU:
            pstSof->components[0].sampling_x = 1;
            break;
        case JPE_RAW_NV12:
        case JPE_RAW_NV21:
            pstSof->components[0].sampling_x = 2;
            break;
        default:
            break;
    }

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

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

static inline int _DrvJpeMarkerAddDHT(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj)
{
    drv_jpegenc_marker *pstMarker;

    pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_y,
                                   pstHeaderObj);
    if (!pstMarker)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_y,
                                   pstHeaderObj);
    if (!pstMarker)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dht_baseline_dc), &__drv_jpegenc_marker_dht_baseline_dc_c,
                                   pstHeaderObj);
    if (!pstMarker)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dht_baseline_ac), &__drv_jpegenc_marker_dht_baseline_ac_c,
                                   pstHeaderObj);
    if (!pstMarker)
        return 0;
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static const drv_jpegenc_marker_dri_baseline __drv_jpegenc_marker_dri_baseline = {
    .marker = BIG_E_ASSIGN_U16(JPEG_MARKER_DRI), .length = BIG_E_ASSIGN_U16(sizeof(drv_jpegenc_marker_dri_baseline) - 2), .interval = 0};

static inline int _DrvJpeMarkerAddDRI(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj,
                                      u32 u32RestartInterval)
{
    drv_jpegenc_marker *pstMarker =
        _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_dri_baseline), &__drv_jpegenc_marker_dri_baseline, pstHeaderObj);
    drv_jpegenc_marker_dri_baseline *pstDri;

    if (!pstMarker)
        return 0;

    pstDri = (drv_jpegenc_marker_dri_baseline *)pstMarker->data;

    pstDri->interval = BIG_E_ASSIGN_U16(u32RestartInterval);

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static inline int _DrvJpeMarkerAddCOM(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj,
                                      u32 u32UserDataSize, void *pUserData)
{
    drv_jpegenc_marker *pstMarker = _DrvJpeMarkerAlloc(0, NULL, pstHeaderObj);

    if (!pstMarker)
        return 0;

    pstMarker->size = u32UserDataSize;
    pstMarker->data = pUserData;

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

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

static inline int _DrvJpeMarkerAddSOS(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstHeaderObj)
{
    drv_jpegenc_marker *pstMarker = _DrvJpeMarkerAlloc(sizeof(drv_jpegenc_marker_sos_baseline), &__drv_jpegenc_marker_sos_baseline, pstHeaderObj);

    if (!pstMarker)
        return 0;

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static inline void _DrvJpeMarkerResetMarkers(ST_JpeHeaderMarker *pstHeaderObj)
{
    struct drv_jpegenc_marker *pstSubMarker, *temp;
    struct CamOsListHead_t *   stHeader = &pstHeaderObj->head;

    if (!stHeader)
    {
        VEN_ERR("marker head is NULL \n");
        return;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstSubMarker, temp, stHeader, node)
    {
        CAM_OS_LIST_DEL(&pstSubMarker->node);
    }
    pstHeaderObj->u32HeaderOffset = 0;
}

int DrvJpeMarkerInit(ST_JpeHeaderMarker *pstHeaderObj)
{
    if (!pstHeaderObj)
    {
        VEN_ERR("pstMarker is NULL\n");
        return -1;
    }

    VEN_MEM_CALLOC(pstHeaderObj->pJpeHeader, JPEG_HEADER_BUF_SIZE);
    if (!pstHeaderObj->pJpeHeader)
    {
        VEN_ERR("malloc jpe header failed\n");
        return -1;
    }
    CAM_OS_INIT_LIST_HEAD(&pstHeaderObj->head);

    return 0;
}

void DrvJpeMarkerRelease(ST_JpeHeaderMarker *pstHeaderObj)
{
    _DrvJpeMarkerResetMarkers(pstHeaderObj);
    VEN_MEM_FREE(pstHeaderObj->pJpeHeader);
}

static inline void *_DrvJpeMarkerCreateAPPn(struct CamOsListHead_t *pstHead, JPEG_MARKER_TYPE type, u16 size,
                                            ST_JpeHeaderMarker *pstHeaderObj)
{
    struct drv_jpegenc_marker *pstMarkerTemp;
    drv_jpegenc_marker *       pstMarker = _DrvJpeMarkerAlloc(size + 4, NULL, pstHeaderObj);

    if (!pstMarker)
        return NULL;

    ((u16 *)(pstMarker->data))[0] = BIG_E_ASSIGN_U16(type);
    ((u16 *)(pstMarker->data))[1] = BIG_E_ASSIGN_U16(size + 2);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarkerTemp, pstHead, node)
    {
        if (GET_MARKER(pstMarkerTemp) == BIG_E_ASSIGN_U16(JPEG_MARKER_APP0))
        {
            CAM_OS_LIST_ADD(&pstMarker->node, &pstMarkerTemp->node);
            break;
        }
    }

    return (u8 *)pstMarker->data + 4;
}

static inline int _DrvJpeMarkerSize(struct CamOsListHead_t *pstHead)
{
    drv_jpegenc_marker *pstMarker;
    int                 s32Size = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarker, pstHead, node)
    {
        s32Size += pstMarker->size;
    }

    return s32Size;
}

static inline int _DrvJpeMarkerDump(struct CamOsListHead_t *pstHead, void *pOutVirAddr)
{
    drv_jpegenc_marker *pstMarker;
    int                 s32Size = 0;
    u8 *                u8Data  = pOutVirAddr;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarker, pstHead, node)
    {
        memcpy(u8Data + s32Size, pstMarker->data, pstMarker->size);
        s32Size += pstMarker->size;
    }

    return s32Size;
}

static inline int _DrvJpeMarkerCreate(struct CamOsListHead_t *pstHead, ST_JpeHeaderMarker *pstMarker)
{
    if (!_DrvJpeMarkerAddSOI(pstHead, pstMarker))
        return 0;

    if (!_DrvJpeMarkerAddAPP0(pstHead, pstMarker))
        return 0;

    if (pstMarker->u32UserDataSize)
    {
        if (!_DrvJpeMarkerAddCOM(pstHead, pstMarker, pstMarker->u32UserDataSize, pstMarker->pUserData))
            return 0;
    }

    if (!_DrvJpeMarkerAddDQT(pstHead, pstMarker, pstMarker->pu8YQTable, pstMarker->pu8CQTable))
        return 0;

    if (!_DrvJpeMarkerBaselineAddSOF(pstHead, pstMarker, pstMarker->u32Width, pstMarker->u32Height, pstMarker->u8Fmt))
        return 0;

    if (!_DrvJpeMarkerAddDHT(pstHead, pstMarker))
        return 0;

    if (pstMarker->bDefaultDriEnable || pstMarker->u32RestartInterval)
    {
        if (!_DrvJpeMarkerAddDRI(pstHead, pstMarker, pstMarker->u32RestartInterval))
            return 0;
    }

    if (!_DrvJpeMarkerAddSOS(pstHead, pstMarker))
        return 0;

    return 1;
}

int DrvJpeMarkerEncHeader(ST_JpeHeaderMarker *pstMarker, void *pstVirAddr, u32 u32BufSize, u8 u8ReEnc)
{
    u32   u32Size;
    void *pData;
    int   s32Round;

    if (CAM_OS_LIST_EMPTY(&pstMarker->head) || u8ReEnc)
    {
        _DrvJpeMarkerResetMarkers(pstMarker);
        CAM_OS_INIT_LIST_HEAD(&pstMarker->head);
        _DrvJpeMarkerCreate(&pstMarker->head, pstMarker);

        u32Size  = _DrvJpeMarkerSize(&pstMarker->head);
        s32Round = 16 - (((u32)pstVirAddr + u32Size) & 0xF);

        if (pstMarker->u8RcMode)
        {
            if (s32Round <= 7)
                u32Size = s32Round + 12;
            else
                u32Size = s32Round - 4;
        }
        else
        {
            if (s32Round <= 4)
                u32Size = s32Round + 12;
            else
                u32Size = s32Round - 4;
        }

        pData = _DrvJpeMarkerCreateAPPn(&pstMarker->head, JPEG_MARKER_APP15, u32Size, pstMarker);
        if (!pData)
        {
            VEN_ERR("header marker app15 create error \n");
            return -1;
        }
        memset(pData, 0, u32Size);

        if (pstMarker->u8RcMode)
            *(int *)pData = pstMarker->u8QFactor;

        u32Size = _DrvJpeMarkerSize(&pstMarker->head);
        if (u32Size > u32BufSize)
        {
            VEN_ERR("no enough outbuf for jpeg header; header size:%d; outbug size:%d \n", __func__, u32Size,
                    u32BufSize);
            return -1;
        }
    }

    return _DrvJpeMarkerDump(&pstMarker->head, pstVirAddr);
}
