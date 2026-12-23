#ifndef _MHAL_CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_
#define _MHAL_CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_

#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include <linux/sched.h>

typedef void *RingBufHandle;

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData);

int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData);

RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);

void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);

void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);

int IspFrameCtxtRingBufStatus(RingBufHandle pHandle);

typedef void *BufPoolHandle;

typedef void *BufHandle;

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, ss_phys_addr_t PhysBase, void *pVirtBase, ss_miu_addr_t MiuBase);

void BufPoolRelease(BufPoolHandle Handle);

void BufPoolFlush(BufPoolHandle Handle);

BufHandle BufPoolGet(BufPoolHandle Handle);

int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);

void *BufGetVirtAddr(BufHandle hBuf);

ss_miu_addr_t BufGetMiuAddr(BufHandle hBuf);

unsigned int BufPoolGetElmSize(BufPoolHandle Handle);

unsigned int BufPoolGetNumUsed(BufPoolHandle Handle);

unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle);

typedef void (*IspMidThreadWorkCallback_fp)(void *, void *, void *);

typedef enum
{
    E_ISPMID_THREAD_WORK_INVALID = 0,
    E_ISPMID_THREAD_WORK_WAIT = 1,
} IspMidThreadWorkStatus_e;

typedef struct
{
    IspMidThreadWorkCallback_fp fpCB;
    void *pData;
    void *pParam;
    void *pParam1;
    IspMidThreadWorkStatus_e eStatus;
} IspMidThreadWork_t;

typedef struct task_struct *IspMidThreadWorkHandle;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    IspMidThreadWorkHandle tThread;
    IspMidThreadWork_t *tWorks;
    unsigned int nThreadWorkCounter;
    unsigned int nThreadFuncCounter;
    unsigned int nThreadTimeoutCounter;
} IspMidThreadWqPool_t;

int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1);

void IspMidThreadWqInit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);

void IspMidThreadWqDeinit(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);

void IspMidThreadWqFlush(u32 nDevId, IspMidThreadWqPool_t *pWorkPool);

int IspMidThreadWqStatusNumWorks(IspMidThreadWqPool_t *ptWorkPool);

u32 IspMidThreadWqStatusWorkCounter(IspMidThreadWqPool_t *ptWorkPool);

u32 IspMidThreadWqStatusFuncCounter(IspMidThreadWqPool_t *ptWorkPool);

u32 IspMidThreadWqStatusTimeoutCounter(IspMidThreadWqPool_t *ptWorkPool);

typedef enum
{
    ISPMID_WORK_STATUS_INVALID = 0,
    ISPMID_WORK_STATUS_WAITING = 1,
    ISPMID_WORK_STATUS_EXPRIED = 2,
} IspMidWorkStatus_e;

typedef enum
{
    ISPMID_WORK_PARAM_TYPE_SENSOR = 1,
    ISPMID_WORK_PARAM_TYPE_3A = 2,
    ISPMID_WORK_PARAM_TYPE_RDMA = 4,
    ISPMID_WORK_PARAM_TYPE_AE_OUTPUT = 8,
    ISPMID_WORK_PARAM_TYPE_3A_PHASE2 = 16,
} IspMidWorkParamType_e;

typedef void (*IspMidWorkCallback_fp)(void *, u32);

typedef union
{
    struct
    {
        u32 nDevId;
        u32 nIspCh;
        u32 uCH;
        u32 uGain;
        u32 uShutter;
        u32 uFNx10;
    } SensorParam_t;
    struct
    {
        u32 nDevId;
        u32 uCH;
        u32 isp_gain_group;
        u8 data[64];
    } IspParam_t;
    struct
    {
        u32 nDevId;
        u32 uCH;
        ss_miu_addr_t uBufAddr;
        u32 uBufSize;
    } RdmaParam_t;
    struct
    {
        u32 nDevId;
        u32 uCH;
        u32 utIq_index;
        u32 utIqPerFrame_index;
        u32 isp_shadow_type;
    } IspShadowTypeParam_t;
    struct
    {
        u32 nDevId;
        u32 uCH;
        u32 Shutter;
        u32 SensorGain;
        u32 IspGain;
        u32 ShutterHDR;
        u32 SensorGainHDR;
        u32 IspGainHDR;
        u32 CurYx10;
        u32 AvgYx10;
        u16 FNx10;
        u32 DebandFPS;
    } AeOutputParam_t;
} IspMidWorkParam_t;

typedef struct
{
    IspMidWorkStatus_e eWorkStatus;
    u64 nWorkFrameID;
    IspMidWorkCallback_fp fpWorkCb;
    IspMidWorkParamType_e eWorkParamType;
    IspMidWorkParam_t ustWorkParam;
    char strWorkTxtMsg[32];
    u32 uWorkDiffCnt;
} IspMidWork_t;

typedef struct
{
    CamOsMutex_t tLock;
    u32 nNumWorks;
    u32 nCurIndex;
    IspMidWork_t *pWorks;
} IspMIdWorkQueue_t;

typedef enum
{
    ISPMID_WORK_OK = 0,
    ISPMID_WORK_FAIL = -1,
} IspMidWorkResult_e;

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCntAndRunMode);

IspMidWorkResult_e IspMidWorkDumpQueue(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun, u32 nIqGroup);

#endif
