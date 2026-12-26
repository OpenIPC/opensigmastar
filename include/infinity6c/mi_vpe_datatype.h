#ifndef _MI_VPE_DATATYPE_H_
#define _MI_VPE_DATATYPE_H_

#include "mi_sys_datatype.h"

#define MI_VPE_OK (0)
#define MI_ERR_VPE_INVALID_CHNID MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x1)
#define MI_ERR_VPE_INVALID_PORTID MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x2)
#define MI_ERR_VPE_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x3)
#define MI_ERR_VPE_EXIST MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x4)
#define MI_ERR_VPE_UNEXIST MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x5)
#define MI_ERR_VPE_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x6)
#define MI_ERR_VPE_NOT_SUPPORT MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x8)
#define MI_ERR_VPE_NOT_PERM MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x9)
#define MI_ERR_VPE_NOMEM MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0xC)
#define MI_ERR_VPE_NOBUF MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0xD)
#define MI_ERR_VPE_BUF_EMPTY MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0xE)
#define MI_ERR_VPE_NOTREADY MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x10)
#define MI_ERR_VPE_BUSY MI_DEF_ERR(E_MI_MODULE_ID_VPE, E_MI_ERR_LEVEL_ERROR, 0x12)
#define CHN_PORT_MODE(PortSrc,PortId) (PortId <<(8* PortSrc))

typedef MI_U32 MI_VPE_CHANNEL;

typedef MI_U32 MI_VPE_PORT;

typedef enum
{
    E_MI_VPE_RUN_INVALID,
    E_MI_VPE_RUN_DVR_MODE,
    E_MI_VPE_RUN_CAM_TOP_MODE,
    E_MI_VPE_RUN_CAM_BOTTOM_MODE = 4,
    E_MI_VPE_RUN_CAM_MODE = 6,
    E_MI_VPE_RUN_REALTIME_TOP_MODE = 8,
    E_MI_VPE_RUN_REALTIME_BOTTOM_MODE = 16,
    E_MI_VPE_RUN_REALTIME_MODE = 24,
    E_MI_VPE_RUNNING_MODE_MAX,
} MI_VPE_RunningMode_e;

typedef enum
{
    E_MI_VPE_HDR_TYPE_OFF,
    E_MI_VPE_HDR_TYPE_VC,
    E_MI_VPE_HDR_TYPE_DOL,
    E_MI_VPE_HDR_TYPE_EMBEDDED,
    E_MI_VPE_HDR_TYPE_LI,
    E_MI_VPE_HDR_TYPE_MAX,
} MI_VPE_HDRType_e;

typedef enum
{
    E_MI_VPE_SENSOR_INVALID,
    E_MI_VPE_SENSOR0,
    E_MI_VPE_SENSOR1,
    E_MI_VPE_SENSOR2 = 4,
    E_MI_VPE_SENSOR3 = 8,
    E_MI_VPE_SENSOR4 = 16,
    E_MI_VPE_SENSOR5 = 32,
    E_MI_VPE_SENSOR6 = 64,
    E_MI_VPE_SENSOR7 = 128,
    E_MI_VPE_SENSOR_MAX,
} MI_VPE_SensorChannel_e;

typedef enum
{
    E_MI_VPE_3DNR_LEVEL_OFF,
    E_MI_VPE_3DNR_LEVEL1,
    E_MI_VPE_3DNR_LEVEL2,
    E_MI_VPE_3DNR_LEVEL3,
    E_MI_VPE_3DNR_LEVEL4,
    E_MI_VPE_3DNR_LEVEL5,
    E_MI_VPE_3DNR_LEVEL6,
    E_MI_VPE_3DNR_LEVEL7,
    E_MI_VPE_3DNR_LEVEL_NUM,
} MI_VPE_3DNR_Level_e;

typedef enum
{
    E_MI_VPE_ZOOM_LDC_NULL,
    E_MI_VPE_ZOOM_LDC_PORT0,
    E_MI_VPE_ZOOM_LDC_PORT1,
    E_MI_VPE_ZOOM_LDC_PORT2 = 4,
    E_MI_VPE_ZOOM_LDC_MAX = 7,
} MI_VPE_ChnPortMode_e;

typedef enum
{
    E_MI_VPE_PORTSRC_FRAME,
    E_MI_VPE_PORTSRC_YUV_REALTIME,
    E_MI_VPE_PORTSRC_BAYER_REALTIME,
    E_MI_VPE_PORTSRC_MAX = 255,
} MI_VPE_PortSource_e;

typedef enum
{
    E_MI_VPE_OUTPUT_PORT0 = 1,
    E_MI_VPE_OUTPUT_PORT1,
    E_MI_VPE_OUTPUT_PORT2 = 4,
    E_MI_VPE_OUTPUT_PORT3 = 8,
    E_MI_VPE_OUTPUT_PORT4 = 16,
    E_MI_VPE_OUTPUT_PORT5 = 32,
    E_MI_VPE_OUTPUT_PORT6 = 64,
    E_MI_VPE_OUTPUT_PORT7 = 128,
    E_MI_VPE_PORT_ALL = 255,
} MI_VPE_OutputPortId_e;

