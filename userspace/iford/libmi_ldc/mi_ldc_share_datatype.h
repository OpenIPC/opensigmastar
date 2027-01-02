#ifndef _MI_LDC_SHARE_DATATYPE_H_
#define _MI_LDC_SHARE_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_dbgbin.h"
#include "mi_sys_datatype.h"

typedef enum
{
    REGION_OPT_NONE = 0,
    REGION_OPT_ADD = 8192,
    REGION_OPT_DEL = 0,
    REGION_OPT_MOD = 8192,
} REGION_OPT_FLAG_E;

typedef enum
{
    E_MI_LDC_DISEVENT_DATARDY = 1,
    E_MI_LDC_DISEVENT_DEVEXIT = 2,
    E_MI_LDC_DISEVENT_CHNEXIT = 3,
    E_MI_LDC_DISEVENT_BUTT = 4,
} mi_ldc_DisEventType_e;

struct mi_ldc_DisEvent_s
{
    mi_ldc_DisEventType_e eType;
};

typedef struct mi_ldc_DisEvent_s mi_ldc_DisEvent_t;

struct mi_ldcEisAlgoAttr_s
{
    MI_U64 u64Pts;
    MI_U32 u32ShutterDuration;
    MI_U16 u16FrameRate;
    MI_U16 u16InputWidth;
    MI_U16 u16InputHeight;
    MI_U16 u16OutputWidth;
    MI_U16 u16OutputHeight;
    MI_U16 u16UserMatrixOn;
    MI_S32 as32UserMatrix[9];
    MI_U32 u32FocalLength_X;
    MI_U32 u32FocalLength_Y;
    MI_U16 u16SuspendMatrix;
    MI_U32 u32UserSliceNum;
    MI_U16 u16TotalLines;
    MI_U16 u16VbLines;
    MI_U16 u16CellWidth;
    MI_U16 u16CellHeight;
    MI_U32 u32RowTime;
};

typedef struct mi_ldcEisAlgoAttr_s mi_ldcEisAlgoAttr_t;

struct mi_ldc_DisBlk_s
{
    MI_S32 s32x;
    MI_S32 s32y;
    MI_S32 s32w;
    MI_S32 s32h;
};

typedef struct mi_ldc_DisBlk_s mi_ldc_DisBlk_t;

struct mi_ldc_DisAlgoAttr_s
{
    volatile MI_BOOL bReady;
    volatile MI_BOOL bGMEBypass;
    volatile MI_BOOL bOnlySclCrop;
    MI_U8 u8LogLevel;
    MI_U8 u8CropRatio;
    MI_U16 u16SrcFrameWidth;
    MI_U16 u16SrcFrameHeight;
    MI_LDC_DISSceneType_e eSceneType;
    MI_LDC_DISMode_e eDisMode;
    MI_S32 s32EisLogLevel;
    mi_ldcEisAlgoAttr_t stEisAlgoAttr;
};

typedef struct mi_ldc_DisAlgoAttr_s mi_ldc_DisAlgoAttr_t;

struct mi_ldc_DisEventData_s
{
    MI_U32 u32DataType;
    MI_U64 u64Pts;
    MI_U32 u32SliceNum;
    MI_S32 s32AlgoResult;
    MI_U32 au32SliceHeight[12];
    MI_S32 as32Matrix[108];
    mi_ldc_DisBlk_t stDisBlk[12];
};

typedef struct mi_ldc_DisEventData_s mi_ldc_DisEventData_t;

struct mi_ldc_DisEventPool_s
{
    volatile MI_S8 s8RdSeqNum;
    volatile MI_S8 s8WrSeqNum;
    volatile MI_S8 s8SubmitNum;
    mi_ldc_DisAlgoAttr_t stDisalgoAttr;
    mi_ldc_DisEventData_t stEventData[8];
};

typedef struct mi_ldc_DisEventPool_s mi_ldc_DisEventPool_t;

struct mi_ldc_MMaBuf_s
{
    void *pVirAddr;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    MI_U32 u32Private;
    void *pUsrVirAddr;
};

typedef struct mi_ldc_MMaBuf_s mi_ldc_MMaBuf_t;

struct mi_ldc_CvPara_s
{
    MI_BOOL bCropEn;
    MI_S32 s32DistortionRatio;
    MI_S32 s32Distance;
    MI_LDC_ProjectionMode_e eProjType;
};

typedef struct mi_ldc_CvPara_s mi_ldc_CvPara_t;

struct mi_ldc_CvParaUser_s
{
    mi_ldc_MMaBuf_t stDisparityMap[0];
};

typedef struct mi_ldc_CvParaUser_s mi_ldc_CvParaUser_t;

