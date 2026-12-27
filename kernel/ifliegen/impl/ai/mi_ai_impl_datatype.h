#ifndef _MI_AI_IMPL_DATATYPE_H_
#define _MI_AI_IMPL_DATATYPE_H_

typedef struct MI_AI_Attr_s MI_AI_Attr_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mhal_audio.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal_rel.h"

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

typedef enum
{
    E_MI_AI_IF_STATUS_UNINIT = 0,
    E_MI_AI_IF_STATUS_CONFIGURED = 1,
} _MI_AI_IMPL_IfStatus_e;

typedef enum
{
    E_MI_AI_IF_NONE_MODE = 0,
    E_MI_AI_IF_ADC_MODE = 1,
    E_MI_AI_IF_DMIC_MODE = 2,
    E_MI_AI_IF_I2S_MODE = 3,
    E_MI_AI_IF_I2S_TDM_MODE = 4,
    E_MI_AI_IF_I2S_PCM_1CHN_MODE = 5,
} _MI_AI_IMPL_IfMode_e;

typedef struct
{
    MI_BOOL bModInit;
} _MI_AI_ModInfo_t;

typedef struct
{
    MI_U8 u8RefCnt;
    MI_U64 u64ReadTotalFrmCnt;
    MI_U64 u64BufIndex;
    MI_BOOL abMutes[8];
    MI_S16 as16DpgaGain[8];
    MI_BOOL bDumpMiChnEnable;
    CamFsFd astMiChnFile[8];
} _MI_AI_ChnGrpImplStatus_t;

typedef struct
{
    MI_U32 u32UserTmpBufSize;
    MI_U32 u32UserDmaBufSize;
} _MI_AI_UserCfgMiscInfo_t;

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
    MI_S16 as16EchoDpgaGain[2];
    CamOsRwsem_t stDevApiLock;
    CamOsRwsem_t stChnGrpApiLock[9];
    MI_BOOL bUsedDmaInterrupt;
    MI_BOOL bResume;
    MI_U32 u32TriggerSize;
    MI_U64 u64TriggerUs;
    CamOsTimespec_t stLastMonotonicTime;
    CamOsTimespec_t stCurMonotonicTime;
    CamOsAtomic_t u32TriggerIsrCnt;
    CamOsAtomic_t u32XrunIsrCnt;
    MI_BOOL bDumpMhalChnEnable;
    CamFsFd astMhalChnFile[8];
    CamOsRwsem_t stMhalChnFileLock;
    CamOsRwsem_t stMiChnGrpFileLock;
    MI_U8 u8RefCnt;
    _MI_AI_UserCfgMiscInfo_t stUserCfgMiscInfo;
} _MI_AI_DevImplStatus_t;

typedef struct
{
    MI_S16 s16LeftGain;
    MI_S16 s16RightGain;
} _MI_AI_IMPL_IfGain_t;

typedef struct
{
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
} _MI_AI_IMPL_IfMute_t;

typedef struct
{
    MI_U32 u32AttachMap;
    _MI_AI_IMPL_IfStatus_e eIfStatus;
    _MI_AI_IMPL_IfMode_e eIfMode;
    _MI_AI_IMPL_IfGain_t stGain;
    _MI_AI_IMPL_IfMute_t stMute;
    MI_BOOL bTandemDpga;
} _MI_AI_IMPL_IfInfo_t;

typedef struct
{
    MI_BOOL bDetailNeed;
    MI_BOOL bWsFmt;
    MI_BOOL bWsInv;
    MI_U8 u8WsWidth;
    MI_BOOL bBckInv;
    MI_U8 u8ShortFF;
} _MI_AUDIO_I2sInteConfig_t;

typedef struct
{
    MI_AUDIO_I2sConfig_t stExteCfg;
    _MI_AUDIO_I2sInteConfig_t stInteCfg;
} _MI_AUDIO_I2sInfo_t;

typedef struct
{
    MI_S32 (*IfToStr)(MI_AI_If_e, char *, MI_U32);
    MI_U32 (*SoundModeToChannelCount)(MI_AUDIO_SoundMode_e);
    MI_S32 (*I2sIfToI2sSet)(MI_AI_If_e);
    MI_S32 (*MhalGetCurrDataLen)(MI_U16, MI_U32 *);
    MI_S32 (*MhalSetIfGain)(MI_AI_If_e, MI_S16, MI_S16);
    MI_S32 (*MhalSetIfMute)(MI_AI_If_e, MI_BOOL, MI_BOOL);
    MI_S32 (*MhalDpgaGain)(MI_U16, MI_U8, MI_S16);
    MI_S32 (*MhalDpgaMute)(MI_U16, MI_U8, MI_BOOL);
    MI_S32 (*MhalSineGenStart)(MI_U8, MI_AUDIO_SampleRate_e, MI_S8);
    MI_S32 (*MhalSineGenStop)(MI_U8);
    MI_S32 (*MhalSetI2sRxChSwap)(MI_AI_If_e, MI_BOOL, MI_BOOL, MI_BOOL, MI_BOOL);
    MI_S32 (*MhalSetDmicShareI2sClk)(MI_BOOL);
    MI_S32 (*MhalSetMicHpf)(MI_AI_If_e, MI_U16);
    MI_S32 (*OpenDumpMiChnFile)(_MI_AI_DevImplStatus_t *const, MI_S8, const char *const);
    MI_S32 (*CloseDumpMiChnFile)(_MI_AI_DevImplStatus_t *const, MI_S8);
    MI_S32 (*OpenAllDumpMhalChnFile)(_MI_AI_DevImplStatus_t *const, const char *const);
    MI_S32 (*CloseAllDumpMhalChnFile)(_MI_AI_DevImplStatus_t *const);
    MI_S32 (*MhalAiAdjustRate)(MI_U16, MI_S32, MI_U8);
} _MI_AI_ModRefOps_t;

typedef struct
{
    _MI_AI_ModRefOps_t *pstAiProcfsOps;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    _MI_AI_IMPL_IfInfo_t (*pIfImplInfo)[43];
    _MI_AUDIO_I2sInfo_t (*pI2sRxConfig)[4];
    MHAL_AUDIO_AiDebugApi_t *pstMhalAudioAiDebugApi;
} _MI_AI_ModRefOpsParam_t;

#endif
