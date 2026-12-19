#ifndef _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPIFUNC_H_
#define _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPIFUNC_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "vpuapi.h"

typedef enum
{
    AUX_BUF_TYPE_MVCOL = 0,
    AUX_BUF_TYPE_FBC_Y_OFFSET = 1,
    AUX_BUF_TYPE_FBC_C_OFFSET = 2,
} AUX_BUF_TYPE;

extern uint32 __VPU_BUSY_TIMEOUT;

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
} IMIBufferInfo;

typedef struct
{
    DecOpenInfo openInfo;
    DecInitParam InitParam;
    DecInitParam newInitParam;
    PhyAddr streamWriteAddr;
    PhyAddr streamReadAddr;
    int32 streamBufEmpty;
    int endOfStream;
    int frmDisplay;
    int DisplayIdxToClean;
    int assignDisplayIdx;
    PhyAddr streamReadAddrRegAddr;
    PhyAddr streamWriteAddrRegAddr;
    PhyAddr startOfStreamBufAddr;
    PhyAddr endOfStreamBufAddr;
    PhyAddr frmDisplayRegAddr;
    PhyAddr curPC;
    PhyAddr inBusyFlagAddr;
    int streamBufSize;
    FrameBuffer_t frameBufPool[62];
    vpuBuffer_t vpuBufFrame;
    vpuBuffer_t vpuBufWTL;
    vpuBuffer_t vpuBufPPU;
    vpuBuffer_t vpuBufMV[62];
    vpuBuffer_t vpuBufFbcYTbl[62];
    vpuBuffer_t vpuBufFbcCTbl[62];
    int chBwbFrmIndex;
    int chFbcFrmIndex;
    uint32 resChangeForInter;
    int frmAllocateExt;
    int ppuAllocateExt;
    int FrmBuffersNum;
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
    int StrideForRotat;
    int rotatorOutBufferValid;
    int InitObtainedInfo;
    int vc1BframeDisplayValid;
    int mapType;
    int tiled2LineEnFlag;
    int tiled2LineMode;
    int wtlEnFlag;
    int wtlMode;
    FormatFrmBuffer wtlFormat;
    IMIBufferInfo IMIBufferInfo;
    CacheInfo cacheInfo;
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
    uint32 PrevDecodeEndTick;
    uint32 cyclePerTick;
    uint32 productCode;
    int customDisableFlag;
} DecInfo;

typedef struct
{
    EncOpenInfo *openInfo;
    EncInitInfo InitParam;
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
    FrameBuffer_t frameBufPool[62];
    vpuBuffer_t vpuBufFrame;
    vpuBuffer_t vpuBufPPU;
    int frmAllocateExt;
    int ppuAllocateExt;
    vpuBuffer_t vbSubSampFrame;
    vpuBuffer_t vbMvcSubSampFrame;
    int FrmBuffersNum;
    int stride;
    int frameBufH;
    int rotatEnFlag;
    int mirrorEnFlag;
    MirrorDirectType mirrorDirectInfo;
    int rotatAngle;
    int InitObtainedInfo;
    int ringBufEnFlag;
    IMIBufferInfo IMIBufferInfo;
    CacheInfo cacheInfo;
    EncSubFrameSyncConfig subFrameSyncConfig;
    EncSubFrameSyncState subFrameSyncState;
    int sliceIntEnable;
    int ActivePPSIdx;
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

RetType InitInstPoolForCodec(uint32 coreIdx);

RetType AllocateCodecInfo(CodecInst *pInst);

RetType GetInstOfCodec(uint32 coreIdx, CodecInst **ppInst);

void FreeCodecInstance(CodecInst *pInst);

int DecBitstreamBufEmpty(DecInfo *pDecoderInfomation);

RetType CheckInstanceValidity(CodecInst *pInst);

int32 ConfigSecAXIWave(uint32 coreIdx, int32 codecMode, IMIBufferInfo *sa, uint32 width, uint32 height, uint32 profile, uint32 levelIdc, uint8 bCheck);

RetType UpdateFrameBufferAddr(TiledMapType mapType, FrameBuffer_t *fbArr, uint32 numOfFrameBuffers, uint32 sizeLuma, uint32 sizeChroma, int32 reserveBuf);

RetType CheckCodecInstanceEffective(EncHandle handle);

RetType CheckEncParam(EncHandle handle, EncParam *param);

RetType LockCore(uint32 coreIdx);

RetType UnlockCore(uint32 coreIdx);

RetType LockDispFlag(uint32 coreIdx);

RetType UnlockDispFlag(uint32 coreIdx);

void PendInstance(uint32 coreIdx, CodecInst *inst);

void UnpendInstance(uint32 coreIdx);

CodecInst *GetPendedInstance(uint32 coreIdx);

int32 CalcStride(uint32 width, uint32 height, FormatFrmBuffer format, uint32 cbcrInterleave, TiledMapType mapType, uint32 isVP9);

int32 CalcLumaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);

int32 CalcChromaSize(CodecInst *inst, int32 productId, int32 stride, int32 height, FormatFrmBuffer format, uint32 cbcrIntl, TiledMapType mapType, DramCfg *pDramCfg);

typedef struct
{
    uint32 prpBwRead;
    uint32 prpBwWrite;
    uint32 fbdYRead;
    uint32 fbcYWrite;
    uint32 fbdCRead;
    uint32 fbcCWrite;
    uint32 priBwRead;
    uint32 priBwWrite;
    uint32 secBwRead;
    uint32 secBwWrite;
    uint32 procBwRead;
    uint32 procBwWrite;
} VPUBWData;

typedef struct
{
    PhyAddr vlcBufBase;
    uint32 requiedVlcBufSize;
} VLCBufInfo;

typedef struct
{
    uint32 priReason;
    uint32 debugInfo0;
    uint32 debugInfo1;
} VPUDebugInfo;

RetType CalcEncCropInfo(CodecInst *instance, EncWaveParam *param, int rotMode, int srcWidth, int srcHeight);

#endif
