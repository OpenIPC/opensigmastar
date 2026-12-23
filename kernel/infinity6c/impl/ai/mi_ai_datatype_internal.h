#ifndef _IMPL_AI_MI_AI_DATATYPE_INTERNAL_H_
#define _IMPL_AI_MI_AI_DATATYPE_INTERNAL_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/aio/mhal_audio_common.h"
#include "cam_os_wrapper.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include <linux/fs.h>

static MI_AI_If_e g_enDev0SupportIfs[6];

static MI_AI_If_e *g_pDevSupportIfsArray[1];

static MI_U8 g_aU8DevSupportIfCnt[1];

static MI_AI_If_e g_enPassthroughDev1SupportIfs[1];

static MI_AI_If_e *g_pPassthroughDevSupportIfsArray[1];

static MI_U8 g_aU8PassthroughDevSupportIfCnt[1];

typedef enum
{
    E_MI_AI_STATUS_UNINIT = 0,
    E_MI_AI_STATUS_OPENED = 1,
    E_MI_AI_STATUS_ATTACHED = 2,
    E_MI_AI_STATUS_STARTED = 3,
} _MI_AI_Dev_Status_e;

typedef enum
{
    E_MI_AI_ECHO_NONE = 0,
    E_MI_AI_ECHO_PART = 1,
    E_MI_AI_ECHO_ALL = 2,
} _MI_AI_Dev_EchoAmount_e;

typedef struct
{
    MI_BOOL bChnGrpEnable;
    MI_U64 u64ReadTotalFrmCnt;
    MI_U64 u64BufIndex;
    MI_BOOL abMutes[8];
    MI_S8 as8DpgaGain[8];
    MI_BOOL bDumpMiChnEnable;
    struct file *astMiChnFile[8];
} _MI_AI_ChnGrpImplStatus_t;

typedef struct
{
    _MI_AI_Dev_Status_e eDevStatus;
    MI_AI_Attr_t stDevAttr;
    _MI_AI_ChnGrpImplStatus_t astChnGrpImplStatus[8];
    MI_PHY u64DmaBufPhyAddr;
    void *pDmaBufVirAddr;
    MI_U32 u32DmaBufSize;
    MI_S16 *ps16TmpBufAddr;
    MI_U32 u32TmpBufSize;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U8 u8CurProcessChnGrpIdx;
    CamOsMutex_t stResourceLock;
    void *pHwTimerHandle;
    MI_U8 u8MhalChnCnt;
    MI_U8 u8ChnGrpCnt;
    MI_AI_If_e aenAiIfs[4];
    _MI_AI_Dev_EchoAmount_e enEchoAmount;
    MI_U64 u64BufPts;
    MI_U32 u32ChnGrpBufSize;
    MI_U64 u64ReadDataFromMhalCount;
    MI_S8 as8EchoDpgaGain[2];
    CamOsRwsem_t stDevApiLock;
    CamOsRwsem_t stChnGrpApiLock[9];
    MI_BOOL bDumpMhalChnEnable;
    struct file *astMhalChnFile[8];
    CamOsRwsem_t stMhalChnFileLock;
    CamOsRwsem_t stMiChnGrpFileLock;
    MI_U8 u8RefCnt;
} _MI_AI_DevImplStatus_t;

typedef struct
{
    MI_S8 s8LeftGain;
    MI_S8 s8RightGain;
} _MI_AI_IMPL_IfGain_t;

typedef struct
{
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
} _MI_AI_IMPL_IfMute_t;

typedef struct
{
    _MI_AI_IMPL_IfGain_t stGain;
    _MI_AI_IMPL_IfMute_t stMute;
} _MI_AI_IMPL_IfInfo_t;

static CamOsAtomic_t g_stAiRefCount;

static _MI_AI_DevImplStatus_t *g_pImplStatus;

static _MI_AI_IMPL_IfInfo_t g_aIfInfo[7];

static MI_AUDIO_I2sConfig_t g_aI2sRxConfig[1];

static MI_U8 g_au8I2sRxRefCnt[1];

static char *g_aIfMapToStr[41];

static MHAL_AI_IF_e g_aMiIfMapToMhalIf[41];

#endif
