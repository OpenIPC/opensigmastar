#ifndef _CHIP_COMMON_DIVP_DRV_INC_MDRV_DIVP_H_
#define _CHIP_COMMON_DIVP_DRV_INC_MDRV_DIVP_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../../../../include/common/mhal_common.h"
#include "../../hal/common/mhal_dip_common.h"
#include "../../hal/infinity6e/pub/mhal_dip.h"
#include "../pub/mhal_divp_datatype.h"

typedef enum
{
    E_DIVP_PROC_REPORT_OFF = 0,
    E_DIVP_PROC_REPORT_FRAMESYNC = 1,
    E_DIVP_PROC_REPORT_IMMEDIATE = 2,
    E_DIVP_PROC_REPORT_TYPE = 3,
} DIVP_PROC_Report_e;

typedef struct
{
    MS_U8 u8BufNum;
    MS_U32 u32BaseAddr;
    MS_U32 u32BufSize;
    MS_U32 u32DISize;
    MS_U8 u8WrInx;
    MS_U8 u8RdInx;
} MHAL_DIVP_3ddiInfo_t;

typedef struct
{
    MHAL_DIVP_Rotate_e eRotateType;
    MHAL_DIVP_Window_t stCropWin;
    MHAL_DIVP_Mirror_t stMirror;
    MHAL_DIVP_TnrLevel_e eTnrLevel;
    MHAL_DIVP_DiType_e eDiType;
    MHAL_DIVP_InputSrc_e eInputSrc;
} MHAL_DIVP_AttrParams_t;

typedef struct
{
    MS_BOOL bInit;
    MHAL_DIVP_DeviceId_e eId;
    MS_U8 u8ChannelId;
    MS_U16 nMaxWidth;
    MS_U16 nMaxHeight;
    MS_U64 u64AllocAddr;
    MS_U32 u32AllocSize;
    PfnAlloc pfAlloc;
    PfnFree pfFree;
    MHAL_DIVP_AttrParams_t stAttr;
    char pCtxString[32];
    MHAL_DIVP_3ddiInfo_t st3dDiInfo;
    ST_XC_DIP_PROPERTY stDiprInfo;
    ST_XC_DIP_PROPERTY stDipwInfo;
    MS_BOOL bIsDiEnable;
    MS_BOOL bRot;
    MS_U32 u32PreFrameCnt;
    MS_U32 u32CurFrameCnt;
    MS_U32 u64PreTime;
    MS_U32 fps;
    MS_U32 time_elapsed;
} MHAL_DIVP_InstPrivate_t;

typedef struct
{
    MS_U16 u16FrameId;
    MS_U16 u16ChanId;
    MS_U32 u32DoneTimeStamp;
} MHAL_DIVP_BufferInfo_t;

typedef struct
{
    MHAL_DIVP_BufferInfo_t stDoneInfo;
    MHAL_DIVP_BufferInfo_t stPrepareInfo;
} MHAL_DIVP_ProcBufferInfo_t;

typedef struct
{
    MS_U8 u8NumOpening;
    SCALER_DIP_WIN enDipWin;
    MS_BOOL bIsInit;
    PfnAlloc pfAlloc;
    PfnFree pfFree;
    MHAL_DIVP_InstPrivate_t *ctx[34];
    MS_U8 u8NwayMaxBufCnt;
    MS_U8 u8FinalChannelId;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo;
    MS_BOOL bUpdateHvsp;
    DIVP_PROC_Report_e eReport;
    MHAL_DIVP_ProcBufferInfo_t stBufferInfo;
    void *devinfo[3];
    MS_U32 u32RecoveryCnt;
} DivpPrivateDevData;

#endif
