#ifndef _CHIP_COMMON_DIVP_DRV_PUB_MHAL_DIVP_DATATYPE_H_
#define _CHIP_COMMON_DIVP_DRV_PUB_MHAL_DIVP_DATATYPE_H_

#include "../../../../include/common/mhal_common.h"

typedef MS_S32 (*PfnAlloc)(MS_U8 *, MS_U32, MS_U64 *);

typedef MS_S32 (*PfnFree)(MS_U64);

typedef enum
{
    E_MHAL_DIVP_Device0 = 0,
    E_MHAL_DIVP_Device1 = 1,
    E_MHAL_DIVP_Device2 = 2,
    E_MHAL_DIVP_Device_MAX = 1,
} MHAL_DIVP_DeviceId_e;

typedef enum
{
    E_MHAL_DIVP_ATTR_TNR = 0,
    E_MHAL_DIVP_ATTR_DI = 1,
    E_MHAL_DIVP_ATTR_ROTATE = 2,
    E_MHAL_DIVP_ATTR_CROP = 3,
    E_MHAL_DIVP_ATTR_MIRROR = 4,
    E_MHAL_DIVP_ATTR_INPUTSRC = 5,
    E_MHAL_DIVP_ATTR_RECOVERY = 6,
} MHAL_DIVP_AttrType_e;

typedef enum
{
    E_MHAL_DIVP_Display0 = 0,
    E_MHAL_DIVP_Display1 = 1,
    E_MHAL_DIVP_Display_MAX = 2,
} MHAL_DIVP_DisplayId_e;

typedef enum
{
    E_MHAL_DIVP_CAP_STAGE_INPUT = 0,
    E_MHAL_DIVP_CAP_STAGE_OUTPUT = 1,
    E_MHAL_DIVP_CAP_STAGE_OUTPUT_WITH_OSD = 2,
    E_MHAL_DIVP_CAP_STAGE_MAX = 3,
} MHAL_DIVP_CapStage_e;

typedef enum
{
    E_MHAL_DIVP_TILE_MODE_NONE = 0,
    E_MHAL_DIVP_TILE_MODE_16x16 = 1,
    E_MHAL_DIVP_TILE_MODE_16x32 = 2,
    E_MHAL_DIVP_TILE_MODE_32x16 = 3,
    E_MHAL_DIVP_TILE_MODE_32x32 = 4,
    E_MHAL_DIVP_TILE_MODE_MAX = 5,
} MHAL_DIVP_TileMode_e;

typedef enum
{
    E_MHAL_DIVP_ROTATE_NONE = 0,
    E_MHAL_DIVP_ROTATE_90 = 1,
    E_MHAL_DIVP_ROTATE_180 = 2,
    E_MHAL_DIVP_ROTATE_270 = 3,
    E_MHAL_DIVP_ROTATE_NUM = 4,
} MHAL_DIVP_Rotate_e;

typedef enum
{
    E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE = 0,
    E_MHAL_DIVP_SCAN_MODE_INTERLACE_FRAME = 1,
    E_MHAL_DIVP_SCAN_MODE_INTERLACE_FIELD = 2,
    E_MHAL_DIVP_SCAN_MODE_MAX = 3,
} MHAL_DIVP_ScanMode_e;

typedef enum
{
    E_MHAL_DIVP_INPUT_SRC_DRAM = 0,
    E_MHAL_DIVP_INPUT_SRC_SCL = 1,
    E_MHAL_DIVP_INPUT_SRC_TYPE = 2,
} MHAL_DIVP_InputSrc_e;

typedef enum
{
    E_MHAL_DIVP_FIELD_TYPE_NONE = 0,
    E_MHAL_DIVP_FIELD_TYPE_TOP = 1,
    E_MHAL_DIVP_FIELD_TYPE_BOTTOM = 2,
    E_MHAL_DIVP_FIELD_TYPE_BOTH = 3,
    E_MHAL_DIVP_FIELD_TYPE_NUM = 4,
} MHAL_DIVP_FieldType_e;

typedef enum
{
    E_MHAL_DIVP_DB_MODE_H264_H265 = 0,
    E_MHAL_DIVP_DB_MODE_VP9 = 1,
    E_MHAL_DIVP_DB_MODE_MAX = 2,
} MHAL_DIVP_DbMode_e;

