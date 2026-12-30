#ifndef _MHAL_CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_
#define _MHAL_CHIP_COMMON_ISPMID_INC_ISP_UTILITY_H_

#include "cam_os_wrapper.h"

typedef void *RingBufHandle;

typedef void *BufPoolHandle;

typedef void *BufHandle;

BufPoolHandle BufPoolInit(unsigned int nNumBuf, unsigned int nBufSize, unsigned int PhysBase, unsigned int VirtBase, unsigned int MiuBase);

void BufPoolRelease(BufPoolHandle Handle);

BufHandle BufPoolGet(BufPoolHandle Handle);

int BufPoolPut(BufPoolHandle Handle, BufHandle hBuf);

unsigned int BufGetVirtAddr(BufHandle hBuf);

unsigned int BufGetMiuAddr(BufHandle hBuf);

unsigned int BufPoolGetElmSize(BufPoolHandle Handle);

unsigned int BufPoolGetMaxUsed(BufPoolHandle Handle);

typedef void (*IspMidThreadWorkCallback_fp)(void *, void *);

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
    IspMidThreadWorkStatus_e eStatus;
} IspMidThreadWork_t;

typedef struct task_struct *IspMidThreadWorkHandle;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTcond_t tTcond;
    IspMidThreadWorkHandle tThread;
    IspMidThreadWork_t tWorks[64];
} IspMidThreadWqPool_t;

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
        unsigned int uCH;
        unsigned int uGain;
        unsigned int uShutter;
    } SensorParam_t;
    struct
    {
        unsigned int uCH;
        unsigned char data[64];
    } IspParam_t;
    struct
    {
        unsigned int uCH;
        unsigned int uBufAddr;
        unsigned int uBufSize;
    } RdmaParam_t;
    struct
    {
        unsigned int uCH;
        unsigned int utIq_index;
        unsigned int utIqPerFrame_index;
        unsigned char isp_shadow_type;
    } IspShadowTypeParam_t;
    struct
    {
        unsigned int uCH;
        unsigned int Shutter;
        unsigned int SensorGain;
        unsigned int IspGain;
        unsigned int ShutterHDR;
        unsigned int SensorGainHDR;
        unsigned int IspGainHDR;
        unsigned int CurYx10;
        unsigned int AvgYx10;
        short unsigned int FNx10;
        unsigned int DebandFPS;
    } AeOutputParam_t;
} IspMidWorkParam_t;

typedef struct
{
    IspMidWorkStatus_e eStatus;
    long long unsigned int nFrameID;
    IspMidWorkCallback_fp fpCb;
    IspMidWorkParamType_e ParamType;
    IspMidWorkParam_t Param;
    char sTxtMsg[32];
} IspMidWork_t;

typedef struct
{
    CamOsMutex_t tLock;
    unsigned int nNumWorks;
    unsigned int nCurIndex;
    IspMidWork_t *pWorks;
} IspMIdWorkQueue_t;

typedef enum
{
    ISPMID_WORK_OK = 0,
    ISPMID_WORK_FAIL = -1,
} IspMidWorkResult_e;

IspMidWorkResult_e IspMidWorkCreate(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkDestroy(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkAdd(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkCallback_fp fpCb, IspMidWorkParamType_e ParamType, IspMidWorkParam_t *pParam, const char *sTxtMsg, unsigned int u32ForceRun);

IspMidWorkResult_e IspMidWorkFlush(IspMIdWorkQueue_t *pWQ);

IspMidWorkResult_e IspMidWorkExecute(IspMIdWorkQueue_t *pWQ, long long unsigned int nFrameID, IspMidWorkParamType_e ParamType, unsigned int u32ForceRun);

#endif
