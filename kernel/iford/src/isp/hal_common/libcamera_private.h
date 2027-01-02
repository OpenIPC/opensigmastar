#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_PRIVATE_H_

#include "isp/mhal_vpe_isp.h"
#include "../../common/hal_common/hal_isp_cmdq_if.h"
#include "mhal_common.h"
#include "../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "drv_isp.h"
#include "drv_isp_shadow.h"
#include "drv_isrcb.h"
#include "drv_mload.h"
#include "drv_ms_isp_general.h"
#include "drv_ms_rwcfg.h"
#include "iford/hal_isp.h"
#include "iford/hal_isp_shadow.h"
#include "isp_3a_if.h"
#include "isp_utility.h"
#include "libcamera.h"
#include "mi_isp_hw_dep_datatype.h"
#include "ms_platform.h"

struct MHAL_CMDQ_CmdqInterface_s;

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
    AeOutput_t tAeOutput __attribute__((aligned(4)));
    AEDEBUG_t tAeDbg;
} __attribute__((aligned(4))) AeInfo_t;

typedef struct
{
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
    IspRotationType_e _eIspRotationType;
    u32 _u32IspRotationMaxFps;
    MS_BOOL _bIspRotationExtraEn;
    MHalVpeIspPdafMode_e eIspPdafMode;
    u32 uChWdmaPDAF;
    u32 u32PdafWidth;
    u32 u32PdafHeight;
    FrameBufferInfo_t tBufInfoPDAF;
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
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSel;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefSe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefLe;
    ISP_AWB_SOURCE_SELECT_e _eIspAwbSrcSelDefMe;
    ISP_HISTO_SOURCE_SELECT_e _eIspHistoSrcSel;
    CameraChGroup_e eSync3aGroupId;
    CameraSync3AType_e eSync3aType;
    CameraAeStatsPostProcessing_e eAeStatsPostProcessing;
    CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing;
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
    u32 u32DoAeCount;
    CameraDatagen_t tDataGen;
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
    CommonIspChData_t *_pIspChDatas[4];
    u32 _uIspCtrlFlags[4];
    u32 _uIspCus3aFlags[4];
    MS_BOOL _bIspInject3aProcs[4];
    FrameBufferInfo_t stIspCmdqBufPoolInfo;
    BufPoolHandle hIspCmdqBufPoolHnd;
    u32 u32IspCmdqBufPoolUnitSize;
    u32 u32IspCmdqBufWorkingHndIndex;
    BufHandle hIspCmdqBufWorkingHnd[2];
    u32 u32IspCmdqBufWorkingWriteIndex[2];
    MS_BOOL bIspCmdqBufWorkingDirtyStatus[2];
    u32 u32IspDbgCmdqBufRegWriteMaxNum;
    MS_BOOL bIspSuspendStatus;
    FrameBufferInfo_t stBufInfoIqBin[3];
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

extern ChipInfo_t g_stChipInfo;
extern IspAlgoInputHandle g_stIspAlgoInputHnd[1];
int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
int CameraSetEarlyAwbDone(u32 nDevId, u32 nCh, MS_CAM_EARLY_AWB_DONE_T *ptIspEarlyAwbDone);
int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
void LIBCAMERA_AddHdrRatioWorkQueue(u32 nSerialCh, CommonIspChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff);
void LIBCAMERA_CameraIspAlgo3aIqDeInit(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgo3aIqInit(CommonIspChData_t *pIspChData);
int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(u32 nVifCh, CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgoDoIq(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoIqPerFrame(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoRefreshIqGainData(CommonIspChData_t *pIspChData);
int LIBCAMERA_CameraIspApplyLastDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u32 nIqGroup);
void LIBCAMERA_IspWqAddAeOutputParam(u32 nChSerialNum, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
IspMidWorkResult_e LIBCAMERA_IspWqAddDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddIqShadow(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddSensorShutterGain(u32 nVifCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
int CameraSetAeStatsPostProcessing(u32 nDevId, int nCh, CameraAeStatsPostProcessing_e eAeStatsPostProcessing);
int CameraSetAwbStatsPostProcessing(u32 nDevId, int nCh, CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing);
void LIBCAMERA_CameraIspApplyIq(CommonIspDev_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
int LIBCAMERA_CameraIspCaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
int LIBCAMERA_CameraIspGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus);
int LIBCAMERA_CameraIspGetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAeStats(u32 nDevId, int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetAfBNR(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus);
int LIBCAMERA_CameraIspGetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspGetAfFilterSq(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfFirFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfLdg(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfPeakMode(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfPreFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspGetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAfStats(u32 nDevId, int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int LIBCAMERA_CameraIspGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfYMap(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspGetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus);
int LIBCAMERA_CameraIspGetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int LIBCAMERA_CameraIspGetDoAeCount(u32 nDevId, int nCh, MS_U32 *puDoAeCount);
int LIBCAMERA_CameraIspGetHistoStats(u32 nDevId, int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int LIBCAMERA_CameraIspGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize);
int LIBCAMERA_CameraIspGetIqSize(u32 uDevId, u32 uChnId, MS_U32 *pu32IqSize);
int LIBCAMERA_CameraIspGetRgbIrHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetVipHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter);
int LIBCAMERA_CameraIspImageStoreGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int LIBCAMERA_CameraIspRawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int LIBCAMERA_CameraIspRawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int LIBCAMERA_CameraIspSensorI2cRead(u32 nDevId, unsigned int nCh, CusSensorI2cParam_t *ptI2cParam);
int LIBCAMERA_CameraIspSensorI2cWrite(u32 nDevId, unsigned int nCh, CusSensorI2cParam_t *ptI2cParam);
int LIBCAMERA_CameraIspSetAeOpMode(u32 nDevId, int nCh, CusAeOpMode_e eAeOpMode);
int LIBCAMERA_CameraIspSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput);
int LIBCAMERA_CameraIspSetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY);
int LIBCAMERA_CameraIspSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspSetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspSetAfGMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput);
int LIBCAMERA_CameraIspSetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspSetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspSetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam);
int LIBCAMERA_CameraIspSetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int LIBCAMERA_CameraIspSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int LIBCAMERA_CameraReadIqDataToUpperLayer(u32 uDevId, u32 uChnId, void *pIqDataBufferFromUpper);
void LIBCAMERA_IspMidEarlyInit(void);
void LIBCAMERA_IspMidFinalRelease(void);
int LIBCAMERA_CameraIspSetAfFilterSq(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfPreFilter(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfYMap(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfLdg(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfBNR(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfPeakMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspSetAfFirFilter(u32 nDevId, int nCh, const void *data);

#endif
