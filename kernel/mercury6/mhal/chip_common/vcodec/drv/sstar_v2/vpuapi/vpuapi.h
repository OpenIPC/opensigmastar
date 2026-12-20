#ifndef _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPI_H_
#define _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_VPUAPI_VPUAPI_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include <linux/types.h>

typedef enum
{
    STD_AVC = 0,
    STD_VC1 = 1,
    STD_MPEG2 = 2,
    STD_MPEG4 = 3,
    STD_H263 = 4,
    STD_DIV3 = 5,
    STD_RV = 6,
    STD_AVS = 7,
    STD_THO = 9,
    STD_VP3 = 10,
    STD_VP8 = 11,
    STD_HEVC = 12,
    STD_VP9 = 13,
    STD_AVS2 = 14,
    STD_SVAC = 15,
    STD_AV1 = 16,
    STD_MAX = 17,
} CodStd;

typedef enum
{
    GET_ENC_PIC_DONE_WRPTR = 0,
    GET_ENC_BSBUF_FULL_WRPTR = 1,
    GET_ENC_LOW_LATENCY_WRPTR = 2,
} ENC_QUERY_WRPTR_SEL;

typedef enum
{
    RETCODE_SUCCESS = 0,
    RETCODE_FAILURE = 1,
    RETCODE_INVALID_HANDLE = 2,
    RETCODE_UNKNOW_PARAM = 3,
    RETCODE_UNKNOW_COMMAND = 4,
    RETCODE_ROTATOR_OUTPUT_NOT_SET = 5,
    RETCODE_ROTATOR_NO_STRIDE = 6,
    RETCODE_FRAME_NOT_COMPLETE = 7,
    RETCODE_INVALID_FRAME_BUFFER = 8,
    RETCODE_INSUFFICIENT_FRAME_BUFFERS = 9,
    RETCODE_USELESS_STRIDE = 10,
    RETCODE_WRONG_CALL_SEQUENCE = 11,
    RETCODE_CALLED_BEFORE = 12,
    RETCODE_NOT_INITIALIZED = 13,
    RETCODE_NO_USERDATA_BUF = 14,
    RETCODE_MEMORY_ACCESS_VIOLATION = 15,
    RETCODE_VPU_RESPONSE_TIMEOUT = 16,
    RETCODE_INSUFFICIENT_RESOURCE = 17,
    RETCODE_NOT_FOUND_BITCODE_PATH = 18,
    RETCODE_NOT_SUPPORTED_FEATURE = 19,
    RETCODE_NOT_FOUND_VPU_DEVICE = 20,
    RETCODE_CP0_EXCEPTION = 21,
    RETCODE_STREAM_BUF_FULL = 22,
    RETCODE_ACCESS_VIOLATION_HW = 23,
    RETCODE_QUERY_FAILURE = 24,
    RETCODE_QUEUEING_FAILURE = 25,
    RETCODE_VPU_STILL_RUNNING = 26,
    RETCODE_REPORT_NOT_READY = 27,
    RETCODE_VLC_BUF_FULL = 28,
    RETCODE_INVALID_SFS_INSTANCE = 29,
    RETCODE_ERROR_FW_FATAL = 30,
    RETCODE_DECODE_HEADER_STREAM_EMPTY = 31,
} RetType;

typedef enum
{
    ROTATION_ENABLE = 0,
    ROTATION_DISABLE = 1,
    MIRRORING_ENABLE = 2,
    MIRRORING_DISABLE = 3,
    SET_MIRROR_DIRECTION = 4,
    SET_ROTATION_ANGLE = 5,
    SET_ROTATOR_OUTPUT = 6,
    SET_ROTATOR_STRIDE = 7,
    DEC_GET_SEQ_INFO = 8,
    DEC_SET_SPS_RBSP = 9,
    DEC_SET_PPS_RBSP = 10,
    DEC_SET_SEQ_CHANGE_MASK = 11,
    DERING_ENABLE = 12,
    DERING_DISABLE = 13,
    SET_SEC_AXI = 14,
    SET_DRAM_CONFIG = 15,
    GET_DRAM_CONFIG = 16,
    REP_USERDATA_ENABLE = 17,
    REP_USERDATA_DISABLE = 18,
    SET_ADDR_REP_USERDATA = 19,
    SET_VIRT_ADDR_REP_USERDATA = 20,
    SET_SIZE_REP_USERDATA = 21,
    SET_USERDATA_REPORT_MODE = 22,
    SET_CACHE_CONFIG = 23,
    GET_TILEDMAP_CONFIG = 24,
    SET_LOW_DELAY_CONFIG = 25,
    GET_LOW_DELAY_OUTPUT = 26,
    DEC_FRAME_DELAY_SET = 27,
    DEC_SET_WTL_FRAME_FORMAT = 28,
    DEC_GET_FIELD_PIC_TYPE = 29,
    DEC_GET_DISPLAY_OUTPUT_INFO = 30,
    DEC_ENABLE_REORDER = 31,
    DEC_DISABLE_REORDER = 32,
    DEC_SET_AVC_ERROR_CONCEAL_MODE = 33,
    DEC_FREE_FRAME_BUFFER = 34,
    DEC_GET_FRAMEBUF_INFO = 35,
    DEC_RESET_FRAMEBUF_INFO = 36,
    ENABLE_DEC_THUMBNAIL_MODE = 37,
    DEC_SET_DISPLAY_FLAG = 38,
    DEC_GET_SCALER_INFO = 39,
    DEC_SET_SCALER_INFO = 40,
    DEC_SET_TARGET_TEMPORAL_ID = 41,
    DEC_SET_BWB_CUR_FRAME_IDX = 42,
    DEC_SET_FBC_CUR_FRAME_IDX = 43,
    DEC_SET_INTER_RES_INFO_ON = 44,
    DEC_SET_INTER_RES_INFO_OFF = 45,
    DEC_FREE_FBC_TABLE_BUFFER = 46,
    DEC_FREE_MV_BUFFER = 47,
    DEC_ALLOC_FBC_Y_TABLE_BUFFER = 48,
    DEC_ALLOC_FBC_C_TABLE_BUFFER = 49,
    DEC_ALLOC_MV_BUFFER = 50,
    DEC_GET_VLC_INFO = 51,
    DEC_UPDATE_VLC_INFO = 52,
    DEC_SET_TEMPORAL_ID_MODE = 53,
    ENC_SET_PARAM = 54,
    ENC_PUT_VIDEO_HEADER = 55,
    ENC_SET_INTRA_MB_REFRESH_NUMBER = 56,
    ENC_ENABLE_HEC = 57,
    ENC_DISABLE_HEC = 58,
    ENC_SET_SLICE_INFO = 59,
    ENC_SET_GOP_NUMBER = 60,
    ENC_SET_INTRA_QP = 61,
    ENC_SET_BITRATE = 62,
    ENC_SET_FRAME_RATE = 63,
    ENC_CONFIG_SUB_FRAME_SYNC = 64,
    ENC_SET_SUB_FRAME_SYNC = 65,
    ENC_SET_PARA_CHANGE = 66,
    ENABLE_LOGGING = 67,
    DISABLE_LOGGING = 68,
    DEC_GET_QUEUE_STATUS = 69,
    ENC_GET_QUEUE_STATUS = 70,
    GET_BANDWIDTH_REPORT = 71,
    ENC_WRPTR_SEL = 72,
    SET_CYCLE_PER_TICK = 73,
    ENC_GET_SRC_BUF_FLAG = 74,
    GET_DEBUG_INFORM = 75,
    DEC_UPDATE_LINEAR_INFO = 76,
    CMD_END = 77,
} CodecCommand;

