#ifndef _IMPL_ISP_HAL_COMMON_ISP_UTILITY_H_
#define _IMPL_ISP_HAL_COMMON_ISP_UTILITY_H_

#include "cam_os_wrapper.h"

typedef struct
{
    unsigned int nStatus;
    ss_miu_addr_t nPhysAddr;
    void *pVirtAddr;
    ss_miu_addr_t nMiuAddr;
} BufPoolElm_t;

typedef struct
{
    unsigned int nNumBuf;
    unsigned int nBufSize;
    unsigned int nCurrentIndex;
    unsigned int nNumUsed;
    unsigned int nMaxUsed;
    BufPoolElm_t pBuf[0];
} BufPool_t;

typedef void *RingBufHandle;

int IspFrameCtxtRingBufPush(RingBufHandle Handle, void *pData);

int IspFrameCtxtRingBufPop(RingBufHandle pHandle, void *pData);

RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);

void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);

void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);

typedef void *BufPoolHandle;

typedef void *BufHandle;

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, ss_phys_addr_t PhysBase, void *pVirtBase, ss_miu_addr_t MiuBase);

void BufPoolRelease(BufPoolHandle Handle);

void BufPoolFlush(BufPoolHandle Handle);

BufHandle BufPoolGet(BufPoolHandle Handle);

BufHandle BufPoolForceGet(BufPoolHandle Handle);

int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);

void *BufGetVirtAddr(BufHandle hBuf);

ss_miu_addr_t BufGetMiuAddr(BufHandle hBuf);

unsigned int BufPoolGetElmSize(BufPoolHandle Handle);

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
    ISPMID_WORK_PARAM_TYPE_DGAIN = 4,
    ISPMID_WORK_PARAM_TYPE_AE_OUTPUT = 8,
} IspMidWorkParamType_e;

typedef void (*IspMidWorkCallback_fp)(void *, u32);

typedef union
{
    struct
    {
        u32 nDevId;
        u32 uCH;
        u32 uGain;
        u32 uShutter;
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
        u32 HdrRatio;
        u32 HdrRatio1;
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

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, u64 nFrameID, IspMidWorkParamType_e ParamType, u32 u32ForceRun, u32 nIqGroup);
unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle);

#endif
