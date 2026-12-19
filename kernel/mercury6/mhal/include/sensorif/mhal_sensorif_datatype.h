#ifndef _INCLUDE_SENSORIF_MHAL_SENSORIF_DATATYPE_H_
#define _INCLUDE_SENSORIF_MHAL_SENSORIF_DATATYPE_H_

#include "../common/mhal_common.h"
#include "cam_os_wrapper.h"

typedef struct
{
    MS_U32 width;
    MS_U32 height;
    MS_U32 max_fps;
    MS_U32 min_fps;
    MS_U32 crop_start_x;
    MS_U32 crop_start_y;
    MS_U32 nOutputWidth;
    MS_U32 nOutputHeight;
    MS_U8 strResDesc[32];
} MHal_SNR_Res_t;

typedef enum
{
    MHAL_SNR_HDR_HW_MODE_NONE = 0,
    MHAL_SNR_HDR_HW_MODE_SONY_DOL = 1,
    MHAL_SNR_HDR_HW_MODE_DCG = 2,
    MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW8 = 3,
    MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW10 = 4,
    MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW12 = 5,
    MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW14 = 6,
    MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW16 = 7,
} MHal_SNR_HDRHWMode_t;

typedef union
{
    struct
    {
        MHal_VIF_SyncAttr_t tSyncAttr;
    } MHal_SNR_AttrParallel;
    struct
    {
        MS_U32 mipi_lane_num;
        MS_U32 mipi_data_format;
        MS_U32 mipi_yuv_order;
        MS_U32 mipi_hsync_mode;
        MS_U32 mipi_sampling_delay;
        MHal_SNR_HDRHWMode_t mipi_hdr_mode;
        MS_U32 mipi_hdr_virtual_channel_num;
        MS_U32 mipi_long_packet_type[2];
    } MHal_SNR_MipiAttr_t;
    struct
    {
        MS_U32 multiplex_num;
        MHal_VIF_SyncAttr_t tSyncAttr;
        MHal_VIF_ClkEdge_e eClkEdge;
        u8 eBitSwap;
    } MHal_SNR_AttrBt656;
} MHal_SNR_IntfAttr_u;

struct MHal_SNR_Info_s
{
    MHal_VIF_IntfMode_e eIntfMode;
    MHalHDRType_e eHDRMode;
    MS_U32 u32PlaneCount;
    MHal_SNR_IntfAttr_u stIntfAttr;
    MS_U8 bEarlyInit;
    MHalWindowRect_t stActiveRect;
    MS_U32 u32FrameLengthLine;
    MS_U32 u32FrameActiveLine;
    MS_U32 u32RowTime;
    MS_U32 u32FrameRate;
    MS_U32 u32PixelSize;
};

typedef struct MHal_SNR_Info_s MHal_SNR_Info_t;

struct MHal_SNR_PlaneInfo_s
{
    MHalWindowRect_t stCapRect;
    MHalPixelFormat_e ePixFormat;
    MHalDataPrecision_e ePixPrecision;
    MS_U32 u32PlaneID;
    MHal_HDRSource_e eHDRSrc;
    char strSensorStreamName[32];
    MS_U32 u32ShutterUs;
    MS_U32 u32SensorGainX1024;
    MS_U32 u32CompGain;
    MHalPixelFormat_e ePixelFormat;
};

typedef struct MHal_SNR_PlaneInfo_s MHal_SNR_PlaneInfo_t;

typedef enum
{
    MHAL_SNR_ANADEC_STATUS_NO_READY = 0,
    MHAL_SNR_ANADEC_STATUS_DISCNT = 1,
    MHAL_SNR_ANADEC_STATUS_CONNECT = 2,
    MHAL_SNR_ANADEC_STATUS_NUM = 3,
} MHal_SNR_Anadec_Status_e;

typedef enum
{
    MHAL_SNR_ANADEC_TRANSFERMODE_CVBS = 0,
    MHAL_SNR_ANADEC_TRANSFERMODE_CVI = 1,
    MHAL_SNR_ANADEC_TRANSFERMODE_TVI = 2,
    MHAL_SNR_ANADEC_TRANSFERMODE_AHD = 3,
    MHAL_SNR_ANADEC_TRANSFERMODE_NUM = 4,
} MHal_SNR_Anadec_TransferMode_e;

typedef enum
{
    MHAL_SNR_ANADEC_FORMAT_NTSC = 0,
    MHAL_SNR_ANADEC_FORMAT_PAL = 1,
    MHAL_SNR_ANADEC_FORMAT_NUM = 2,
} MHal_SNR_Anadec_Format_e;

struct MHal_SNR_Anadec_SrcAttr_s
{
    MHal_SNR_Anadec_Status_e eStatus;
    MHal_SNR_Anadec_TransferMode_e eTransferMode;
    MHal_SNR_Anadec_Format_e eFormat;
    MS_U32 u32width;
    MS_U32 u32height;
    MS_U32 u32Fps;
};

typedef struct MHal_SNR_Anadec_SrcAttr_s MHal_SNR_Anadec_SrcAttr_t;

typedef struct
{
    MHalPixelFormat_e eBayerID;
    MHalDataPrecision_e ePixelDepth;
    unsigned int u32Width;
    unsigned int u32Height;
    unsigned int u32FpsX1000;
    unsigned int u32ShutterUs;
    unsigned int u32GainX1024;
    unsigned int u32ShutterShortUs;
    unsigned int u32GainShortX1024;
    unsigned char u8ResId;
    unsigned char u8HdrMode;
    unsigned int bEarlyInit;
} Mhal_SNR_EarlyInitInfo;

#endif
