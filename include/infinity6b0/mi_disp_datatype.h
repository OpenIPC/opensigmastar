#ifndef _MI_DISP_DATATYPE_H_
#define _MI_DISP_DATATYPE_H_

#include "mi_sys_datatype.h"

#define MI_DISP_SUCCESS (0)
#define MI_DISP_FAIL (1)
#define MI_ERR_DISP_INVALID_DEVID (0xA00F8001)
#define MI_ERR_DISP_INVALID_CHNID (0xA00F8002)
#define MI_ERR_DISP_ILLEGAL_PARAM (0xA00F8003)
#define MI_ERR_DISP_NULL_PTR (0xA00F8006)
#define MI_ERR_DISP_NOT_SUPPORT (0xA00F8008)
#define MI_ERR_DISP_NOT_PERMIT (0xA00F8009)
#define MI_ERR_DISP_NO_MEM (0xA00F800C)
#define MI_ERR_DISP_SYS_NOTREADY (0xA00F8010)
#define MI_ERR_DISP_BUSY (0xA00F8012)
#define MI_ERR_DISP_DEV_NOT_CONFIG (0xA00F8040)
#define MI_ERR_DISP_DEV_NOT_ENABLE (0xA00F8041)
#define MI_ERR_DISP_DEV_HAS_ENABLED (0xA00F8042)
#define MI_ERR_DISP_DEV_HAS_BINDED (0xA00F8043)
#define MI_ERR_DISP_DEV_NOT_BINDED (0xA00F8044)
#define MI_ERR_DISP_VIDEO_NOT_ENABLE (0xA00F8045)
#define MI_ERR_DISP_VIDEO_NOT_DISABLE (0xA00F8046)
#define MI_ERR_DISP_VIDEO_NOT_CONFIG (0xA00F8047)
#define MI_ERR_DISP_CHN_NOT_DISABLE (0xA00F8048)
#define MI_ERR_DISP_CHN_NOT_ENABLE (0xA00F8049)
#define MI_ERR_DISP_CHN_NOT_CONFIG (0xA00F804A)
#define MI_ERR_DISP_CHN_NOT_ALLOC (0xA00F804B)
#define MI_ERR_DISP_INVALID_PATTERN (0xA00F804C)
#define MI_ERR_DISP_INVALID_POSITION (0xA00F804D)
#define MI_ERR_DISP_WAIT_TIMEOUT (0xA00F804E)
#define MI_ERR_DISP_INVALID_VFRAME (0xA00F804F)
#define MI_ERR_DISP_INVALID_RECT_PARA (0xA00F8050)
#define MI_ERR_DISP_GFX_NOT_DISABLE (0xA00F8065)
#define MI_ERR_DISP_GFX_NOT_BIND (0xA00F8066)
#define MI_ERR_DISP_GFX_NOT_UNBIND (0xA00F8067)
#define MI_ERR_DISP_GFX_INVALID_ID (0xA00F8068)
#define MI_ERR_DISP_CHN_AREA_OVERLAP (0xA00F806b)
#define MI_ERR_DISP_INVALID_LAYERID (0xA00F806d)
#define MI_ERR_DISP_VIDEO_HAS_BINDED (0xA00F806e)
#define MI_ERR_DISP_VIDEO_NOT_BINDED (0xA00F806f)
#define MI_DISP_DEV_MAX 1
#define MI_DISP_LAYER_MAX 2
#define MI_DISP_INPUTPORT_MAX 16

typedef MI_U32 MI_DISP_INPUTPORT;

typedef enum
{
    E_MI_DISP_INTF_CVBS,
    E_MI_DISP_INTF_YPBPR,
    E_MI_DISP_INTF_VGA,
    E_MI_DISP_INTF_BT656,
    E_MI_DISP_INTF_BT1120,
    E_MI_DISP_INTF_HDMI,
    E_MI_DISP_INTF_LCD,
    E_MI_DISP_INTF_BT656_H,
    E_MI_DISP_INTF_BT656_L,
    E_MI_DISP_INTF_TTL,
    E_MI_DISP_INTF_MIPIDSI,
    E_MI_DISP_INTF_TTL_SPI_IF,
    E_MI_DISP_INTF_MAX,
} MI_DISP_Interface_e;

