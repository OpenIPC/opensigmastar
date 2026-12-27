#ifndef _DRV_ISP_DATATYPE_H_
#define _DRV_ISP_DATATYPE_H_

typedef struct ISP_CmdqIf_t ISP_CmdqIf_t;
typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "drv_isp_3a.h"
#include "drv_isp_ai.h"
#include "drv_isp_cmdq.h"
#include "drv_isp_ip.h"
#include "drv_isp_iq.h"
#include "drv_isp_isr.h"
#include "drv_isp_usersnr.h"
#include "drv_isp_util.h"
#include "hal_isp_ip.h"
#include "isp_3a_if.h"
#include "isp_sys_common.h"
#include "isp_sys_datatype.h"
#include "mi_ipu_datatype_aiisp.h"
#include "mi_isp_hw_dep_datatype.h"
#include "sgs_isp_general.h"

typedef enum
{
    E_ISP_RUN_STATE_NONE = 0,
    E_ISP_RUN_STATE_INIT = 1,
    E_ISP_RUN_STATE_RUNTIME = 2,
    E_ISP_RUN_STATE_UPDATE = 3,
    E_ISP_RUN_STATE_EXEC_SENSOR = 4,
    E_ISP_RUN_STATE_SET_AE = 5,
    E_ISP_RUN_STATE_SET_AWB = 6,
} ISP_RunState_e;

typedef enum
{
    E_ISP_CLOSE_STATE_NOEN = 0,
    E_ISP_CLOSE_STATE_DISABLE = 1,
    E_ISP_CLOSE_STATE_DESTROY = 2,
    E_ISP_CLOSE_STATE_MAX = 3,
} ISP_CloseState_e;

typedef enum
{
    E_ISP_YUV_ORDER_NONE = 0,
    E_ISP_YUV_ORDER_YC_UV = 1,
    E_ISP_YUV_ORDER_CY_UV = 2,
    E_ISP_YUV_ORDER_YC_VU = 3,
    E_ISP_YUV_ORDER_CY_VU = 4,
    E_ISP_YUV_ORDER_MAX = 5,
} ISP_YuvOrder_e;

typedef enum
{
    E_ISP_COLOR_SPACE_NONE = 0,
    E_ISP_COLOR_SPACE_BAYER = 1,
    E_ISP_COLOR_SPACE_YUV = 2,
    E_ISP_COLOR_SPACE_MAX = 3,
} ISP_ColorSpace_e;

typedef enum
{
    E_ISP_DUMP_BUF_TYPE_ISP_INPUT = 0,
    E_ISP_DUMP_BUF_TYPE_ISP_OUTPUT = 1,
    E_ISP_DUMP_BUF_TYPE_3DNR_REF = 2,
    E_ISP_DUMP_BUF_TYPE_3DNR_MOTION = 3,
    E_ISP_DUMP_BUF_TYPE_AIBNR_INPUT = 4,
    E_ISP_DUMP_BUF_TYPE_AIBNR_HDRMAP = 5,
    E_ISP_DUMP_BUF_TYPE_AIBNR_DENOISED = 6,
    E_ISP_DUMP_BUF_TYPE_AIBNR_IIR = 7,
    E_ISP_DUMP_BUF_TYPE_AIBNR_PARAM = 8,
    E_ISP_DUMP_BUF_TYPE_AIBNR_FOUT = 9,
    E_ISP_DUMP_BUF_TYPE_AIBNR_FUSED = 10,
    E_ISP_DUMP_BUF_TYPE_AIBNR_ROTHDR = 11,
    E_ISP_DUMP_BUF_TYPE_AIWDR_INPUT = 12,
    E_ISP_DUMP_BUF_TYPE_AIWDR_OUTPUT = 13,
    E_ISP_DUMP_BUF_TYPE_MAX = 14,
} ISP_DumpBufType_e;

