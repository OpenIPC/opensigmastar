#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_

#include "../../../interface/include/isp/mhal_vpe_isp.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../../common/hal_common/hal_isp_cmdq_if.h"
#include "../../common/hal_common/mhal_common.h"
#include "../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "drv_isp.h"
#include "drv_isp_shadow.h"
#include "drv_isrcb.h"
#include "drv_mload.h"
#include "drv_ms_isp_general.h"
#include "drv_ms_rwcfg.h"
#include "ifado/hal_isp.h"
#include "ifado/hal_isp_shadow.h"
#include "isp_3a_if.h"
#include "isp_utility.h"
#include "libcamera.h"
#include "ms_platform.h"

typedef struct
{
    u32 nIsp3aFramePeriodTotal;
    u32 nIsp3aFrameCountDoAe;
    u32 nIsp3aFrameCountDoAwb;
    u32 nIsp3aFrameCountDoAwbPerFrame;
    u32 nIsp3aFrameCountDoIq;
    u32 nIsp3aFrameCountSetShutter;
    u32 nIsp3aFrameCountSetGain;
    u32 nIsp3aFrameCountShadowFrameStart;
    u32 nIsp3aFrameCountShadowFrameEnd;
    u32 _u32FrmCntDiffSnrShutter;
    u32 _u32FrmCntDiffSnrGain;
    u32 _u32FrmCntDiffIspGain;
    u32 _u32FrmCntDiffApplyIq;
} ISP_3A_FrameCountInfo_t;

typedef struct
{
    u32 nWidth;
    u32 nHeight;
    u32 nPitch;
    void *pVirt;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    u32 nBufSize;
} FrameBufferInfo_t;

typedef struct
{
    IqCfgHandle hIq;
    IqOutput_t tIqOutput __attribute__((aligned(16)));
    IQDEBUG_t tIqDbg;
} __attribute__((aligned(16))) IqInfo_t;

typedef struct
{
    AeHandle hAe;
    AeInitParam_t tAeInitParam;
    AeOutput_t tAeOutput __attribute__((aligned(4)));
    AEDEBUG_t tAeDbg;
} __attribute__((aligned(4))) AeInfo_t;

typedef struct
{
    AwbHandle hAwb;
    AwbOutput_t tAwbOutput;
    AWBDEBUG_t tAwbDbg;
} AwbInfo_t;

typedef struct
{
    AfOutput_t tAfOutput __attribute__((aligned(4)));
    AFDEBUG_t tAfDbg;
} __attribute__((aligned(4))) AfInfo_t;

typedef struct
{
    MS_BOOL bEnable;
    u32 u32Width;
    u32 u32Height;
    CameraPixelFmtDomain_e eInputFmt;
    MS_BOOL bStatusChangeFlag;
} CameraDatagen_t;

typedef struct
{
    u32 nContextSwitch;
    u32 nAwbR;
    u32 nAwbGR;
    u32 nAwbGB;
    u32 nAwbB;
    u32 nLastFrameIndex;
    u32 Shutter[6];
    u32 SensorGain[6];
    u32 ColorTmp[6];
} IspMidChDbgInfo_t;

typedef enum
{
    eCameraIqGroup0_FS = 0x1,
    eCameraIqGroup0_FE = 0x2,
    eCameraIqSegment1 = 0x10,
    eCameraIqSegment2 = 0x20,
    eCameraIqSegment3 = 0x40,
    eCameraIqSegment4 = 0x80,
} CameraIqGroup_e;

typedef struct
{
    MS_BOOL bEnable;
    MS_BOOL bStarted;
    u32 u32Reserved;
    u64 u64PhysicalAddr;
} IspCaptureInfo_t;