typedef enum
{
    MIRDIR_NONE = 0,
    MIRDIR_VER = 1,
    MIRDIR_HOR = 2,
    MIRDIR_HOR_VER = 3,
} MirrorDirectType;

typedef enum
{
    FORMAT_ERR = -1,
    FORMAT_420 = 0,
    FORMAT_422 = 1,
    FORMAT_224 = 2,
    FORMAT_444 = 3,
    FORMAT_400 = 4,
    FORMAT_420_P10_16BIT_MSB = 5,
    FORMAT_420_P10_16BIT_LSB = 6,
    FORMAT_420_P10_32BIT_MSB = 7,
    FORMAT_420_P10_32BIT_LSB = 8,
    FORMAT_422_P10_16BIT_MSB = 9,
    FORMAT_422_P10_16BIT_LSB = 10,
    FORMAT_422_P10_32BIT_MSB = 11,
    FORMAT_422_P10_32BIT_LSB = 12,
    FORMAT_YUYV = 13,
    FORMAT_YUYV_P10_16BIT_MSB = 14,
    FORMAT_YUYV_P10_16BIT_LSB = 15,
    FORMAT_YUYV_P10_32BIT_MSB = 16,
    FORMAT_YUYV_P10_32BIT_LSB = 17,
    FORMAT_YVYU = 18,
    FORMAT_YVYU_P10_16BIT_MSB = 19,
    FORMAT_YVYU_P10_16BIT_LSB = 20,
    FORMAT_YVYU_P10_32BIT_MSB = 21,
    FORMAT_YVYU_P10_32BIT_LSB = 22,
    FORMAT_UYVY = 23,
    FORMAT_UYVY_P10_16BIT_MSB = 24,
    FORMAT_UYVY_P10_16BIT_LSB = 25,
    FORMAT_UYVY_P10_32BIT_MSB = 26,
    FORMAT_UYVY_P10_32BIT_LSB = 27,
    FORMAT_VYUY = 28,
    FORMAT_VYUY_P10_16BIT_MSB = 29,
    FORMAT_VYUY_P10_16BIT_LSB = 30,
    FORMAT_VYUY_P10_32BIT_MSB = 31,
    FORMAT_VYUY_P10_32BIT_LSB = 32,
    FORMAT_MAX = 33,
} FormatFrmBuffer;

typedef enum
{
    PIC_TYPE_I = 0,
    PIC_TYPE_KEY = 0,
    PIC_TYPE_P = 1,
    PIC_TYPE_INTER = 1,
    PIC_TYPE_B = 2,
    PIC_TYPE_REPEAT = 2,
    PIC_TYPE_VC1_BI = 2,
    PIC_TYPE_VC1_B = 3,
    PIC_TYPE_D = 3,
    PIC_TYPE_S = 3,
    PIC_TYPE_AVS2_F = 3,
    PIC_TYPE_VC1_P_SKIP = 4,
    PIC_TYPE_MP4_P_SKIP_NOT_CODED = 4,
    PIC_TYPE_AVS2_S = 4,
    PIC_TYPE_IDR = 5,
    PIC_TYPE_AVS2_G = 5,
    PIC_TYPE_AVS2_GB = 6,
    PIC_TYPE_MAX = 7,
} PicType;

typedef enum
{
    BS_MODE_INTERRUPT = 0,
    BS_MODE_RESERVED = 1,
    BS_MODE_PIC_END = 2,
} BitStreamMode;

typedef enum
{
    SW_RESET_SAFETY = 0,
    SW_RESET_FORCE = 1,
    SW_RESET_ON_BOOT = 2,
} ModeOfSWReset;

