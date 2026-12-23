#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPIFUNC_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPIFUNC_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"

extern uint32 g_u32VpuBusyTimeout;

typedef struct
{
    union
    {
        struct
        {
            int useBitEnable;
            int useIpEnable;
            int useDbkYEnable;
            int useDbkCEnable;
            int useOvlEnable;
            int useBtpEnable;
            PhyAddr bufBitUse;
            PhyAddr bufIpAcDcUse;
            PhyAddr bufDbkYUse;
            PhyAddr bufDbkCUse;
            PhyAddr bufOvlUse;
            PhyAddr bufBtpUse;
        } coda9;
        struct
        {
            int useIpEnable;
            int useSclEnable;
            int useLfRowEnable;
            int useBitEnable;
            PhyAddr bufIp;
            PhyAddr bufLfRow;
            PhyAddr bufBit;
            PhyAddr bufScaler;
            PhyAddr bufScalerPackedData;
            int useEncImdEnable;
            int useEncRdoEnable;
            int useEncLfEnable;
            PhyAddr bufImd;
            PhyAddr bufRdo;
            PhyAddr bufLf;
        } wave;
    } u;
    int bufSize;
    PhyAddr bufBase;
    CODEC3_ImiMode_e eImiMode;
} ImiBufferInfo;

typedef struct
{
    int s32WtPtr;
    uint32 au32FireIdx[3];
} ST_EnqueTask;

typedef struct
{
    DecOpenInfo openInfo;
    DecInitParam stInitParam;
    DecInitParam stNewInitParam;
    PhyAddr streamWriteAddr;
    PhyAddr streamReadAddr;
    int32 streamBufEmpty;
    int endOfStream;
    int frmDisplay;
    int displayIdxToClean;
    int assignDisplayIdx;
    PhyAddr streamReadAddrRegAddr;
    PhyAddr streamWriteAddrRegAddr;
    PhyAddr startOfStreamBufAddr;
    PhyAddr endOfStreamBufAddr;
    PhyAddr frmDisplayRegAddr;
    PhyAddr curPC;
    PhyAddr inBusyFlagAddr;
    int streamBufSize;
    FrameBuffer_t frameBufPool[6];
    vpuBuffer_t vpuBufFrame;
    vpuBuffer_t vpuBufWTL;
    vpuBuffer_t vpuBufPPU;
    vpuBuffer_t vpuBufMV[6];
    vpuBuffer_t vpuBufFbcYTbl[6];
    vpuBuffer_t vpuBufFbcCTbl[6];
    int chBwbFrmIndex;
    int chFbcFrmIndex;
    uint32 resChangeForInter;
    int frmAllocateExt;
    int ppuAllocateExt;
    int frmBuffersNum;
    int fbsForDecNum;
    int numFbsForWTL;
    int stride;
    int frameBufferHeight;
    int rotatEnFlag;
    int mirrorEnFlag;
    int deringEnFlag;
    MirrorDirectType mirrorDirectInfo;
    int rotationAngle;
    FrameBuffer_t rotatorOutBuffer;
    int strideForRotat;
    int rotatorOutBufferValid;
    int initObtainedInfo;
    int vc1BframeDisplayValid;
    int mapType;
    int tiled2LineEnFlag;
    int tiled2LineMode;
    int wtlEnFlag;
    int wtlMode;
    FormatFrmBuffer wtlFormat;
    ImiBufferInfo stImiBufferInfo;
    int chunkSize;
    int seqInitEscFlag;
    PhyAddr userDataBufAddr;
    vpuBuffer_t vpuBufferUserData;
    uint32 userDataEnFlag;
    int userDataBufferSize;
    int userDataOutMode;
    LowDelayParam lowDelayParam;
    int posFrameStart;
    int posFrameEnd;
    int frameDelay;
    vpuBuffer_t vbSlice;
    vpuBuffer_t vbWork;
    vpuBuffer_t vbTemp;
    vpuBuffer_t vbReport;
    vpuBuffer_t vbTask;
    vpuBuffer_t vbDumpReg;
    ST_EnqueTask stEnqueTask;
    int workBufferAllocExt;
    DecOutputInfo decOutInfo[31];
    TiledMapConfig mapCfg;
    int reorderEnable;
    uint32 avcErrorConcealMode;
    DramCfg dramCfg;
    int thumbnailMode;
    int seqChangeMask;
    int scalerEnable;
    uint32 scaleWidth;
    uint32 scaleHeight;
    int32 targetSubLayerId;
    int rdPtrValidFlag;
    int32 instanceQueueCount;
    int32 totalQueueCount;
    uint32 firstCycleCheck;
    uint32 prevDecodeEndTick;
    uint32 cyclePerTick;
    uint32 productCode;
    int customDisableFlag;
    uint8 u8RefBufInfoOutputEnable;
    uint8 u8FlushOption;
} DecInfo;

