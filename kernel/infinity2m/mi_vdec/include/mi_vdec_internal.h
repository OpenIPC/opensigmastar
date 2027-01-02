#ifndef _MI_VDEC_INTERNAL_H_
#define _MI_VDEC_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_MI_VDEC_DB_MODE_H264_H265 = 0,
    E_MI_VDEC_DB_MODE_VP9 = 1,
    E_MI_VDEC_DB_MODE_MAX = 2,
} mi_vdec_DbMode_e;

struct mi_vdec_DbInfo_s
{
    MI_BOOL bDbEnable;
    MI_U8 u8DbSelect;
    MI_BOOL bHMirror;
    MI_BOOL bVMirror;
    MI_BOOL bUncompressMode;
    MI_BOOL bBypassCodecMode;
    mi_vdec_DbMode_e eDbMode;
    MI_U16 u16StartX;
    MI_U16 u16StartY;
    MI_U16 u16HSize;
    MI_U16 u16VSize;
    MI_PHY phyDbBase;
    MI_U16 u16DbStride;
    MI_U8 u8DbMiuSel;
    MI_PHY phyLbAddr;
    MI_U8 u8LbSize;
    MI_U8 u8LbTableId;
};

typedef struct mi_vdec_DbInfo_s mi_vdec_DbInfo_t;

typedef enum
{
    E_MI_VDEC_FRAME_TYPE_I = 0,
    E_MI_VDEC_FRAME_TYPE_P = 1,
    E_MI_VDEC_FRAME_TYPE_B = 2,
    E_MI_VDEC_FRAME_TYPE_OTHER = 3,
    E_MI_VDEC_FRAME_TYPE_NUM = 4,
} mi_vdec_FrameType_e;

typedef struct
{
    MI_PHY phyLumaAddr;
    MI_PHY phyChromaAddr;
    MI_U32 u32TimeStamp;
    MI_U32 u32IdL;
    MI_U32 u32IdH;
    MI_U16 u16Stride;
    MI_U16 u16Width;
    MI_U16 u16Height;
    mi_vdec_FrameType_e eFrameType;
    MI_SYS_FieldType_e eFieldType;
} mi_vdec_FrameInfo_t;

struct mi_vdec_FrameInfoExt_s
{
    MI_PHY phyLumaAddr2bit;
    MI_PHY phyChromaAddr2bit;
    MI_U8 u8LumaBitDepth;
    MI_U8 u8ChromaBitDepth;
    MI_U16 u16Stride2bit;
    MI_SYS_FrameTileMode_e eFrameTileMode;
    MI_SYS_FrameScanMode_e eFrameScanMode;
};

typedef struct mi_vdec_FrameInfoExt_s mi_vdec_FrameInfoExt_t;

struct mi_vdec_DispInfo_s
{
    MI_U16 u16HorSize;
    MI_U16 u16VerSize;
    MI_U32 u32FrameRate;
    MI_U8 u8Interlace;
    MI_U16 u16CropRight;
    MI_U16 u16CropLeft;
    MI_U16 u16CropBottom;
    MI_U16 u16CropTop;
    MI_U16 u16Stride;
};

typedef struct mi_vdec_DispInfo_s mi_vdec_DispInfo_t;

struct mi_vdec_DispFrame_s
{
    mi_vdec_FrameInfo_t stFrmInfo;
    MI_U32 u32PriData;
    MI_S32 s32Idx;
    mi_vdec_FrameInfoExt_t stFrmInfoExt;
    mi_vdec_DbInfo_t stDbInfo;
    mi_vdec_DispInfo_t stDispInfo;
    MI_SYS_PixelFormat_e ePixelFmt;
    CamOsAtomic_t u32FastChnId;
};

typedef struct mi_vdec_DispFrame_s mi_vdec_DispFrame_t;

#endif