typedef enum
{
    E_MHAL_DIVP_DI_TYPE_OFF = 0,
    E_MHAL_DIVP_DI_TYPE_2D = 1,
    E_MHAL_DIVP_DI_TYPE_3D = 2,
    E_MHAL_DIVP_DI_TYPE_MED = 3,
    E_MHAL_DIVP_DI_TYPE_3DDI = 4,
    E_MHAL_DIVP_DI_TYPE_NUM = 5,
} MHAL_DIVP_DiType_e;

typedef enum
{
    E_MHAL_DIVP_DI_MODE_BOB = 0,
    E_MHAL_DIVP_DI_MODE_EODI = 1,
    E_MHAL_DIVP_DI_MODE_WAVE = 2,
    E_MHAL_DIVP_DI_MODE_MAX = 3,
} MHAL_DIVP_DiMode_e;

typedef enum
{
    E_MHAL_DIVP_TNR_LEVEL_OFF = 0,
    E_MHAL_DIVP_TNR_LEVEL_LOW = 1,
    E_MHAL_DIVP_TNR_LEVEL_MIDDLE = 2,
    E_MHAL_DIVP_TNR_LEVEL_HIGH = 3,
    E_MHAL_DIVP_TNR_LEVEL_NUM = 4,
} MHAL_DIVP_TnrLevel_e;

typedef enum
{
    E_MHAL_DIVP_FIELD_ORDER_TYPE_BOTTOM = 0,
    E_MHAL_DIVP_FIELD_ORDER_TYPE_TOP = 1,
    E_MHAL_DIVP_FIELD_ORDER_TYPE_MAX = 2,
} MHAL_DIVP_FieldOrderType_e;

typedef struct
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHAL_DIVP_Window_t;

typedef struct
{
    MHAL_DIVP_DiMode_e eDiMode;
    MHAL_DIVP_FieldOrderType_e eFieldOrderType;
    MHAL_DIVP_FieldType_e eFieldType;
} MHAL_DIVP_DiSettings_t;

typedef struct
{
    MS_BOOL bHMirror;
    MS_BOOL bVMirror;
} MHAL_DIVP_Mirror_t;

typedef struct
{
    MHAL_DIVP_InputSrc_e enInputSrc;
} MHAL_DIVP_InputSrc_t;

typedef struct
{
    MS_U64 u64BufAddr[3];
    MS_U32 u32BufSize;
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_U16 u16Stride[3];
    MHalPixelFormat_e eInputPxlFmt;
    MHalPixelFormat_e eOutputPxlFmt;
    MHAL_DIVP_DisplayId_e eDispId;
    MHAL_DIVP_CapStage_e eCapStage;
    MHAL_DIVP_Rotate_e eRotate;
    MHAL_DIVP_Mirror_t stMirror;
    MHAL_DIVP_Window_t stCropWin;
} MHAL_DIVP_CaptureInfo_t;

typedef struct
{
    MS_U64 u64BufAddr[3];
    MS_U32 u32BufSize;
    MS_U16 u16OutputWidth;
    MS_U16 u16OutputHeight;
    MS_U16 u16Stride[3];
    MHalPixelFormat_e ePxlFmt;
} MHAL_DIVP_OutPutInfo_t;

typedef struct
{
    MS_BOOL bDbEnable;
    MS_U8 u8DbSelect;
    MHAL_DIVP_Mirror_t stMirror;
    MS_BOOL bUncompressMode;
    MS_BOOL bBypassCodecMode;
    MHAL_DIVP_DbMode_e eDbMode;
    MS_U16 u16StartX;
    MS_U16 u16StartY;
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_U64 u64DbBaseAddr;
    MS_U16 u16DbPitch;
    MS_U8 u8DbMiuSel;
    MS_U64 u64LbAddr;
    MS_U8 u8LbSize;
    MS_U8 u8LbTableId;
} MHAL_DIVP_MFdecInfo_t;

typedef struct
{
    MS_U64 u64BufAddr[3];
    MS_U32 u32BufSize;
    MS_U16 u16InputWidth;
    MS_U16 u16InputHeight;
    MS_U16 u16Stride[3];
    MS_U64 u64Pts;
    MHalPixelFormat_e ePxlFmt;
    MHAL_DIVP_TileMode_e eTileMode;
    MHAL_DIVP_ScanMode_e eScanMode;
    MHAL_DIVP_Window_t stCropWin;
    MHAL_DIVP_MFdecInfo_t stMfdecInfo;
    MHAL_DIVP_DiSettings_t stDiSettings;
    MS_BOOL b2P_Enable;
} MHAL_DIVP_InputInfo_t;

#endif
