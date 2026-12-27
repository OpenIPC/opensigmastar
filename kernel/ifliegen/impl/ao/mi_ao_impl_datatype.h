#ifndef _MI_AO_IMPL_DATATYPE_H_
#define _MI_AO_IMPL_DATATYPE_H_

typedef struct MI_AO_Attr_s MI_AO_Attr_t;
typedef struct MI_AUDIO_I2sConfig_s MI_AUDIO_I2sConfig_t;

#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mhal_audio.h"
#include "mhal_audio_common.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal_rel.h"

typedef enum
{
    E_MI_AO_STATUS_UNINIT = 0,
    E_MI_AO_STATUS_OPENED = 1,
} _MI_AO_Dev_Status_e;

typedef enum
{
    E_MI_AO_IF_STATUS_UNINIT = 0,
    E_MI_AO_IF_STATUS_CONFIGURED = 1,
} _MI_AO_IMPL_IfStatus_e;

typedef enum
{
    E_MI_AO_IF_NONE_MODE = 0,
} _MI_AO_IMPL_IfMode_e;

typedef struct
{
    MI_S16 s16DpgaGain;
    MI_BOOL bDpgaMute;
    MI_AO_GainFading_e enFading;
} _MI_AO_DpgaInfo_t;

typedef struct
{
    MI_U32 u32UserDmaBufSize;
} _MI_AO_UserCfgMiscInfo_t;

typedef struct
{
    MI_PHY u64BufPhyAddr;
    void *pBufVirAddr;
    MI_U32 u32BufSize;
} _MI_AO_MmaBufInfo_t;

typedef enum
{
    E_MI_AO_DMA_BUF = 0,
    E_MI_AO_TMP_BUF = 1,
} _MI_AO_MmaBufType_e;

typedef struct
{
    MI_BOOL bModInit;
} _MI_AO_ModInfo_t;

typedef struct
{
    _MI_AO_Dev_Status_e eDevStatus;
    MI_AO_Attr_t stDevAttr;
    _MI_AO_MmaBufInfo_t stDmaBufInfo;
    _MI_AO_MmaBufInfo_t stTmpBufInfo;
    MI_U32 u32MmaBufSize;
    MI_SYS_DRV_HANDLE hDevSysHandle;
    MI_U64 u64WriteTotalFrmCnt;
    MI_BOOL bDumpEnable;
    CamFsFd stDumpFile;
    MI_AO_If_e enAoIf;
    MI_AO_If_e enAoIfIsMixing;
    MHAL_AO_IF_e enLeftAoIf;
    MHAL_AO_IF_e enRightAoIf;
    MI_BOOL bStartDma;
    MI_BOOL bPauseDma;
    MI_BOOL bXrun;
    MI_BOOL bResume;
    CamOsTimespec_t stStartMonotonicTime;
    MI_U64 u64WriteTotalSize;
    MI_U64 u64LastStart2XrunBytes;
    MI_U64 u64LastStart2XrunUs;
    MI_U32 u32LastAppWriteSize;
    CamOsAtomic_t u32XrunIsrCnt;
    _MI_AO_DpgaInfo_t astDpgaInfo[2];
    MI_U8 u8RefCnt;
    _MI_AO_UserCfgMiscInfo_t stUserCfgMiscInfo;
    CamOsRwsem_t stDevStatusLock;
    CamOsRwsem_t stDevWriteLock;
    CamOsRwsem_t stDevMiscLock;
} _MI_AO_DevImplStatus_t;

typedef struct
{
    MI_S16 s16LeftIfGain;
    MI_S16 s16RightIfGain;
} _MI_AO_IfGain_t;

typedef struct
{
    MI_BOOL bLeftMute;
    MI_BOOL bRightMute;
} _MI_AO_IfMute_t;

typedef struct
{
    MI_U32 u32AttachMap;
    _MI_AO_IMPL_IfStatus_e eIfStatus;
    _MI_AO_IMPL_IfMode_e eIfMode;
    _MI_AO_IfGain_t stGain;
    _MI_AO_IfMute_t stMute;
} _MI_AO_IfInfo_t;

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
    MI_S32 (*GetIfIndex)(MI_AO_If_e);
    MI_S32 (*I2sIfToI2sSet)(MI_AO_If_e);
    MI_S32 (*IfToStr)(MI_AO_If_e, char *, MI_U32);
    MI_S32 (*MhalGetLeftIfToStr)(_MI_AO_DevImplStatus_t *, char *, MI_U32);
    MI_S32 (*MhalGetRightIfToStr)(_MI_AO_DevImplStatus_t *, char *, MI_U32);
    MI_S32 (*MhalGetCurrDataLen)(MI_U16, MI_U32 *);
    MI_S32 (*MhalDpgaMute)(MI_U16, MI_U8, MI_BOOL, MI_AO_GainFading_e);
    MI_S32 (*MhalDpgaGain)(MI_U16, MI_U8, MI_S16, MI_AO_GainFading_e);
    MI_S32 (*MhalSetIfMute)(MI_AO_If_e, MI_BOOL, MI_BOOL);
    MI_S32 (*MhalSetIfGain)(MI_AO_If_e, MI_S16, MI_S16);
    MI_S32 (*MhalSineGenStart)(MI_U8, MI_AUDIO_SampleRate_e, MI_S8);
    MI_S32 (*MhalSineGenStop)(MI_U8);
    MI_S32 (*MhalSetChannelMode)(MI_U16, MI_AO_ChannelMode_e);
    MI_S32 (*MhalSetI2sTxChSwap)(MI_AO_If_e, MI_BOOL, MI_BOOL, MI_BOOL, MI_BOOL);
    MI_S32 (*MhalSetDtsValue)(const char *, MI_U32);
    MI_S32 (*MhalSetDtsValues)(const char *, MI_U8, MI_U32);
    MI_S32 (*MhalAoAdjustSpeed)(MI_U16, MI_S16);
    MI_S32 (*OpenDumpPcmFile)(_MI_AO_DevImplStatus_t *, char *);
    MI_S32 (*CloseDumpPcmFile)(_MI_AO_DevImplStatus_t *);
    MI_S32 (*MhalAoAdjustRate)(MI_U16, MI_S32, MI_U8);
} _MI_AO_ModRefOps_t;

typedef struct
{
    _MI_AO_ModRefOps_t *pstAoProcfsOps;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    _MI_AO_IfInfo_t (*pIfImplInfo)[7];
    _MI_AUDIO_I2sInfo_t (*pI2sTxConfig)[3];
    MHAL_AUDIO_AoDebugApi_t *pstMhalAudioAoDebugApi;
} _MI_AO_ModRefOpsParam_t;

#endif