typedef struct
{
    bool valid;
    bool cache;
    u32 size;
    void *virtAddr;
    ss_phys_addr_t phyAddr;
    ss_miu_addr_t miuAddr;
} ISP_LocalBufInfo_t;

typedef struct
{
    u32 chn;
    u64 frameId;
    ISP_BUF_POOL_ELM_HND staBufWorkingHnd;
    void *pStaBufRef;
    u8 staSrcHdrPipe;
    ss_miu_addr_t dnrHistWaddr;
    ss_miu_addr_t userMotAddr;
} ISP_ProcFrameInfo_t;

typedef struct
{
    bool flag;
    u32 mode;
    u32 snrPad;
} ISP_SensorSwitch_t;

typedef struct
{
    u32 bindId;
    u32 vifChnId;
    u16 fps;
    u64 curSnrFid;
    u64 lastSnrFid;
    u32 aeGainDelay;
    u32 aeShutterDelay;
    u32 aeGainCtrlNum;
    u32 aeShutterCtrlNum;
    u32 snrFlag;
    ISP_SensorSwitch_t snrSwitch;
} ISP_SensorData_t;

typedef struct
{
    ISP_HDRType_e type;
    ISP_HDRFusionType_e fusion;
    u32 exposureMask;
    s32 ringBufRatio;
    u32 ispHdrPipeNum;
    u32 snrHdrPipeNum;
    bool fbcdMode;
    bool ringMode;
    bool onlyLongMode;
    u32 bufHeight;
    u32 width;
    u32 height;
    u32 bufSize;
    u32 reqSize;
    ISP_LocalBufInfo_t bufInfo;
} ISP_HdrData_t;

typedef struct
{
    u32 level;
    u32 bnRatio;
    u32 width;
    u32 height;
    u32 pitch;
    ISP_DnrPreHistDs_e ds;
    u8 need1stFrameCnt;
    u32 histReqSize;
    u32 refReqSize;
    u32 motReqSize;
    ss_miu_addr_t histRdmaAddr[1];
    ss_miu_addr_t histWdmaAddr[1];
    ss_miu_addr_t refRdmaAddr[1];
    ss_miu_addr_t refWdmaAddr[1];
    ss_miu_addr_t motRdmaAddr[1];
    ss_miu_addr_t motWdmaAddr[1];
    ISP_LocalBufInfo_t histBufInfo;
    ISP_LocalBufInfo_t refBufInfo;
    ISP_LocalBufInfo_t motBufInfo;
    bool tnrRingMode;
    bool dnrRingMode;
    ISP_TnrRingRecord_t ringRecord[1];
    ISP_TnrRingRecord_t refRingRecord[1];
} ISP_DnrData_t;

typedef struct
{
    u16 action;
    u16 ofs_w_00;
    u16 ofs_w_01;
    u16 ofs_w_10;
    u16 ofs_w_11;
    u32 frameClkAfterRot;
    u16 sliceNumM1;
    u16 isPingPong;
    u16 miuRdCnt;
    u16 extra0;
    u16 width0;
    u16 pitch00;
    u16 pitch01;
    u32 addr00Size;
    u32 addr01Size;
    u16 extra1;
    u16 width1;
    u16 pitch10;
    u16 pitch11;
    u32 addr10Size;
    u32 addr11Size;
} ISP_RotParam_t;

typedef struct
{
    ISP_RotType_e type;
    u32 width;
    u32 height;
    u32 pitch;
    u32 reqSize;
    ss_miu_addr_t baseAddr;
    ISP_LocalBufInfo_t bufInfo;
    u16 fps;
    s32 extraBuffer;
    bool frameFlag;
    bool multiMode;
    ISP_RotParam_t param;
} ISP_RotData_t;

