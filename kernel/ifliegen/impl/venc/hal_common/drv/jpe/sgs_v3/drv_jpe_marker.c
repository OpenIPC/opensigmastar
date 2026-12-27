#include "drv_jpe_marker.h"
#include "hal_vcodec_common.h"
#include "mhve_def.h"
#include "hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "venc_macros.h"

#define JPEG_HEADER_BUF_SIZE 1536

#define BIG_E_ASSIGN_U16(v) ((((v) << 8) & 0xFF00) | (((v) >> 8) & 0x00FF))

#define GET_MARKER(m) (((u16 *)((m)->data))[0])

typedef struct DRV_JPE_MARKER_Marker_s
{
    struct CamOsListHead_t node;
    u16 size;
    void *data;
} DRV_JPE_MARKER_Marker_t;

#pragma pack(push)
#pragma pack(1)

typedef struct DRV_JPE_MARKER_Soi_s
{
    u16 marker;
} DRV_JPE_MARKER_Soi_t;

typedef struct DRV_JPE_MARKER_App0Jfif_s
{
    u16 marker;
    u16 length;
    u8 identifier[5];
    u8 version[2];
    u8 u8DensityUnit;
    u16 u16DensityX;
    u16 u16DensityY;
    u8 u8ThumbnailWidth;
    u8 u8ThumbnailHeight;
} DRV_JPE_MARKER_App0Jfif_t;

typedef struct DRV_JPE_MARKER_Dqt8_s
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 precision : 4;
    u8 u8DqtData[64];
} DRV_JPE_MARKER_Dqt8_t;

typedef struct DRV_JPE_MARKER_Sof0_s
{
    u16 marker;
    u16 length;
    u8 u8SamplePrecision;
    u16 height;
    u16 width;
    u8 u8NumComponents;
    struct
    {
        u8 index;
        u8 sampling_x : 4;
        u8 sampling_y : 4;
        u8 dqt_idx;
    } components[3];
} DRV_JPE_MARKER_Sof0_t;

typedef struct DRV_JPE_MARKER_DhtBaseLineDc_s
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 u8CodeLength[16];
    u8 u8CodeTable[12];
} DRV_JPE_MARKER_DhtBaseLineDc_t;

typedef struct DRV_JPE_MARKER_DhtBaseLineAc_s
{
    u16 marker;
    u16 length;
    u8 index : 4;
    u8 class : 4;
    u8 u8CodeLength[16];
    u8 u8CodeTable[162];
} DRV_JPE_MARKER_DhtBaseLineAc_t;

typedef struct DRV_JPE_MARKER_DriBaseLine_s
{
    u16 marker;
    u16 length;
    u16 interval;
} DRV_JPE_MARKER_DriBaseLine_t;

typedef struct DRV_JPE_MARKER_SosBaseLine_s
{
    u16 marker;
    u16 length;
    u8 u8NumComponents;
    struct
    {
        u8 component_select;
        u8 ac_select : 4;
        u8 dc_select : 4;
    } select[3];
    u8 u8StartSelect;
    u8 u8EndSelect;
    u8 al : 4;
    u8 ah : 4;
} DRV_JPE_MARKER_SosBaseLine_t;

#pragma pack(pop)

static DRV_JPE_MARKER_Marker_t *_DRV_JPE_MARKER_Alloc(u32 u32Size, const void *pData, DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstMarker;

    pstMarker = (DRV_JPE_MARKER_Marker_t *)((u8 *)pstHeaderObj->pJpeHeader + pstHeaderObj->u32HeaderOffset);
    pstHeaderObj->u32HeaderOffset += (sizeof(DRV_JPE_MARKER_Marker_t) + u32Size + 3) & ~3;
    if (pstHeaderObj->u32HeaderOffset >= JPEG_HEADER_BUF_SIZE)
    {
        HAL_VCODEC_COMMON_VenLogE("%s Jpeg header len out of range", __func__);
        return NULL;
    }

    pstMarker->data = (void *)(&pstMarker[1]);
    pstMarker->size = u32Size;

    if (pData)
    {
        CamOsMemcpy(pstMarker->data, pData, u32Size);
    }

    return pstMarker;
}