typedef enum
{
    E_MI_DISP_OUTPUT_PAL,
    E_MI_DISP_OUTPUT_NTSC,
    E_MI_DISP_OUTPUT_960H_PAL,
    E_MI_DISP_OUTPUT_960H_NTSC,
    E_MI_DISP_OUTPUT_480i60,
    E_MI_DISP_OUTPUT_576i50,
    E_MI_DISP_OUTPUT_480P60,
    E_MI_DISP_OUTPUT_576P50,
    E_MI_DISP_OUTPUT_720P50,
    E_MI_DISP_OUTPUT_720P60,
    E_MI_DISP_OUTPUT_1080P24,
    E_MI_DISP_OUTPUT_1080P25,
    E_MI_DISP_OUTPUT_1080P30,
    E_MI_DISP_OUTPUT_1080I50,
    E_MI_DISP_OUTPUT_1080I60,
    E_MI_DISP_OUTPUT_1080P50,
    E_MI_DISP_OUTPUT_1080P60,
    E_MI_DISP_OUTPUT_640x480_60,
    E_MI_DISP_OUTPUT_800x600_60,
    E_MI_DISP_OUTPUT_1024x768_60,
    E_MI_DISP_OUTPUT_1280x1024_60,
    E_MI_DISP_OUTPUT_1366x768_60,
    E_MI_DISP_OUTPUT_1440x900_60,
    E_MI_DISP_OUTPUT_1280x800_60,
    E_MI_DISP_OUTPUT_1680x1050_60,
    E_MI_DISP_OUTPUT_1920x2160_30,
    E_MI_DISP_OUTPUT_1600x1200_60,
    E_MI_DISP_OUTPUT_1920x1200_60,
    E_MI_DISP_OUTPUT_2560x1440_30,
    E_MI_DISP_OUTPUT_2560x1600_60,
    E_MI_DISP_OUTPUT_3840x2160_30,
    E_MI_DISP_OUTPUT_3840x2160_60,
    E_MI_DISP_OUTPUT_USER,
    E_MI_DISP_OUTPUT_MAX,
} MI_DISP_OutputTiming_e;

typedef enum
{
    E_MI_DISP_ROTATE_NONE,
    E_MI_DISP_ROTATE_90,
    E_MI_DISP_ROTATE_180,
    E_MI_DISP_ROTATE_270,
    E_MI_DISP_ROTATE_NUM,
} MI_DISP_RotateMode_e;

typedef enum
{
    E_MI_DISP_CSC_MATRIX_BYPASS,
    E_MI_DISP_CSC_MATRIX_BT601_TO_BT709,
    E_MI_DISP_CSC_MATRIX_BT709_TO_BT601,
    E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC,
    E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC,
    E_MI_DISP_CSC_MATRIX_RGB_TO_BT601_PC,
    E_MI_DISP_CSC_MATRIX_RGB_TO_BT709_PC,
    E_MI_DISP_CSC_MATRIX_NUM,
} MI_DISP_CscMattrix_e;

typedef enum
{
    E_MI_DISP_SYNC_MODE_INVALID,
    E_MI_DISP_SYNC_MODE_CHECK_PTS,
    E_MI_DISP_SYNC_MODE_FREE_RUN,
    E_MI_DISP_SYNC_MODE_NUM,
} MI_DISP_SyncMode_e;

typedef enum
{
    E_MI_LAYER_INPUTPORT_STATUS_INVALID,
    E_MI_LAYER_INPUTPORT_STATUS_PAUSE,
    E_MI_LAYER_INPUTPORT_STATUS_RESUME,
    E_MI_LAYER_INPUTPORT_STATUS_STEP,
    E_MI_LAYER_INPUTPORT_STATUS_REFRESH,
    E_MI_LAYER_INPUTPORT_STATUS_SHOW,
    E_MI_LAYER_INPUTPORT_STATUS_HIDE,
    E_MI_LAYER_INPUTPORT_STATUS_NUM,
} MI_DISP_InputPortStatus_e;