typedef struct
{
    EncOpenInfo *openInfo;
    EncInitInfo stInitParam;
    PhyAddr streamReadAddr;
    PhyAddr streamWriteAddr;
    int endOfStream;
    PhyAddr streamReadAddrReg;
    PhyAddr streamWriteAddrReg;
    PhyAddr startOfStreamBufAddr;
    PhyAddr endOfStreamBufAddr;
    PhyAddr curPC;
    PhyAddr inBusyFlagAddr;
    int streamBufSize;
    int linear2TiledEnable;
    int linear2TiledMode;
    TiledMapType mapType;
    int userMapEnable;
    FrameBuffer_t frameBufPool[6];
    vpuBuffer_t vpuBufFrame;
    vpuBuffer_t vpuBufPPU;
    int frmAllocateExt;
    int ppuAllocateExt;
    vpuBuffer_t vbSubSampFrame;
    vpuBuffer_t vbMvcSubSampFrame;
    int frmBuffersNum;
    int stride;
    int rotatEnFlag;
    int mirrorEnFlag;
    MirrorDirectType mirrorDirectInfo;
    int rotatAngle;
    int initObtainedInfo;
    int ringBufEnFlag;
    ImiBufferInfo stImiBufferInfo;
    EncSubFrameSyncConfig subFrameSyncConfig;
    EncSubFrameSyncState subFrameSyncState;
    int sliceIntEnable;
    int activePpsIdx;
    int frameIdx;
    int fieldDone;
    int lineBufIntEnFlag;
    vpuBuffer_t vbWork;
    vpuBuffer_t vbScratch;
    vpuBuffer_t vbTemp;
    vpuBuffer_t vpuBufMV;
    vpuBuffer_t vbMVBL;
    vpuBuffer_t vpuBufFbcYTbl;
    vpuBuffer_t vpuBufFbcCTbl;
    vpuBuffer_t vbFbcYTblBL;
    vpuBuffer_t vbFbcCTblBL;
    vpuBuffer_t vbSubSamBuf;
    vpuBuffer_t vbSubSamBufBL;
    vpuBuffer_t vbTask;
    vpuBuffer_t vbDumpReg;
    uint32 u32FireIdx;
    TiledMapConfig mapCfg;
    DramCfg dramCfg;
    int32 errorReasonCode;
    uint32 instanceQueueCount;
    uint32 reportQueueCount;
    uint32 encWrPtrSel;
    uint32 firstCycleCheck;
    uint32 PrevEncodeEndTick;
    uint32 cyclePerTick;
    uint32 productCode;
    uint32 vlcBufSize;
    uint32 paramBufSize;
    int32 ringBufferWrapEnable;
    PhyAddr streamBufTobeReadStartAddr;
    PhyAddr streamBufTobeReadEndAddr;
    int32 streamBufTobeReadSize;
} EncInfo;

struct CodecInst
{
    int32 inUse;
    int32 instIndex;
    int32 coreIdx;
    int32 codecMode;
    int32 codecModeAux;
    int32 productId;
    int32 logEnFlag;
    uint32 isDecoder;
    union
    {
        EncInfo encInfo;
        DecInfo decInfo;
    } *CodecInfo;
};

typedef struct CodecInst CodecInst;

RetType DrvVcodecVpuFuncInitInstPoolForCodec(uint32 u32CoreIdx);

RetType DrvVcodecVpuFuncAllocateCodecInfo(CodecInst *pstInst);

RetType DrvVcodecVpuFuncGetInstOfCodec(uint32 u32CoreIdx, CodecInst **ppstInst);

void DrvVcodecVpuFuncFreeCodecInstance(CodecInst *pstInst);

int32 DrvVcodecVpuFuncConfigSecAXIWave(uint32 u32CoreIdx, int32 s32CodecMode, ImiBufferInfo *pstIMIBuff, uint32 u32Width, uint32 u32Height, uint32 u32Profile, uint32 u32LevelIdc, uint8 bCheck);

RetType DrvVcodecVpuFuncUpdateFrameBufferAddr(TiledMapType eMapType, FrameBuffer_t *parrstFrameBuff, uint32 u32NumOfFrameBuffers, int32 s32ReserveBuf);

RetType DrvVcodecVpuFuncCheckCodecInstanceEffective(EncHandle pstEncHandle);

RetType DrvVcodecVpuFuncCheckEncParam(EncHandle pstEncHandle, EncParam *pstEncParam);

RetType DrvVcodecVpuFuncLockCore(uint32 u32CoreIdx, uint8 HwSemLockEnable);

RetType DrvVcodecVpuFuncUnlockCore(uint32 u32CoreIdx, uint8 HwSemLockDisable);

int32 DrvVcodecVpuFuncCalcLumaSize(CodecInst *pstInst, int32 s32ProductId, int32 s32Stride, int32 s32Height, FormatFrmBuffer eFormat, uint32 u32CbCrIntl, TiledMapType eMapType, DramCfg *pstDramCfg);

int32 DrvVcodecVpuFuncCalcChromaSize(CodecInst *pstInst, int32 s32ProductId, int32 s32Stride, int32 s32Height, FormatFrmBuffer eFormat, uint32 u32CbCrIntl, TiledMapType eMapType, DramCfg *pstDramCfg);

#endif