static int _DRV_JPE_MARKER_AddSoi(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *    pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_Soi_t), NULL, pstHeaderObj);
    DRV_JPE_MARKER_Soi_t *pstSoi;

    if (!pstMarker)
    {
        return 0;
    }

    pstSoi         = (DRV_JPE_MARKER_Soi_t *)pstMarker->data;
    pstSoi->marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_SOI);

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static const DRV_JPE_MARKER_App0Jfif_t g_drvJpegencMarkerApP0Jfif = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_APP0),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_App0Jfif_t) - 2),
    .identifier = "JFIF",
    .version = {1, 1},
    .u8DensityUnit = 2,
    .u16DensityX = BIG_E_ASSIGN_U16(118),
    .u16DensityY = BIG_E_ASSIGN_U16(118),
    .u8ThumbnailWidth = 0,
    .u8ThumbnailHeight = 0};

static int _DRV_JPE_MARKER_AddAPP0(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_App0Jfif_t), &g_drvJpegencMarkerApP0Jfif, pstHeaderObj);

    if (!pstMarker)
    {
        return 0;
    }

    if (pstHeaderObj->JpeDpiWidth && pstHeaderObj->JpeDpiHeight)
    {
        DRV_JPE_MARKER_App0Jfif_t *pData = (DRV_JPE_MARKER_App0Jfif_t *)pstMarker->data;

        if (pData
            && ((pstHeaderObj->u32Width <= pstHeaderObj->JpeDpiWidth && pstHeaderObj->u32Height <= pstHeaderObj->JpeDpiHeight)
                || (pstHeaderObj->u32Width <= pstHeaderObj->JpeDpiHeight && pstHeaderObj->u32Height <= pstHeaderObj->JpeDpiWidth)))
        {
            pData->u8DensityUnit = pstHeaderObj->JpeDpiDensityUnit;
            pData->u16DensityX    = BIG_E_ASSIGN_U16(pstHeaderObj->JpeDpiValue);
            pData->u16DensityY    = BIG_E_ASSIGN_U16(pstHeaderObj->JpeDpiValue);
        }
    }

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static int _DRV_JPE_MARKER_AddDqt(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj, u8 *pu8YQTable,
                                      u8 *pu8CQTable)
{
    DRV_JPE_MARKER_Marker_t *      pstMarker;
    DRV_JPE_MARKER_Dqt8_t *dqt;
    u8                        i;
    u8 *                      pu8Table = pu8YQTable;

    for (i = 0; i < 2; i++, pu8Table = pu8CQTable)
    {
        pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_Dqt8_t), NULL, pstHeaderObj);
        if (!pstMarker)
        {
            return 0;
        }

        dqt            = (DRV_JPE_MARKER_Dqt8_t *)pstMarker->data;
        dqt->marker    = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DQT);
        dqt->length    = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_Dqt8_t) - 2);
        dqt->index     = i;
        dqt->precision = 0;
        CamOsMemcpy(dqt->u8DqtData, pu8Table, sizeof(dqt->u8DqtData));

        CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);
    }

    return 1;
}

static const DRV_JPE_MARKER_Sof0_t g_drvJpegencMarkerSoF0Yuv = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_SOF0),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_Sof0_t) - 2),
    .u8SamplePrecision = 8,
    .width = 0,
    .height = 0,
    .u8NumComponents = 3,
    .components = {{1, 1, 2, 0}, {2, 1, 1, 1}, {3, 1, 1, 1}}};