struct mi_ldc_ViewPara_s
{
    struct
    {
        struct
        {
            MI_U32 u32Grid;
        } stMapInfo;
        MI_LDC_ChnDISAttr_t stDisAttr;
        struct
        {
            mi_eptz_para stEptzPara;
        };
        struct
        {
            mi_ldc_CvPara_t stCvPara;
        };
    };
    MI_LDC_RegionMode_e eRegionMode;
    MI_U32 u32MapRegionId;
    MI_SYS_WindowRect_t stOutRect;
    MI_SYS_WindowRect_t stInRect;
};

typedef struct mi_ldc_ViewPara_s mi_ldc_ViewPara_t;

struct mi_ldc_ViewParaUser_s
{
    struct
    {
        struct
        {
            mi_ldc_MMaBuf_t stXmap;
            mi_ldc_MMaBuf_t stYmap;
        } stMapInfo;
        struct
        {
            mi_ldc_CvParaUser_t stCvPara;
        };
    };
};

typedef struct mi_ldc_ViewParaUser_s mi_ldc_ViewParaUser_t;

typedef enum
{
    E_MI_LDC_USRCHN_STATE_DESTROYED = 1,
    E_MI_LDC_USRCHN_STATE_CREATED = 2,
    E_MI_LDC_USRCHN_STATE_BUTT = 0xffffffff,
} mi_ldc_UsrChnState_e;

struct mi_ldc_ChnParam_s
{
    MI_LDC_WorkMode_e eWorkMode;
    MI_SYS_BindType_e eInputBindType;
    MI_BOOL bCustom;
    MI_BOOL bBgColor;
    MI_U32 u32BgColor;
    MI_LDC_MountMode_e eMountMode;
    mi_ldc_MMaBuf_t stCalibInfo;
    MI_S32 s32CenterXOffset;
    MI_S32 s32CenterYOffset;
    MI_S32 s32FisheyeRadius;
    MI_U8 u8PlaneNum;
    union
    {
        MI_U32 u32RegionNumArry[8];
        MI_U32 u32RegionNum;
    };
    mi_ldc_MMaBuf_t stTmpCalibInfo;
    MI_S32 s32RegionMask;
    MI_LDC_OutputPortAttr_t stSetOutputAttr;
    MI_LDC_InputPortAttr_t stSetInputAttr;
    mi_ldc_ViewPara_t stViewPara[0];
};

typedef struct mi_ldc_ChnParam_s mi_ldc_ChnParam_t;

#define LDC_CHN_PARAM_SIZE (sizeof(mi_ldc_ChnParam_t) + LDC_MAX_REGION_NUM * sizeof(mi_ldc_ViewPara_t))

struct mi_ldc_ChnParamUser_s
{
    mi_ldc_UsrChnState_e eCurUsrTaskStatus;
    mi_ldc_MMaBuf_t stCalibInfo;
    mi_ldc_ViewParaUser_t stViewPara[LDC_MAX_REGION_NUM];
};

typedef struct mi_ldc_ChnParamUser_s mi_ldc_ChnParamUser_t;

struct mi_ldc_BinBuf_s
{
    MI_LDC_DbgBufType_e eType;
    MI_S32 as32Matrix[9];
    mi_ldc_MMaBuf_t stBinBuf;
    MI_BOOL bHwPadding;
};

typedef struct mi_ldc_BinBuf_s mi_ldc_BinBuf_t;

struct mi_ldc_BinCfg_s
{
    MI_U32 u32BufNum;
    MI_U64 u64Pts;
    mi_ldc_BinBuf_t astBinBuf[0];
};

typedef struct mi_ldc_BinCfg_s mi_ldc_BinCfg_t;

#define LDC_BIN_CFG_SIZE (sizeof(mi_ldc_BinCfg_t) + LDC_MAX_REGION_NUM * sizeof(mi_ldc_BinBuf_t))

struct mi_ldc_ShareMem_s
{
    mi_ldc_MMaBuf_t stBufChnParam;
    mi_ldc_MMaBuf_t stBufDisPool;
};

typedef struct mi_ldc_ShareMem_s mi_ldc_ShareMem_t;

struct mi_ldc_ChnInfo_s
{
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_VIRT hBinGen;
    struct
    {
        mi_ldc_ChnParam_t *pstChnParam;
        mi_ldc_ChnParamUser_t stChnParamUser;
    };
    mi_ldc_ShareMem_t stShareMem;
    MI_S32 s32PrivateCnt;
    mi_ldc_MMaBuf_t stPrivateData[8];
    mi_ldc_DisEventPool_t *pstDisPool;
    void *pstDisalgoInstance;
};

typedef struct mi_ldc_ChnInfo_s mi_ldc_ChnInfo_t;

#endif
