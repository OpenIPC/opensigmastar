#ifndef _CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_
#define _CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_

#include "cam_os_wrapper.h"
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

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, u32 PhysBase, u32 VirtBase, u32 MiuBase);

void BufPoolRelease(BufPoolHandle Handle);

BufHandle BufPoolGet(BufPoolHandle Handle);

int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);

unsigned int BufGetVirtAddr(BufHandle hBuf);

unsigned int BufGetMiuAddr(BufHandle hBuf);

unsigned int BufPoolGetElmSize(BufPoolHandle Handle);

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
} IspMidThreadWqPool_t;

int IspMidThreadWqAdd(IspMidThreadWqPool_t *ptWorkPool, IspMidThreadWorkCallback_fp fpCB, void *pData, void *pParam, void *pParam1);

void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool);

void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool);

void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool);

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
} IspMidWorkParamType_e;

typedef void (*IspMidWorkCallback_fp)(void *);

typedef union
{
    struct
    {
        u32 uCH;
        u32 uGain;
        u32 uShutter;
    } SensorParam_t;
    struct
    {
        u32 uCH;
        u8 data[64];
    } IspParam_t;
    struct
    {
        u32 uCH;
        u32 uBufAddr;
        u32 uBufSize;
    } RdmaParam_t;
    struct
    {
        u32 uCH;
        u32 utIq_index;
        u32 utIqPerFrame_index;
        u8 isp_shadow_type;
    } IspShadowTypeParam_t;
    struct
    {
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
    IspMidWorkStatus_e eStatus;
    u64 nFrameID;
    IspMidWorkCallback_fp fpCb;
    IspMidWorkParamType_e ParamType;
    IspMidWorkParam_t Param;
    char sTxtMsg[32];
    u32 nDiffCnt;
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

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, u32 u32DiffCnt_ForceRun);

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun);

#endif