typedef struct
{
    bool enable;
    bool modeChange;
    u8 mode;
    u8 preMode;
    u8 targetMode;
    u8 need1stFrameCnt;
    u32 width;
    u32 height;
    u32 pitch;
    u32 reqSize;
    u32 bufNum;
    ISP_LocalBufInfo_t bufInfo;
    ISP_WdrBufferLayout_t bufLayout;
    u8 ipuChn;
    u8 frameRecord;
    bool ringMode;
    u32 aiWdrType;
    ISP_AiDesc_t aiDesc;
    ISP_CompressMode_e compressMode;
    ISP_DnrData_t *pRefDnrData;
    ss_miu_addr_t histAddrRecord[1];
    ISP_AiTensorAddr_t aiwdrTsAddr;
} ISP_WdrData_t;

typedef struct
{
    bool ready;
    u32 skip3aCount;
    u32 reqSize;
    u32 bufNum;
    ISP_LocalBufInfo_t bufInfo;
    ISP_BUF_POOL_HND bufPoolHnd;
    ISP_BUF_POOL_ELM_HND bufPoolElmWorking;
    ss_miu_addr_t curMiuAddr;
    ss_miu_addr_t oriMiuAddr;
    void *pStaVirtPre;
    void *pStaVirtAligned;
    void *staResultRef[8];
    ISP_VifStaConfig_t vifStaCfg;
} ISP_StaData_t;

typedef struct
{
    u32 widthInvFixed;
    u32 fixedPointFractation;
} ISP_InsideLdcPriv_t;

typedef struct
{
    u32 u0;
    u32 v0;
    u32 alpha;
    u32 beta;
} ISP_InsideLdcParam_t;

typedef struct
{
    ISP_InsideLdcParam_t param;
    bool enable;
    u32 width;
    u32 height;
    u32 cropLeft;
    u32 cropRight;
    void *privData;
} ISP_InsideLdcInfo_t;

typedef struct
{
    bool enable;
    ISP_InsideLdcInfo_t ldcInfo;
} ISP_LdcData_t;

typedef struct
{
    bool enable;
    bool bSwapYC;
    bool bSwapUV;
} ISP_Y2bData_t;

typedef struct
{
    u32 bufNum;
    u32 reqSize;
    void *virtBaseAddr;
    ISP_BUF_POOL_HND bufPoolHnd;
    ISP_BUF_POOL_ELM_HND bufPoolElmWorking;
    ISP_UserSnrRegInfo_t *userSnrRegInfo;
} ISP_userSnrData_t;

typedef struct
{
    u32 frmCntPeriodTotal;
    u32 frmCntDoIq;
    u32 frmCntSetShutter;
    u32 frmCntSetGain;
    u32 frmCntShadowFrameStart;
    u32 frmCntShadowFrameEnd;
    u32 frmCntDiffSnrShutter;
    u32 frmCntDiffSnrGain;
    u32 frmCntDiffIspGain;
    u32 frmCntDiffApplyIq;
} ISP_3A_FrameCountInfo_t;

typedef struct
{
    bool aeEnable;
    bool awbEnable;
    bool afEnable;
    ISP_Cus3aAeOutput_t aeOutput;
    ISP_Cus3aAwbOutput_t awbOutput;
    ISP_WindowRect_t aeRect;
    ISP_WindowRect_t awbRect;
    ISP_WindowRect_t aeRectMax;
    ISP_WindowRect_t awbRectMax;
    ISP_WindowRect_t histoRect;
    ISP_WindowRect_t afRect;
    ISP_Cus3aAeWin_t aeWin;
    ISP_Cus3aHistoWin_t histoWin;
    ISP_Cus3aAwbWin_t awbWin;
    ISP_Cus3aAfWin_t afWin;
    CusAFFilter_t afFilter;
    CusAFFilterSq_t afFilterSq;
    CusAFBNR_t afBnr;
    CusAFYParam_t afYParam;
    CusAFPreFilter_t afPreFilter;
    CusAFFirFilter_t afFirFilter;
    CusAFYMap_t afYMap;
    CusAFLdg_t afLdg;
    CusAFPeakMode_t afPeakMode;
    CusAFGMode_t afGMode;
    u8 aeSrc;
    u8 histoSrc;
    u8 awbSrc;
    u8 afSrc;
    u8 shortesetExpoIdx;
    u8 longestExpoIdx;
    u8 histoSrcHdr[2];
    u8 awbSrcHdr[2];
    u32 inWidth;
    u32 inHeight;
    u32 afterRotWidth;
    u32 afterRotHeight;
    bool resumeCus3a;
    ISP_StaRewindPath_e rewindPath;
    ISP_BayerId_e bayerFormat;
    const ISP_HdrData_t *pHdrDataRef;
    ISP_Early3aDoneInfo_t awbEarlyDoneInfo;
    ISP_Sync3aGroup_t *pRefSync3aGroup;
    ISP_AwbDone_t earlyAwbDone;
    u32 doAeCount;
} ISP_Cus3aData_t;

