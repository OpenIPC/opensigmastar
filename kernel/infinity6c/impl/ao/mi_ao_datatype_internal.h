#ifndef _IMPL_AO_MI_AO_DATATYPE_INTERNAL_H_
#define _IMPL_AO_MI_AO_DATATYPE_INTERNAL_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../mhal/include/aio/mhal_audio_common.h"
#include "cam_os_wrapper.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"
#include <linux/fs.h>

static MI_AO_If_e enDev0SupportIfs[3];

static MI_AO_If_e *pDevSupportIfsArray[1];

static MI_U8 aU8DevSupportIfCnt[1];

static MI_AO_If_e enPassthroughDev1SupportIfs[1];

static MI_AO_If_e *pPassthroughDevSupportIfsArray[1];

static MI_U8 aU8PassthroughDevSupportIfCnt[1];

static MI_AUDIO_SampleRate_e aDacSupportSampleRate[9];

static MI_AUDIO_SampleRate_e aEchoSupportSampleRate[9];

static MI_AUDIO_SampleRate_e aHdmiSupportSampleRate[2];

static MI_AUDIO_SampleRate_e aI2sSupportSampleRate[4];

typedef enum
{
    E_MI_AO_STATUS_UNINIT = 0,
    E_MI_AO_STATUS_OPENED = 1,
} _MI_AO_Dev_Status_e;

typedef struct
{
    MI_S8 s8DpgaGain;
    MI_BOOL bDpgaMute;
    MI_AO_GainFading_e enFading;
} _MI_AO_DpgaInfo_t;

typedef struct
{
    _MI_AO_Dev_Status_e eDevStatus;
    MI_AO_Attr_t stDevAttr;
    MI_PHY u64DmaBufPhyAddr;
    void *pDmaBufVirAddr;
    MI_U32 u32DmaBufSize;
    MI_PHY u64TmpBufPhyAddr;
    void *pTmpBufVirAddr;
    MI_U32 u32TmpBufSize;
    MI_U32 u32MmaBufSize;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U64 u64WriteSizeBeforeStartDma;
    MI_U64 u64WriteTotalFrmCnt;
    MI_BOOL bDumpEnable;
    struct file *pstDumpFile;
    MI_AO_If_e enAoIf;
    MI_AO_If_e enAoIfIsMixing;
    MHAL_AO_IF_e enLeftAoIf;
    MHAL_AO_IF_e enRightAoIf;
    MI_BOOL bStartDma;
    MI_BOOL bPauseDma;
    _MI_AO_DpgaInfo_t astDpgaInfo[2];
    MI_U8 u8RefCnt;
    CamOsRwsem_t stDevStatusLock;
    CamOsRwsem_t stDevWriteLock;
    CamOsRwsem_t stDevMiscLock;
} _MI_AO_DevImplStatus_t;

typedef struct
{
    MI_S8 s8LeftIfGain;
    MI_S8 s8RightIfGain;
} _MI_AO_IfGain_t;

typedef struct
{
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
} _MI_AO_IfMute_t;

typedef struct
{
    _MI_AO_IfGain_t stGain;
    _MI_AO_IfMute_t stMute;
} _MI_AO_IfInfo_t;

static CamOsAtomic_t stAoRefCount;

static _MI_AO_DevImplStatus_t *gp_pImplStatus;

static _MI_AO_IfInfo_t g_aIfInfo[6];

static MI_AUDIO_I2sConfig_t g_aI2sTxConfig[2];

static MI_U8 g_au8I2sTxRefCnt[2];

#endif