typedef enum
{
    LINEAR_FRAME_MAP = 0,
    TILED_FRAME_V_MAP = 1,
    TILED_FRAME_H_MAP = 2,
    TILED_FIELD_V_MAP = 3,
    TILED_MIXED_V_MAP = 4,
    TILED_FRAME_MB_RASTER_MAP = 5,
    TILED_FIELD_MB_RASTER_MAP = 6,
    TILED_FRAME_NO_BANK_MAP = 7,
    TILED_FIELD_NO_BANK_MAP = 8,
    LINEAR_FIELD_MAP = 9,
    CODA_TILED_MAP_TYPE_MAX = 10,
    ARM_COMPRESSED_FRAME_MAP = 10,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_8BIT = 11,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_10BIT = 12,
    COMPRESSED_FRAME_MAP_V50_LOSSY = 13,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_8BIT = 14,
    COMPRESSED_FRAME_MAP_V50_LOSSLESS_422_10BIT = 15,
    COMPRESSED_FRAME_MAP_V50_LOSSY_422 = 16,
    COMPRESSED_FRAME_MAP = 17,
    COMPRESSED_FRAME_MAP_SVAC_SVC_BL = 18,
    COMPRESSED_FRAME_MAP_DUAL_CORE_8BIT = 19,
    COMPRESSED_FRAME_MAP_DUAL_CORE_10BIT = 20,
    TILED_MAP_TYPE_MAX = 21,
} TiledMapType;

typedef enum
{
    FB_TYPE_CODEC = 0,
    FB_TYPE_PPU = 1,
} FramebufferAllocType;

typedef struct
{
    uint32 productId;
    uint32 productNumber;
    char productName[8];
    uint32 productVersion;
    uint32 fwVersion;
    uint32 customerId;
    uint32 supportDecoders;
    uint32 supportEncoders;
    uint32 numberOfMemProtectRgns;
    uint32 maxNumVcores;
    uint32 supportWTL;
    uint32 supportTiled2Linear;
    uint32 supportTiledMap;
    uint32 supportMapTypes;
    uint32 supportLinear2Tiled;
    uint32 support128bitBus;
    uint32 supportThumbnailMode;
    uint32 supportBitstreamMode;
    uint32 supportFBCBWOptimization;
    uint32 supportGDIHW;
    uint32 supportCommandQueue;
    uint32 supportBackbone;
    uint32 supportNewTimer;
    uint32 support2AlignScaler;
    uint32 supportAVC10bitEnc;
    uint32 supportHEVC10bitEnc;
    uint32 supportEndianMask;
    uint32 framebufferCacheType;
    uint32 bitstreamBufferMargin;
    uint32 hwConfigDef0;
    uint32 hwConfigDef1;
    uint32 hwConfigFeature;
    uint32 hwConfigDate;
    uint32 hwConfigRev;
    uint32 hwConfigType;
    uint32 supportDualCore;
} VpuAttr;

typedef struct
{
    int xy2axiLumMap[32];
    int xy2axiChrMap[32];
    int xy2axiConfig;
    int xy2caMap[16];
    int xy2baMap[16];
    int xy2raMap[16];
    int rbc2axiMap[32];
    int xy2rbcConfig;
    long unsigned int tiledBaseAddr;
    int mapType;
    int productId;
    int tbSeparateMap;
    int topBotSplit;
    int tiledMap;
    int convLinear;
} TiledMapConfig;

typedef struct
{
    int rasBit;
    int casBit;
    int bankBit;
    int busBit;
    int tx16y;
    int tx16c;
} DramCfg;

typedef struct
{
    PhyAddr bufY;
    PhyAddr bufCb;
    PhyAddr bufCr;
    PhyAddr bufYBot;
    PhyAddr bufCbBot;
    PhyAddr bufCrBot;
    int cbcrInterleave;
    int nv21;
    int endian;
    int myIndex;
    TiledMapType mapType;
    int stride;
    int width;
    int height;
    int size;
    int lumaBitDepth;
    int chromaBitDepth;
    FormatFrmBuffer format;
    int sourceLBurstEn;
    int sequenceNo;
    uint32 updateFbInfo;
} FrameBuffer_t;

typedef struct
{
    int mapType;
    int cbcrInterleave;
    int nv21;
    FormatFrmBuffer format;
    int stride;
    int height;
    int size;
    int lumaBitDepth;
    int chromaBitDepth;
    int endian;
    int num;
    int type;
} FrameBufferAllocInfo;

typedef struct
{
    uint32 left;
    uint32 top;
    uint32 right;
    uint32 bottom;
} VpuRect;

typedef struct
{
    int frameWidth;
    int frameHeight;
    int picWidth;
    int picHeight;
    int picOffsetX;
    int picOffsetY;
} ThoScaleInfo;

typedef struct
{
    unsigned int hScaleFactor : 2;
    unsigned int vScaleFactor : 2;
    unsigned int picWidth : 14;
    unsigned int picHeight : 14;
} Vp8ScaleInfo;

typedef struct
{
    int enScaler;
    uint32 scaleWidth;
    uint32 scaleHeight;
} ScalerInfo;

typedef struct
{
    int lowDelayEn;
    int numRows;
} LowDelayParam;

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
        } coda9;
        struct
        {
            int useSclEnable;
            int useBitEnable;
            int useIpEnable;
            int useLfRowEnable;
            int useEncImdEnable;
            int useEncLfEnable;
            int useEncRdoEnable;
        } wave;
    } u;
} SecAxiUse;

typedef struct
{
    unsigned int BufferSize : 8;
    unsigned int PageSizeX : 4;
    unsigned int PageSizeY : 4;
    unsigned int CacheSizeX : 4;
    unsigned int CacheSizeY : 4;
    unsigned int Reserved : 8;
} CacheSizeCfg;

typedef struct
{
    struct
    {
        union
        {
            uint32 word;
            CacheSizeCfg cfg;
        } luma;
        union
        {
            uint32 word;
            CacheSizeCfg cfg;
        } chroma;
        unsigned int Bypass : 1;
        unsigned int DualConf : 1;
        unsigned int PageMerge : 2;
    } type1;
    struct
    {
        unsigned int CacheMode;
    } type2;
} CacheInfo;

typedef struct CodecInst *VpuHandle;

typedef struct CodecInst *DecHandle;