static int _DRV_JPE_MARKER_BaselineAddSof(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj,
                                              u32 u32Width, u32 u32Height, u8 fmt)
{
    DRV_JPE_MARKER_Marker_t *pstMarker =
        _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_Sof0_t), &g_drvJpegencMarkerSoF0Yuv, pstHeaderObj);
    DRV_JPE_MARKER_Sof0_t *pstSof;

    if (!pstMarker)
    {
        return 0;
    }

    pstSof = (DRV_JPE_MARKER_Sof0_t *)pstMarker->data;

    pstSof->height = BIG_E_ASSIGN_U16(u32Height);
    pstSof->width  = BIG_E_ASSIGN_U16(u32Width);

    switch (fmt)
    {
        case E_JPE_RAW_YUYV:
        case E_JPE_RAW_YVYU:
            pstSof->components[0].sampling_x = 1;
            break;
        case E_JPE_RAW_N_V12:
        case E_JPE_RAW_N_V21:
            pstSof->components[0].sampling_x = 2;
            break;
        default:
            break;
    }

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static const DRV_JPE_MARKER_DhtBaseLineDc_t g_drvJpegencMarkerDhtBaselineDcY = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_DhtBaseLineDc_t) - 2),
    .index = 0,
    .class = 0,
    .u8CodeLength = {0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    .u8CodeTable = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B}};

static const DRV_JPE_MARKER_DhtBaseLineAc_t g_drvJpegencMarkerDhtBaselineAcY = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_DhtBaseLineAc_t) - 2),
    .index = 0,
    .class = 1,
    .u8CodeLength = {0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05, 0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7D},
    .u8CodeTable = {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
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

static const DRV_JPE_MARKER_DhtBaseLineDc_t g_drvJpegencMarkerDhtBaselineDcC = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_DhtBaseLineDc_t) - 2),
    .index = 1,
    .class = 0,
    .u8CodeLength = {0x00, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00},
    .u8CodeTable = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B}};

static const DRV_JPE_MARKER_DhtBaseLineAc_t g_drvJpegencMarkerDhtBaselineAcC = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DHT),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_DhtBaseLineAc_t) - 2),
    .index = 1,
    .class = 1,
    .u8CodeLength = {0x00, 0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77},
    .u8CodeTable = {0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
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

static int _DRV_JPE_MARKER_AddDht(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstMarker;

    pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_DhtBaseLineDc_t), &g_drvJpegencMarkerDhtBaselineDcY,
                                   pstHeaderObj);
    if (!pstMarker)
    {
        return 0;
    }
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_DhtBaseLineAc_t), &g_drvJpegencMarkerDhtBaselineAcY,
                                   pstHeaderObj);
    if (!pstMarker)
    {
        return 0;
    }
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_DhtBaseLineDc_t), &g_drvJpegencMarkerDhtBaselineDcC,
                                   pstHeaderObj);
    if (!pstMarker)
    {
        return 0;
    }
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_DhtBaseLineAc_t), &g_drvJpegencMarkerDhtBaselineAcC,
                                   pstHeaderObj);
    if (!pstMarker)
    {
        return 0;
    }
    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static const DRV_JPE_MARKER_DriBaseLine_t g_drvJpegencMarkerDriBaseline = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_DRI), .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_DriBaseLine_t) - 2), .interval = 0};