typedef struct
{
    u8 aeEnable;
    u8 histoEnable;
    u8 awbEnable;
    u8 afEnable;
    u8 aeSrc;
    u8 histoSrc;
    u8 awbSrc;
    u8 afSrc;
    u8 sensorPad;
    ISP_WindowRect_t aeRect;
    ISP_WindowRect_t awbRect;
    ISP_WindowRect_t aeRectMax;
    ISP_WindowRect_t awbRectMax;
    ISP_WindowRect_t histoRect;
    ISP_WindowRect_t afRect;
    ISP_Cus3aAeWin_t aeWin;
    ISP_Cus3aHistoWin_t histoWin;
    ISP_Cus3aAwbWin_t awbWin;
    ISP_Cus3aAfWin_t afWin;
    CusAFFilter_t afFilter;
    CusAFFilterSq_t afFilterSq;
    CusAFBNR_t afBnr;
    CusAFYParam_t afYParam;
    CusAFPreFilter_t afPreFilter;
    CusAFFirFilter_t afFirFilter;
    CusAFYMap_t afYMap;
    CusAFLdg_t afLdg;
    CusAFPeakMode_t afPeakMode;
    CusAFGMode_t afGMode;
} ISP_Cus3aDataToVif_t;

typedef struct
{
    ISP_CFG_BUF_HANDLE sIspCfgDbgHnd;
    u32 width;
    u32 height;
    u32 excuteActIdx;
    u32 iqActIdx;
    u32 iqActIdxBackUp;
    IqInfo_t tIq[3] __attribute__((aligned(64)));
    u32 excutePerFrmActIdx;
    u32 iqPerFrmActIdx;
    u32 iqPerFrmActIdxBackUp;
    HalIspRegShadowPerFrame_t tIqShdPerFrm[9] __attribute__((aligned(4)));
    u8 iqDirtyPerFrame[9][72];
    IQNoiseEst_t IqNE0;
    IQWDRDefog_t Defog;
    IQHDREst_t stIspIqHdr;
} __attribute__((aligned(64))) ISP_IqData_t;

typedef struct
{
    struct CamOsListHead_t dumpTask;
    char fileName[128];
    u32 fileSize;
    ISP_LocalBufInfo_t bufInfo;
} ISP_DumpTask_t;

typedef struct
{
    struct CamOsListHead_t list;
    CamOsTsem_t semlock;
    CamOsThread thread;
} ISP_DumpTaskList_t;

typedef struct
{
    u32 size;
    u32 frameSize;
    u32 lineSize;
    u32 offset;
    ss_miu_addr_t addr;
} ISP_BasicBufInfo_t;

typedef struct
{
    int chn;
    char *bufName;
    int totalNum;
    int currentNum;
    u32 startFrame;
    u64 dumpFence;
    bool oneFile;
    char filePath[128];
} ISP_DumpBufInfo_t;

typedef struct
{
    int num;
    int count;
    bool oneFile;
    bool loop;
    u32 startFrame;
    char filePath[128];
    ISP_LocalBufInfo_t buf;
} ISP_InjectBufInfo_t;