typedef struct
{
    u32 _uIspDevId;
    u32 _uIspChnId;
    MS_BOOL _bIspChnEn;
    u32 _uIspSensorBindId;
    u32 _uIspWdmaBindId;
    IspRunMode_e _eIspRunMode;
    IspHdrCfg_t stHdrCfg;
    u32 _uIsp3dnrLevel;
    u32 _uIsp3dnrBnRatio;
    IspRotationType_e _eIspRotationType;
    u32 _u32IspRotationMaxFps;
    MS_BOOL _bIspRotationExtraEn;
    CameraPixelFmtDomain_e _eIspOpenPixelFmtDomain;
    CameraBayerID_e _eIspOpenBayerId;
    CameraYuvOrder_e _eIspOpenYuvOrder;
    u64 _u64IspFrameCount;
    u64 _u64IspMetaInfo;
    u64 _uIspCurSensorFID;
    u64 _uIspLastSensorFID;
    AeInfo_t tAe __attribute__((aligned(4)));
    AwbInfo_t tAwb;
    AfInfo_t tAf __attribute__((aligned(4)));
    IqInfo_t tIq[3] __attribute__((aligned(16)));
    HalIspRegShadowPerFrame_t tIqShdPerFrame[9] __attribute__((aligned(2)));
    u32 _uIspIqActIndex;
    u32 _uIspIqPerFrameActIndex;
    ISP_CFG_BUF_HANDLE _pIsp3aCfgBufHnd;
    u32 _uIspCtrlFlag;
    u32 _uIspCus3aFlag;
    MS_BOOL _bIspInject3aProc;
    MS_BOOL _bIsRunStateExecIspPipe;
    ISP_3A_FrameCountInfo_t stIsp3aFrameCntInfo;
    SensorPlaneInfo_t _stIspSnrInfo;
    SensorShutterInfo_t _stIspSnrShutterInfo;
    MS_U32 _u32IspSnrMinGainInfo;
    MS_U32 _u32IspSnrMaxGainInfo;
    MS_U32 _u32IspSnrFpsInfo;
    MS_U32 _u32IspMaxGain;
    IspInOutAttr_t _stIspCfgAttr;
    IspDnrAttr_t _stIspDnrCfgAttr;
    IspRotAttr_t _stIspRotCfgAttr;
    IspRotParam_t _stIspRotCfgParam;
    IspMotionAttr_t _stIspMotCfgAttr;
    FrameBufferInfo_t stIspStatsBufPoolInfo;
    BufPoolHandle hIspStatsBufPoolHnd;
    BufHandle hIspStatsBufWorkingHnd;
    BufHandle hIspStatsBufFinishedHnd;
    IspAllStats_t _pstIspAllStatsRefBuf;
    FrameBufferInfo_t stIsp3dnrHistBufPoolInfo;
    FrameBufferInfo_t stIsp3dnrRefBufPoolInfo;
    FrameBufferInfo_t stIsp3dnrMotBufPoolInfo;
    FrameBufferInfo_t stIspWdrBufPoolInfo;
    BufPoolHandle hHwWdrBufPoolHandler;
    BufHandle hWdrBufHndOutput[3];
    FrameBufferInfo_t stIspWdrSmaBufPoolInfo;
    BufPoolHandle hHwWdrSmaBufPoolHandler;
    BufHandle hWdrSmaBufHndOutput[3];
    FrameBufferInfo_t stIspRotBufPoolInfo;
    MLOAD_HANDLE _hIspMloadHnd;
    int _nIspMloadBufId;
    IspMIdWorkQueue_t _stIspIqWQ;
    u32 nIspImageStoreCounter;
    ss_miu_addr_t nCapHdrPipeBufMiuAddr;
    u32 nIspImageStoreRdmaCounter;
    IspMidChDbgInfo_t tDbgInfo;
    IQNoiseEst_t IqNE0;
    IQWDRDefog_t Defog;
    IQHDREst_t stIspIqHdr;
    DrvMloadShd_t tIqMloadPerFrame[9] __attribute__((aligned(16)));
    u32 au32Reserved0[4];
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSel;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefSe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefLe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefMe;
    u32 au32Reserved1[2];
    ISP_HISTO_SOURCE_SELECT_e _eIspHistoSrcSel;
    CameraChGroup_e eSync3aGroupId;
    CameraSync3AType_e eSync3aType;
    CameraAeStatsPostProcessing_e eAeStatsPostProcessing;
    CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing;
    u32 au32Reserved2[2];
    int nIspApplyIqResultFS;
    int nIspApplyDgainResult;
    int nIspMloadFireResult;
    u32 u32ApplyIQFsCnt;
    u32 u32ApplyIQFsLostCnt;
    u32 u32ApplyDGainCnt;
    u32 u32ApplyDGainLostCnt;
    u32 u32MloadProcCnt;
    u32 u32MloadLostCnt;
    u32 _u32IspPipeAction;
    u32 _u32CountSkip3a;
    MS_BOOL bIsInsideLdcUsed;
    IspInsideLdcInfo_t stLdcInfo;
    CusAeOpMode_e eAeOpMode;
    IspCaptureInfo_t stCaptureInfo;
} __attribute__((aligned(16))) CommonIspChData_t;