typedef struct
{
    int fixedFrameRateFlag;
    int timingInfoPresent;
    int chromaLocBotField;
    int chromaLocTopField;
    int chromaLocInfoPresent;
    int colorPrimaries;
    int colorDescPresent;
    int isExtSAR;
    int vidFullRange;
    int vidFormat;
    int vidSigTypePresent;
    int vuiParamPresent;
    int vuiPicStructPresent;
    int vuiPicStruct;
} AvcVuiInfo;

typedef struct
{
    int barLeft;
    int barRight;
    int barTop;
    int barBottom;
} MP2BarDataInfo;

typedef struct
{
    uint32 offsetNum;
    int16 horizontalOffset1;
    int16 horizontalOffset2;
    int16 horizontalOffset3;
    int16 verticalOffset1;
    int16 verticalOffset2;
    int16 verticalOffset3;
} MP2PicDispExtInfo;

typedef struct
{
    CodStd bitstreamFormat;
    PhyAddr bitstreamBuffer;
    int bitstreamBufferSize;
    int mp4DeblkEnable;
    int avcExtension;
    int mp4Class;
    int tiled2LineEnFlag;
    int tiled2LineMode;
    int wtlEnFlag;
    int wtlMode;
    int cbcrInterleave;
    int nv21;
    int cbcrOrder;
    int bwbEnable;
    EndianMode frameEndian;
    EndianMode streamEndian;
    BitStreamMode bitstreamMode;
    uint32 coreIdx;
    vpuBuffer_t vbWork;
    uint32 virtAxiID;
    uint32 bwOptimization;
    uint32 tempIdSelectMode;
    uint32 inPlaceBufferMode;
    int32 maxVerticalMV;
    uint32 customDisableFlag;
} DecOpenInfo;

typedef struct
{
    int32 picWidth;
    int32 picHeight;
    int32 fRateNumerator;
    int32 fRateDenominator;
    VpuRect picCropRect;
    int32 mp4DataPartitionEnable;
    int32 mp4ReversibleVlcEnable;
    int32 mp4ShortVideoHeader;
    int32 h263AnnexJEnable;
    int32 minFrameBufferCount;
    int32 frameBufDelay;
    int32 normalSliceSize;
    int32 worstSliceSize;
    int32 maxSubLayers;
    int32 profile;
    int32 level;
    int32 tier;
    int32 interlace;
    int32 constraint_set_flag[4];
    int32 direct8x8Flag;
    int32 vc1Psf;
    int32 isExtSAR;
    int32 maxNumRefFrmFlag;
    int32 maxNumRefFrm;
    int32 aspectRateInfo;
    int32 bitRate;
    ThoScaleInfo thoScaleInfo;
    Vp8ScaleInfo vp8ScaleInfo;
    int32 mp2LowDelay;
    int32 mp2DispVerSize;
    int32 mp2DispHorSize;
    uint32 userDataHeader;
    int32 userDataNum;
    int32 userDataSize;
    int32 userDataBufFull;
    int32 chromaFormatIDC;
    int32 lumaBitdepth;
    int32 chromaBitdepth;
    uint32 seqInitErrReason;
    int32 warnInfo;
    PhyAddr rdPtr;
    PhyAddr wrPtr;
    AvcVuiInfo avcVuiInfo;
    MP2BarDataInfo mp2BardataInfo;
    uint32 sequenceNo;
    int32 spatialSvcEnable;
    int32 spatialSvcMode;
    uint32 outputBitDepth;
} DecInitParam;

typedef enum
{
    INPLACE_MODE_OFF = 0,
    INPLACE_MODE_SHORTTERM = 1,
    INPLACE_MODE_LONGTERM = 2,
} InplaceBufMode;

typedef enum
{
    RC_MODE_INVALID = -1,
    RC_MODE_CBR = 0,
    RC_MODE_VBR = 1,
    RC_MODE_AVBR = 2,
    RC_MODE_UBR = 3,
} RcMode;

typedef struct
{
    int32 iframeSearchEnable;
    int32 skipframeMode;
    int32 selSvacLayer;
    union
    {
        int32 mp2PicFlush;
        int32 rvDbkMode;
    } DecStdParam;
    uint32 craAsBlaFlag;
    PhyAddr addrLinearBufY;
    PhyAddr addrLinearBufCb;
    PhyAddr addrLinearBufCr;
    uint32 linearLumaStride;
    uint32 scaleWidth;
    uint32 scaleHeight;
    PhyAddr addrVlcBuf;
    uint32 vlcBufSize;
    uint32 crop_x_st;
    uint32 crop_x_end;
    uint32 crop_y_st;
    uint32 crop_y_end;
    uint8 tile_mode;
    uint8 repeat_frame;
    uint8 u8IgnoreTid;
} DecParam;

typedef struct
{
    uint32 userDataHeader;
    uint32 userDataNum;
    uint32 userDataSize;
    uint32 userDataBufFull;
    uint32 activeFormat;
} DecOutputExtData;

typedef struct
{
    unsigned int showFrame : 1;
    unsigned int versionNumber : 3;
    unsigned int refIdxLast : 8;
    unsigned int refIdxAltr : 8;
    unsigned int refIdxGold : 8;
} Vp8PicInfo;

typedef struct
{
    int viewIdxDisplay;
    int viewIdxDecoded;
} MvcPicInfo;

typedef struct
{
    unsigned int exist;
    unsigned int framePackingArrangementId;
    unsigned int framePackingArrangementCancelFlag;
    unsigned int quincunxSamplingFlag;
    unsigned int spatialFlippingFlag;
    unsigned int frame0FlippedFlag;
    unsigned int fieldViewsFlag;
    unsigned int currentFrameIsFrame0Flag;
    unsigned int frame0SelfContainedFlag;
    unsigned int frame1SelfContainedFlag;
    unsigned int framePackingArrangementExtensionFlag;
    unsigned int framePackingArrangementType;
    unsigned int contentInterpretationType;
    unsigned int frame0GridPositionX;
    unsigned int frame0GridPositionY;
    unsigned int frame1GridPositionX;
    unsigned int frame1GridPositionY;
    unsigned int framePackingArrangementRepetitionPeriod;
} AvcFpaSei;

