#ifndef _MI_DIVP_DATATYPE_INTERNAL_H_
#define _MI_DIVP_DATATYPE_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_divp_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define MI_DIVP_MAX_CHN_NUM 18 // the last one is the scaling channel

struct MI_DIVP_ProcDebugInfo_s
{
    MI_BOOL bProcessOneChnl;
    MI_U32 u32ProcessChnId;
};

typedef struct MI_DIVP_ProcDebugInfo_s MI_DIVP_ProcDebugInfo_t;

typedef enum
{
    E_MI_DIVP_CHN_INITED = 0,
    E_MI_DIVP_CHN_CREATED = 1,
    E_MI_DIVP_CHN_STARTED = 2,
    E_MI_DIVP_CHN_STOPED = 3,
    E_MI_DIVP_CHN_DISTROYED = 4,
} mi_divp_ChnStatus_e;

struct mi_divp_FrameInfo_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_SYS_PixelFormat_e ePxlFmt;
    MI_U32 u32Stride;
    MI_PHY u64Phyaddr;
} __attribute__((packed, aligned(4)));

typedef struct mi_divp_FrameInfo_s mi_divp_FrameInfo_t;

struct DIVP_Scaling_Task_s;

typedef int (*finish_notifier_fn_t)(struct DIVP_Scaling_Task_s *, MI_BOOL);

struct DIVP_Scaling_Task_s
{
    MI_SYS_FrameData_t srcFrameData;
    MI_SYS_FrameData_t dstFrameData;
    MI_SYS_WindowRect_t stSrcCrop;
    void *pcallerPrivateData;
    MI_BOOL bFinished;
    unsigned int : 24;
    finish_notifier_fn_t finish_notifier_call;
} __attribute__((packed, aligned(4)));

typedef struct DIVP_Scaling_Task_s DIVP_Scaling_Task_t;

struct MI_DIVP_ChnRes_s
{
    MI_BOOL bCreate;
    MI_BOOL bStart;
    unsigned int : 16;
    MI_DIVP_CHN u32ChnId;
    struct MI_DIVP_DevRes_s *pstDevRes;
    void *pHalCtx;
    MI_BOOL bChnAttrChg;
    unsigned int : 24;
    mi_divp_ChnStatus_e eChnStatus;
    MI_DIVP_ChnAttr_t stChnAttr;
    MI_DIVP_ChnAttr_t stChnAttrPre;
    MI_DIVP_ChnAttr_t stChnAttrOrg;
    MI_DIVP_OutputPortAttr_t stOutputPortAttr;
    mi_divp_FrameInfo_t stInputInfoPre;
    mi_divp_FrameInfo_t stOutputInfoPre;
    MI_BOOL bIPchg;
    unsigned int : 24;
    MI_SYS_FieldType_e eaFieldType[2];
    MI_BOOL bInputChange;
    MI_BOOL bOutputChange;
    MI_BOOL b2Pmode;
    unsigned int : 8;
    CamOsAtomic_t ChnEnqueueTaskCnt;
    MI_S32 s32NeedDropCnt;
    MI_U64 u64GetInputTaskCnt;
    MI_U64 u64EnqueueTaskCnt;
    MI_U64 u64FinishTaskCnt;
    MI_BOOL bCheckFrameID;
    MI_BOOL bStopOneChnl;
} __attribute__((packed, aligned(4)));

typedef struct MI_DIVP_ChnRes_s MI_DIVP_ChnRes_t;

struct MI_DIVP_DevPassRes_s
{
    MI_U8 u8PassId;
    mi_sys_DevPassOpsInfo_t stDevPassOpsInfo;
    struct MI_DIVP_DevRes_s *pstDevRes;
};

typedef struct MI_DIVP_DevPassRes_s MI_DIVP_DevPassRes_t;

struct MI_DIVP_DevRes_s
{
    struct MI_DIVP_ModRes_s *pstModRes;
    MI_DIVP_DevPassRes_t stDevPassRes;
    MI_DIVP_ChnRes_t *pastChnRes[MI_DIVP_MAX_CHN_NUM];
    MI_SYS_DRV_HANDLE hMiDev;
    MI_BOOL bInit;
    MI_U8 u8DevId;
    MI_U32 u32MaxChnNum;
    MI_U32 u32DivpCaps;
    MI_U32 u32IsrNum;
    MI_U32 u32DevNum;
    MI_U32 u32ChnNum;
    MI_BOOL bResetAllAttr[MI_DIVP_MAX_CHN_NUM];
    CamOsTsem_t ChnCtxSem[MI_DIVP_MAX_CHN_NUM];
    CamOsTsem_t DevCtxSem;
    CamOsAtomic_t DevEnqueueTaskCnt;
    CamOsTcond_t TaskWaitCond;
    CamOsMemCache_t ChnResCachep;
    MI_SYS_BindType_e eBindType;
};

typedef struct MI_DIVP_DevRes_s MI_DIVP_DevRes_t;

struct MI_DIVP_ModRes_s
{
    MI_BOOL bInit;
    MI_DIVP_DevRes_t stDevRes;
};

typedef struct MI_DIVP_ModRes_s MI_DIVP_ModRes_t;

#endif