typedef struct MI_DISP_SyncInfo_s
{
    MI_BOOL bSynm;
    MI_BOOL bIop;
    MI_U8 u8Intfb;
    MI_U16 u16Vact;
    MI_U16 u16Vbb;
    MI_U16 u16Vfb;
    MI_U16 u16Hact;
    MI_U16 u16Hbb;
    MI_U16 u16Hfb;
    MI_U16 u16Hmid;
    MI_U16 u16Bvact;
    MI_U16 u16Bvbb;
    MI_U16 u16Bvfb;
    MI_U16 u16Hpw;
    MI_U16 u16Vpw;
    MI_BOOL bIdv;
    MI_BOOL bIhs;
    MI_BOOL bIvs;
    MI_U32 u32FrameRate;
} MI_DISP_SyncInfo_t;

typedef struct MI_DISP_PubAttr_s
{
    MI_U32 u32BgColor;
    MI_DISP_Interface_e eIntfType;
    MI_DISP_OutputTiming_e eIntfSync;
    MI_DISP_SyncInfo_t stSyncInfo;
} MI_DISP_PubAttr_t;

typedef struct MI_DISP_CompressAttr_s
{
    MI_BOOL bSupportCompress;
} MI_DISP_CompressAttr_t;

typedef struct MI_DISP_VidWin_Rect_s
{
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_DISP_VidWinRect_t;

typedef struct MI_DISP_VideoLayerSize_s
{
    MI_U32 u16Width;
    MI_U32 u16Height;
} MI_DISP_VideoLayerSize_t;

typedef struct MI_DISP_VideoLayerAttr_s
{
    MI_DISP_VidWinRect_t stVidLayerDispWin;
    MI_DISP_VideoLayerSize_t stVidLayerSize;
    MI_SYS_PixelFormat_e ePixFormat;
} MI_DISP_VideoLayerAttr_t;

typedef struct MI_DISP_Csc_s
{
    MI_DISP_CscMattrix_e eCscMatrix;
    MI_U32 u32Luma;
    MI_U32 u32Contrast;
    MI_U32 u32Hue;
    MI_U32 u32Saturation;
} MI_DISP_Csc_t;

typedef struct MI_DISP_VideoFrame_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_PHY aphyAddr;
    void *pavirAddr;
    MI_U64 u64pts;
    MI_U32 u32PrivateData;
    MI_U32 u32Size;
    MI_U32 u32Stride;
} MI_DISP_VideoFrame_t;

typedef struct MI_DISP_InputPortAttr_s
{
    MI_DISP_VidWinRect_t stDispWin;
    MI_U16 u16SrcWidth;
    MI_U16 u16SrcHeight;
} MI_DISP_InputPortAttr_t;

typedef struct MI_DISP_Position_s
{
    MI_U16 u16X;
    MI_U16 u16Y;
} MI_DISP_Position_t;

typedef struct MI_DISP_QueryChannelStatus_s
{
    MI_BOOL bEnable;
    MI_DISP_InputPortStatus_e eStatus;
} MI_DISP_QueryChannelStatus_t;

typedef struct MI_DISP_VgaParam_s
{
    MI_DISP_Csc_t stCsc;
    MI_U32 u32Gain;
    MI_U32 u32Sharpness;
} MI_DISP_VgaParam_t;

typedef struct MI_DISP_HdmiParam_s
{
    MI_DISP_Csc_t stCsc;
    MI_U32 u32Gain;
    MI_U32 u32Sharpness;
} MI_DISP_HdmiParam_t;

typedef struct MI_DISP_LcdParam_s
{
    MI_DISP_Csc_t stCsc;
    MI_U32 u32Sharpness;
} MI_DISP_LcdParam_t;

typedef struct MI_DISP_CvbsParam_s
{
    MI_BOOL bEnable;
} MI_DISP_CvbsParam_t;

typedef struct MI_DISP_RotateConfig_s
{
    MI_DISP_RotateMode_e eRotateMode;
} MI_DISP_RotateConfig_t;

typedef struct
{
    MI_U16 u16RedOffset;
    MI_U16 u16GreenOffset;
    MI_U16 u16BlueOffset;
    MI_U16 u16RedColor;
    MI_U16 u16GreenColor;
    MI_U16 u16BlueColor;
} MI_DISP_ColorTemperature_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16EntryNum;
    MI_U8 *pu8ColorR;
    MI_U8 *pu8ColorG;
    MI_U8 *pu8ColorB;
} MI_DISP_GammaParam_t;

typedef struct MI_DISP_InitParam_s
{
    MI_U32 u32DevId;
    MI_U8 *u8Data;
} MI_DISP_InitParam_t;

#endif
