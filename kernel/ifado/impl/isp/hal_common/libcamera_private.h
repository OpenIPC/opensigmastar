#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_

#include "../../../interface/include/isp/mhal_vpe_isp.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../../common/hal_common/hal_isp_cmdq_if.h"
#include "../../common/hal_common/mhal_common.h"
#include "../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../interface/include/cus3a/isp_cus3a_if.h"
#include "../../common/hal_common/mhal_earlyinit_para.h"
#include "common_isp_datatype.h"
#include "drv_isp.h"
#include "drv_isp_private.h"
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
#include "libcamera_module.h"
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
    AfHandle hAf;
    AfOutput_t tAfOutput;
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
    u32 u32Node;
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
    u32 u32DoAeCount;
    u32 u32DoAwbCount;
    IQNoiseEst_t IqNE0;
    IQWDRDefog_t Defog;
    IQHDREst_t stIspIqHdr;
    DrvMloadShd_t tIqMloadPerFrame[9] __attribute__((aligned(16)));
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSel;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefSe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefLe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefMe;
    u32 au32Reserved0[2];
    ISP_HISTO_SOURCE_SELECT_e _eIspHistoSrcSel;
    CameraChGroup_e eSync3aGroupId;
    CameraSync3AType_e eSync3aType;
    CameraAeStatsPostProcessing_e eAeStatsPostProcessing;
    CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing;
    u32 au32Reserved1[2];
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
    MS_U32 u32SnrFrameDoneRefCnt[12];
    ISRCB_Handle hIsrCB_SnrFrameDone_Hnd[12];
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

#include "common_isp.h"

extern CommonIspDev_t g_stCommonIspDev[1];

