#ifndef _MI_SENSOR_DATATYPE_H_
#define _MI_SENSOR_DATATYPE_H_

#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

#define MI_ERR_SNR_INVALID_DEVID MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_DEVID)
#define MI_ERR_SNR_INVALID_CHNID MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_INVALID_CHNID)
#define MI_ERR_SNR_INVALID_PARA MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_ERR_SNR_INVALID_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)
#define MI_ERR_SNR_FAILED_NOTCONFIG MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_CONFIG)
#define MI_ERR_SNR_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_SUPPORT)
#define MI_ERR_SNR_NOT_PERM MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOT_PERM)
#define MI_ERR_SNR_NOMEM MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NOMEM)
#define MI_ERR_SNR_BUF_EMPTY MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_EMPTY)
#define MI_ERR_SNR_BUF_FULL MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUF_FULL)
#define MI_ERR_SNR_SYS_NOTREADY MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_SYS_NOTREADY)
#define MI_ERR_SNR_BUSY MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_BUSY)
#define MI_ERR_SNR_FAIL MI_DEF_ERR(E_MI_MODULE_ID_SNR, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)
#define MI_SNR_MAX_PADNUM 4
#define MI_SNR_MAX_PLANENUM 3

typedef struct MI_SNR_Res_s
{
    MI_SYS_WindowRect_t stCropRect;
    MI_SYS_WindowSize_t stOutputSize;
    MI_U32 u32MaxFps;
    MI_U32 u32MinFps;
    MI_S8 strResDesc[32];
} __attribute__((aligned(4))) MI_SNR_Res_t;

typedef enum
{
    E_MI_SNR_HDR_HW_MODE_NONE,
    E_MI_SNR_HDR_HW_MODE_SONY_DOL,
    E_MI_SNR_HDR_HW_MODE_DCG,
    E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW8,
    E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW10,
    E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW12,
    E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW16,
} MI_SNR_HDRHWMode_e;

typedef enum
{
    E_MI_SNR_PAD_ID_0,
    E_MI_SNR_PAD_ID_1,
    E_MI_SNR_PAD_ID_2,
    E_MI_SNR_PAD_ID_3,
    E_MI_SNR_PAD_ID_MAX = 3,
    E_MI_SNR_PAD_ID_NA = 255,
} MI_SNR_PAD_ID_e;

typedef enum
{
    E_MI_SNR_HDR_SOURCE_VC0,
    E_MI_SNR_HDR_SOURCE_VC1,
    E_MI_SNR_HDR_SOURCE_VC2,
    E_MI_SNR_HDR_SOURCE_VC3,
    E_MI_SNR_HDR_SOURCE_MAX,
} MI_SNR_HDRSrc_e;

typedef enum
{
    E_MI_SNR_CUSTDATA_TO_DRIVER,
    E_MI_SNR_CUSTDATA_TO_USER,
    E_MI_SNR_CUSTDATA_MAX = 1,
} MI_SNR_CUST_DIR_e;

typedef struct MI_SNR_AttrParallel_s
{
    MI_VIF_SyncAttr_t stSyncAttr;
} MI_SNR_AttrParallel_t;

typedef struct MI_SNR_MipiAttr_s
{
    MI_U32 u32LaneNum;
    MI_U32 u32DataFormat;
    MI_VIF_DataYuvSeq_e eDataYUVOrder;
    MI_U32 u32HsyncMode;
    MI_U32 u32Sampling_delay;
    MI_SNR_HDRHWMode_e eHdrHWmode;
    MI_U32 u32Hdr_Virchn_num;
    MI_U32 u32Long_packet_type[2];
} MI_SNR_MipiAttr_t;

typedef struct MI_SNR_AttrBt656_s
{
    MI_U32 u32Multiplex_num;
    MI_VIF_SyncAttr_t stSyncAttr;
    MI_VIF_ClkEdge_e eClkEdge;
    MI_VIF_BitOrder_e eBitSwap;
} MI_SNR_AttrBt656_t;

typedef union
{
    MI_SNR_AttrParallel_t stParallelAttr;
    MI_SNR_MipiAttr_t stMipiAttr;
    MI_SNR_AttrBt656_t stBt656Attr;
} MI_SNR_IntfAttr_u;

typedef struct MI_SNR_PADInfo_s
{
    MI_U32 u32PlaneCount;
    MI_VIF_IntfMode_e eIntfMode;
    MI_VIF_HDRType_e eHDRMode;
    MI_SNR_IntfAttr_u unIntfAttr;
    MI_BOOL bEarlyInit;
} MI_SNR_PADInfo_t;

typedef struct MI_SNR_PlaneInfo_s
{
    MI_U32 u32PlaneID;
    MI_S8 s8SensorName[32];
    MI_SYS_WindowRect_t stCapRect;
    MI_SYS_BayerId_e eBayerId;
    MI_SYS_DataPrecision_e ePixPrecision;
    MI_SNR_HDRSrc_e eHdrSrc;
    MI_U32 u32ShutterUs;
    MI_U32 u32SensorGainX1024;
    MI_U32 u32CompGain;
    MI_SYS_PixelFormat_e ePixel;
} MI_SNR_PlaneInfo_t;

typedef enum
{
    E_MI_SNR_ANADEC_SRC_NO_READY,
    E_MI_SNR_ANADEC_SRC_DISCNT,
    E_MI_SNR_ANADEC_SRC_PAL,
    E_MI_SNR_ANADEC_SRC_NTSC,
    E_MI_SNR_ANADEC_SRC_HD_25P,
    E_MI_SNR_ANADEC_SRC_HD_30P,
    E_MI_SNR_ANADEC_SRC_HD_50P,
    E_MI_SNR_ANADEC_SRC_HD_60P,
    E_MI_SNR_ANADEC_SRC_FHD_25P,
    E_MI_SNR_ANADEC_SRC_FHD_30P,
    E_MI_SNR_ANADEC_SRC_NUM,
} MI_SNR_Anadec_SrcType_e;

typedef struct MI_SNR_InitParam_s
{
    MI_U32 u32DevId;
    MI_U8 *u8Data;
} MI_SNR_InitParam_t;

#endif