static int _DRV_JPE_MARKER_AddDri(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj,
                                      u32 u32RestartInterval)
{
    DRV_JPE_MARKER_Marker_t *pstMarker =
        _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_DriBaseLine_t), &g_drvJpegencMarkerDriBaseline, pstHeaderObj);
    DRV_JPE_MARKER_DriBaseLine_t *pstDri;

    if (!pstMarker)
    {
        return 0;
    }

    pstDri = (DRV_JPE_MARKER_DriBaseLine_t *)pstMarker->data;

    pstDri->interval = BIG_E_ASSIGN_U16(u32RestartInterval);

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static int _DRV_JPE_MARKER_AddCom(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj,
                                      u32 u32UserDataSize, void *pUserData)
{
    DRV_JPE_MARKER_Marker_t *pstMarker = _DRV_JPE_MARKER_Alloc(0, NULL, pstHeaderObj);

    if (!pstMarker)
    {
        return 0;
    }

    pstMarker->data               = pUserData;
    pstMarker->size               = u32UserDataSize + 4;
    ((u16 *)(pstMarker->data))[0] = BIG_E_ASSIGN_U16(E_JPEG_MARKER_COM);
    ((u16 *)(pstMarker->data))[1] = BIG_E_ASSIGN_U16(u32UserDataSize + 2);

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static const DRV_JPE_MARKER_SosBaseLine_t g_drvJpegencMarkerSosBaseline = {
    .marker = BIG_E_ASSIGN_U16(E_JPEG_MARKER_SOS),
    .length = BIG_E_ASSIGN_U16(sizeof(DRV_JPE_MARKER_SosBaseLine_t) - 2),
    .u8NumComponents = 3,
    .select = {{1, 0, 0}, {2, 1, 1}, {3, 1, 1}},
    .u8StartSelect = 0,
    .u8EndSelect = 0x3F,
    .al = 0,
    .ah = 0};

static int _DRV_JPE_MARKER_AddSos(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstMarker = _DRV_JPE_MARKER_Alloc(sizeof(DRV_JPE_MARKER_SosBaseLine_t), &g_drvJpegencMarkerSosBaseline, pstHeaderObj);

    if (!pstMarker)
    {
        return 0;
    }

    CAM_OS_LIST_ADD_TAIL(&pstMarker->node, pstHead);

    return 1;
}

static void _DRV_JPE_MARKER_ResetMarkers(DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstSubMarker, *temp;
    struct CamOsListHead_t *   stHeader = &pstHeaderObj->head;

    if (!stHeader)
    {
        HAL_VCODEC_COMMON_VenLogE("marker head is NULL \n");
        return;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstSubMarker, temp, stHeader, node)
    {
        CAM_OS_LIST_DEL(&pstSubMarker->node);
    }
    pstHeaderObj->u32HeaderOffset = 0;
}

int DRV_JPE_MARKER_Init(DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    if (!pstHeaderObj)
    {
        HAL_VCODEC_COMMON_VenLogE("pstMarker is NULL\n");
        return -1;
    }

    VEN_MEM_ALLOC(pstHeaderObj->pJpeHeader, JPEG_HEADER_BUF_SIZE, 509);
    if (!pstHeaderObj->pJpeHeader)
    {
        HAL_VCODEC_COMMON_VenLogE("malloc jpe header failed\n");
        return -1;
    }
    CAM_OS_INIT_LIST_HEAD(&pstHeaderObj->head);

    return 0;
}

void DRV_JPE_MARKER_Release(DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    _DRV_JPE_MARKER_ResetMarkers(pstHeaderObj);
    VEN_MEM_FREE(pstHeaderObj->pJpeHeader, 522);
}

static void *_DRV_JPE_MARKER_CreateAPPn(struct CamOsListHead_t *pstHead, JPEG_MARKER_TYPE type, u16 size,
                                            DRV_JPE_MARKER_S_t *pstHeaderObj)
{
    DRV_JPE_MARKER_Marker_t *pstMarkerTemp;
    DRV_JPE_MARKER_Marker_t *       pstMarker = _DRV_JPE_MARKER_Alloc(size + 4, NULL, pstHeaderObj);

    if (!pstMarker)
    {
        return NULL;
    }

    ((u16 *)(pstMarker->data))[0] = BIG_E_ASSIGN_U16(type);
    ((u16 *)(pstMarker->data))[1] = BIG_E_ASSIGN_U16(size + 2);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarkerTemp, pstHead, node)
    {
        if (GET_MARKER(pstMarkerTemp) == BIG_E_ASSIGN_U16(E_JPEG_MARKER_APP0))
        {
            CAM_OS_LIST_ADD(&pstMarker->node, &pstMarkerTemp->node);
            break;
        }
    }

    return (u8 *)pstMarker->data + 4;
}

static int _DRV_JPE_MARKER_Size(struct CamOsListHead_t *pstHead)
{
    DRV_JPE_MARKER_Marker_t *pstMarker;
    int                 s32Size = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarker, pstHead, node)
    {
        s32Size += pstMarker->size;
    }

    return s32Size;
}

static int _DRV_JPE_MARKER_Dump(struct CamOsListHead_t *pstHead, void *pOutVirAddr)
{
    DRV_JPE_MARKER_Marker_t *pstMarker;
    int                 s32Size = 0;
    u8 *                u8Data  = pOutVirAddr;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstMarker, pstHead, node)
    {
        CamOsMemcpy(u8Data + s32Size, pstMarker->data, pstMarker->size);
        s32Size += pstMarker->size;
    }

    return s32Size;
}

