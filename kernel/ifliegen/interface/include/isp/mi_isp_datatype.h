#ifndef _MI_ISP_DATATYPE_H_
#define _MI_ISP_DATATYPE_H_

typedef struct MI_ISP_AiBnrAttr_s MI_ISP_AiBnrAttr_t;
typedef struct MI_ISP_AiWdrAttr_s MI_ISP_AiWdrAttr_t;
typedef struct MI_ISP_CallBackParam_s MI_ISP_CallBackParam_t;
typedef struct MI_ISP_ChannelAttr_s MI_ISP_ChannelAttr_t;
typedef struct MI_ISP_ChnParam_s MI_ISP_ChnParam_t;
typedef struct MI_ISP_CustIQParam_s MI_ISP_CustIQParam_t;
typedef struct MI_ISP_DevAttr_s MI_ISP_DevAttr_t;
typedef struct MI_ISP_IQApiHeader_s MI_ISP_IQApiHeader_t;
typedef struct MI_ISP_LdcAttr_s MI_ISP_LdcAttr_t;
typedef struct MI_ISP_OutPortParam_s MI_ISP_OutPortParam_t;
typedef struct MI_ISP_VersionPara_s MI_ISP_VersionPara_t;
typedef struct MI_ISP_ZoomAttr_s MI_ISP_ZoomAttr_t;
typedef struct MI_ISP_ZoomEntry_s MI_ISP_ZoomEntry_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

typedef MI_U32 MI_ISP_DEV;

typedef MI_U32 MI_ISP_CHANNEL;

typedef MI_U32 MI_ISP_SUB_CHANNEL;

typedef MI_U32 MI_ISP_PORT;

struct MI_ISP_DevAttr_s
{
    MI_U32 u32DevStitchMask;
};

typedef struct MI_ISP_DevAttr_s MI_ISP_DevAttr_t;

typedef enum
{
    E_MI_ISP_HDR_TYPE_OFF = 0,
    E_MI_ISP_HDR_TYPE_VC = 1,
    E_MI_ISP_HDR_TYPE_DOL = 2,
    E_MI_ISP_HDR_TYPE_COMP = 4,
    E_MI_ISP_HDR_TYPE_LI = 8,
    E_MI_ISP_HDR_TYPE_COMPVS = 16,
    E_MI_ISP_HDR_TYPE_DCG = 32,
    E_MI_ISP_HDR_TYPE_MAX = 33,
} MI_ISP_HDRType_e;

typedef enum
{
    E_MI_ISP_HDR_FUSION_TYPE_NONE = 0,
    E_MI_ISP_HDR_FUSION_TYPE_2TO1 = 1,
    E_MI_ISP_HDR_FUSION_TYPE_3TO1 = 2,
    E_MI_ISP_HDR_FUSION_TYPE_MAX = 3,
} MI_ISP_HDRFusionType_e;

typedef enum
{
    E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE = 0,
    E_MI_ISP_AI_BNR_SOURCE_TYPE_LINEAR = 1,
    E_MI_ISP_AI_BNR_SOURCE_TYPE_HDR_FUSION = 2,
    E_MI_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG = 3,
    E_MI_ISP_AI_BNR_SOURCE_TYPE_MAX = 4,
} MI_ISP_AiBnrSourceType_e;

typedef enum
{
    E_MI_ISP_3DNR_LEVEL_OFF = 0,
    E_MI_ISP_3DNR_LEVEL1 = 1,
    E_MI_ISP_3DNR_LEVEL2 = 2,
    E_MI_ISP_3DNR_LEVEL3 = 3,
    E_MI_ISP_3DNR_LEVEL4 = 4,
    E_MI_ISP_3DNR_LEVEL5 = 5,
    E_MI_ISP_3DNR_LEVEL6 = 6,
    E_MI_ISP_3DNR_LEVEL7 = 7,
    E_MI_ISP_3DNR_LEVEL_NUM = 8,
} MI_ISP_3DNR_Level_e;

typedef enum
{
    E_MI_ISP_SENSOR_INVALID = 0,
    E_MI_ISP_SENSOR0 = 1,
    E_MI_ISP_SENSOR1 = 2,
    E_MI_ISP_SENSOR2 = 4,
    E_MI_ISP_SENSOR3 = 8,
    E_MI_ISP_SENSOR4 = 16,
    E_MI_ISP_SENSOR5 = 32,
    E_MI_ISP_SENSOR6 = 64,
    E_MI_ISP_SENSOR7 = 128,
    E_MI_ISP_SENSOR_MAX = 8,
} MI_ISP_BindSnrId_e;