typedef struct
{
    int cpbMinus1;
    int vclHrdParamFlag;
    int nalHrdParamFlag;
} AvcHrdInfo;

typedef struct
{
    unsigned int exist;
    int recoveryFrameCnt;
    int exactMatchFlag;
    int brokenLinkFlag;
    int changingSliceGroupIdc;
} AvcRpSei;

typedef struct
{
    unsigned int exist;
    int recoveryPocCnt;
    int exactMatchFlag;
    int brokenLinkFlag;
} H265RpSei;

typedef struct
{
    int decodedPOC;
    int displayPOC;
    int temporalId;
} H265Info;

typedef struct
{
    int spatialSvcMode;
    int spatialSvcLayer;
    int temporalId;
    int spatialSvcFlag;
    int maxTemporalId;
} SvacInfo;

typedef struct
{
    int decodedPOI;
    int displayPOI;
    int temporalId;
} Avs2Info;

typedef struct
{
    int indexFrameDisplay;
    int indexFrameDisplayForTiled;
    int indexFrameDecoded;
    int indexInterFrameDecoded;
    int indexFrameDecodedForTiled;
    int nalType;
    int picType;
    int picTypeFirst;
    int numOfErrMBs;
    int numOfTotMBs;
    int numOfErrMBsInDisplay;
    int numOfTotMBsInDisplay;
    uint32 refMissingFrameFlag;
    int notSufficientSliceBuffer;
    int notSufficientPsBuffer;
    uint32 decodingSuccess;
    int interlacedFrame;
    int chunkReuseRequired;
    VpuRect rcDisplay;
    int dispPicWidth;
    int dispPicHeight;
    VpuRect rcDecoded;
    int decPicWidth;
    int decPicHeight;
    int aspectRateInfo;
    int fRateNumerator;
    int fRateDenominator;
    Vp8ScaleInfo vp8ScaleInfo;
    Vp8PicInfo vp8PicInfo;
    MvcPicInfo mvcPicInfo;
    AvcFpaSei avcFpaSei;
    AvcHrdInfo avcHrdInfo;
    AvcVuiInfo avcVuiInfo;
    H265Info h265Info;
    SvacInfo svacInfo;
    Avs2Info avs2Info;
    int decodedPOC;
    int displayPOC;
    int temporalId;
    int vc1NpfFieldInfo;
    int mp2DispVerSize;
    int mp2DispHorSize;
    int mp2NpfFieldInfo;
    MP2BarDataInfo mp2BardataInfo;
    MP2PicDispExtInfo mp2PicDispExtInfo;
    AvcRpSei avcRpSei;
    H265RpSei h265RpSei;
    int avcNpfFieldInfo;
    int avcPocPic;
    int avcPocTop;
    int avcPocBot;
    int pictureStructure;
    int topFieldFirst;
    int repeatFirstField;
    int progressiveFrame;
    int fieldSequence;
    int frameDct;
    int nalRefIdc;
    int decFrameInfo;
    int picStrPresent;
    int picTimingStruct;
    int progressiveSequence;
    int mp4TimeIncrement;
    int mp4ModuloTimeBase;
    DecOutputExtData decOutputExtData;
    int consumedByte;
    int rdPtr;
    int wrPtr;
    PhyAddr bytePosFrameStart;
    PhyAddr bytePosFrameEnd;
    FrameBuffer_t dispFrame;
    int frmDisplay;
    int sequenceChanged;
    int streamEndFlag;
    int frameCycle;
    int errorReason;
    uint32 errorReasonExt;
    int warnInfo;
    uint32 sequenceNo;
    int rvTr;
    int rvTrB;
    int indexFramePrescan;
    uint32 decHostCmdTick;
    uint32 decSeekStartTick;
    uint32 decSeekEndTick;
    uint32 decParseStartTick;
    uint32 decParseEndTick;
    uint32 decDecodeStartTick;
    uint32 decDecodeEndTick;
    uint32 decPrevDecodeEndTick;
    uint32 seekCycle;
    uint32 parseCycle;
    uint32 DecodedCycle;
    int32 ctuSize;
    int32 outputFlag;
    PhyAddr VLCOutBufBase;
    PhyAddr inplaceBufY;
    PhyAddr inplaceBufC;
    uint32 refFlags;
} DecOutputInfo;

typedef struct
{
    vpuBuffer_t vpuBufFrame;
    vpuBuffer_t vpuBufWTL;
    vpuBuffer_t vpuBufFbcYTbl[62];
    vpuBuffer_t vpuBufFbcCTbl[62];
    vpuBuffer_t vbMvCol[62];
    vpuBuffer_t vbTask;
    FrameBuffer_t framebufPool[64];
} DecGetFramebufInfo;

typedef struct
{
    uint32 instanceQueueCount;
    uint32 totalQueueCount;
} QueueStatusInfo;

typedef struct CodecInst EncInst;

typedef EncInst *EncHandle;

typedef struct
{
    int mp4DataPartitionEnable;
    int mp4ReversibleVlcEnable;
    int mp4IntraDcVlcThr;
    int mp4HecEnable;
    int mp4Verid;
} EncMp4Param;

typedef struct
{
    int h263AnnexIEnable;
    int h263AnnexJEnable;
    int h263AnnexKEnable;
    int h263AnnexTEnable;
} EncH263Param;

typedef struct
{
    int picType;
    int pocOffset;
    int picQp;
    int numRefPicL0;
    int refPocL0;
    int refPocL1;
    int temporalId;
} CustomGopPicParam;

typedef struct
{
    int customGopSize;
    CustomGopPicParam picParam[8];
} CustomGopParam;

typedef struct
{
    int roiAvgQp;
    int customRoiMapEnable;
    int customLambdaMapEnable;
    int customModeMapEnable;
    int customCoefDropEnable;
    PhyAddr addrCustomMap;
} WaveCustomMapOpt;