typedef enum
{
    E_MI_VPE_SYNC3A_NONE,
    E_MI_VPE_SYNC3A_AE,
    E_MI_VPE_SYNC3A_AWB,
    E_MI_VPE_SYNC3A_IQ = 4,
} MI_VPE_SYNC3A_e;

typedef struct MI_VPE_IspApiHeader_s
{
    MI_U32 u32HeadSize;
    MI_U32 u32DataLen;
    MI_U32 u32CtrlID;
    MI_U32 u32Channel;
    MI_S32 s32Ret;
} MI_VPE_IspApiHeader_t;

typedef struct MI_VPE_IspInitPara_s
{
    MI_U32 u32Revision;
    MI_U32 u32Size;
    MI_U8 u8Data[64];
} MI_VPE_IspInitPara_t;

typedef struct MI_VPE_ChannelAttr_s
{
    MI_U16 u16MaxW;
    MI_U16 u16MaxH;
    MI_SYS_PixelFormat_e ePixFmt;
    MI_VPE_HDRType_e eHDRType;
    MI_VPE_SensorChannel_e eSensorBindId;
    MI_BOOL bNrEn;
    MI_BOOL bEdgeEn;
    MI_BOOL bEsEn;
    MI_BOOL bContrastEn;
    MI_BOOL bUvInvert;
    MI_BOOL bRotation;
    MI_VPE_RunningMode_e eRunningMode;
    MI_VPE_IspInitPara_t tIspInitPara;
    MI_BOOL bEnLdc;
    MI_U32 u32ChnPortMode;
} MI_VPE_ChannelAttr_t;

typedef struct MI_VPE_MultiChannelStitchAttr_s
{
    MI_U16 u16MaxW;
    MI_U16 u16MaxH;
    MI_SYS_PixelFormat_e ePixFmt;
    MI_VPE_HDRType_e eHDRType;
    MI_U32 u32StitchedSensorBitmap;
    MI_VPE_RunningMode_e eRunningMode;
    MI_VPE_IspInitPara_t tIspInitPara;
    MI_BOOL bEnLdc;
    MI_U32 u32ChnPortMode;
    MI_U32 u32MultiChannelNum;
    MI_U32 u32Sync3AType;
    MI_BOOL bForceOutputBufBeforeLDC;
} MI_VPE_MultiChannelStitchAttr_t;

typedef struct MI_VPE_PqParam_s
{
    MI_U8 u8NrcSfStr;
    MI_U8 u8NrcTfStr;
    MI_U8 u8NrySfStr;
    MI_U8 u8NryTfStr;
    MI_U8 u8NryBlendMotionTh;
    MI_U8 u8NryBlendStillTh;
    MI_U8 u8NryBlendMotionWei;
    MI_U8 u8NryBlendOtherWei;
    MI_U8 u8NryBlendStillWei;
    MI_U8 u8EdgeGain[6];
    MI_U8 u8Contrast;
} MI_VPE_PqParam_t;

typedef struct MI_VPE_ChannelPara_s
{
    MI_VPE_PqParam_t stPqParam;
    MI_VPE_HDRType_e eHDRType;
    MI_VPE_3DNR_Level_e e3DNRLevel;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_BOOL bWdrEn;
    MI_BOOL bEnLdc;
} MI_VPE_ChannelPara_t;

typedef struct MI_VPE_RegionInfo_s
{
    MI_SYS_WindowRect_t *pstWinRect;
    MI_U32 u32RegionNum;
} MI_VPE_RegionInfo_t;

typedef struct MI_VPE_PortMode_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
} MI_VPE_PortMode_t;

typedef struct MI_VPE_InitParam_s
{
    MI_U32 u32DevId;
    MI_U8 *u8Data;
} MI_VPE_InitParam_t;

typedef MI_S32 (*MI_VPE_CALLBK_FUNC)(MI_U64);

typedef enum
{
    E_MI_VPE_CALLBACK_ISR,
    E_MI_VPE_CALLBACK_MAX,
} MI_VPE_CallBackMode_e;

typedef enum
{
    E_MI_VPE_IRQ_ISPVSYNC,
    E_MI_VPE_IRQ_ISPFRAMEDONE,
    E_MI_VPE_IRQ_MAX,
} MI_VPE_IrqType_e;

typedef struct MI_VPE_CallBackParam_s
{
    MI_VPE_CallBackMode_e eCallBackMode;
    MI_VPE_IrqType_e eIrqType;
    MI_VPE_CALLBK_FUNC pfnCallBackFunc;
    MI_U64 u64Data;
} MI_VPE_CallBackParam_t;

typedef struct MI_VPE_ZoomEntry_s
{
    MI_SYS_WindowRect_t stCropWin;
    MI_U8 u8ZoomSensorId;
} MI_VPE_ZoomEntry_t;

typedef struct MI_VPE_ZoomTable_s
{
    MI_U32 u32EntryNum;
    MI_VPE_ZoomEntry_t *pVirTableAddr;
} MI_VPE_ZoomTable_t;

typedef struct MI_VPE_ZoomAttr_s
{
    MI_U32 u32FromEntryIndex;
    MI_U32 u32ToEntryIndex;
    MI_U32 u32CurEntryIndex;
} MI_VPE_ZoomAttr_t;

#endif