typedef struct
{
    u32 refMask;
    ISP_LocalBufInfo_t bufInfo;
    u32 lastOffset;
} ISP_AiBnrRingBuf_t;

typedef MI_IPU_AiIspRingDesc_t ISP_AiBnrRingDesc_t;

typedef ISP_AiUserConfig_t ISP_AiBnrRingUserData_t;

typedef struct
{
    ISP_AiBnrRingSegInfo_t fe;
    ISP_AiBnrRingSegInfo_t ipu;
    ISP_AiBnrRingSegInfo_t be;
    bool byPassIpu;
    bool canSwitchToLegacy;
    ISP_AiBnrRingDesc_t desc;
    ISP_AiBnrRingUserData_t userData;
    ISP_AiBnrRingBuf_t *ringBuf;
} ISP_AiBnrRingData_t;

typedef struct
{
    bool needUpdate;
    s16 userCtrlparam[64];
    s32 pregain;
    s32 postgain;
    s32 lastPostgain;
    s32 ob[3];
    ISP_AiBnrRingDebugInfo_t ringDebugInfo;
} ISP_AiBnrDebugData_t;

typedef struct
{
    u8 ipuChn;
    u8 frameRecord;
    u16 scalerRatio;
    u32 width;
    u32 height;
    ISP_AiBnrSourceType_e type;
    ISP_AiBnrBufferMethod_e bufMethod;
    ISP_LocalBufInfo_t bufInfo;
    ISP_AiBnrBufInfo_t buf[8];
    u32 reqSize;
    ISP_AiDesc_t aiDesc;
    ISP_RotData_t rotData;
    u8 need1stFrameCnt;
    bool ringMode;
    bool custParam;
    ISP_AiBnrRunMode_e hwMode;
    ISP_AiBnrRunMode_e swMode;
    ISP_AiBnrDebugData_t *debugData;
    ISP_AiBnrRingData_t ringData;
} ISP_AiBnrData_t;

typedef struct
{
    u8 frameRecord;
    bool enable;
} ISP_AiHdrData_t;

typedef struct
{
    u8 frameRecord;
} ISP_AiCiData_t;

typedef struct
{
    u32 swap2Idx : 1;
    u32 swap3Idx : 2;
    u32 swapReserve : 5;
} ISP_SwapBufIndex_t;

typedef struct
{
    bool enable;
    u32 pipe;
    u32 width;
    u32 height;
    bool yuvIn;
    u32 dataOrder;
    bool changeFlag;
} ISP_DatagenCfg_t;

typedef struct
{
    bool captureOn;
    bool isApplied;
    u16 pipeSelectMask;
    u64 rawPhyAddr[2];
} ISP_CaptureRawData_t;

typedef struct
{
    struct
    {
        s32 x;
        s32 y;
        s32 w;
        s32 h;
    } process;
    struct
    {
        s32 x;
        s32 y;
        s32 w;
        s32 h;
    } valid;
} ISP_SplitBlk_t;

typedef struct
{
    u8 enable;
    u8 curWorkSliceId;
    u8 rows;
    u8 cols;
    u8 blkNums;
    u32 overlap;
    u32 oriWidth;
    u32 oriHeight;
    ISP_SplitBlk_t *blks;
} ISP_SplitInfo_t;

typedef struct
{
    u32 reqSize;
    u32 bufNum;
    ISP_LocalBufInfo_t bufInfo;
    DrvMloadShd_t *pVirtMloadShd;
    u8 mloadFireResult;
    u8 mloadFireResultFe;
    u8 curSliceId;
} ISP_MloadData_t;