typedef struct
{
    uint32 vuiParamFlags;
    uint32 vuiAspectRatioIdc;
    uint32 vuiSarSize;
    uint32 vuiOverScanAppropriate;
    uint32 videoSignal;
    uint32 vuiChromaSampleLoc;
    uint32 vuiDispWinLeftRight;
    uint32 vuiDispWinTopBottom;
} HevcVuiParam;

typedef struct
{
    int profile;
    int enStillPicture;
    int level;
    int tier;
    int internalBitDepth;
    int losslessEnable;
    int constIntraPredFlag;
    int gopPresetIdx;
    int decodingRefreshType;
    int intraQP;
    int intraPeriod;
    int pframeQP;
    int confWinTop;
    int confWinBot;
    int confWinLeft;
    int confWinRight;
    int independSliceMode;
    int independSliceModeArg;
    int dependSliceMode;
    int dependSliceModeArg;
    int intraRefreshMode;
    int intraRefreshArg;
    int useRecommendEncParam;
    int scalingListEnable;
    int cuSizeMode;
    int tmvpEnable;
    int wppEnable;
    int maxNumMerge;
    int disableDeblk;
    int lfCrossSliceBoundaryEnable;
    int betaOffsetDiv2;
    int tcOffsetDiv2;
    int skipIntraTrans;
    int saoEnable;
    int intraNxNEnable;
    int bitAllocMode;
    int fixedBitRatio[8];
    int cuLevelRCEnable;
    int hvsQPEnable;
    int hvsQpScale;
    int maxDeltaQp;
    CustomGopParam gopParam;
    int roiEnable;
    uint32 numUnitsInTick;
    uint32 timeScale;
    uint32 numTicksPocDiffOne;
    int chromaCbQpOffset;
    int chromaCrQpOffset;
    int initialRcQp;
    uint32 nrYEnable;
    uint32 nrCbEnable;
    uint32 nrCrEnable;
    uint32 nrIntraWeightY;
    uint32 nrIntraWeightCb;
    uint32 nrIntraWeightCr;
    uint32 nrInterWeightY;
    uint32 nrInterWeightCb;
    uint32 nrInterWeightCr;
    uint32 nrNoiseEstEnable;
    uint32 nrNoiseSigmaY;
    uint32 nrNoiseSigmaCb;
    uint32 nrNoiseSigmaCr;
    uint32 useLongTerm;
    uint32 monochromeEnable;
    uint32 strongIntraSmoothEnable;
    uint32 weightPredEnable;
    uint32 bgDetectEnable;
    uint32 bgThrDiff;
    uint32 bgThrMeanDiff;
    uint32 bgLambdaQp;
    int bgDeltaQp;
    uint32 customLambdaEnable;
    uint32 customMDEnable;
    int pu04DeltaRate;
    int pu08DeltaRate;
    int pu16DeltaRate;
    int pu32DeltaRate;
    int pu04IntraPlanarDeltaRate;
    int pu04IntraDcDeltaRate;
    int pu04IntraAngleDeltaRate;
    int pu08IntraPlanarDeltaRate;
    int pu08IntraDcDeltaRate;
    int pu08IntraAngleDeltaRate;
    int pu16IntraPlanarDeltaRate;
    int pu16IntraDcDeltaRate;
    int pu16IntraAngleDeltaRate;
    int pu32IntraPlanarDeltaRate;
    int pu32IntraDcDeltaRate;
    int pu32IntraAngleDeltaRate;
    int cu08IntraDeltaRate;
    int cu08InterDeltaRate;
    int cu08MergeDeltaRate;
    int cu16IntraDeltaRate;
    int cu16InterDeltaRate;
    int cu16MergeDeltaRate;
    int cu32IntraDeltaRate;
    int cu32InterDeltaRate;
    int cu32MergeDeltaRate;
    int coefClearDisable;
    int minQpI;
    int maxQpI;
    int minQpP;
    int maxQpP;
    int minQpB;
    int maxQpB;
    PhyAddr customLambdaAddr;
    PhyAddr userScalingListAddr;
    int svcEnable;
    int svcMode;
    int lumaDcQpOffset;
    int chromaDcQpOffset;
    int chromaAcQpOffset;
    int rdoSkip;
    int lambdaScalingEnable;
    int transform8x8Enable;
    int avcSliceMode;
    int avcSliceArg;
    int intraMbRefreshMode;
    int intraMbRefreshArg;
    int mbLevelRcEnable;
    int entropyCodingMode;
    int s2fmeDisable;
    HevcVuiParam vuiParam;
    uint32 enReportMvHisto;
    uint32 reportMvHistoThreshold0;
    uint32 reportMvHistoThreshold1;
    uint32 reportMvHistoThreshold2;
    uint32 reportMvHistoThreshold3;
    int s2SearchCenterEnable;
    int s2SearchCenterXDiv4;
    int s2SearchCenterYDiv4;
    int s2SearchRangeXDiv4;
    int s2SearchRangeYDiv4;
} EncWaveParam;

typedef struct
{
    int constrainedIntraPredFlag;
    int disableDeblk;
    int deblkFilterOffsetAlpha;
    int deblkFilterOffsetBeta;
    int chromaQpOffset;
    int audEnable;
    int frameCroppingFlag;
    int frameCropLeft;
    int frameCropRight;
    int frameCropTop;
    int frameCropBottom;
    int level;
    int profile;
} EncAvcParam;

typedef struct
{
    int sliceMode;
    int sliceSizeMode;
    int sliceSize;
} EncSliceMode;

typedef struct
{
    uint32 subFrameSyncMode;
    uint32 subFrameSyncOn;
    uint32 subFrameSyncSrcWriteMode;
    uint32 sourceBufNumber;
    uint32 sourceBufIndexBase;
    uint32 curEncSourceIdx;
} EncSubFrameSyncConfig;