typedef struct
{
    void *pWdr0Buf;
    void *pWdr1Buf;
} IspWdrBuf_t;

typedef struct
{
    u8 nTotalFrameNum;
    u8 nFrameCntHori;
    u8 nFrameCntVert;
    IspWdrBuf_t stWdrBuf[16];
    BufHandle pWdrHnd[16];
} IspProcStitchWdrInfo;

typedef struct
{
    u8 u8SyncNum;
    MS_BOOL bStatsBufReady[1][4];
    IspAllStats_t tStatsRefBuf;
    IspProcStitchWdrInfo tWdrInfo[8];
} CommonIspSync3aInfo_t;

typedef struct
{
    u32 _uIspCurSerialCh;
    CamOsMutex_t stIspMutexLock;
    FrameBufferInfo_t stIspHdrBufPoolInfo;
    u32 u32IspHdrRingHeight;
    CameraMemAlloctor_t _stIspMemAlloc;
    struct MHAL_CMDQ_CmdqInterface_s *_pstIspCurCmdqHnd;
    struct MHAL_CMDQ_CmdqInterface_s *_pstIspLocalCmdqHnd;
    IspCmdqIf_t stIspRegCmdqIf;
    RingBufHandle hProcFrameQueueHnd;
    CommonIspChData_t *_pIspChDatas[32];
    u32 _uIspCtrlFlags[32];
    u32 _uIspCus3aFlags[32];
    MS_BOOL _bIspInject3aProcs[32];
    FrameBufferInfo_t stIspCmdqBufPoolInfo;
    BufPoolHandle hIspCmdqBufPoolHnd;
    u32 u32IspCmdqBufPoolUnitSize;
    u32 u32IspCmdqBufWorkingHndIndex;
    BufHandle hIspCmdqBufWorkingHnd[2];
    u32 u32IspCmdqBufWorkingWriteIndex[2];
    MS_BOOL bIspCmdqBufWorkingDirtyStatus[2];
    u32 u32IspDbgCmdqBufRegWriteMaxNum;
    MS_BOOL bIspSuspendStatus;
} CommonIspDev_t;

typedef struct
{
    ISRCB_Handle hIsrCB_SnrFrameDone_Hnd[12];
    CommonIspSync3aInfo_t tSync3aInto[5];
} IspMidSysInfo_t;

typedef struct
{
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHDR;
    u32 SensorGainHDR;
    u32 IspGainHDR;
    u32 HDRExpRatio;
    u32 MaxLongShutter;
    u32 MinLongShutter;
    u32 MaxShortShutter;
    u32 MinShortShutter;
    u32 MaxLongSensorGain;
    u32 MinLongSensorGain;
    u32 MaxShortSensorGain;
    u32 MinShortSensorGain;
    u8 HDRMode;
} ISP_AE_HDR_Linear_Conversion_Input_t;

typedef struct
{
    u32 FNx10;
    u32 Shutter;
    u32 SensorGain;
    u32 IspGain;
    u32 ShutterHDR;
    u32 SensorGainHDR;
    u32 IspGainHDR;
} ISP_AE_HDR_Linear_Conversion_Output_t;

typedef struct
{
    u32 u32ChipId;
    u32 u32ChipRevision;
    CamOsDramInfo_t tDramInfo;
    u16 u16ResolutionId;
} ChipInfo_t;

extern unsigned int g_nIspDbgSkipFuncFlag;

extern CommonIspDev_t g_stCommonIspDev[1];

#endif