int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
void LIBCAMERA_IspMidSetHdrRingDivider(u32 nDevId, u32 nDiv);
int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
void LIBCAMERA_CameraIspApplyIq(CommonIspDev_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
int LIBCAMERA_CameraIspApplyLastDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u32 nIqGroup);
int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(u32 nVifCh, CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgo3aIqInit(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgo3aIqDeInit(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgoSnrEarlyInitParam(MasterEarlyInitParam_t *pstEarlyInitParam, CommonIspChData_t *pIspChData);
int ms_get_temp(void);
void LIBCAMERA_CameraIspAlgoDoAe(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoAwb(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoIq(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoIqPerFrame(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoRefreshIqGainData(CommonIspChData_t *pIspChData);
IspMidWorkResult_e LIBCAMERA_IspWqAddIqShadow(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddSensorShutterGain(u32 nVifCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
void LIBCAMERA_IspWqAddAeOutputParam(u32 nChSerialNum, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
int LIBCAMERA_CameraIspImageStoreGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
s32 LIBCAMERA_CameraIspImageStoreGetCounter(u32 nDevId, u32 nChannel, MS_U32 *data);
int LIBCAMERA_ImageStoreEnable(u32 nDevId, u32 nCh, MS_CAM_ISP_OUT_IMAGE *data);
int LIBCAMERA_CameraIspAlgoGetAeHdrMode(MS_U8 *pu8hdr_mode);
int LIBCAMERA_ConfigCaptureStart(CommonIspChData_t *pIspChData);
int LIBCAMERA_ConfigCaptureEnd(CommonIspChData_t *pIspChData);
int LIBCAMERA_CameraIspGetAeStats(u32 nDevId, int nCh, int nAeWinSel, uint nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, uint nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetHistoStats(u32 nDevId, int nCh, int nHistoSel, uint nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetAfStats(u32 nDevId, int nCh, uint nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int LIBCAMERA_CameraIspGetRgbIrHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetVipHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspSetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspSetAfBNR(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfBNR(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspGetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspSetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspGetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspSetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata);
int LIBCAMERA_CameraIspSetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspGetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspSetAfFilterSq(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfFilterSq(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfPreFilter(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfPreFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfFirFilter(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfFirFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfYMap(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfYMap(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfLdg(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfLdg(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfPeakMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfPeakMode(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfGMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfGMode(u32 nDevId, int nCh, void *data);
u32 LIBCAMERA_CameraIspGetHistDelayIndex(int param_1, int param_2, int *param_3);
int LIBCAMERA_CameraIspSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput);
int LIBCAMERA_CameraIspGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus);
int LIBCAMERA_CameraIspSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam);
int LIBCAMERA_CameraIspSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY);
int LIBCAMERA_CameraIspSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int LIBCAMERA_CameraIspSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int LIBCAMERA_CameraIspSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int LIBCAMERA_CameraIspGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraSetAeStatsPostProcessing(u32 nDevId, int nCh, CameraAeStatsPostProcessing_e eAeStatsPostProcessing);
int CameraSetAwbStatsPostProcessing(u32 nDevId, int nCh, CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing);
int LIBCAMERA_CameraIspGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus);
int LIBCAMERA_CameraIspSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput);
int LIBCAMERA_CameraIspGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize);
int LIBCAMERA_CameraIspSetAeOpMode(u32 nDevId, int nCh, CusAeOpMode_e eAeOpMode);
int LIBCAMERA_CameraIspSensorI2cRead(u32 nDevId, uint nCh, CusSensorI2cParam_t *ptI2cParam);
int LIBCAMERA_CameraIspSensorI2cWrite(u32 nDevId, uint nCh, CusSensorI2cParam_t *ptI2cParam);
void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn);
int LIBCAMERA_CameraIspGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus);
void LIBCAMERA_CmdqRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask);
void LIBCAMERA_CmdqRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal);
uint LIBCAMERA_CmdqRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size);
int LIBCAMERA_CmdqPollWait(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort uMask, uint u32TimeNs);
void LIBCAMERA_CmdqDelay(uint nDevId, IspCmdqIf_t *pThis, uint uTimeNs);
void LIBCAMERA_CmdqBufModeRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask);
void LIBCAMERA_CmdqBufModeRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal);
uint LIBCAMERA_CmdqBufModeRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size);
void LIBCAMERA_IspMidEarlyInit(void);
void LIBCAMERA_IspMidFinalRelease(void);

MS_S32 COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(CommonIspChData_t *pIspChData, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void COMMON_ISP_PROC_Cus3aReopenEvent(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_FrameDoneProc(void *pData, void *pParam);
void COMMON_ISP_PROC_FrameStartProc(void *pData, void *pParam);
void COMMON_ISP_PROC_SensorFrameDoneISR(void *pData, void *pDevId);
MS_BOOL COMMON_ISP_PROC_ConfigDataGen(MS_U32 uDevId, MS_U32 uChnId, MS_BOOL bEnable);
HAL_ISP_HANDLE COMMON_ISP_GetHalHnd(MS_U32 uDevId);
DRV_ISP_HANDLE COMMON_ISP_GetDrvHnd(MS_U32 uDevId);
MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID);
u32 COMMON_ISP_GetSensorFPS(MI_U32 param_1, MI_U32 *param_2);
MS_BOOL COMMON_ISP_IsFrameMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsRealtimeMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsRgbIrType(SEN_RGBIR eRgbIrId);
MS_BOOL COMMON_ISP_IsYuv(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsRotMode(IspRotationType_e eRotType);
MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId);
MS_U64 COMMON_ISP_GetSensorFrmCnt(CommonIspChData_t *pIspChData);
void COMMON_ISP_SetSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData);
MS_U32 COMMON_ISP_ChnOpenedNum(MS_U32 uDevId);
void COMMON_ISP_CmdqAddWaitEvent(MS_U32 uIspDevId, IspCmdqIrqEvent_e eIrqEvent, MS_BOOL bIsClrBeforeAdd, MS_BOOL bIsRealtimeMode);
void COMMON_ISP_MaskIspInput(MS_U32 uDevId, CommonIspChData_t *pIspChData, MS_U32 uIspPipe, MS_BOOL bMaskEn, MS_BOOL bShadowEn);
void COMMON_ISP_ApplyBypassMode(CommonIspChData_t *pIspChData, MS_U16 nDgainMode);
int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
void COMMON_ISP_WdrUpdate(CommonIspChData_t *pIspChData);
void COMMON_ISP_3dnrEnable(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
void COMMON_ISP_AckTie1Cfg(CommonIspChData_t *pIspChData, u32 nPipe, u8 u8AckTieMask);
int COMMON_ISP_FullConfig(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
int COMMON_ISP_EnableCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn);
int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int COMMON_ISP_GetIspDeviceMapByWdmaId(MS_U32 nVpeBindWdmaId, MS_U32 *pu32IspDevId);

extern IspMidSysInfo_t g_stCommonIspSysInfo;
extern MS_U32 g_u32Wdma2IspDevIdMap[12];
extern MS_S32 g_u32IspCmdqLoaclAvailableID[1];
extern IspAlgoInputHandle g_stIspAlgoInputHnd[1];
extern ChipInfo_t g_stChipInfo;

#endif