typedef struct
{
    uint32 ipuEndOfRow;
    uint32 ipuNewFrame;
    uint32 ipuCurFrameIndex;
    int ipuCurRowIdx;
} EncSubFrameSyncState;

typedef struct
{
    PhyAddr bitstreamBuffer;
    uint32 bitstreamBufferSize;
    CodStd bitstreamFormat;
    int ringBufEnFlag;
    int picWidth;
    int picHeight;
    int linear2TiledEnable;
    int linear2TiledMode;
    union
    {
        struct
        {
            uint32 frameRateInfoNum : 16;
            uint32 frameRateInfoDen : 16;
        } frameRateInfoV2;
        uint32 frameRateInfo;
    };
    uint32 u32RealtimeFps;
    int MESearchRangeX;
    int MESearchRangeY;
    int rcGopIQpOffsetEn;
    int rcGopIQpOffset;
    int MESearchRange;
    int vbvBufferSize;
    int frameSkipDisable;
    int gopSize;
    int idrInterval;
    int meBlkMode;
    EncSliceMode sliceMode;
    int intraRefreshNum;
    int ConscIntraRefreshEnable;
    int userQpMax;
    int maxIntraSize;
    int userMaxDeltaQp;
    int userMinDeltaQp;
    int userQpMin;
    int MEUseZeroPmv;
    int intraCostWeight;
    int rcIntraQp;
    int userGamma;
    int rcIntervalMode;
    int mbInterval;
    unsigned int bitRate;
    int bitRateBL;
    int rcInitDelay;
    int rcEnable;
    union
    {
        EncMp4Param mp4Param;
        EncH263Param h263Param;
        EncAvcParam avcParam;
        EncWaveParam waveParam;
    } EncStdParam;
    int cacheBypass;
    int cbcrInterleave;
    int cbcrOrder;
    int frameEndian;
    int streamEndian;
    int sourceEndian;
    int bwbEnable;
    int lineBufIntEnFlag;
    int packedFormat;
    FormatFrmBuffer srcFormat;
    FormatFrmBuffer outputFormat;
    int srcBitDepth;
    uint32 coreIdx;
    int nv21;
    uint32 virtAxiID;
    uint32 enablePTS;
    int lowLatencyMode;
    uint32 enableNonRefFbcWrite;
    int picWidthBL;
    int picHeightBL;
    int sourceBufCount;
    int streamBufCount;
    int streamBufSize;
    int subFrameSyncEnable;
    int subFrameSyncMode;
    int rcWeightFactor;
    int srcReleaseIntEnable;
    int ringBufferWrapEnable;
    uint32 encodeHrdRbspInVPS;
    uint32 encodeHrdRbspInVUI;
    uint32 hrdRbspDataSize;
    PhyAddr hrdRbspDataAddr;
    uint32 encodeVuiRbsp;
    uint32 vuiRbspDataSize;
    PhyAddr vuiRbspDataAddr;
    int enable_option;
    InplaceBufMode inPlaceBufferMode;
    int bitrateChangePosition;
    int8 s8IQpDelta;
    uint32 u32IFrmSizeThr;
    uint32 u32PFrmSizeThr;
    uint32 u32MaxIFrmSize;
    uint32 u32MaxPFrmSize;
    uint32 u32MaxIPProp;
    uint32 u32MinStillPercent;
    uint32 u32MotionSensitivity;
    uint8 u8MotionResponseLevel;
    uint8 u8MdDownSpeedRatio;
    uint8 u8StillBitrateCompensate;
    RcMode rcMode;
    uint32 reservedBufSize;
    uint8 u8GradientLevel;
    uint32 u32SliceRowCount;
} EncOpenInfo;

typedef struct
{
    int minFrameBufferCount;
    int minSrcFrameCount;
    int maxLatencyPictures;
    int seqInitErrReason;
    int warnInfo;
    uint32 vlcBufSize;
    uint32 paramBufSize;
} EncInitInfo;

typedef struct
{
    int implicitHeaderEncode;
    int encodeVCL;
    int encodeVPS;
    int encodeSPS;
    int encodePPS;
    int encodeAUD;
    int encodeEOS;
    int encodeEOB;
    int encodeVUI;
    int encodeFiller;
} EncCodeOpt;

typedef union
{
    struct
    {
        uint32 nal_enable : 1;
        uint32 reserved0 : 15;
        uint32 nal_size : 16;
    } field;
    uint32 data;
} avc_enc_sei_info_param_t;

typedef struct
{
    avc_enc_sei_info_param_t sei_data_info;
    uint32 sei_data_addr;
} avc_sei_data_in_t;

typedef struct
{
    FrameBuffer_t *sourceFrame;
    int forceIPicture;
    int skipPicture;
    uint8 enSkipCtu;
    int quantParam;
    PhyAddr picStreamBufferAddr;
    int picStreamBufferSize;
    int fieldRun;
    int forcePicQpEnable;
    int forcePicQpI;
    int forcePicQpP;
    int forcePicQpB;
    int forcePicTypeEnable;
    int forcePicType;
    int srcIdx;
    int srcEndFlag;
    EncCodeOpt codeOption;
    uint32 useCurSrcAsLongtermPic;
    uint32 useLongtermRef;
    uint32 coda9RoiEnable;
    uint32 coda9RoiPicAvgQp;
    PhyAddr roiQpMapAddr;
    uint32 nonRoiQp;
    WaveCustomMapOpt customMapOpt;
    uint32 wpPixSigmaY;
    uint32 wpPixSigmaCb;
    uint32 wpPixSigmaCr;
    uint32 wpPixMeanY;
    uint32 wpPixMeanCb;
    uint32 wpPixMeanCr;
    uint32 forceAllCtuCoefDropEnable;
    int32 userFilterLevelEnable;
    int32 lfFilterLevel;
    int32 sharpLevel;
    int32 lfRefDeltaIntra;
    int32 lfRefDeltaRef0;
    int32 lfRefDeltaRef1;
    int32 lfModeDelta;
    int32 svcLayerFlag;
    FrameBuffer_t *OffsetTblBuffer;
    uint32 qosEnable;
    uint32 qosConfig;
    uint32 qosValVcore0;
    uint32 qosValVcore1;
    uchar lowlantencyen;
    uchar vcpuHostLowLatencyEn;
    int8 s8QpOffset;
    avc_sei_data_in_t prefix_sei_in;
    avc_sei_data_in_t prefix_sei_message;
    uint16 u16RingBufHeight;
    uint16 u16RingBufStartLine;
    uchar md_percentage;
    uint16 u16Gradient;
    uint32 u32PicTargetBits;
    uint32 u32FrmSeqNum;
} EncParam;