typedef enum
{
    E_MI_ISP_OVERLAP_NONE = 0,
    E_MI_ISP_OVERLAP_128 = 1,
    E_MI_ISP_OVERLAP_256 = 2,
    E_MI_ISP_OVERLAP_384 = 3,
    E_MI_ISP_OVERLAP_512 = 4,
    E_MI_ISP_OVERLAP_640 = 5,
    E_MI_ISP_OVERLAP_MAX = 6,
} MI_ISP_Overlap_e;

typedef enum
{
    E_MI_ISP_BUFFER_LAYOUT_ONE_FRAME = 0,
    E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE = 1,
    E_MI_ISP_BUFFER_LAYOUT_MAX = 2,
} MI_ISP_BufferLayout_e;

struct MI_ISP_IQApiHeader_s
{
    MI_U32 u32HeadSize;
    MI_U32 u32DataLen;
    MI_U32 u32CtrlID;
    MI_U32 u32Channel;
    MI_U32 u32DevId;
    MI_S32 s32Ret;
};

typedef struct MI_ISP_IQApiHeader_s MI_ISP_IQApiHeader_t;

struct MI_ISP_VersionPara_s
{
    MI_U32 u32Revision;
    MI_U32 u32Size;
    MI_U8 u8Data[64];
};

typedef struct MI_ISP_VersionPara_s MI_ISP_VersionPara_t;

struct MI_ISP_CustIQParam_s
{
    MI_ISP_VersionPara_t stVersion;
};

typedef struct MI_ISP_CustIQParam_s MI_ISP_CustIQParam_t;

struct MI_ISP_ChannelAttr_s
{
    MI_U32 u32SensorBindId;
    MI_ISP_CustIQParam_t stIspCustIqParam;
    MI_U32 u32Sync3AType;
};

typedef struct MI_ISP_ChannelAttr_s MI_ISP_ChannelAttr_t;

struct MI_ISP_ChnParam_s
{
    MI_ISP_HDRType_e eHDRType;
    MI_ISP_3DNR_Level_e e3DNRLevel;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_SYS_Rotate_e eRot;
    MI_BOOL bY2bEnable;
    MI_BOOL bLdcEnable;
    MI_ISP_HDRFusionType_e eHDRFusionType;
    MI_U16 u16HDRExposureMask;
};

typedef struct MI_ISP_ChnParam_s MI_ISP_ChnParam_t;

struct MI_ISP_OutPortParam_s
{
    MI_SYS_WindowRect_t stCropRect;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_ISP_BufferLayout_e eBufLayout;
};

typedef struct MI_ISP_OutPortParam_s MI_ISP_OutPortParam_t;

struct MI_ISP_LdcAttr_s
{
    MI_U32 u32CenterXOffset;
    MI_U32 u32CenterYOffset;
    MI_S32 s32Alpha;
    MI_S32 s32Beta;
    MI_U32 u32CropLeft;
    MI_U32 u32CropRight;
};

typedef struct MI_ISP_LdcAttr_s MI_ISP_LdcAttr_t;

struct MI_ISP_AiBnrAttr_s
{
    MI_ISP_AiBnrSourceType_e eAiSourceType;
    MI_U32 u32ModelId;
};

typedef struct MI_ISP_AiBnrAttr_s MI_ISP_AiBnrAttr_t;

struct MI_ISP_AiWdrAttr_s
{
    MI_U32 u32AiWdrType;
    MI_U32 u32ModelId;
};

typedef struct MI_ISP_AiWdrAttr_s MI_ISP_AiWdrAttr_t;

typedef MI_S32 (*MI_ISP_CALLBK_FUNC)(MI_U64);

typedef enum
{
    E_MI_ISP_CALLBACK_ISR = 0,
    E_MI_ISP_CALLBACK_MAX = 1,
} MI_ISP_CallBackMode_e;

typedef enum
{
    E_MI_ISP_IRQ_ISPVSYNC = 0,
    E_MI_ISP_IRQ_ISPFRAMEDONE = 1,
    E_MI_ISP_IRQ_MAX = 2,
} MI_ISP_IrqType_e;

struct MI_ISP_CallBackParam_s
{
    MI_ISP_CallBackMode_e eCallBackMode;
    MI_ISP_IrqType_e eIrqType;
    MI_ISP_CALLBK_FUNC pfnCallBackFunc;
    MI_U64 u64Data;
};

typedef struct MI_ISP_CallBackParam_s MI_ISP_CallBackParam_t;

struct MI_ISP_ZoomEntry_s
{
    MI_SYS_WindowRect_t stCropWin;
    MI_U8 u8ZoomSensorId;
};

typedef struct MI_ISP_ZoomEntry_s MI_ISP_ZoomEntry_t;

struct MI_ISP_ZoomAttr_s
{
    MI_U32 u32FromEntryIndex;
    MI_U32 u32ToEntryIndex;
    MI_U32 u32CurEntryIndex;
};

typedef struct MI_ISP_ZoomAttr_s MI_ISP_ZoomAttr_t;

#endif