typedef struct
{
    struct CamOsListHead_t listNode;
    u32 dev;
    u32 chn;
    bool enable;
    bool configExecutePipe;
    u64 frameCount;
    u64 metaInfo;
    u32 acktieMask;
    u32 actFlag;
    u32 ctrlFlag;
    bool inject3aProc;
    bool ipuRun;
    ISP_RING_BUF_HND frameQueueHnd;
    ISP_SplitInfo_t splitInfo;
    ISP_InputMode_e inputMode;
    ISP_WorkQueue_t workQueue;
    ISP_InConfig_t inData;
    ISP_SensorData_t snrData;
    ISP_HdrData_t hdrData;
    ISP_RotData_t rotData;
    ISP_DnrData_t dnrData;
    ISP_WdrData_t wdrData;
    ISP_LdcData_t ldcData;
    ISP_Y2bData_t y2bData;
    ISP_StaData_t staData;
    ISP_Cus3aData_t cus3aData;
    ISP_IqData_t iqData __attribute__((aligned(64)));
    ISP_MloadData_t mloadData;
    ISP_3A_FrameCountInfo_t isp3aFrmCntInfo;
    ISP_MiscInfo_t ispMiscInfo;
    ISP_SwapBufIndex_t swapIdx;
    ISP_DatagenCfg_t datagenCfg;
    ISP_userSnrData_t userSnrData;
    ISP_DumpBufInfo_t **pDumpInfo;
    ISP_InjectBufInfo_t **pInjectInfo;
    ISP_AiBnrData_t aibnrData;
    ISP_AiHdrData_t aihdrData;
    ISP_AiCiData_t aiciData;
    ISP_CaptureRawData_t captureRawData;
    ISP_UserSnrRegInfo_t userSnrRegInfo;
} __attribute__((aligned(64))) ISP_ChnData_t;

typedef struct
{
    ISP_DumpBufInfo_t *pDumpBufInfo[14];
    CamOsMutex_t dumpLock;
    ISP_InjectBufInfo_t *pInjectBufInfo[14];
    CamOsMutex_t injectLock;
    int debugValue[8];
    ISP_AiBnrDebugData_t aibnrDebugData;
} ISP_ChnDebugData_t;

typedef struct
{
    ISP_BUF_POOL_HND poolHnd;
    u32 poolSize;
    ISP_LocalBufInfo_t bufInfo;
    u32 bufIndex;
    ISP_BUF_POOL_ELM_HND bufHnd[2];
    u32 writeIndex[2];
    bool dirtyStatus[2];
    u32 dbgWriteMaxNum;
} ISP_CmdqBufPoolInfo_t;

typedef struct
{
    u32 devId;
    u32 curChn;
    u32 enableChnCount;
    CamOsMutex_t devLock;
    ISP_MemAllocator_t memAlloc;
    void *halHnd;
    void *miHnd;
    ISP_ChnData_t *pChnData[8];
    u32 cus3aFlag[8];
    ISP_HwCapability_t hwCap;
    ISP_ThreadWorkPool_t threadWorkPool;
    ISP_CallBackParam_t callbackParam[8];
    ISP_CmdqMode_e cmdqMode;
    MHAL_CMDQ_CmdqInterface_t *pCurCmdqHnd;
    ISP_CmdqMode_e lastCmdqMode;
    MHAL_CMDQ_CmdqInterface_t *pLastCmdqHnd;
    MHAL_CMDQ_CmdqInterface_t *pLocalCmdqHnd;
    s32 cmdqLocalAvailableId;
    ISP_CmdqBufPoolInfo_t cmdqBufPool;
    ISP_CmdqIf_t regCmdIf;
    ISP_ApiFilter_t apiFilter;
    bool suspendStatus;
    ISP_FifoFullStatus_t fifofullStatus;
    ISP_DumpTaskList_t dumpTaskList;
    ISP_AiBnrRingBuf_t aibnrRingBuf[3];
    u16 awaitedFence;
} ISP_Device_t;

typedef struct
{
    ISP_Device_t *ispHwDev[1];
    ISP_ChnDebugData_t *pDebugData[1][8];
    bool fifofullBypass;
} ISP_Module_t;

extern ISP_Module_t *gp_ispModule;

#endif