typedef struct
{
    int enable;
    int type;
    int sz;
    PhyAddr addr;
} EncReportInfo;

typedef struct
{
    PhyAddr bitstreamBuffer;
    uint32 bitstreamSize;
    int bitstreamWrapAround;
    int picType;
    int numOfSlices;
    int reconFrameIndex;
    FrameBuffer_t reconFrame;
    int rdPtr;
    int wrPtr;
    int picSkipped;
    int numOfIntra;
    int numOfMerge;
    int numOfSkipBlock;
    int avgCtuQp;
    int encPicByte;
    int encGopPicIdx;
    int encPicPoc;
    int releaseSrcFlag;
    int encSrcIdx;
    int encNumNut;
    int encNuts;
    int encNuts1;
    int encPicCnt;
    int errorReason;
    int warnInfo;
    EncReportInfo mbInfo;
    EncReportInfo mvInfo;
    EncReportInfo sliceInfo;
    int frameCycle;
    uint32 cyclePerTick;
    uint32 encHostCmdTick;
    uint32 encPrepareStartTick;
    uint32 encPrepareEndTick;
    uint32 encProcessingStartTick;
    uint32 encProcessingEndTick;
    uint32 encEncodeStartTick;
    uint32 encEncodeEndTick;
    uint32 encVceSppHwTickLow;
    uint32 encVceSppHwTickHigh;
    uint32 prepareCycle;
    uint32 processing;
    uint32 EncodedCycle;
    uint32 picDistortionLow;
    uint32 picDistortionHigh;
    uint32 isSvcLayerEL;
    RetType result;
    int drop_cnt;
} EncOutputInfo;

typedef struct
{
    PhyAddr buf;
    int32 size;
    int32 headerType;
    uint32 zeroPaddingEnable;
} EncHeaderParam;

RetType VPU_InitWithBitcode(uint32 coreIdx, const ushort *code, uint32 size);

int32 VPU_IsInit(uint32 coreIdx);

RetType VPU_DeInit(uint32 coreIdx);

int32 VPU_WaitInterruptEx(VpuHandle handle, int timeout);

void VPU_ClearInterruptEx(VpuHandle handle, int32 intrFlag);

RetType VPU_SWReset(uint32 core, ModeOfSWReset resetMode, void *Inst);

int VPU_GetProductId(int coreIdx);

RetType VPU_GetProductInfo(uint32 coreIdx, VpuAttr *productInfo);

int VPU_GetFrameBufSize(VpuHandle handle, int coreIdx, int stride, int height, int mapType, int format, int interleave, DramCfg *pDramCfg);

RetType VPU_DecOpen(void *pWrapperCtx);

RetType VPU_DecClose(void *pmhalHandle, DecHandle handle);

RetType VPU_DecIssueSeqInit(DecHandle handle);

RetType VPU_DecCompleteSeqInit(DecHandle handle, DecInitParam *info);

RetType VPU_DecRegisterFrameBufferEx(DecHandle handle, FrameBuffer_t *bufArray, int numOfDecFbs, int numOfDisplayFbs, int stride, int height, int mapType);

RetType VPU_DecAllocateFrameBuffer(DecHandle handle, FrameBufferAllocInfo info, FrameBuffer_t *frameBuffer);

RetType VPU_DecStartOneFrame(DecHandle handle, DecParam *param);

RetType VPU_DecGetOutputInfo(DecHandle handle, DecOutputInfo *info);

RetType VPU_GiveCmdDec(DecHandle handle, CodecCommand cmd, void *args);

RetType VPU_DecGetBitstreamBuffer(DecHandle handle, PhyAddr *prdPtr, PhyAddr *pwrPtr, uint32 *size);

RetType VPU_DecUpdateBitstreamBuffer(DecHandle handle, int size);

RetType VPU_DecSetRdPtr(DecHandle handle, PhyAddr addr, int updateWrPtr);

RetType VPU_DecFrameBufferFlush(DecHandle handle, DecOutputInfo *pRemainings, uint32 *retNum);

RetType VPU_DecClrDispFlag(DecHandle handle, int idx);

RetType Vpu_GetCodecInstance(struct CodecInst **pInstance);

RetType Vpu_ReleaseCodecInstance(struct CodecInst *pInstance);

RetType VPU_EncOpen(void *pWrapperCtx);

RetType VPU_EncClose(void *pmhalHandle, EncHandle handle);

RetType VPU_EncIssueSeqInit(EncHandle handle);

RetType VPU_EncCompleteSeqInit(EncHandle handle, EncInitInfo *info);

RetType VPU_EncRegisterFrameBuffer(void *pMhalHanle, EncHandle handle, FrameBuffer_t *bufArray, int num, int stride, int height, TiledMapType mapType);

RetType VPU_EncStartOneFrame(EncHandle handle, EncParam *param);

RetType VPU_EncGetOutputInfo(EncHandle handle, EncOutputInfo *info);

RetType VPU_EncGiveCommand(EncHandle handle, CodecCommand cmd, void *args);

RetType VPU_BitstreamBufGet(EncHandle handle, PhyAddr *pReadPrt, PhyAddr *pWritePtr, int *pSize);

RetType VPU_EncUpdateNewBitstreamBuffer(EncHandle handle, PhyAddr startAddr, int size);

#endif