static int _DRV_JPE_MARKER_Create(struct CamOsListHead_t *pstHead, DRV_JPE_MARKER_S_t *pstMarker)
{
    if (!_DRV_JPE_MARKER_AddSoi(pstHead, pstMarker))
    {
        return 0;
    }

    if (!_DRV_JPE_MARKER_AddAPP0(pstHead, pstMarker))
    {
        return 0;
    }

    if (pstMarker->u32UserDataSize)
    {
        if (!_DRV_JPE_MARKER_AddCom(pstHead, pstMarker, pstMarker->u32UserDataSize, pstMarker->pUserData))
        {
            return 0;
        }
    }

    if (!_DRV_JPE_MARKER_AddDqt(pstHead, pstMarker, pstMarker->pu8YQTable, pstMarker->pu8CQTable))
    {
        return 0;
    }

    if (!_DRV_JPE_MARKER_BaselineAddSof(pstHead, pstMarker, pstMarker->u32Width, pstMarker->u32Height, pstMarker->u8Fmt))
    {
        return 0;
    }

    if (!_DRV_JPE_MARKER_AddDht(pstHead, pstMarker))
    {
        return 0;
    }

    if (pstMarker->bDefaultDriEnable || pstMarker->u32RestartInterval)
    {
        if (!_DRV_JPE_MARKER_AddDri(pstHead, pstMarker, pstMarker->u32RestartInterval))
        {
            return 0;
        }
    }

    if (!_DRV_JPE_MARKER_AddSos(pstHead, pstMarker))
    {
        return 0;
    }

    return 1;
}

int DRV_JPE_MARKER_EncHeader(DRV_JPE_MARKER_S_t *pstMarker, void *pstVirAddr, u32 u32BufSize, u8 u8ReEnc)
{
    u32   u32Size;
    void *pData;
    int   s32Round;

    if (CAM_OS_LIST_EMPTY(&pstMarker->head) || u8ReEnc)
    {
        _DRV_JPE_MARKER_ResetMarkers(pstMarker);
        CAM_OS_INIT_LIST_HEAD(&pstMarker->head);
        if (!_DRV_JPE_MARKER_Create(&pstMarker->head, pstMarker))
        {
            HAL_VCODEC_COMMON_VenLogE("jpeg header create error\n");
            _DRV_JPE_MARKER_ResetMarkers(pstMarker);
            return 0;
        }

        u32Size  = _DRV_JPE_MARKER_Size(&pstMarker->head);
        s32Round = ((u32)pstVirAddr + u32Size) & 0xF;
        u32Size  = 16 - s32Round;

        if (pstMarker->u8RcMode)
        {
            if (u32Size <= 7)
            {
                u32Size = 28 - s32Round;
            }
            else
            {
                u32Size = 12 - s32Round;
            }
        }
        else
        {
            if (u32Size <= 4)
            {
                u32Size = 28 - s32Round;
            }
            else
            {
                u32Size = 12 - s32Round;
            }
        }

        pData = _DRV_JPE_MARKER_CreateAPPn(&pstMarker->head, E_JPEG_MARKER_APP15, u32Size, pstMarker);
        if (!pData)
        {
            HAL_VCODEC_COMMON_VenLogE("header marker app15 create error \n");
            _DRV_JPE_MARKER_ResetMarkers(pstMarker);
            return 0;
        }
        CamOsMemset(pData, 0, u32Size);

        if (pstMarker->u8RcMode)
        {
            *(int *)pData = pstMarker->u8QFactor;
        }
    }

    u32Size = _DRV_JPE_MARKER_Size(&pstMarker->head);
    if (u32Size > u32BufSize)
    {
        HAL_VCODEC_COMMON_VenLogE("%s jpeg header:%d overflow:%d\n", __func__, u32Size, u32BufSize);
        return 0;
    }

    return _DRV_JPE_MARKER_Dump(&pstMarker->head, pstVirAddr);
}
