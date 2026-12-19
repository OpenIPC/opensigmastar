#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_vdec.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/mhve_ios.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../inc/drv_codec40_common.h"
#include "../../common/inc/drv_venc_module.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../vpuapi/product.h"
#include "../../common/inc/drv_codec_module.h"
#include "../inc/drv_venc_proc.h"

#define VDEC_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VDEC_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VDEC_ERR(fmt, args...)                                       \
    do                                                               \
    {                                                                \
        if (VDEC_LOG_LEVEL >= 0)                                     \
            CamOsPrintf("[ven-e][%s] " fmt, VDEC_LOG_TAG, ##args);   \
    } while (0)

#define VDEC_WRN(fmt, args...)                                       \
    do                                                               \
    {                                                                \
        if (VDEC_LOG_LEVEL > 0)                                      \
            CamOsPrintf("[ven-w][%s] " fmt, VDEC_LOG_TAG, ##args);   \
    } while (0)

#define VDEC_KMSG(fmt, args...)                                         \
    do                                                                  \
    {                                                                   \
        if (VDEC_LOG_LEVEL > 1)                                         \
            CamOsPrintf("[ven-w][%s] " fmt, VDEC_LOG_TAG, ##args);      \
        else if (VDEC_LOG_LEVEL == 1)                                   \
            CamOsPrintf("\0017[ven-k][%s] " fmt, VDEC_LOG_TAG, ##args); \
    } while (0)

#define VDEC_INFO(fmt, args...)                                      \
    do                                                               \
    {                                                                \
        if (VDEC_LOG_LEVEL > 2)                                      \
            CamOsPrintf("[ven-i][%s] " fmt, VDEC_LOG_TAG, ##args);   \
    } while (0)

#define VDEC_DBG(fmt, args...)                                       \
    do                                                               \
    {                                                                \
        if (VDEC_LOG_LEVEL > 3)                                      \
            CamOsPrintf("[ven-d][%s] " fmt, VDEC_LOG_TAG, ##args);   \
    } while (0)

#define VDEC_CHECK_VERSION(ptr, type)                                                                         \
    ({                                                                                                        \
        MS_U32 _rval = 0;                                                                                     \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != 1)                       \
        {                                                                                                     \
            VDEC_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", (ptr)->stVerCtl.u32Size, \
                     sizeof(type), (ptr)->stVerCtl.u32Version, 1);                                            \
            _rval = 1;                                                                                        \
        }                                                                                                     \
        _rval;                                                                                                \
    })

#define VDEC_MEM_CALLOC(num, size)        \
    ({                                    \
        ven_mem_allc_release_cnt++;       \
        CamOsMemCalloc(num, size);        \
    })

#define VDEC_MEM_FREE(ptr)                \
    do                                    \
    {                                     \
        CamOsMemRelease(ptr);             \
        ven_mem_allc_release_cnt--;       \
    } while (0)

#define VDEC_SETREG16(addr, val) (*(volatile u16 *)(addr) |= (val))

#define VPU_ALIGN2(_x)    (((_x) + 0x01) & ~0x01)
#define VPU_ALIGN4(_x)    (((_x) + 0x03) & ~0x03)
#define VPU_ALIGN8(_x)    (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x)   (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x)   (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x)   (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN128(_x)  (((_x) + 0x7f) & ~0x7f)
#define VPU_ALIGN256(_x)  (((_x) + 0xff) & ~0xff)
#define VPU_ALIGN4096(_x) (((_x) + 0xfff) / 4096 * 4096)

#define WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(_w, _h) ((((_w) + 63) / 64) * (((_h) + 63) / 64) * 256 + 64)
#define WAVE5_DEC_AVC_MVCOL_BUF_SIZE(_w, _h)  ((((VPU_ALIGN256(_w) / 16) * (VPU_ALIGN16(_h) / 16)) + 16) * 80)
#define WAVE5_FBC_LUMA_TABLE_SIZE(_w, _h)     (VPU_ALIGN16(_h) * VPU_ALIGN256(_w) / 32)
#define WAVE5_FBC_CHROMA_TABLE_SIZE(_w, _h)   (VPU_ALIGN16(_h) * VPU_ALIGN256((_w) / 2) / 32)

#define MAX_REG_FRAME 62

#define W_HEVC_DEC 0x00
#define W_AVC_DEC  0x02

#define PRODUCT_ID_W_SERIES(x) ((x) >= 2 && (x) <= 7)

#define VLC_BUFFER_NUM 3
#define VLC_BUFFER_SIZE 0x1000
#define VDEC_WORK_BUF_SIZE 0x31000
#define VDEC_SHM_INST_OFFSET 0x30000

struct _performance_stati
{
    uint64 total_time[2];
    u32 total_frame[2];
    u32 av_time[2];
    CamOsTimespec_t start[2];
};

typedef struct _performance_stati performance_stati;

static inline VlcBuffer *GetFreeVlcBuffer(void);
static void SetVlcBufferState(VlcBuffer *buf, VlcBufState_e state);
static inline int32 FreeVlcBufferPool(uint32 coreIdx);
static inline int32 ReallocVlcBuffer(uint32 coreIdx, VlcBuffer *buf, uint32 size);
static inline int32 ReleaseVlcBuffer(uint32 coreIdx);
static inline int32 InitVlcBuffer(uint32 coreIdx);
static inline int32 ResetVlcBuffer(uint32 coreIdx);
static inline VlcBuffer *FindVlcBuffer(PhyAddr addr);
static inline int32 SetShmParam(MhalVdecCtx *pCtx);
static inline int32 SetUpDecoderOpenParamDefault(DecOpenInfo *pDecOP, CodStd bitFormat);
int vdec_dev_preset(MhalCodecDev *vdec_dev);
static inline DEC_INT_STATUS HandlingInterruptFlag(MhalVdecCtx *ctx);
static inline int32 DecodeHeader(MhalVdecCtx *pCtx);
static inline int32 CompleteDecodeHeader(MhalVdecCtx *pCtx);
inline MS_S32 _ErrorWarnDrv2Api(int32 ErrorWarnReason, MHAL_VDEC_DecResultStatus_e *peStatus, CodStd bitstreamFormat, MS_BOOL bErrorReason);
MS_S32 _UpdateEsbuffer(MhalVdecCtx *pCtx, MS_S32 u32EsSize);
MS_U32 _UpdateVdecDynamicSramInfo(MhalVdecCtx *pCtx, MHAL_VDEC_InOutBuf_t *pstInOutBuf);
static int32 GetDecFrameBufNum(MhalVdecCtx *pCtx);
void ReleaseDecFrameBuffer(MhalVdecCtx *pCtx, uint32 coreIndex, vpuBuffer_t *memoryArr, uint32 count);
static int32 AllocateDecFrameBuffer(MhalVdecCtx *pCtx, DecHandle decHandle, int32 compressedFbCount, int32 linearFbCount, FrameBuffer_t *retFbArray, vpuBuffer_t *retFbAddrs, uint32 *retStride);
static inline int MHAL_VDEC_AllocWorkBuf(MhalVdecCtx *pCtx);
static int MHAL_VDEC_ReleaseWorkBuf(MhalVdecCtx *pCtx);
static int MHAL_VDEC_AllocMemory(MhalVdecCtx *pCtx);
static int MHAL_VDEC_ReleaseMemory(MhalVdecCtx *pCtx);
static MS_S32 MHAL_VDEC_CheckDecodeParaValid(MhalVdecCtx *pCtx, MHAL_VDEC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_VDEC_CreateDevice(MS_U32 u32DevId, MHAL_VCODEC_DEV_HANDLE *phDev);
MS_S32 MHAL_VDEC_DestroyDevice(MHAL_VDEC_DEV_HANDLE hDev);
MS_S32 MHAL_VDEC_SetDevConfig(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam);
MS_S32 MHAL_VDEC_GetDevConfig(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam);
MS_S32 MHAL_VDEC_CreateInstance(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_ModeType_e eCodecType, MHAL_VDEC_INST_HANDLE *phInst);
MS_S32 MHAL_VDEC_DestroyInstance(MHAL_VDEC_INST_HANDLE hInst);
MS_S32 MHAL_VDEC_StreamOn(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_OpenInfo_t *pstOpenInfo);
MS_S32 MHAL_VDEC_StreamOff(MHAL_VDEC_INST_HANDLE hInst);
MS_S32 MHAL_VDEC_SeqInit(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo);
MS_S32 MHAL_VDEC_CompletSeqInit(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo);
inline MS_S32 MHAL_VDEC_SeqDeinit(MHAL_VDEC_INST_HANDLE hInst);
MS_S32 MHAL_VDEC_SeqChange(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo);
MS_S32 MHAL_VDEC_UpdateSeqChange(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_VDEC_SetBSRdPtr(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32BSRdPtr, MS_BOOL bUpdateWrPtr);
MS_S32 MHAL_VDEC_GetBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_BSBuf_t *pstBSBuf);
MS_S32 MHAL_VDEC_UpdateBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32Size);
MS_S32 MHAL_VDEC_FlushBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_BSBuf_t *pstBSBuf);
MS_S32 MHAL_VDEC_ClearDispFlag(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32BufIdx);
MS_S32 MHAL_VDEC_SetParam(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam);
MS_S32 MHAL_VDEC_GetParam(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam);
MS_S32 MHAL_VDEC_DecodeOneFrame(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_VDEC_DecodeFrameDone(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_DecResult_t *pstDecRet);
MS_S32 MHAL_VDEC_AddVlcBuffer(MHAL_VDEC_INST_HANDLE hInst);
MS_S32 MHAL_VDEC_QueryBufSize(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InternalBuf_t *pstParam);
MS_S32 MHAL_VDEC_GetEngStatus(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VCODEC_Status_t *pstParam);
MS_S32 MHAL_VDEC_DecodeAddInBuff(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_AddInBuf_t *pstAddInBuf);
MS_S32 MHAL_VDEC_DecodeCancel(MHAL_VDEC_INST_HANDLE hInst);
MS_S32 MHAL_VDEC_CheckInstanceStatus(MHAL_VDEC_INST_HANDLE hInst, MHAL_VCODEC_InstanceStatus_e *penStatus);

static const ven_tag_e ven_log_tag = VDE_LOG_TAG_MHAL_DEFAULT;

static performance_stati VdecDoneStart;

static VlcBuffer vlcBuffer[VLC_BUFFER_NUM];

static CamOsMutex_t vlcBufferLock;

static inline VlcBuffer *GetFreeVlcBuffer(void)
{
    uint32 i;
    VlcBuffer *buf = NULL;

    CamOsMutexLock(&vlcBufferLock);
    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        if (vlcBuffer[i].state == VLC_BUFFER_STATE_FREE)
        {
            buf = &vlcBuffer[i];
            buf->state = VLC_BUFFER_STATE_READY;
            break;
        }
    }
    CamOsMutexUnlock(&vlcBufferLock);

    return buf;
}

static void SetVlcBufferState(VlcBuffer *buf, VlcBufState_e state)
{
    CamOsMutexLock(&vlcBufferLock);
    if (buf->vb.size)
    {
        buf->state = state;
    }
    CamOsMutexUnlock(&vlcBufferLock);
}

static inline int32 FreeVlcBufferPool(uint32 coreIdx)
{
    uint32 i;

    CamOsMutexLock(&vlcBufferLock);
    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        if (vlcBuffer[i].vb.size)
            vlcBuffer[i].state = VLC_BUFFER_STATE_FREE;
    }
    CamOsMutexUnlock(&vlcBufferLock);

    return 1;
}

static inline int32 ReallocVlcBuffer(uint32 coreIdx, VlcBuffer *buf, uint32 size)
{
    uint32 i;

    if (buf->state != VLC_BUFFER_STATE_USING && buf->vb.size)
    {
        VDEC_ERR("<%s> The state:%d of the buffer:%p is not VLC_BUFFER_STATE_USING.\n", __FUNCTION__, buf->state,
                 (void *)buf->vb.phys_addr);
        return 0;
    }

    CamOsMutexLock(&vlcBufferLock);
    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        if (buf == &vlcBuffer[i])
        {
            vpuBuffer_t vb = {0};
            char szBufName[32] = {0};

            if (buf->vb.size)
            {
                codec3_free_dma_memory(NULL, coreIdx, &buf->vb, MMA_CODEC_TYPE_DECODE);
            }
            buf->vb.size = 0;
            buf->vb.phys_addr = 0;

            vb.size = size;
            vb.phys_addr = 0;
            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "vde_tmp", i);
            if (codec3_allocate_dma_memory(NULL, coreIdx, &vb, szBufName, MMA_CODEC_TYPE_DECODE, 0) < 0)
            {
                VDEC_ERR("<%s> Failed to allocate memory(%d)\n", __FUNCTION__, size);
                CamOsMutexUnlock(&vlcBufferLock);
                return 0;
            }
            buf->vb = vb;
            break;
        }
    }
    CamOsMutexUnlock(&vlcBufferLock);

    if (i == VLC_BUFFER_NUM)
    {
        VDEC_ERR("<%s> Not found VlcBuffer(buf:%p, addr: %p)\n", __FUNCTION__, buf, (void *)buf->vb.phys_addr);
        return 0;
    }

    return 1;
}

static inline int32 ReleaseVlcBuffer(uint32 coreIdx)
{
    uint32 i;

    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        if (vlcBuffer[i].state)
        {
            VDEC_ERR("<%s> in wrong vlc buffer state=%d\n", __FUNCTION__, vlcBuffer[i].state);
            return 0;
        }

        if (vlcBuffer[i].vb.size)
            codec3_free_dma_memory(NULL, coreIdx, &vlcBuffer[i].vb, MMA_CODEC_TYPE_DECODE);

        vlcBuffer[i].vb.size = 0;
        vlcBuffer[i].vb.phys_addr = 0;
    }

    return 1;
}

static inline int32 InitVlcBuffer(uint32 coreIdx)
{
    uint32 i;

    memset(vlcBuffer, 0, sizeof(vlcBuffer));

    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        char szBufName[32] = {0};
        vpuBuffer_t vb;

        vb.phys_addr = 0;
        vb.virt_addr = 0;
        vb.size = VLC_BUFFER_SIZE;
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "vde_tmp", i);
        if (codec3_allocate_dma_memory(NULL, coreIdx, &vb, szBufName, MMA_CODEC_TYPE_DECODE, 0) < 0)
        {
            VDEC_ERR("%s:%d fail to allocate frame buffer\n", __FUNCTION__, 324);
            codec3_free_dma_memory(NULL, coreIdx, &vb, MMA_CODEC_TYPE_DECODE);
            return 0;
        }

        vlcBuffer[i].vb = vb;
    }

    return 1;
}

static inline int32 ResetVlcBuffer(uint32 coreIdx)
{
    int32 ret;

    ret = ReleaseVlcBuffer(coreIdx);
    ret &= InitVlcBuffer(coreIdx);

    return ret;
}

static inline VlcBuffer *FindVlcBuffer(PhyAddr addr)
{
    uint32 i;
    VlcBuffer *buf = NULL;

    CamOsMutexLock(&vlcBufferLock);
    for (i = 0; i < VLC_BUFFER_NUM; i++)
    {
        if (vlcBuffer[i].vb.phys_addr == addr)
        {
            buf = &vlcBuffer[i];
            break;
        }
    }
    CamOsMutexUnlock(&vlcBufferLock);

    if (buf == NULL)
        VDEC_ERR("<%s> Not found VlcBuffer with address: %08x\n", __FUNCTION__, addr);

    return buf;
}

static inline int32 SetShmParam(MhalVdecCtx *pCtx)
{
    DecOpenInfo *pDecOP = pCtx->pDecOpenInfo;

    if (pCtx->pshm_inst_info)
    {
        pCtx->pshm_inst_info->in_param.minqp_scaling =
            (pDecOP->bitstreamFormat == STD_HEVC) ? g_mheMinqpScaling : g_mfeMinqpScaling;

        if (pCtx->pFlushCacheCb)
            pCtx->pFlushCacheCb(pCtx->pshm_inst_info, sizeof(shm_inst_t));
        else
            CamOsMemFlush(pCtx->pshm_inst_info, sizeof(shm_inst_t));
    }
    else
    {
        VDEC_ERR("%s fail", __func__);
    }

    return 0;
}

static inline int32 SetUpDecoderOpenParamDefault(DecOpenInfo *pDecOP, CodStd bitFormat)
{
    if (pDecOP == NULL)
        return 0;

    pDecOP->bitstreamFormat = bitFormat;
    pDecOP->bitstreamBuffer = 0;
    pDecOP->bitstreamBufferSize = 0;
    pDecOP->coreIdx = 0;
    pDecOP->bitstreamMode = BS_MODE_PIC_END;
    pDecOP->wtlEnFlag = 1;
    pDecOP->wtlMode = 1;
    pDecOP->cbcrInterleave = 1;
    pDecOP->nv21 = 0;
    pDecOP->cbcrOrder = 0;
    pDecOP->bwbEnable = 0;
    pDecOP->frameEndian = 16;
    pDecOP->streamEndian = 16;
    pDecOP->bwOptimization = 0;
    pDecOP->inPlaceBufferMode = 0;
    pDecOP->maxVerticalMV = 256;
    pDecOP->customDisableFlag = 0;

    return 1;
}

int vdec_dev_preset(MhalCodecDev *vdec_dev)
{
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (_UpdateMaxResAndSramSize(pcodec3_device, 1))
    {
        VDEC_ERR("%s:%d _UpdateMaxResAndSramSize error.\n", __FUNCTION__, 407);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    return 0;
}

static inline DEC_INT_STATUS HandlingInterruptFlag(MhalVdecCtx *ctx)
{
    CamOsMsSleep(100);

    return DEC_INT_STATUS_NONE;
}

static inline int32 DecodeHeader(MhalVdecCtx *pCtx)
{
    DecHandle handle = pCtx->pHandle;
    RetType ret;
    PhyAddr rdPtr = 0;
    PhyAddr wrPtr = 0;
    uint32 room = 0;

    VDEC_DBG(
        "%s:%d u8CtxId %d, InputSize: %#X, VA=0x%x rdPtr=0x%x wrPtr=0x%x room=0x%x Nalu Header: %#04x %#04x %#04x %#04x "
        "%#04x %#04x.\n",
        __FUNCTION__, 488, pCtx->u8CtxId, pCtx->u32BSBufSize, pCtx->u32BSBufVirAddr, rdPtr, wrPtr, room,
        ((MS_U8 *)pCtx->u32BSBufVirAddr)[0], ((MS_U8 *)pCtx->u32BSBufVirAddr)[1], ((MS_U8 *)pCtx->u32BSBufVirAddr)[2],
        ((MS_U8 *)pCtx->u32BSBufVirAddr)[3], ((MS_U8 *)pCtx->u32BSBufVirAddr)[4], ((MS_U8 *)pCtx->u32BSBufVirAddr)[5]);

    if (pCtx->stateDoing == 0)
    {
        ret = VPU_DecIssueSeqInit(handle);
        if (ret != RETCODE_SUCCESS)
        {
            if (ret != RETCODE_QUEUEING_FAILURE)
            {
                VDEC_ERR("%s:%d chn=%d Failed to VPU_DecIssueSeqInit() ret(%d)\n", __FUNCTION__, 504, pCtx->u8CtxId,
                         ret);
                return 2;
            }

            VDEC_KMSG("%s:%d chn=%d VPU_DecIssueSeqInit enqueue fail, ret(%d)\n", __FUNCTION__, 508, pCtx->u8CtxId,
                      ret);
            return 4;
        }
    }
    else
    {
        VDEC_ERR("%s:%d chn=%d DecodeHeader has been doing before:%d\n", __FUNCTION__, 513, pCtx->u8CtxId,
                 pCtx->stateDoing);
        return 3;
    }

    pCtx->stateDoing = 1;

    return 0;
}

static inline int32 CompleteDecodeHeader(MhalVdecCtx *pCtx)
{
    DecHandle handle = pCtx->pHandle;
    RetType ret;
    DecInitParam *initialInfo = &pCtx->initialInfo;
    SecAxiUse secAxiUse;

    ret = VPU_DecCompleteSeqInit(handle, initialInfo);

    if (ret != RETCODE_SUCCESS)
    {
        if (initialInfo->seqInitErrReason != 0x5000 && initialInfo->seqInitErrReason != 0x5001)
            VDEC_ERR("%s:%d chn=%d FAILED TO DEC_PIC_HDR: ret(%d), SEQERR(%08x)\n", __FUNCTION__, 532, pCtx->u8CtxId,
                     ret, initialInfo->seqInitErrReason);
        else
            VDEC_KMSG("%s:%d chn=%d DEC_PIC_HDR not found sps or not found vcl: ret(%d), SEQERR(%08x)\n", __FUNCTION__,
                      534, pCtx->u8CtxId, ret, initialInfo->seqInitErrReason);
        pCtx->stateDoing = 0;
        return initialInfo->seqInitErrReason;
    }

    VDEC_INFO("INSTANCE#%d min fb count: %d\n", handle->instIndex, initialInfo->minFrameBufferCount);

    if (pCtx->pDecOpenInfo->wtlEnFlag == 1)
    {
        VPU_GiveCmdDec(handle, DEC_SET_WTL_FRAME_FORMAT, &pCtx->wtlFormat);
    }

    secAxiUse.u.wave.useIpEnable = 1;
    secAxiUse.u.wave.useLfRowEnable = 1;
    secAxiUse.u.wave.useBitEnable = 1;
    secAxiUse.u.wave.useSclEnable = 1;
    VPU_GiveCmdDec(handle, SET_SEC_AXI, &secAxiUse);

    if (pCtx->pDecOpenInfo->customDisableFlag == 1)
    {
        if (pCtx->enableScaler == 1)
        {
            ScalerInfo sclInfo;

            sclInfo.scaleWidth = pCtx->scaleWidth;
            sclInfo.scaleHeight = pCtx->scaleHeight;
            sclInfo.enScaler = pCtx->enableScaler;
            if (VPU_GiveCmdDec(handle, DEC_SET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS)
            {
                VDEC_ERR("chn=%d Failed to VPU_GiveCmdDec(DEC_SET_SCALER_INFO)\n", pCtx->u8CtxId);
                return 4;
            }
        }
    }

    pCtx->stateDoing = 0;
    return 0;
}

inline MS_S32 _ErrorWarnDrv2Api(int32 ErrorWarnReason, MHAL_VDEC_DecResultStatus_e *peStatus, CodStd bitstreamFormat,
                                MS_BOOL bErrorReason)
{
    if (bErrorReason)
    {
        switch (ErrorWarnReason)
        {
            case 0x5000:
                *peStatus = E_MHAL_VDEC_Result_ERROR_INIT_SEQ_SPS_NOT_FOUND;
                break;
            case 0x5001:
                *peStatus = E_MHAL_VDEC_Result_ERROR_DEC_PIC_VCL_NOT_FOUND;
                break;
            case 0x5002:
                *peStatus = E_MHAL_VDEC_Result_ERROR_NO_VALID_SLICE_IN_AU;
                break;
            case 0x500f:
                *peStatus = E_MHAL_VDEC_Result_ERROR_INPLACE_V;
                break;
            case 0x20000:
                *peStatus = E_MHAL_VDEC_Result_ERROR_TIMEOUT;
                break;
            case 0x80000:
                *peStatus = E_MHAL_VDEC_Result_ERROR_TIMEOUT_VCPU;
                break;
            case 0x4004:
            case 0x4005:
                *peStatus = E_MHAL_VDEC_Result_ERROR_OVER_MULTISLICE_NUM;
                break;
            default:
                *peStatus = E_MHAL_VDEC_Result_ERROR_OTHER;
                break;
        }
    }
    else
    {
        *peStatus = E_MHAL_VDEC_Result_SUCCESS;
        if (ErrorWarnReason & 0x10000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_INIT_SEQ_VCL_NOT_FOUND;
        if (ErrorWarnReason & 0x20000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_MISSING_REFERENCE_PICTURE;
        if (ErrorWarnReason & 0x40000)
            *peStatus |= (bitstreamFormat == STD_HEVC) ? E_MHAL_VDEC_Result_WARN_WRONG_TEMPORAL_ID
                                                       : E_MHAL_VDEC_Result_WARN_WRONG_FRAME_NUM;
        if (ErrorWarnReason & 0x80000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_ERROR_PICTURE_IS_REFERENCED;
        if (ErrorWarnReason & 0x100000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_OVER_PROFILE;
        if (ErrorWarnReason & 0x200000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_OVER_LEVEL;
        if (ErrorWarnReason & 0x400000)
            *peStatus |= E_MHAL_VDEC_Result_WARN_REFERENCE_FRAME_CNT_OVERFLOW;
    }

    return 0;
}

MS_S32 _UpdateEsbuffer(MhalVdecCtx *pCtx, MS_S32 u32EsSize)
{
    RetType eVpuRet;
    PhyAddr rdPtr = 0;
    PhyAddr wrPtr = 0;
    MS_U32 size = 0;

    eVpuRet = VPU_DecGetBitstreamBuffer(pCtx->pHandle, &rdPtr, &wrPtr, &size);
    if (eVpuRet != RETCODE_SUCCESS)
    {
        VDEC_ERR("Chn %d get bitstream buffer failed, ret: 0x%08x.\n", pCtx->u8CtxId, eVpuRet);
        return 1;
    }

    VDEC_DBG("rdPtr=0x%x wrPtr=0x%x size=0x%x.\n", rdPtr, wrPtr, size);
    VDEC_DBG("[%s %d] pCtx->bitstreamBuffer=0x%x,0x%x u32BitstreamKernelVa=0x%x u32EsSize=0x%x.\n", __FUNCTION__, 640,
             pCtx->u64BSBufPhyAddr, pCtx->u32BSBufSize, pCtx->u32BSBufVirAddr, u32EsSize);
    VDEC_DBG("u8CtxId %d, InputSize: %#X, Nalu Header: %#04x %#04x %#04x %#04x %#04x.\n", pCtx->u8CtxId,
             pCtx->u32BSBufSize,
             ((MS_U8 *)(pCtx->u32BSBufVirAddr + (wrPtr - (MS_U32)pCtx->u64BSBufPhyAddr)))[0],
             ((MS_U8 *)(pCtx->u32BSBufVirAddr + (wrPtr - (MS_U32)pCtx->u64BSBufPhyAddr)))[1],
             ((MS_U8 *)(pCtx->u32BSBufVirAddr + (wrPtr - (MS_U32)pCtx->u64BSBufPhyAddr)))[2],
             ((MS_U8 *)(pCtx->u32BSBufVirAddr + (wrPtr - (MS_U32)pCtx->u64BSBufPhyAddr)))[3],
             ((MS_U8 *)(pCtx->u32BSBufVirAddr + (wrPtr - (MS_U32)pCtx->u64BSBufPhyAddr)))[4]);

    if ((MS_U32)u32EsSize > size)
    {
        VDEC_ERR("%s:%d u32EsSize(0x%x) is bigger than room size(0x%x).\n", __FUNCTION__, 651, u32EsSize, size);
        return 1;
    }

    eVpuRet = VPU_DecUpdateBitstreamBuffer(pCtx->pHandle, u32EsSize);
    if (eVpuRet != RETCODE_SUCCESS)
    {
        VDEC_ERR("Chn %d update bitstream buffer failed, ret: 0x%08x.\n", pCtx->u8CtxId, eVpuRet);
        return 1;
    }

    return 0;
}

MS_U32 _UpdateVdecDynamicSramInfo(MhalVdecCtx *pCtx, MHAL_VDEC_InOutBuf_t *pstInOutBuf)
{
    CodecInst *pInstance = pCtx->pHandle;
    DecInfo *pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    codec3_info_t *pstCodec3Device = codec3_get_device_info(0);

    if (pstInOutBuf->stImiInfo.eImiMode == E_MHAL_VCODEC_IMI_MODE_DYNAMIC)
    {
        SecAxiUse stSecAxiUse;

        if (pstInOutBuf->stImiInfo.stImiBuffer.u32Size < pstCodec3Device->u32VdecMaxSramSize)
        {
            VDEC_ERR("%s:%d error sram addr=0x%llx, size=0x%x max size=0x%x,0x%x.\n", __FUNCTION__, 681,
                     pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress, pstInOutBuf->stImiInfo.stImiBuffer.u32Size,
                     pstCodec3Device->u32VdecMaxSramSize,
                     _CalculateMaxVdecSramSize(pCtx->pHandle->CodecInfo->decInfo.InitParam.picWidth));
            return E_MHAL_ERR_BADADDR;
        }

        stSecAxiUse.u.wave.useIpEnable = 1;
        stSecAxiUse.u.wave.useLfRowEnable = 1;
        stSecAxiUse.u.wave.useSclEnable = 1;
        stSecAxiUse.u.wave.useBitEnable = 1;
        VPU_GiveCmdDec(pCtx->pHandle, SET_SEC_AXI, &stSecAxiUse);

        pDecoderInfomation->IMIBufferInfo.eImiMode = E_CODEC3_IMI_MODE_DYNAMIC;
        pDecoderInfomation->IMIBufferInfo.bufBase = (PhyAddr)pstInOutBuf->stImiInfo.stImiBuffer.u64phyAddress;
        pDecoderInfomation->IMIBufferInfo.bufSize = pstInOutBuf->stImiInfo.stImiBuffer.u32Size;
    }
    else
    {
        VDEC_ERR("%s:%d not support eImiMode=%d.\n", __FUNCTION__, 698, pstInOutBuf->stImiInfo.eImiMode);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

static int32 GetDecFrameBufNum(MhalVdecCtx *pCtx)
{
    if (pCtx->pDecOpenInfo->inPlaceBufferMode)
    {
        pCtx->fbCount.compressedNum = pCtx->pDecOpenInfo->inPlaceBufferMode;
        if (pCtx->pDecOpenInfo->inPlaceBufferMode + 1 < pCtx->initialInfo.minFrameBufferCount)
        {
            VDEC_WRN("Chn %d inplace mode(%d) but minFrameBufferCount(%d), decoder may not work well.\n",
                     pCtx->u8CtxId, pCtx->pDecOpenInfo->inPlaceBufferMode, pCtx->initialInfo.minFrameBufferCount);
        }
    }
    else if (pCtx->maxRefNum)
    {
        pCtx->fbCount.compressedNum = (pCtx->maxRefNum + 1 > pCtx->initialInfo.minFrameBufferCount)
                                          ? pCtx->initialInfo.minFrameBufferCount
                                          : pCtx->maxRefNum + 1;
    }
    else
    {
        pCtx->fbCount.compressedNum = pCtx->initialInfo.minFrameBufferCount;
    }

    if (pCtx->pDecOpenInfo->wtlEnFlag == 1 && pCtx->pDecOpenInfo->customDisableFlag)
        pCtx->fbCount.linearNum = pCtx->initialInfo.frameBufDelay + 4;
    else
        pCtx->fbCount.linearNum = 0;

    return 1;
}

void ReleaseDecFrameBuffer(MhalVdecCtx *pCtx, uint32 coreIndex, vpuBuffer_t *memoryArr, uint32 count)
{
    uint32 idx;

    for (idx = 0; idx < count; idx++)
    {
        if (memoryArr[idx].size)
            codec3_free_dma_memory(pCtx, coreIndex, &memoryArr[idx], MMA_CODEC_TYPE_DECODE);
    }
}

static int32 AllocateDecFrameBuffer(MhalVdecCtx *pCtx, DecHandle decHandle, int32 compressedFbCount,
                                    int32 linearFbCount, FrameBuffer_t *retFbArray, vpuBuffer_t *retFbAddrs,
                                    uint32 *retStride)
{
    uint32 framebufSize;
    uint32 totalFbCount, linearFbStartIdx;
    uint32 coreIndex = decHandle->coreIdx;
    uint32 idx;
    FormatFrmBuffer format;
    DecInitParam seqInfo;
    FrameBufferAllocInfo fbAllocInfo;
    RetType ret;
    vpuBuffer_t *pvb;
    int32 framebufStride;
    int32 framebufHeight;
    uint32 productId;
    int height;
    int maxV;
    DecOpenInfo *pDecOP = pCtx->pDecOpenInfo;

    format = pCtx->wtlFormat;
    productId = decHandle->productId;

    VPU_GiveCmdDec(decHandle, DEC_GET_SEQ_INFO, &seqInfo);
    height = seqInfo.picHeight;

    if (pDecOP->maxVerticalMV > height)
    {
        VDEC_WRN("maxVerticalMV %d exceed pic height %d, force maxVerticalMV to height\n", pDecOP->maxVerticalMV,
                 height);
        pDecOP->maxVerticalMV = height;
    }
    maxV = pDecOP->maxVerticalMV;
    if (pDecOP->inPlaceBufferMode)
        height = seqInfo.picHeight + VPU_ALIGN4(maxV + 8);

    totalFbCount = compressedFbCount + linearFbCount;
    linearFbStartIdx = compressedFbCount;

    if (PRODUCT_ID_W_SERIES(productId))
        format = (seqInfo.lumaBitdepth > 8 || seqInfo.chromaBitdepth > 8) ? FORMAT_420_P10_16BIT_LSB : FORMAT_420;

    *retStride = VPU_ALIGN32(seqInfo.picWidth);
    framebufStride = CalcStride(seqInfo.picWidth, height, format, pDecOP->cbcrInterleave, COMPRESSED_FRAME_MAP, 0);
    framebufHeight = VPU_ALIGN32(height);
    framebufSize = VPU_ALIGN4096(VPU_GetFrameBufSize(decHandle, decHandle->coreIdx, framebufStride, framebufHeight,
                                                     COMPRESSED_FRAME_MAP, format, pDecOP->cbcrInterleave, NULL));

    memset(&fbAllocInfo, 0x00, sizeof(fbAllocInfo));
    memset(retFbArray, 0x00, sizeof(FrameBuffer_t) * totalFbCount);
    fbAllocInfo.format = format;
    fbAllocInfo.cbcrInterleave = pDecOP->cbcrInterleave;
    fbAllocInfo.mapType = COMPRESSED_FRAME_MAP;
    fbAllocInfo.stride = framebufStride;
    fbAllocInfo.height = framebufHeight;
    fbAllocInfo.size = framebufSize;
    fbAllocInfo.lumaBitDepth = seqInfo.lumaBitdepth;
    fbAllocInfo.chromaBitDepth = seqInfo.chromaBitdepth;
    fbAllocInfo.num = compressedFbCount;
    fbAllocInfo.endian = 16;

    memset(retFbAddrs, 0x00, sizeof(vpuBuffer_t) * totalFbCount);
    VDEC_INFO("ALLOC MEM - FB compressedFbCount:%d linearFbCount:%d\n", compressedFbCount, linearFbCount);
    for (idx = 0; idx < compressedFbCount; idx++)
    {
        char szBufName[32] = {0};

        pvb = &retFbAddrs[idx];
        pvb->size = framebufSize;
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "vde_rec", idx, pCtx->u8CtxId);
        if (codec3_allocate_dma_memory(pCtx, coreIndex, pvb, szBufName, MMA_CODEC_TYPE_DECODE, 0) < 0)
        {
            VDEC_ERR("%s:%d fail to allocate frame buffer\n", __FUNCTION__, 827);
            goto ERR_FREE;
        }
        retFbArray[idx].bufY = pvb->phys_addr;
        retFbArray[idx].bufCb = (PhyAddr)-1;
        retFbArray[idx].bufCr = (PhyAddr)-1;
        retFbArray[idx].updateFbInfo = 1;
        retFbArray[idx].size = framebufSize;
        retFbArray[idx].width = seqInfo.picWidth;
    }

    if (compressedFbCount)
    {
        if ((ret = VPU_DecAllocateFrameBuffer(decHandle, fbAllocInfo, retFbArray)) != RETCODE_SUCCESS)
        {
            VDEC_ERR("%s:%d failed to VPU_DecAllocateFrameBuffer(), ret(%d)\n", __FUNCTION__, 841, ret);
            goto ERR_FREE;
        }
    }

    if (pDecOP->wtlEnFlag == 1 || linearFbCount)
    {
        size_t linearStride;
        size_t picWidth;
        size_t picHeight;
        size_t fbHeight;
        uint32 mapType = LINEAR_FRAME_MAP;
        FormatFrmBuffer outFormat;

        outFormat = pCtx->wtlFormat;
        picWidth = seqInfo.picWidth;
        picHeight = seqInfo.picHeight;
        fbHeight = picHeight;

        if (pCtx->enableScaler)
        {
            ScalerInfo sclInfo;

            VPU_GiveCmdDec(decHandle, DEC_GET_SCALER_INFO, &sclInfo);
            if (sclInfo.enScaler == 1)
            {
                picWidth = sclInfo.scaleWidth;
                picHeight = sclInfo.scaleHeight;
                if (pDecOP->bitstreamFormat == STD_VP9)
                    fbHeight = VPU_ALIGN64(picHeight);
                else
                    fbHeight = VPU_ALIGN2(picHeight);
            }
        }

        if (pDecOP->bitstreamFormat == STD_VP9)
            linearStride = CalcStride(VPU_ALIGN64(picWidth), picHeight, outFormat, pDecOP->cbcrInterleave,
                                      (TiledMapType)mapType, 1);
        else
            linearStride =
                CalcStride(picWidth, picHeight, outFormat, pDecOP->cbcrInterleave, (TiledMapType)mapType, 0);

        framebufSize = VPU_ALIGN4096(VPU_GetFrameBufSize(decHandle, coreIndex, linearStride, fbHeight, mapType,
                                                         outFormat, pDecOP->cbcrInterleave, NULL));

        for (idx = linearFbStartIdx; idx < totalFbCount; idx++)
        {
            char szBufName[32] = {0};

            pvb = &retFbAddrs[idx];
            pvb->size = framebufSize;
            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "vde_disp", idx);
            if (codec3_allocate_dma_memory(pCtx, coreIndex, pvb, szBufName, MMA_CODEC_TYPE_DECODE, 0) < 0)
            {
                VDEC_ERR("%s:%d fail to allocate frame buffer\n", __FUNCTION__, 887);
                goto ERR_FREE;
            }
            retFbArray[idx].bufY = pvb->phys_addr;
            retFbArray[idx].bufCb = (PhyAddr)-1;
            retFbArray[idx].bufCr = (PhyAddr)-1;
            retFbArray[idx].updateFbInfo = 1;
            retFbArray[idx].size = framebufSize;
            retFbArray[idx].width = picWidth;
        }

        fbAllocInfo.nv21 = pDecOP->nv21;
        fbAllocInfo.format = outFormat;
        fbAllocInfo.num = linearFbCount;
        fbAllocInfo.mapType = mapType;
        fbAllocInfo.stride = linearStride;
        fbAllocInfo.height = fbHeight;
        ret = VPU_DecAllocateFrameBuffer(decHandle, fbAllocInfo, &retFbArray[linearFbStartIdx]);
        if (ret != RETCODE_SUCCESS)
        {
            VDEC_ERR("%s:%d failed to VPU_DecAllocateFrameBuffer() ret:%d\n", __FUNCTION__, 907, ret);
            goto ERR_FREE;
        }
    }

    return 1;

ERR_FREE:
    ReleaseDecFrameBuffer(pCtx, coreIndex, retFbAddrs, totalFbCount);
    return 0;
}

static inline int MHAL_VDEC_AllocWorkBuf(MhalVdecCtx *pCtx)
{
    int s32Ret = 0;
    CodecInst *pInstance = pCtx->pHandle;
    DecInfo *pDecInfo = &pInstance->CodecInfo->decInfo;
    char szBufName[64] = {0};
    MhalVcodecAttr *pVcodecAttr;

    pVcodecAttr = GetMhalVcodecAttr();

    pDecInfo->vbWork.size = VDEC_WORK_BUF_SIZE;
    CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d", "vde_work", pCtx->u8CtxId);
    if (pVcodecAttr->bMiuProtectHeapValid
        && !_codec3_allocate_MMA_alloc(NULL, &pDecInfo->vbWork, pVcodecAttr->u8MMAHeapName, szBufName, 1,
                                       MMA_CODEC_TYPE_DECODE))
    {
        pCtx->pshm_inst_info = (shm_inst_t *)(pDecInfo->vbWork.virt_addr + VDEC_SHM_INST_OFFSET);
        pCtx->bMiuProtectBufFlag = 1;
        VDEC_INFO("%s:%d miu protect heap protect_chn=%d addr=0x%x, VA=0x%x,size=0x%x.\n", __FUNCTION__, 932,
                  pVcodecAttr->u32VdecMaxMiuProtectChn, pDecInfo->vbWork.phys_addr, pDecInfo->vbWork.virt_addr,
                  pDecInfo->vbWork.size);
    }
    else
    {
        VDEC_INFO("%s:%d bMiuProtectHeapValid=%d, protect_chn=%d ,codec heap no mem, use MMA heap.\n", __FUNCTION__,
                  935, pVcodecAttr->bMiuProtectHeapValid, pVcodecAttr->u32VdecMaxMiuProtectChn);
        pCtx->bMiuProtectBufFlag = 0;
        if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &pDecInfo->vbWork, szBufName, MMA_CODEC_TYPE_DECODE,
                                       1)
            < 0)
        {
            VDEC_ERR("alloc %s memory failed\n", "vde_work");
            pDecInfo->vbWork.phys_addr = 0;
            pDecInfo->vbWork.size = 0;
            pDecInfo->vbWork.virt_addr = 0;
            return -1;
        }
        pCtx->pshm_inst_info = (shm_inst_t *)(pDecInfo->vbWork.virt_addr + VDEC_SHM_INST_OFFSET);
    }

    return s32Ret;
}

static int MHAL_VDEC_ReleaseWorkBuf(MhalVdecCtx *pCtx)
{
    CodecInst *pInstance = pCtx->pHandle;
    DecInfo *pDecoderInfomation = &pInstance->CodecInfo->decInfo;
    MhalVcodecAttr *pVcodecAttr = GetMhalVcodecAttr();

    if (pDecoderInfomation->vbWork.size)
    {
        _codec3_allocate_MMA_free(pCtx, &pDecoderInfomation->vbWork, MMA_CODEC_TYPE_DECODE,
                                  (pCtx->bMiuProtectBufFlag == 1) ? pVcodecAttr->u8MMAHeapName : NULL);
        pCtx->pshm_inst_info = NULL;
    }

    return 0;
}

static int MHAL_VDEC_AllocMemory(MhalVdecCtx *pCtx)
{
    CodecInst *pInstance = pCtx->pHandle;
    DecInfo *pDecInfo = &pInstance->CodecInfo->decInfo;
    uint32 initPicWidth = pDecInfo->InitParam.picWidth;
    uint32 initPicHeight = pDecInfo->InitParam.picHeight;
    uint32 count = pDecInfo->InitParam.minFrameBufferCount;
    vpuBuffer_t vbBuffer = {0};
    uint32 mvColSize, fbcYTblSize, fbcCTblSize;
    uint32 k;

    if (pCtx->pDecOpenInfo->inPlaceBufferMode && pCtx->pDecOpenInfo->inPlaceBufferMode + 1 > count)
    {
        VDEC_WRN("Chn %d inplace mode(%d)+1 > minFrameBufferCount(%d)\n", pCtx->u8CtxId,
                 pCtx->pDecOpenInfo->inPlaceBufferMode, count);
        count = pCtx->pDecOpenInfo->inPlaceBufferMode + 1;
        pDecInfo->InitParam.minFrameBufferCount = count;
    }

    if (pInstance->codecMode == W_HEVC_DEC)
    {
        mvColSize = WAVE5_DEC_HEVC_MVCOL_BUF_SIZE(initPicWidth, initPicHeight);
    }
    else if (pInstance->codecMode == W_AVC_DEC)
    {
        mvColSize = WAVE5_DEC_AVC_MVCOL_BUF_SIZE(initPicWidth, initPicHeight);
    }
    else
    {
        return -1;
    }
    fbcYTblSize = WAVE5_FBC_LUMA_TABLE_SIZE(initPicWidth, initPicHeight);
    fbcCTblSize = WAVE5_FBC_CHROMA_TABLE_SIZE(initPicWidth, initPicHeight);

    vbBuffer.phys_addr = 0;
    vbBuffer.size = VPU_ALIGN4096(mvColSize) + 4096;
    VDEC_DBG("ALLOC MEM - MV\n");
    for (k = 0; k < count; k++)
    {
        if (pDecInfo->vpuBufMV[k].size == 0)
        {
            char szBufName[32] = {0};

            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "vde_mv", k, pCtx->u8CtxId);
            if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &vbBuffer, szBufName, MMA_CODEC_TYPE_DECODE, 0)
                < 0)
                return -1;
            pDecInfo->vpuBufMV[k] = vbBuffer;
        }
    }

    vbBuffer.phys_addr = 0;
    vbBuffer.size = VPU_ALIGN4096(fbcYTblSize) + 4096;
    VDEC_DBG("ALLOC MEM - FBC Y TBL\n");
    for (k = 0; k < count; k++)
    {
        if (pDecInfo->vpuBufFbcYTbl[k].size == 0)
        {
            char szBufName[32] = {0};

            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "vde_fcty", k, pCtx->u8CtxId);
            if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &vbBuffer, szBufName, MMA_CODEC_TYPE_DECODE, 0)
                < 0)
                return -1;
            pDecInfo->vpuBufFbcYTbl[k] = vbBuffer;
        }
    }

    vbBuffer.phys_addr = 0;
    vbBuffer.size = VPU_ALIGN4096(fbcCTblSize) + 4096;
    VDEC_DBG("ALLOC MEM - FBC C TBL\n");
    for (k = 0; k < count; k++)
    {
        if (pDecInfo->vpuBufFbcCTbl[k].size == 0)
        {
            char szBufName[32] = {0};

            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "vde_fctc", k, pCtx->u8CtxId);
            if (codec3_allocate_dma_memory(pCtx, pInstance->coreIdx, &vbBuffer, szBufName, MMA_CODEC_TYPE_DECODE, 0)
                < 0)
                return -1;
            pDecInfo->vpuBufFbcCTbl[k] = vbBuffer;
        }
    }

    return 0;
}

static int MHAL_VDEC_ReleaseMemory(MhalVdecCtx *pCtx)
{
    int i;
    CodecInst *pInstance = pCtx->pHandle;
    DecInfo *pDecoderInfomation = &pInstance->CodecInfo->decInfo;

    for (i = 0; i < MAX_REG_FRAME; i++)
    {
        if (pDecoderInfomation->vpuBufMV[i].size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pDecoderInfomation->vpuBufMV[i], MMA_CODEC_TYPE_DECODE);
        if (pDecoderInfomation->vpuBufFbcYTbl[i].size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcYTbl[i],
                                   MMA_CODEC_TYPE_DECODE);
        if (pDecoderInfomation->vpuBufFbcCTbl[i].size)
            codec3_free_dma_memory(pCtx, pInstance->coreIdx, &pDecoderInfomation->vpuBufFbcCTbl[i],
                                   MMA_CODEC_TYPE_DECODE);
    }

    return 0;
}

static MS_S32 MHAL_VDEC_CheckDecodeParaValid(MhalVdecCtx *pCtx, MHAL_VDEC_InOutBuf_t *pstInOutBuf)
{
    DecParam *decParam = &pCtx->decParam;
    DecInfo *pDecInfo = &pCtx->pHandle->CodecInfo->decInfo;
    uint32 minScaleWidth = VPU_ALIGN2(pDecInfo->InitParam.picWidth >> 3);
    uint32 minScaleHeight = VPU_ALIGN2(pDecInfo->InitParam.picHeight >> 3);

    decParam->addrLinearBufY = pstInOutBuf->stOutputYUVBufY.u64phyAddress;
    decParam->addrLinearBufCb = pstInOutBuf->stOutputYUVBufCb.u64phyAddress;
    decParam->addrLinearBufCr = pstInOutBuf->stOutputYUVBufCr.u64phyAddress;
    decParam->linearLumaStride = pstInOutBuf->stOutputYUVBufY.u32Srtide;
    decParam->scaleWidth = pstInOutBuf->stOutputRes.u32Width;
    decParam->scaleHeight = pstInOutBuf->stOutputRes.u32Height;
    decParam->tile_mode = pstInOutBuf->bEnableTileMode;

    if (minScaleWidth == 0)
        minScaleWidth = 8;
    if (minScaleHeight == 0)
        minScaleHeight = 8;

    if (decParam->scaleWidth < minScaleWidth || decParam->scaleHeight < minScaleHeight)
    {
        VDEC_ERR("scale width(%d) or height(%d) is smaller than min scaler size (%d %d)\n", decParam->scaleWidth,
                 decParam->scaleHeight, minScaleWidth, minScaleHeight);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (decParam->scaleWidth > VPU_ALIGN8(pDecInfo->InitParam.picWidth))
    {
        VDEC_ERR("scale width(%d) should not be larger than pic width(%d)\n", decParam->scaleWidth,
                 pDecInfo->InitParam.picWidth);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (decParam->scaleHeight > VPU_ALIGN8(pDecInfo->InitParam.picHeight))
    {
        VDEC_ERR("scale height(%d) should not be larger than pic height(%d)n\n", decParam->scaleWidth,
                 pDecInfo->InitParam.picHeight);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if ((decParam->scaleWidth & 1) || (decParam->scaleHeight & 1))
    {
        VDEC_ERR("scale width(%d) need 2 align, height(%d) need 2 align\n", decParam->scaleWidth,
                 decParam->scaleHeight);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if ((pstInOutBuf->stCropRect.u32X & 0xf) || (pstInOutBuf->stCropRect.u32W & 0xf)
        || (pstInOutBuf->stCropRect.u32Y & 1) || (pstInOutBuf->stCropRect.u32H & 1))
    {
        VDEC_ERR("crop x 16 aligned,y 2 aligned,%x %x %x %x\n", pstInOutBuf->stCropRect.u32X,
                 pstInOutBuf->stCropRect.u32W, pstInOutBuf->stCropRect.u32Y, pstInOutBuf->stCropRect.u32H);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!pstInOutBuf->bEnableTileMode)
    {
        if (pstInOutBuf->stCropRect.u32X || pstInOutBuf->stCropRect.u32Y || pstInOutBuf->stCropRect.u32W
            || pstInOutBuf->stCropRect.u32H)
        {
            if ((pstInOutBuf->stOutputYUVBufY.u32Srtide & 0xf)
                || VPU_ALIGN16(pstInOutBuf->stCropRect.u32W) > pstInOutBuf->stOutputYUVBufY.u32Srtide)
            {
                VDEC_ERR("BufY stride:%d not 16 aligned up crop width:%d\n", pstInOutBuf->stOutputYUVBufY.u32Srtide,
                         pstInOutBuf->stCropRect.u32W);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        else
        {
            if ((pstInOutBuf->stOutputYUVBufY.u32Srtide & 0xf)
                || VPU_ALIGN16(decParam->scaleWidth) > pstInOutBuf->stOutputYUVBufY.u32Srtide)
            {
                VDEC_ERR("scale stride %d is not 16 aligned width scale width %d\n",
                         pstInOutBuf->stOutputYUVBufY.u32Srtide, decParam->scaleWidth);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
    }
    else
    {
        MS_U32 u32AlignW, u32AlignH;

        if (pstInOutBuf->stCropRect.u32X || pstInOutBuf->stCropRect.u32Y || pstInOutBuf->stCropRect.u32W
            || pstInOutBuf->stCropRect.u32H)
        {
            u32AlignW = pstInOutBuf->stCropRect.u32W;
            u32AlignH = pstInOutBuf->stCropRect.u32H;
        }
        else
        {
            u32AlignW = decParam->scaleWidth;
            u32AlignH = decParam->scaleHeight;
        }

        if (VPU_ALIGN128(u32AlignW) != pstInOutBuf->stOutputYUVBufY.u32Srtide)
        {
            VDEC_ERR("tile BufY stride:%d not 128 aligned up output pic width:%d\n",
                     pstInOutBuf->stOutputYUVBufY.u32Srtide, u32AlignW);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstInOutBuf->stOutputYUVBufY.u32Size != pstInOutBuf->stOutputYUVBufY.u32Srtide * VPU_ALIGN64(u32AlignH))
        {
            VDEC_ERR("tile BufY height:%d not 64 aligned up output pic height:%d\n",
                     pstInOutBuf->stOutputYUVBufY.u32Size / pstInOutBuf->stOutputYUVBufY.u32Srtide, u32AlignH);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstInOutBuf->stOutputYUVBufY.u32Srtide != pstInOutBuf->stOutputYUVBufCb.u32Srtide)
        {
            VDEC_ERR("tile BufCb stride:%d not 128 aligned up output pic width:%d\n",
                     pstInOutBuf->stOutputYUVBufCb.u32Srtide, u32AlignW);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstInOutBuf->stOutputYUVBufCb.u32Size
            != pstInOutBuf->stOutputYUVBufY.u32Srtide * VPU_ALIGN64(u32AlignH / 2))
        {
            VDEC_ERR("tile BufCb height:%d not 64 aligned up output pic height:%d\n",
                     pstInOutBuf->stOutputYUVBufCb.u32Size / pstInOutBuf->stOutputYUVBufY.u32Srtide, u32AlignH);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if ((pstInOutBuf->stCropRect.u32X || pstInOutBuf->stCropRect.u32Y || pstInOutBuf->stCropRect.u32W
         || pstInOutBuf->stCropRect.u32H)
        && (decParam->scaleWidth != pstInOutBuf->stCropRect.u32W
            || decParam->scaleHeight != pstInOutBuf->stCropRect.u32H))
    {
        decParam->crop_x_st = (MS_U16)pstInOutBuf->stCropRect.u32X;
        decParam->crop_x_end = (MS_U16)pstInOutBuf->stCropRect.u32X + (MS_U16)pstInOutBuf->stCropRect.u32W - 1;
        decParam->crop_y_st = (MS_U16)pstInOutBuf->stCropRect.u32Y;
        decParam->crop_y_end = (MS_U16)pstInOutBuf->stCropRect.u32Y + (MS_U16)pstInOutBuf->stCropRect.u32H - 1;
    }
    else
    {
        decParam->crop_x_st = 0;
        decParam->crop_x_end = 0;
        decParam->crop_y_st = 0;
        decParam->crop_y_end = 0;
    }

    return 0;
}

MS_S32 MHAL_VDEC_CreateDevice(MS_U32 u32DevId, MHAL_VCODEC_DEV_HANDLE *phDev)
{
    MhalCodecDev *vdec_dev = MHAL_VDEC_Get_GDev();
    codec3_info_t *pcodec3_device;

    if (vdec_dev && vdec_dev->b_vpuInit)
    {
        vdec_dev->i_users++;
        *phDev = vdec_dev;
        return 0;
    }

    if (vdec_dev == NULL)
    {
        vdec_dev = MHAL_VDEC_Alloc_GDev();
        if (vdec_dev == NULL)
        {
            VDEC_ERR("[%s %d] allocate mem fail.\n", __FUNCTION__, 1214);
            return E_MHAL_ERR_NOMEM;
        }
    }

    vdec_dev->i_users++;
    pcodec3_device = codec3_get_device_info(0);
    pcodec3_device->bVencDevReset = 0;

    VDEC_DBG("[%s %d] g_vdec_dev->i_users=%d\n", __FUNCTION__, 1223, vdec_dev->i_users);
    if (!pcodec3_device->VdecMMACB.Alloc || !pcodec3_device->VdecMMACB.Free || !pcodec3_device->VdecMMACB.Map
        || !pcodec3_device->VdecMMACB.Unmap || !pcodec3_device->VdecMMACB.Flush)
    {
        VDEC_ERR("vdec MMA callback function is NULL!\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    VencProcInit(vdec_dev);

    CamOsMutexLock(&g_codec_dev_mutex);

    if (vdec_dev->inst_cnt == 0 && (vdec_dev->venc_dev == NULL || !vdec_dev->venc_dev->b_vpuinit))
    {
        codec_miu_protect_enable(&pcodec3_device->VdecMMACB);
        venc_dev_init(vdec_dev, 0);

        if (codec_dev_preset())
        {
            VDEC_ERR("%s:%d codec_dev_preset error.\n", __FUNCTION__, 1240);
            CamOsMutexUnlock(&g_codec_dev_mutex);
            return E_MHAL_ERR_NOT_CONFIG;
        }

        memset(vdec_dev->dev_stat.u32ResetNum, 0, sizeof(vdec_dev->dev_stat.u32ResetNum));

        if (codec_load_firmware() < 0)
        {
            VDEC_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            VDEC_ERR(">>>>>>>>>>>>>>>>>>>>>vdec load firmware fail<<<<<<<<<<<<<<<<<<\n");
            VDEC_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            CamOsMutexUnlock(&g_codec_dev_mutex);
            return E_MHAL_ERR_NOT_SUPPORT;
        }

        vdec_dev->venc_dev->b_vpuinit = 1;
    }

    CamOsMutexUnlock(&g_codec_dev_mutex);

    vdec_dev->pshm_dev_info = (shm_dev_t *)pcodec3_device->devshm_vdb.virt_addr;

    CamOsMutexInit(&vdec_dev->mhal_dev_mutex);

    CamOsMutexInit(&vlcBufferLock);
    if (InitVlcBuffer(0) != 1)
    {
        return E_MHAL_ERR_NOMEM;
    }

    *phDev = vdec_dev;
    vdec_dev->b_vpuInit = 1;

    return 0;
}

MS_S32 MHAL_VDEC_DestroyDevice(MHAL_VDEC_DEV_HANDLE hDev)
{
    MhalCodecDev *mdev = (MhalCodecDev *)hDev;
    MhalCodecDev *mdev_vdec = MHAL_VDEC_Get_GDev();
    struct venc_device *venc_dev;
    MHAL_ErrCode_e eError = 0;
    RetType ret;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    VDEC_DBG("[%s %d]\n", __FUNCTION__, 1288);
    if (mdev && mdev_vdec && mdev == mdev_vdec)
    {
        mdev_vdec->i_users--;
        venc_dev = mdev_vdec->venc_dev;
        VDEC_DBG("[%s %d] mdev->i_users=%d mdev->b_vpuInit=%d\n", __FUNCTION__, 1293, mdev_vdec->i_users,
                 mdev_vdec->b_vpuInit);

        if (mdev_vdec->i_users == 0 && mdev_vdec->b_vpuInit)
        {
            if (ReleaseVlcBuffer(0) != 1)
                VDEC_WRN("release vlc buffer failed in destroy device\n");

            CamOsMutexDestroy(&vlcBufferLock);

            CamOsMutexDestroy(&mdev_vdec->mhal_dev_mutex);

            CamOsMutexLock(&g_codec_dev_mutex);

            if (venc_dev && venc_dev->inst_cnt == 0 && venc_dev->b_vpuinit)
            {
                VDEC_SETREG16(0xFD2C5284, 0xFE);
                venc_dev_deinit(mdev_vdec);
                ret = VPU_DeInit(0);
                if (ret != RETCODE_SUCCESS)
                {
                    VDEC_ERR("Failed to vpu deinit, ret: 0x%08x.\n", ret);
                    CamOsMutexUnlock(&g_codec_dev_mutex);
                    return E_MHAL_ERR_NOT_SUPPORT;
                }

                venc_dev->b_vpuinit = 0;

                codec_miu_protect_disable(&pcodec3_device->VdecMMACB);
            }

            CamOsMutexUnlock(&g_codec_dev_mutex);

            VDEC_INFO("[%s %d] VPU_IsInit=0x%x\n", __FUNCTION__, 1330, VPU_IsInit(0));
            mdev_vdec->b_vpuInit = 0;
            VencProcDeInit(mdev_vdec);
            mdev_vdec->pshm_dev_info = NULL;

            memset(&pcodec3_device->VdecMMACB, 0, sizeof(pcodec3_device->VdecMMACB));

            mdev_vdec->ISR_CB = NULL;
            mdev_vdec->RESET_CB = NULL;
        }
    }
    else
    {
        VDEC_ERR("[%s %d]dev:%p %p\n", __FUNCTION__, 1350, hDev, mdev_vdec);
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_VDEC_SetDevConfig(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    MHAL_VCODEC_MMA_CB_t *pVDecMMACB;
    MHAL_VCODEC_ISR_CB_t *pVdecIsrCB;
    MHAL_VCODEC_RESET_CB_t *pVdecResetCB;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VDEC_MMA_CB:
            pVDecMMACB = (MHAL_VCODEC_MMA_CB_t *)pstParam;
            if (pVDecMMACB)
            {
                if (!pVDecMMACB->Map || !pVDecMMACB->Unmap || !pVDecMMACB->AllocMma || !pVDecMMACB->FreeMma
                    || !pVDecMMACB->Flush)
                {
                    VDEC_ERR("vdec MMA callback function is NULL!\n");
                    return E_MHAL_ERR_NULL_PTR;
                }

                pcodec3_device->VdecMMACB.Alloc = pVDecMMACB->AllocMma;
                pcodec3_device->VdecMMACB.Free = pVDecMMACB->FreeMma;
                pcodec3_device->VdecMMACB.Map = pVDecMMACB->Map;
                pcodec3_device->VdecMMACB.Unmap = pVDecMMACB->Unmap;
                pcodec3_device->VdecMMACB.Flush = pVDecMMACB->Flush;
                pcodec3_device->VdecMMACB.GetMMaHeapName = pVDecMMACB->GetMMaHeapName;
                pcodec3_device->VdecMMACB.SetMiuProtectMMa = pVDecMMACB->SetMiuProtectMMa;
            }
            else
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            break;
        case E_MHAL_VDEC_ISR_CB:
        {
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;

            pVdecIsrCB = (MHAL_VCODEC_ISR_CB_t *)pstParam;
            if (mdev == NULL || pVdecIsrCB == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VDEC_CHECK_VERSION(pVdecIsrCB, MHAL_VCODEC_ISR_CB_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            mdev->ISR_CB = pVdecIsrCB->IsrCB;
        }
        break;
        case E_MHAL_VDEC_HW_RESET:
        {
            int ret;
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;
            MHAL_VCODEC_DevReset_t *pstResetPara = (MHAL_VCODEC_DevReset_t *)pstParam;

            if (VDEC_CHECK_VERSION(pstResetPara, MHAL_VCODEC_DevReset_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            VDEC_WRN("vdec recover flag %d, Dev reset %d\n", mdev->enErrState, pcodec3_device->bVencDevReset);
            CamOsMutexLock(&g_codec_dev_mutex);
            mdev->dev_stat.u32ResetNum[mdev->enErrState]++;
            if (mdev->enErrState == CODEC_ERR_DEC && !pcodec3_device->bVencDevReset)
            {
                codec_dev_resume();
                pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_SUCCEED;
            }
            else
            {
                ret = codec_dev_reset(mdev, CODEC_VDEC_RESET);
                FreeVlcBufferPool(0);
                if (ret == 1)
                {
                    VDEC_WRN("vdec recover wait cb\n");
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_WAIT_CB;
                }
                else if (ret == 0)
                {
                    VDEC_WRN("vdec recover succeed\n");
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_SUCCEED;
                }
                else
                {
                    pstResetPara->eResetResult = E_MHAL_VCODEC_RESET_FAIL;
                    VDEC_WRN("vdec recover fail\n");
                }
            }
            mdev->enErrState = CODEC_ERR_NONE;
            CamOsMutexUnlock(&g_codec_dev_mutex);
        }
        break;
        case E_MHAL_VDEC_DEV_HW_PRERESET:
        {
            int s32Ret;
            MHAL_VCODEC_DevPreReset_t *pstPreResetPara = (MHAL_VCODEC_DevPreReset_t *)pstParam;

            VDEC_WRN("vdec pre reset\n");

            if (pstPreResetPara == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VDEC_CHECK_VERSION(pstPreResetPara, MHAL_VCODEC_DevPreReset_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            CamOsMutexLock(&g_codec_dev_mutex);
            s32Ret = codec_dev_reset((MhalCodecDev *)hDev, CODEC_VDEC_PRE_RESET);
            if (s32Ret == 1)
            {
                VDEC_WRN("vdec pre recover wait cb\n");
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_WAIT_CB;
            }
            else if (s32Ret == 0)
            {
                VDEC_WRN("vdec pre recover succeed\n");
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_SUCCEED;
            }
            else
            {
                pstPreResetPara->ePreResetResult = E_MHAL_VCODEC_PRE_RESET_FAIL;
                VDEC_WRN("vdec pre recover fail\n");
            }
            CamOsMutexUnlock(&g_codec_dev_mutex);
        }
        break;
        case E_MHAL_VDEC_RESET_CB:
        {
            MhalCodecDev *mdev = (MhalCodecDev *)hDev;

            pVdecResetCB = (MHAL_VCODEC_RESET_CB_t *)pstParam;
            if (pVdecResetCB == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VDEC_CHECK_VERSION(pVdecResetCB, MHAL_VCODEC_RESET_CB_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (mdev)
                mdev->RESET_CB = pVdecResetCB->ResetCB;
        }
        break;
        case E_MHAL_VDEC_MAX_DECODE_RESOLUTION:
        {
            MHAL_VDEC_Resoluton_t *pVdecMaxRes = (MHAL_VDEC_Resoluton_t *)pstParam;
            MhalCodecDev *g_mhal_dev = MHAL_VDEC_Get_GDev();

            if (pVdecMaxRes == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (g_mhal_dev && g_mhal_dev->b_vpuInit)
            {
                VDEC_KMSG(
                    "vdec dev created, not support set E_MHAL_VDEC_MAX_DECODE_RESOLUTION, pls set before createdev\n");
                return E_MHAL_ERR_SYS_NOTREADY;
            }

            if (pVdecMaxRes->u32Width <= 4096 && pVdecMaxRes->u32Width * pVdecMaxRes->u32Height <= 4096 * 4096)
            {
                pcodec3_device->VdecMaxSupportRes.Width = pVdecMaxRes->u32Width;
                pcodec3_device->VdecMaxSupportRes.Height = pVdecMaxRes->u32Height;
            }
            else
            {
                VDEC_WRN("illegal width and height. will use default value (%d %d)\n", 4096, 4096);
                pcodec3_device->VdecMaxSupportRes.Width = 4096;
                pcodec3_device->VdecMaxSupportRes.Height = 4096;
            }
        }
        break;
        default:
            VDEC_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_ILLEGAL_PARAM;
            break;
    }

    return eError;
}

MS_S32 MHAL_VDEC_GetDevConfig(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VDEC_DEV_SUPPORT:
        {
            MHAL_VCODEC_DevSupport_t *pVEncDevSupport = (MHAL_VCODEC_DevSupport_t *)pstParam;

            if (pVEncDevSupport == NULL)
                return E_MHAL_ERR_NULL_PTR;

            if (VDEC_CHECK_VERSION(pVEncDevSupport, MHAL_VCODEC_DevSupport_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncDevSupport->bDevSupport = 1;
        }
        break;
        case E_MHAL_VDEC_DEV_MAX_SRAM_SIZE:
        {
            MHAL_VCODEC_ParamInt_t *pVdecParam = (MHAL_VCODEC_ParamInt_t *)pstParam;
            MhalCodecDev *g_mhal_dev = MHAL_VDEC_Get_GDev();

            if (pVdecParam == NULL)
            {
                VDEC_ERR("%s:%d pVdecParam is null.\n", __FUNCTION__, 1544);
                return E_MHAL_ERR_NULL_PTR;
            }

            if (g_mhal_dev == NULL || !g_mhal_dev->b_vpuInit)
            {
                VDEC_KMSG(
                    "vdec dev not created, not support get E_MHAL_VDEC_DEV_MAX_SRAM_SIZE, pls set after createdev\n");
                return E_MHAL_ERR_SYS_NOTREADY;
            }

            if (VDEC_CHECK_VERSION(pVdecParam, MHAL_VCODEC_ParamInt_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVdecParam->u32Val = (pcodec3_device->u32VencMaxSramSize < pcodec3_device->u32VdecMaxSramSize)
                                     ? pcodec3_device->u32VdecMaxSramSize
                                     : pcodec3_device->u32VencMaxSramSize;
        }
        break;
        default:
            eError = E_MHAL_ERR_NOT_SUPPORT;
            VDEC_ERR("MHAL_VDEC_GetDevConfig not support!\n");
            break;
    }

    return eError;
}

MS_S32 MHAL_VDEC_CreateInstance(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_ModeType_e eCodecType,
                                MHAL_VDEC_INST_HANDLE *phInst)
{
    MhalCodecDev *pDev = (MhalCodecDev *)hDev;
    RetType eResult;
    MHAL_ErrCode_e eRet = 0;
    MhalVdecCtx *pCtx = NULL;
    DecOpenInfo *pDecOP;

    VDEC_DBG("[%s %d] >>>\n", __FUNCTION__, 1578);

    if (pDev == NULL || phInst == NULL)
        return E_MHAL_ERR_NULL_PTR;
    if (!pDev->b_vpuInit)
    {
        VDEC_ERR("Please call CREATE_DEVICE first!!! (b_vpuInit=%d).\n", __FUNCTION__, 1582, pDev->b_vpuInit);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    pCtx = VDEC_MEM_CALLOC(1, sizeof(MhalVdecCtx));
    if (pCtx == NULL)
    {
        VDEC_ERR("memory alloc fail \n");
        eRet = E_MHAL_ERR_NOBUF;
        VDEC_ERR("[%s %d] <<< CreateInstance fail\n", __FUNCTION__, 1651);
        return eRet;
    }

    memset(pCtx, 0, sizeof(MhalVdecCtx));

    CamOsMutexLock(&g_codec_dev_mutex);

    eResult = Vpu_GetCodecInstance(&pCtx->pHandle);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("[%s %d] <<< Vpu_GetCodecInstanceIdx fail\n", __FUNCTION__, 1599);
        eRet = E_MHAL_ERR_BUSY;
        goto ERROR;
    }

    pCtx->u8CtxId = pCtx->pHandle->instIndex;
    pDecOP = &pCtx->pHandle->CodecInfo->decInfo.openInfo;
    memset(pCtx->pHandle->CodecInfo, 0, sizeof(DecInfo));
    pCtx->pDecOpenInfo = pDecOP;
    pCtx->state = CODEC_STATE_NONE;

    SetUpDecoderOpenParamDefault(pDecOP, (eCodecType == E_MHAL_VDEC_MOD_TYPE_264E) ? STD_AVC : STD_HEVC);

    {
        VpuAttr productInfo;

        eResult = VPU_GetProductInfo(pDecOP->coreIdx, &productInfo);
        if (eResult != RETCODE_SUCCESS)
        {
            VDEC_INFO("<%s:%d> Failed to PrintVpuProductInfo(), result=%d.\n", __FUNCTION__, 1616, eResult);
            eRet = E_MHAL_ERR_ILLEGAL_PARAM;
            goto ERROR;
        }

        pCtx->cyclePerTick = 32768;
        if (productInfo.supportNewTimer == 1)
            pCtx->cyclePerTick = 256;
    }

    *phInst = pCtx;
    pCtx->pDevHandle = pDev;

    pDev->inst_cnt++;
    pDev->venc_dev->inst_cnt++;
    pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = pCtx;
    pCtx->state = CODEC_STATE_READY;

    CamOsMutexUnlock(&g_codec_dev_mutex);
    return 0;

ERROR:
    CamOsMutexUnlock(&g_codec_dev_mutex);

    if (pCtx)
    {
        VDEC_MEM_FREE(pCtx);
        pCtx = NULL;
    }

    VDEC_ERR("[%s %d] <<< CreateInstance fail\n", __FUNCTION__, 1651);
    return eRet;
}

MS_S32 MHAL_VDEC_DestroyInstance(MHAL_VDEC_INST_HANDLE hInst)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MhalCodecDev *mdev_vdec = MHAL_VDEC_Get_GDev();
    MHAL_ErrCode_e eError = 0;

    VDEC_DBG("[%s %d] >>>\n", __FUNCTION__, 1660);

    if (pCtx == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, eError);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state == CODEC_STATE_NONE)
    {
        VDEC_ERR("%s:%d u8CtxId=%d state:%d invalid\n", __FUNCTION__, 1669, pCtx->u8CtxId, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pCtx->state >= CODEC_STATE_STREAM_ON && pCtx->state <= CODEC_STATE_SEQ_CHANGE)
    {
        MHAL_VDEC_StreamOff(hInst);
    }

    if (pCtx->state == CODEC_STATE_STREAM_OFF)
    {
        MHAL_VDEC_SeqDeinit(hInst);
    }

    pCtx->pDevHandle->p_mctx[pCtx->u8CtxId] = NULL;
    pCtx->state = CODEC_STATE_NONE;
    Vpu_ReleaseCodecInstance(pCtx->pHandle);

    VDEC_MEM_FREE(pCtx);
    pCtx = NULL;

    CamOsMutexLock(&mdev_vdec->mhal_dev_mutex);
    mdev_vdec->inst_cnt--;
    if (mdev_vdec->inst_cnt == 0)
    {
        if (ResetVlcBuffer(0) != 1)
            VDEC_WRN("reset vlc buffer failed\n");
    }
    CamOsMutexUnlock(&mdev_vdec->mhal_dev_mutex);

    CamOsMutexLock(&g_codec_dev_mutex);
    mdev_vdec->venc_dev->inst_cnt--;
    CamOsMutexUnlock(&g_codec_dev_mutex);

    return eError;
}

MS_S32 MHAL_VDEC_StreamOn(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_OpenInfo_t *pstOpenInfo)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;
    DecOpenInfo *pDecOP;
    CodecInst *pInstance;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (VDEC_CHECK_VERSION(pstOpenInfo, MHAL_VDEC_OpenInfo_t))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (pCtx->state > CODEC_STATE_READY)
    {
        VDEC_ERR("%s:%d _CtxStreamOn state:%d invalid\n", __FUNCTION__, 1734, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pDecOP = pCtx->pDecOpenInfo;
    pInstance = pCtx->pHandle;

    pDecOP->bitstreamBuffer = (PhyAddr)pstOpenInfo->stBSBuf.u64BSBufPhyAddr;
    pDecOP->bitstreamBufferSize = pstOpenInfo->stBSBuf.u32BSBufSize;
    pDecOP->customDisableFlag = pstOpenInfo->bCustomDpbDisable;
    pCtx->u64BSBufPhyAddr = pstOpenInfo->stBSBuf.u64BSBufPhyAddr;
    pCtx->u32BSBufSize = pstOpenInfo->stBSBuf.u32BSBufSize;
    pCtx->u32BSBufVirAddr = pstOpenInfo->stBSBuf.u32BSBufVirAddr;
    pCtx->maxRefNum = pstOpenInfo->u32MaxRefNum;

    if (MHAL_VDEC_AllocWorkBuf(pCtx) != 0)
    {
        VDEC_ERR("[%s %d] >>>\n", __FUNCTION__, 1751);
        eError = E_MHAL_ERR_NOMEM;
        goto RELEASE_WORK_BUF;
    }

    SetShmParam(pCtx);
    eResult = VPU_DecOpen(pCtx);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("VPU_DecOpen failed Error code is 0x%x \n", eResult);
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto RELEASE_WORK_BUF;
    }

    VPU_DecUpdateBitstreamBuffer(pCtx->pHandle, -1);

    if (pDecOP->customDisableFlag == 0 && pDecOP->wtlEnFlag == 1)
    {
        VPU_GiveCmdDec(pInstance, DEC_DISABLE_REORDER, NULL);
    }

    pCtx->state = CODEC_STATE_STREAM_ON;
    pCtx->eStatus = CODEC_STATE_IDLE;
    pCtx->bEndOfDecode = 0;

    return eError;

RELEASE_WORK_BUF:
    MHAL_VDEC_ReleaseWorkBuf(pCtx);

    return eError;
}

MS_S32 MHAL_VDEC_StreamOff(MHAL_VDEC_INST_HANDLE hInst)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    DEC_INT_STATUS eIntStatus;

    VDEC_DBG("[%s %d] >>>\n", __FUNCTION__, 1786);

    if (pCtx == NULL)
        return E_MHAL_ERR_NULL_PTR;

    if (pCtx->state != CODEC_STATE_STREAM_ON && pCtx->state != CODEC_STATE_INIT_SEQ
        && pCtx->state != CODEC_STATE_SEQ_CHANGE)
    {
        VDEC_ERR("%s:%d _CtxStreamOff u8CtxId=%d state:%d invalid\n", __FUNCTION__, 1789, pCtx->u8CtxId, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pCtx)
    {
        VPU_DecUpdateBitstreamBuffer(pCtx->pHandle, 0);
        while (VPU_DecClose(pCtx, pCtx->pHandle) == RETCODE_VPU_STILL_RUNNING)
        {
            eIntStatus = HandlingInterruptFlag(pCtx);
            {
                DecOutputInfo outputInfo;
                VlcBuffer *vlcBuf;

                memset(&outputInfo, 0, sizeof(outputInfo));
                VDEC_INFO("VPU_DecClose() : CLEAR REMAIN INTERRUPT\n");
                VPU_DecGetOutputInfo(pCtx->pHandle, &outputInfo);
                vlcBuf = FindVlcBuffer(outputInfo.VLCOutBufBase);
                if (vlcBuf)
                {
                    SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_FREE);
                    VDEC_INFO("%s. THE VLC BUFFER MARKED AS FREE %p\n", __FUNCTION__, (void *)vlcBuf->vb.phys_addr);
                }
            }
        }
    }
    else
    {
        VDEC_ERR("[%s %d] pCtx == %p.\n", __FUNCTION__, 1825, pCtx);
        return E_MHAL_ERR_NULL_PTR;
    }

    MHAL_VDEC_ReleaseWorkBuf(pCtx);
    MHAL_VDEC_ReleaseMemory(pCtx);

    if (pCtx->state == CODEC_STATE_INIT_SEQ || pCtx->state == CODEC_STATE_SEQ_CHANGE)
        pCtx->state = CODEC_STATE_STREAM_OFF;
    else
        pCtx->state = CODEC_STATE_READY;

    pCtx->eStatus = CODEC_STATE_IDLE;
    pCtx->stateDoing = 0;

    return eError;
}

MS_S32 MHAL_VDEC_SeqInit(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    MS_S32 ret;

    pstSeqInfo->eStatus = E_MHAL_VDEC_Result_SUCCESS;
    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("chn=%d In %s parameter mctx is null! pCtx=%p, err = %x\n", pCtx ? pCtx->u8CtxId : -1, __FUNCTION__, pCtx,
                 E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state != CODEC_STATE_STREAM_ON)
    {
        VDEC_ERR("%s:%d SeqInit u8CtxId=%d state:%d invalid\n", __FUNCTION__, 1864, pCtx->u8CtxId, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pCtx->u_seqinitincnt++;

    ret = DecodeHeader(pCtx);
    if (ret)
    {
        _ErrorWarnDrv2Api(ret, &pstSeqInfo->eStatus, pCtx->pDecOpenInfo->bitstreamFormat, 1);
        if (ret != 4)
            VDEC_ERR("chn=%d DecodeHeader failed, ret=0x%x\n", pCtx->u8CtxId, ret);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pCtx->u_seqinitoutcnt++;

    return eError;
}

MS_S32 MHAL_VDEC_CompletSeqInit(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;
    MS_S32 ret;
    codec3_info_t *pstCodec3Device = codec3_get_device_info(0);
    uint32 coreIndex;

    pstSeqInfo->eStatus = E_MHAL_VDEC_Result_ERROR_OTHER;
    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }
    coreIndex = pCtx->pHandle->coreIdx;

    if (pCtx->state != CODEC_STATE_STREAM_ON)
    {
        VDEC_ERR("%s:%d SeqInit state:%d invalid\n", __FUNCTION__, 1901, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pCtx->u_seqinitdoneincnt++;

    ret = CompleteDecodeHeader(pCtx);
    if (ret)
    {
        _ErrorWarnDrv2Api(ret, &pstSeqInfo->eStatus, pCtx->pDecOpenInfo->bitstreamFormat, 1);
        if (pstSeqInfo->eStatus != E_MHAL_VDEC_Result_ERROR_INIT_SEQ_SPS_NOT_FOUND)
            VDEC_ERR("CompleteDecodeHeader failed, ret=0x%x\n", ret);

        pstSeqInfo->u32BSRdPtr = pCtx->initialInfo.rdPtr;
        pstSeqInfo->u32BSWrPtr = pCtx->initialInfo.wrPtr;
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    if (!GetDecFrameBufNum(pCtx))
    {
        VDEC_ERR("GetDecFrameBufNum failed\n");
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    if (!AllocateDecFrameBuffer(pCtx, pCtx->pHandle, pCtx->fbCount.compressedNum, pCtx->fbCount.linearNum,
                                pCtx->pFrame, pCtx->pFbMem, &pCtx->framebufStride))
    {
        VDEC_ERR("AllocateDecFrameBuffer failed\n");
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    if (MHAL_VDEC_AllocMemory(pCtx))
    {
        eError = E_MHAL_ERR_NOMEM;
        goto ERROR;
    }

    eResult = VPU_DecRegisterFrameBufferEx(pCtx->pHandle, pCtx->pFrame, pCtx->fbCount.compressedNum,
                                           pCtx->fbCount.linearNum, pCtx->framebufStride, pCtx->initialInfo.picHeight,
                                           COMPRESSED_FRAME_MAP);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("%s:%d Failed to VPU_DecRegisterFrameBufferEx(%d)\n", __FUNCTION__, 1942, eResult);
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    pCtx->state = CODEC_STATE_REGISTER_FB;

    pstSeqInfo->u32PicWidth = pCtx->initialInfo.picWidth;
    pstSeqInfo->u32PicHeight = pCtx->initialInfo.picHeight;
    pstSeqInfo->u32BSRdPtr = pCtx->initialInfo.rdPtr;
    pstSeqInfo->u32BSWrPtr = pCtx->initialInfo.wrPtr;
    pstSeqInfo->u32LinearFrmBufCount = pCtx->fbCount.linearNum;
    pstSeqInfo->u32RefRecFrmBufCount = pCtx->initialInfo.minFrameBufferCount;
    pstSeqInfo->stPicCropRect.u32X = pCtx->initialInfo.picCropRect.left;
    pstSeqInfo->stPicCropRect.u32Y = pCtx->initialInfo.picCropRect.top;
    pstSeqInfo->stPicCropRect.u32W = pCtx->initialInfo.picCropRect.right - pCtx->initialInfo.picCropRect.left;
    pstSeqInfo->stPicCropRect.u32H = pCtx->initialInfo.picCropRect.bottom - pCtx->initialInfo.picCropRect.top;
    pstSeqInfo->eStatus = E_MHAL_VDEC_Result_SUCCESS;
    pCtx->pHandle->CodecInfo->decInfo.scaleWidth = pCtx->initialInfo.picWidth;
    pCtx->pHandle->CodecInfo->decInfo.scaleHeight = pCtx->initialInfo.picHeight;

    if (pstSeqInfo->u32PicWidth > pstCodec3Device->VdecMaxSupportRes.Width
        || pstSeqInfo->u32PicWidth * pstSeqInfo->u32PicHeight
               > pstCodec3Device->VdecMaxSupportRes.Width * pstCodec3Device->VdecMaxSupportRes.Height)
    {
        VDEC_ERR("invalid decoder resolution=%d:%d max=%d:%d.\n", pstSeqInfo->u32PicWidth, pstSeqInfo->u32PicHeight,
                 pstCodec3Device->VdecMaxSupportRes.Width, pstCodec3Device->VdecMaxSupportRes.Height);
        pCtx->state = CODEC_STATE_STREAM_ON;
        eError = E_MHAL_ERR_NOT_SUPPORT;
        goto ERROR;
    }

    pCtx->u_seqinitdoneoutcnt++;
    pCtx->state = CODEC_STATE_INIT_SEQ;
    VDEC_DBG("[%s %d] chn=%d >>>\n", __FUNCTION__, 1971, pCtx->u8CtxId);

    return eError;

ERROR:
    ReleaseDecFrameBuffer(pCtx, coreIndex, pCtx->pFbMem, pCtx->fbCount.linearNum + pCtx->fbCount.compressedNum);
    MHAL_VDEC_ReleaseMemory(pCtx);

    return eError;
}

inline MS_S32 MHAL_VDEC_SeqDeinit(MHAL_VDEC_INST_HANDLE hInst)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    uint32 coreIndex;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("%s chn=%d parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx ? pCtx->u8CtxId : -1, pCtx,
                 E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state != CODEC_STATE_STREAM_OFF)
    {
        VDEC_ERR("%s:%d chn=%d SeqDeinit state:%d invalid\n", __FUNCTION__, 1995, pCtx->u8CtxId, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    coreIndex = pCtx->pHandle->coreIdx;
    ReleaseDecFrameBuffer(pCtx, coreIndex, pCtx->pFbMem, pCtx->fbCount.linearNum + pCtx->fbCount.compressedNum);
    pCtx->state = CODEC_STATE_READY;

    return eError;
}

MS_S32 MHAL_VDEC_SeqChange(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_SequenceInfo_t *pstSeqInfo)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    DecInitParam initialInfo;
    MHAL_ErrCode_e eError = 0;
    codec3_info_t *pstCodec3Device = codec3_get_device_info(0);

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s chn=%d parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx ? pCtx->u8CtxId : -1, pCtx,
                 eError);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state != CODEC_STATE_SEQ_CHANGE)
    {
        VDEC_ERR("inst[%d] going wrong SeqChange at state:%x !\n", pCtx->u8CtxId, pCtx->state);
        return E_MHAL_ERR_NOT_PERM;
    }

    VPU_GiveCmdDec(pCtx->pHandle, DEC_GET_SEQ_INFO, &initialInfo);
    memcpy(&pCtx->initialInfo, &initialInfo, sizeof(DecInitParam));

    pstSeqInfo->u32PicWidth = pCtx->initialInfo.picWidth;
    pstSeqInfo->u32PicHeight = pCtx->initialInfo.picHeight;
    pstSeqInfo->u32BSRdPtr = pCtx->initialInfo.rdPtr;
    pstSeqInfo->u32BSWrPtr = pCtx->initialInfo.wrPtr;
    pstSeqInfo->u32LinearFrmBufCount = pCtx->fbCount.linearNum;
    pstSeqInfo->u32RefRecFrmBufCount = pCtx->initialInfo.minFrameBufferCount;

    if (pstSeqInfo->u32PicWidth > pstCodec3Device->VdecMaxSupportRes.Width
        || pstSeqInfo->u32PicWidth * pstSeqInfo->u32PicHeight
               > pstCodec3Device->VdecMaxSupportRes.Width * pstCodec3Device->VdecMaxSupportRes.Height)
    {
        VDEC_ERR("chn=%d invalid decoder resolution=%d:%d max=%d:%d.\n", pCtx->u8CtxId, pstSeqInfo->u32PicWidth,
                 pstSeqInfo->u32PicHeight, pstCodec3Device->VdecMaxSupportRes.Width,
                 pstCodec3Device->VdecMaxSupportRes.Height);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    pstSeqInfo->eStatus = E_MHAL_VDEC_Result_SUCCESS;

    return eError;
}

MS_S32 MHAL_VDEC_UpdateSeqChange(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InOutBuf_t *pstInOutBuf)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    DecInfo *pDecInfo = &pCtx->pHandle->CodecInfo->decInfo;
    DecParam *decParam = &pCtx->decParam;
    DecInitParam *sequenceInfo = &pCtx->initialInfo;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;
    DecGetFramebufInfo *pcurFbInfo;
    MS_U32 coreIndex;
    int i;

    if (pDecInfo->frmDisplay)
    {
        VDEC_ERR("inst[%d] going wrong SeqChange at frmDisplay:0x%x\n", pCtx->u8CtxId, pDecInfo->frmDisplay);
        return E_MHAL_ERR_NOT_PERM;
    }

    coreIndex = pCtx->pHandle->coreIdx;

    pcurFbInfo = VDEC_MEM_CALLOC(1, sizeof(DecGetFramebufInfo));
    if (pcurFbInfo == NULL)
    {
        VDEC_ERR("%s allocate fail\n", __FUNCTION__);
        return E_MHAL_ERR_NOBUF;
    }
    memset(pcurFbInfo, 0, sizeof(DecGetFramebufInfo));

    VPU_GiveCmdDec(pCtx->pHandle, DEC_GET_FRAMEBUF_INFO, pcurFbInfo);
    for (i = 0; i < MAX_REG_FRAME; i++)
    {
        if (pCtx->pFbMem[i].size)
        {
            codec3_free_dma_memory(pCtx, coreIndex, &pCtx->pFbMem[i], MMA_CODEC_TYPE_DECODE);
            pCtx->pFbMem[i].size = 0;
            pCtx->pFbMem[i].phys_addr = 0;
            pCtx->pFbMem[i].virt_addr = 0;
        }

        if (pcurFbInfo->vpuBufFbcYTbl[i].size)
        {
            codec3_free_dma_memory(pCtx, coreIndex, &pcurFbInfo->vpuBufFbcYTbl[i], MMA_CODEC_TYPE_DECODE);
        }

        if (pcurFbInfo->vpuBufFbcCTbl[i].size)
        {
            codec3_free_dma_memory(pCtx, coreIndex, &pcurFbInfo->vpuBufFbcCTbl[i], MMA_CODEC_TYPE_DECODE);
        }

        if (pcurFbInfo->vbMvCol[i].size)
        {
            codec3_free_dma_memory(pCtx, coreIndex, &pcurFbInfo->vbMvCol[i], MMA_CODEC_TYPE_DECODE);
        }
    }
    VDEC_MEM_FREE(pcurFbInfo);
    VPU_GiveCmdDec(pCtx->pHandle, DEC_RESET_FRAMEBUF_INFO, NULL);

    if (!ConfigSecAXIWave(0, pCtx->pHandle->codecMode, &pDecInfo->IMIBufferInfo, pDecInfo->InitParam.picWidth,
                          pDecInfo->InitParam.picHeight, pDecInfo->InitParam.profile, pDecInfo->InitParam.level, 1))
    {
        VDEC_ERR("Calculate sec axi fail\n");
        return E_MHAL_ERR_NOMEM;
    }

    if (pCtx->pDecOpenInfo->customDisableFlag == 0)
    {
        MS_S32 s32Ret = MHAL_VDEC_CheckDecodeParaValid(pCtx, pstInOutBuf);
        if (s32Ret)
            return s32Ret;
    }

    VPU_GiveCmdDec(pCtx->pHandle, DEC_UPDATE_LINEAR_INFO, decParam);

    if ((pCtx->enableScaler && (pCtx->scaleWidth || pCtx->scaleHeight)) || pCtx->pDecOpenInfo->customDisableFlag == 0)
    {
        ScalerInfo sclInfo;

        sclInfo.scaleWidth =
            pCtx->pDecOpenInfo->customDisableFlag ? pCtx->scaleWidth : pstInOutBuf->stOutputRes.u32Width;
        sclInfo.scaleHeight =
            pCtx->pDecOpenInfo->customDisableFlag ? pCtx->scaleHeight : pstInOutBuf->stOutputRes.u32Height;
        sclInfo.enScaler = 1;
        if (VPU_GiveCmdDec(pCtx->pHandle, DEC_SET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS)
        {
            VDEC_ERR("[%s:%d] Failed to VPU_DecGiveCommand(DEC_SET_SCALER_INFO)\n", __FUNCTION__, 2108);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    if (!GetDecFrameBufNum(pCtx))
    {
        VDEC_ERR("GetDecFrameBufNum failed\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!AllocateDecFrameBuffer(pCtx, pCtx->pHandle, pCtx->fbCount.compressedNum, pCtx->fbCount.linearNum,
                                pCtx->pFrame, pCtx->pFbMem, &pCtx->framebufStride))
    {
        VDEC_ERR("AllocateDecFrameBuffer failed\n");
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    if (MHAL_VDEC_AllocMemory(pCtx))
    {
        VDEC_ERR("MHAL_VDEC_AllocMemory failed\n");
        eError = E_MHAL_ERR_NOMEM;
        goto ERROR;
    }

    eResult = VPU_DecRegisterFrameBufferEx(pCtx->pHandle, pCtx->pFrame, pCtx->fbCount.compressedNum,
                                           pCtx->fbCount.linearNum, pCtx->framebufStride, sequenceInfo->picHeight,
                                           COMPRESSED_FRAME_MAP);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("%s:%d Failed to VPU_DecRegisterFrameBufferEx(%d)\n", __FUNCTION__, 2136, eResult);
        eError = E_MHAL_ERR_ILLEGAL_PARAM;
        goto ERROR;
    }

    pCtx->eStatus = CODEC_STATE_BUSY;

    return eError;

ERROR:
    ReleaseDecFrameBuffer(pCtx, coreIndex, pCtx->pFbMem, pCtx->fbCount.linearNum + pCtx->fbCount.compressedNum);
    MHAL_VDEC_ReleaseMemory(pCtx);

    return eError;
}

MS_S32 MHAL_VDEC_SetBSRdPtr(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32BSRdPtr, MS_BOOL bUpdateWrPtr)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;

    VDEC_DBG("%s:%d u32BSRdPtr=0x%x bUpdateWrPtr=0x%x", __FUNCTION__, 2158, u32BSRdPtr, bUpdateWrPtr);

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    eResult = VPU_DecSetRdPtr(pCtx->pHandle, u32BSRdPtr, bUpdateWrPtr);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("VPU_DecSetRdPtr failed Error code is 0x%x \n", eError);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_VDEC_GetBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_BSBuf_t *pstBSBuf)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstBSBuf == NULL)
        return E_MHAL_ERR_NULL_PTR;

    if (pCtx->u64BSBufPhyAddr != pstBSBuf->u64BSBufPhyAddr)
    {
        VDEC_ERR("mismatch BSBufPhyAddr (0x%llx 0x%llx)\n", pCtx->u64BSBufPhyAddr, pstBSBuf->u64BSBufPhyAddr);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    eResult = VPU_DecGetBitstreamBuffer(pCtx->pHandle, &pstBSBuf->u32BSBufRdPtr, &pstBSBuf->u32BSBufWrPtr,
                                        &pstBSBuf->u32BSBufRoom);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("VPU_DecGetBitstreamBuffer failed Error code is 0x%x \n", eError);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_VDEC_UpdateBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32Size)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->pDecOpenInfo->customDisableFlag && pCtx->pHandle->CodecInfo->decInfo.endOfStream)
    {
        VDEC_ERR("In %s update BS buffer is not support after sending stream end! err = %x\n", __FUNCTION__,
                 E_MHAL_ERR_NOT_SUPPORT);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    eResult = VPU_DecUpdateBitstreamBuffer(pCtx->pHandle, u32Size);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("VPU_DecUpdateBitstreamBuffer failed Error code is 0x%x \n", eResult);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_VDEC_FlushBSBuffer(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_BSBuf_t *pstBSBuf)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    MS_U32 timeoutCount = 0;
    MS_U32 intReason;
    PhyAddr curRdPtr, curWrPtr;
    DecOutputInfo outputInfo;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pstBSBuf == NULL)
        return E_MHAL_ERR_NULL_PTR;

    if (pCtx->u64BSBufPhyAddr != pstBSBuf->u64BSBufPhyAddr)
    {
        VDEC_ERR("mismatch BSBufPhyAddr (0x%llx 0x%llx)\n", pCtx->u64BSBufPhyAddr, pstBSBuf->u64BSBufPhyAddr);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    VDEC_INFO("flush bitstream buffer\n");

    VPU_DecUpdateBitstreamBuffer(pCtx->pHandle, -2);

    while (VPU_DecFrameBufferFlush(pCtx->pHandle, NULL, NULL) == RETCODE_VPU_STILL_RUNNING)
    {
        intReason = VPU_WaitInterruptEx(pCtx->pHandle, 1);
        if (intReason && intReason != (MS_U32)-1)
        {
            VlcBuffer *vlcBuf;

            VPU_ClearInterruptEx(pCtx->pHandle, intReason);
            VPU_DecGetOutputInfo(pCtx->pHandle, &outputInfo);
            vlcBuf = FindVlcBuffer(outputInfo.VLCOutBufBase);
            if (vlcBuf)
            {
                SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_FREE);
            }
        }

        if (++timeoutCount > 10000)
        {
            VDEC_ERR("NO RESPONSE FROM VPU_DecFrameBufferFlush()\n");
            return E_MHAL_ERR_NOT_PERM;
        }

        CamOsUsSleep(1000);

        VPU_DecGetBitstreamBuffer(pCtx->pHandle, &curRdPtr, &curWrPtr, NULL);
        VPU_DecSetRdPtr(pCtx->pHandle, curWrPtr, 1);
    }

    return eError;
}

MS_S32 MHAL_VDEC_ClearDispFlag(MHAL_VDEC_INST_HANDLE hInst, MS_U32 u32BufIdx)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    RetType eResult;
    MHAL_ErrCode_e eError = 0;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    eResult = VPU_DecClrDispFlag(pCtx->pHandle, u32BufIdx);
    if (eResult != RETCODE_SUCCESS)
    {
        VDEC_ERR("VPU_DecClrDispFlag failed Error code is 0x%x \n", eResult);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_VDEC_SetParam(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    DecOpenInfo *pDecOP;
    codec3_info_t *pcodec3_device;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state == CODEC_STATE_NONE)
    {
        VDEC_WRN("%s:%d SetParam/StreamOn/Off state:%d invalid\n", __FUNCTION__, 2328, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pDecOP = pCtx->pDecOpenInfo;
    pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VDEC_REC_REF_RING:
        {
            MHAL_VDEC_RecRefRing_t *pVDecRecRefRing = (MHAL_VDEC_RecRefRing_t *)pstParam;

            if (VDEC_CHECK_VERSION(pVDecRecRefRing, MHAL_VDEC_RecRefRing_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (pVDecRecRefRing->eRecRefRingMode <= E_MHAL_VDEC_REC_REF_RING_MODE_LONGTERM)
            {
                pDecOP->inPlaceBufferMode = pVDecRecRefRing->eRecRefRingMode;
                pDecOP->maxVerticalMV = pVDecRecRefRing->u32MaxVerticalMV;
            }
            else
            {
                VDEC_ERR("invalid inplace mode:%d\n", pVDecRecRefRing->eRecRefRingMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        break;
        case E_MHAL_VDEC_INPUT_MODE:
        {
            MHAL_VDEC_InPutMode_t *pVDecInputMode = (MHAL_VDEC_InPutMode_t *)pstParam;

            if (VDEC_CHECK_VERSION(pVDecInputMode, MHAL_VDEC_InPutMode_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (pVDecInputMode->eInputMode == E_MHAL_VDEC_INPUT_INTERRUPT)
            {
                pDecOP->bitstreamMode = BS_MODE_INTERRUPT;
            }
            else if (pVDecInputMode->eInputMode == E_MHAL_VDEC_INPUT_PIC_END)
            {
                pDecOP->bitstreamMode = BS_MODE_PIC_END;
            }
            else
            {
                VDEC_ERR("invalid input mode:%d\n", pVDecInputMode->eInputMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        break;
        case E_MHAL_VDEC_OUTPUT_SCALE:
        {
            MHAL_VDEC_OUTPUT_SCALE_t *pVDecOutputScale = (MHAL_VDEC_OUTPUT_SCALE_t *)pstParam;

            if (VDEC_CHECK_VERSION(pVDecOutputScale, MHAL_VDEC_OUTPUT_SCALE_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (pCtx->state >= CODEC_STATE_INIT_SEQ)
            {
                VDEC_ERR("%s:%d set output scale state:%d invalid\n", __FUNCTION__, 2399, pCtx->state);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (pVDecOutputScale->bEnableScale)
            {
                if (pVDecOutputScale->u32ScaleWidth == 0 && pVDecOutputScale->u32ScaleHeight == 0)
                    break;
                if (pVDecOutputScale->u32ScaleWidth & 1)
                {
                    VDEC_ERR("[%s:%u] RETURN ERR\n", __func__, 2406);
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }

                pCtx->scaleWidth = pVDecOutputScale->u32ScaleWidth;
                pCtx->scaleHeight = pVDecOutputScale->u32ScaleHeight;
                pCtx->enableScaler = pVDecOutputScale->bEnableScale;
            }
            else
            {
                pCtx->enableScaler = 0;
            }
        }
        break;
        default:
            if (eType <= E_MHAL_VDEC_IDX || eType >= E_MHAL_VDEC_IDX_MAX)
            {
                VDEC_WRN("In %s command 0x%x is not support!\n", __func__, eType);
                eError = E_MHAL_ERR_NOT_SUPPORT;
            }
            break;
    }

    return eError;
}

MS_S32 MHAL_VDEC_GetParam(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_IDX eType, MHAL_VCODEC_Param_t *pstParam)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    MHAL_ErrCode_e eError = 0;
    DecOpenInfo *pDecOP;
    codec3_info_t *pcodec3_device;

    if (pCtx == NULL || pCtx->pDecOpenInfo == NULL)
    {
        VDEC_ERR("In %s parameter mctx is null! pCtx=%p, err = %x\n", __FUNCTION__, pCtx, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->state == CODEC_STATE_NONE)
    {
        VDEC_WRN("%s:%d SetParam/StreamOn/Off state:%d invalid\n", __FUNCTION__, 2445, pCtx->state);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pDecOP = pCtx->pDecOpenInfo;
    pcodec3_device = codec3_get_device_info(0);

    switch (eType)
    {
        case E_MHAL_VDEC_REC_REF_RING:
        {
            MHAL_VDEC_RecRefRing_t *pVDecRecRefRing = (MHAL_VDEC_RecRefRing_t *)pstParam;

            if (VDEC_CHECK_VERSION(pVDecRecRefRing, MHAL_VDEC_RecRefRing_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVDecRecRefRing->eRecRefRingMode = pDecOP->inPlaceBufferMode;
            pVDecRecRefRing->u32MaxVerticalMV = pDecOP->maxVerticalMV;
        }
        break;
        case E_MHAL_VDEC_INPUT_MODE:
        {
            MHAL_VDEC_InPutMode_t *pVDecInputMode = (MHAL_VDEC_InPutMode_t *)pstParam;

            if (VDEC_CHECK_VERSION(pVDecInputMode, MHAL_VDEC_InPutMode_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (pDecOP->bitstreamMode == BS_MODE_INTERRUPT)
            {
                pVDecInputMode->eInputMode = E_MHAL_VDEC_INPUT_INTERRUPT;
            }
            else if (pDecOP->bitstreamMode == BS_MODE_PIC_END)
            {
                pVDecInputMode->eInputMode = E_MHAL_VDEC_INPUT_PIC_END;
            }
            else
            {
                VDEC_ERR("invalid bitstreamMode:%d\n", pDecOP->bitstreamMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
        }
        break;
        case E_MHAL_VDEC_OUTPUT_SCALE:
        {
            MHAL_VDEC_OUTPUT_SCALE_t *pVDecOutputScale = (MHAL_VDEC_OUTPUT_SCALE_t *)pstParam;
            ScalerInfo sclInfo = {0};

            if (VDEC_CHECK_VERSION(pVDecOutputScale, MHAL_VDEC_OUTPUT_SCALE_t))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (VPU_GiveCmdDec(pCtx->pHandle, DEC_GET_SCALER_INFO, &sclInfo) != RETCODE_SUCCESS)
            {
                VDEC_ERR("Failed to VPU_GiveCmdDec(DEC_GET_SCALER_INFO)\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            pVDecOutputScale->bEnableScale = sclInfo.enScaler;
            pVDecOutputScale->u32ScaleWidth = sclInfo.scaleWidth;
            pVDecOutputScale->u32ScaleHeight = sclInfo.scaleHeight;
        }
        break;
        default:
            VDEC_DBG("[%s %d]\n", __FUNCTION__, 2534);
            if (eType <= E_MHAL_VDEC_IDX || eType >= E_MHAL_VDEC_IDX_MAX)
            {
                VDEC_ERR("In %s command 0x%x is not support!\n", __func__, eType);
                eError = E_MHAL_ERR_NOT_SUPPORT;
            }
            break;
    }

    return eError;
}

MS_S32 MHAL_VDEC_DecodeOneFrame(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InOutBuf_t *pstInOutBuf)
{
    MHAL_ErrCode_e eError = 0;
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    DecParam *decParam = NULL;
    RetType result;
    CodecDevStatic_t *pDevStat;
    VlcBuffer *vlcBuf;
    codec_status_e eTempStatus;

    if (pCtx == NULL || pCtx->pHandle == NULL)
    {
        VDEC_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 2560);
        return E_MHAL_ERR_NULL_PTR;
    }

    VDEC_DBG("[in %s %d] hInst:%p    pCtx->pHandle:%p    decParam:%p\n", __FUNCTION__, 2557, hInst, pCtx->pHandle,
             decParam);

    if (pCtx->state < CODEC_STATE_STREAM_ON)
    {
        VDEC_ERR("[%s %d] Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 2564, pCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    if (pCtx->pDecOpenInfo->customDisableFlag && pCtx->bEndOfDecode)
    {
        VDEC_ERR("In %s decode one frame is not support after stream end! err = %x\n", __FUNCTION__,
                 E_MHAL_ERR_NOT_SUPPORT);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    if (pCtx->eStatus != CODEC_STATE_IDLE && pCtx->eStatus != CODEC_STATE_HEADER_DONE)
    {
        VDEC_ERR("[%s %d] eStatus[%d]: decoding is running.\n", __FUNCTION__, 2575, pCtx->eStatus);
        return E_MHAL_ERR_BUSY;
    }

    decParam = &pCtx->decParam;
    pDevStat = &pCtx->pDevHandle->dev_stat;
    pCtx->u_fireincnt++;
    CamOsGetMonotonicTime(&pDevStat->decode_start_time);
    VdecDoneStart.total_time[0] += CodecTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->decode_start_time);
    VdecDoneStart.total_time[1] += CodecTimespecDiffNs(&pDevStat->utilization_end, &pDevStat->decode_start_time);

    eError = _UpdateVdecDynamicSramInfo(pCtx, pstInOutBuf);
    if (eError)
    {
        VDEC_ERR("chn=%d _UpdateVdecDynamicSramInfo return error=%d\n", pCtx->u8CtxId, eError);
        return eError;
    }

    switch (pstInOutBuf->eSkipMode)
    {
        case E_MHAL_VDEC_SKIP_NON_IRAP:
            decParam->skipframeMode = 1;
            break;
        case E_MHAL_VDEC_SKIP_NON_REF:
            decParam->skipframeMode = 2;
            break;
        default:
            decParam->skipframeMode = 0;
            break;
    }

    decParam->repeat_frame = pstInOutBuf->bRepeatFrame;
    if (decParam->repeat_frame)
    {
        if (pCtx->pDecOpenInfo->bwOptimization)
        {
            VDEC_WRN("repeat frame should close none reference writing fbc\n");
        }

        if (pCtx->pDecOpenInfo->bitstreamMode != BS_MODE_PIC_END)
        {
            VDEC_ERR("only pic end mode support repeat frame decoding\n");
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
    }

    decParam->u8IgnoreTid = 1;

    pCtx->u_firemidcnt++;

    if (pCtx->pDecOpenInfo->customDisableFlag == 0)
    {
        MS_S32 s32Ret = MHAL_VDEC_CheckDecodeParaValid(pCtx, pstInOutBuf);
        if (s32Ret)
            return s32Ret;
    }

    vlcBuf = GetFreeVlcBuffer();
    if (vlcBuf == NULL)
    {
        VDEC_ERR("chn=%d no free vlc buffer\n", pCtx->u8CtxId);
        goto ERROR;
    }

    decParam->addrVlcBuf = vlcBuf->vb.phys_addr;
    decParam->vlcBufSize = vlcBuf->vb.size;

    pCtx->u_firecnt++;
    eTempStatus = pCtx->eStatus;
    pCtx->eStatus = CODEC_STATE_BUSY;
    result = VPU_DecStartOneFrame(pCtx->pHandle, decParam);
    if (result == RETCODE_SUCCESS)
    {
        SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_USING);
    }
    else
    {
        SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_FREE);
        VDEC_ERR("Chn %d start one frame failed, result: 0x%08x.\n", pCtx->pHandle->instIndex, result);
        pCtx->eStatus = eTempStatus;
        goto ERROR;
    }

    pCtx->u_fireoutcnt++;

    {
        CamOsTimespec_t timer;

        CamOsGetMonotonicTime(&timer);
        pCtx->stDecStatics[0].total_fire_time += CodecTimespecDiffNs(&pDevStat->decode_start_time, &timer);
        pCtx->stDecStatics[1].total_fire_time += CodecTimespecDiffNs(&pDevStat->decode_start_time, &timer);
    }

    return eError;

ERROR:
    return E_MHAL_ERR_BUSY;
}

MS_S32 MHAL_VDEC_DecodeFrameDone(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_DecResult_t *pstDecRet)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    DecOutputInfo decOutputInfo;
    CodecDevStatic_t *pDevStat;
    RetType result;
    DecParam *decParam;
    VlcBuffer *vlcBuf;
    uint32 uClk2ndpuRate;
    VcodecFWPerformance_t FWDecPerformace;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    uint64 timer_ns_diff;
    performance_stati *pDoneStart = &VdecDoneStart;

    CamOsGetMonotonicTime(&timer_start);

    VDEC_DBG("[%s %d]\n", __FUNCTION__, 2683);

    if (pCtx == NULL)
    {
        VDEC_ERR("[%s %d] ERR inst\n", __FUNCTION__, 2686);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->pHandle == NULL)
    {
        VDEC_ERR("[%s %d] ERR inst handle\n", __FUNCTION__, 2690);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->pDevHandle == NULL)
    {
        VDEC_ERR("[%s %d] ERR pCtx->pDevHandle\n", __FUNCTION__, 2694);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->pDevHandle->venc_dev == NULL)
    {
        VDEC_ERR("[%s %d] ERR pCtx->pDevHandle->venc_dev\n", __FUNCTION__, 2698);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pCtx->state < CODEC_STATE_STREAM_ON)
    {
        VDEC_ERR("Please call STREAM_ON first!!! (state=%d).\n", __FUNCTION__, 2702, pCtx->state);
        return E_MHAL_ERR_NOT_CONFIG;
    }

    decParam = &pCtx->decParam;
    pDevStat = &pCtx->pDevHandle->dev_stat;

    pCtx->u_doneincnt++;
    pCtx->u_donemidcnt++;

    memset(&decOutputInfo, 0, sizeof(DecOutputInfo));
    result = VPU_DecGetOutputInfo(pCtx->pHandle, &decOutputInfo);
    pCtx->u_donecnt++;
    if (decOutputInfo.sequenceChanged || (pCtx->pDecOpenInfo->customDisableFlag && pCtx->bEndOfDecode))
    {
        VDEC_INFO("chn=%d Seq change flag = %d, end of decode flag = %d, no need to free vlc buffer\n",
                  pCtx->u8CtxId, decOutputInfo.sequenceChanged, pCtx->bEndOfDecode);
    }
    else
    {
        vlcBuf = FindVlcBuffer(decOutputInfo.VLCOutBufBase);
        if (vlcBuf)
        {
            SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_FREE);
            VDEC_INFO("THE VLC BUFFER MARKED AS FREE %p\n", (void *)vlcBuf->vb.phys_addr);
        }
    }

    if (pCtx->pDecOpenInfo->customDisableFlag && pCtx->pHandle->CodecInfo->decInfo.endOfStream)
    {
        pCtx->bEndOfDecode = 1;
    }

    if (result != RETCODE_SUCCESS)
    {
        VDEC_ERR("Chn %d VPU_DecGetOutputInfo failed, result: 0x%08x.\n", pCtx->pHandle->instIndex, result);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (decOutputInfo.decodingSuccess)
    {
        _ErrorWarnDrv2Api(decOutputInfo.warnInfo, &pstDecRet->eStatus, pCtx->pDecOpenInfo->bitstreamFormat, 0);
        if (pstDecRet->eStatus != E_MHAL_VDEC_Result_SUCCESS)
        {
            pCtx->u32DecWarnCnt++;
            VDEC_KMSG("decode warnning 0x%x eStatus 0x%x\n", decOutputInfo.warnInfo, pstDecRet->eStatus);
        }
        pCtx->u32DecCnt++;
    }
    else
    {
        if (decOutputInfo.errorReason)
        {
            _ErrorWarnDrv2Api(decOutputInfo.errorReason, &pstDecRet->eStatus, pCtx->pDecOpenInfo->bitstreamFormat, 1);
            if (pstDecRet->eStatus != E_MHAL_VDEC_Result_ERROR_DEC_PIC_VCL_NOT_FOUND)
            {
                pCtx->u32DecErrCnt++;
                VDEC_ERR("chn=%d decode error 0x%x eStatus 0x%x\n", pCtx->u8CtxId, decOutputInfo.errorReason,
                         pstDecRet->eStatus);
            }
        }
    }

    pstDecRet->decPicWidth = decOutputInfo.decPicWidth;
    pstDecRet->decPicHeight = decOutputInfo.decPicHeight;
    if (decParam->crop_y_end && decParam->crop_x_end)
    {
        pstDecRet->dispPicWidth = decParam->crop_x_end + 1 - decParam->crop_x_st;
        pstDecRet->dispPicHeight = decParam->crop_y_end + 1 - decParam->crop_y_st;
    }
    else
    {
        pstDecRet->dispPicWidth = decOutputInfo.dispPicWidth;
        pstDecRet->dispPicHeight = decOutputInfo.dispPicHeight;
    }
    pstDecRet->phyBSRdPtr = decOutputInfo.rdPtr;
    pstDecRet->phyBSWrPtr = decOutputInfo.wrPtr;

    pstDecRet->stOutputYUVBufY.u64phyAddress = decOutputInfo.dispFrame.bufY;
    pstDecRet->stOutputYUVBufCb.u64phyAddress = decOutputInfo.dispFrame.bufCb;
    pstDecRet->stOutputYUVBufCr.u64phyAddress = decOutputInfo.dispFrame.bufCr;

    pstDecRet->stDecRect.u32X = decOutputInfo.rcDecoded.left;
    pstDecRet->stDecRect.u32Y = decOutputInfo.rcDecoded.top;
    pstDecRet->stDecRect.u32W = decOutputInfo.rcDecoded.right - decOutputInfo.rcDecoded.left;
    pstDecRet->stDecRect.u32H = decOutputInfo.rcDecoded.bottom - decOutputInfo.rcDecoded.top;

    pstDecRet->stDispRect.u32X = decOutputInfo.rcDisplay.left;
    pstDecRet->stDispRect.u32Y = decOutputInfo.rcDisplay.top;
    pstDecRet->stDispRect.u32W = decOutputInfo.rcDisplay.right - decOutputInfo.rcDisplay.left;
    pstDecRet->stDispRect.u32H = decOutputInfo.rcDisplay.bottom - decOutputInfo.rcDisplay.top;

    pstDecRet->stDecodedInfo.u32NalType = decOutputInfo.nalType;
    pstDecRet->stDecodedInfo.bUsedLongtermRef = decOutputInfo.refFlags;
    pstDecRet->stDecodedInfo.u32ErrMBNum = decOutputInfo.numOfErrMBs;
    pstDecRet->stDecodedInfo.u32TotMBNum = decOutputInfo.numOfTotMBs;
    pstDecRet->stDecodedInfo.u32FrmStartPos = decOutputInfo.bytePosFrameStart;
    pstDecRet->stDecodedInfo.u32FrmEndPos = decOutputInfo.bytePosFrameEnd;
    pstDecRet->stDecodedInfo.s32FrmDecodedIdx = decOutputInfo.indexFrameDecoded;
    pstDecRet->stDecodedInfo.s32FrmDisplayIdx = decOutputInfo.indexFrameDisplay;

    pstDecRet->u32SeqChanged = decOutputInfo.sequenceChanged;

    if (pstDecRet->u32SeqChanged)
    {
        pCtx->state = CODEC_STATE_SEQ_CHANGE;
    }

    pCtx->eStatus = CODEC_STATE_IDLE;
    pCtx->u_doneoutcnt++;
    pCtx->ePicType = decOutputInfo.picType;

    memset(&FWDecPerformace, 0, sizeof(VcodecFWPerformance_t));
    uClk2ndpuRate = pCtx->pDevHandle->venc_dev->clk_2ndpu_rate;
    FWDecPerformace.uSeekTime =
        (uint64)(decOutputInfo.decSeekEndTick - decOutputInfo.decSeekStartTick) * pCtx->cyclePerTick * 1000000
        / uClk2ndpuRate;
    FWDecPerformace.uParsingTime =
        (uint64)(decOutputInfo.decParseEndTick - decOutputInfo.decParseStartTick) * pCtx->cyclePerTick * 1000000
        / uClk2ndpuRate;
    FWDecPerformace.uDecodingTime =
        (uint64)(decOutputInfo.decDecodeEndTick - decOutputInfo.decDecodeStartTick) * pCtx->cyclePerTick * 1000000
        / uClk2ndpuRate;
    FWDecPerformace.uTotalTime =
        (uint64)(decOutputInfo.decDecodeEndTick - decOutputInfo.decHostCmdTick) * pCtx->cyclePerTick * 1000000
        / uClk2ndpuRate;
    FWDecPerformace.uTimeParseStartToDecStart =
        (uint64)(decOutputInfo.decDecodeStartTick - decOutputInfo.decParseStartTick) * pCtx->cyclePerTick * 1000000
        / uClk2ndpuRate;

    VDEC_INFO(
        "PicType%d, SeekTime %u.%03u, ParsingTime %u.%03u, DecodingTime %u.%03u, TotalTime %u.%03u, "
        "ParseStartToDecStartTime %u.%03u\n",
        decOutputInfo.picType, FWDecPerformace.uSeekTime / 1000, FWDecPerformace.uSeekTime % 1000,
        FWDecPerformace.uParsingTime / 1000, FWDecPerformace.uParsingTime % 1000,
        FWDecPerformace.uDecodingTime / 1000, FWDecPerformace.uDecodingTime % 1000, FWDecPerformace.uTotalTime / 1000,
        FWDecPerformace.uTotalTime % 1000, FWDecPerformace.uTimeParseStartToDecStart / 1000,
        FWDecPerformace.uTimeParseStartToDecStart % 1000);

    if (pCtx->ePicType == PIC_TYPE_I)
        pCtx->stFWDecPfStat[0] = FWDecPerformace;
    else
        pCtx->stFWDecPfStat[1] = FWDecPerformace;

    if (pCtx->stFWDecPfStat[2].uParsingTime <= FWDecPerformace.uParsingTime)
        pCtx->stFWDecPfStat[2] = FWDecPerformace;

    if (pCtx->stFWDecPfStat[3].uDecodingTime <= FWDecPerformace.uDecodingTime)
        pCtx->stFWDecPfStat[3] = FWDecPerformace;

    if (pCtx->stFWDecPfStat[4].uTotalTime <= FWDecPerformace.uTotalTime)
        pCtx->stFWDecPfStat[4] = FWDecPerformace;

    CamOsGetMonotonicTime(&timer);

    pCtx->stDecStatics[0].total_frame++;
    pCtx->stDecStatics[1].total_frame++;
    pCtx->stDecStatics[2].total_frame++;
    pCtx->stDecStatics[3].total_frame++;
    pCtx->stDecStatics[0].total_time += CodecTimespecDiffNs(&pDevStat->decode_start_time, &timer);
    pCtx->stDecStatics[1].total_time += CodecTimespecDiffNs(&pDevStat->decode_start_time, &timer);
    pCtx->stDecStatics[0].total_isr_time += pDevStat->decode_total_ns0;
    pCtx->stDecStatics[1].total_isr_time += pDevStat->decode_total_ns0;
    pCtx->stDecStatics[0].total_isr_done_time += CodecTimespecDiffNs(&pDevStat->isr_end_time, &timer);
    pCtx->stDecStatics[1].total_isr_done_time += CodecTimespecDiffNs(&pDevStat->isr_end_time, &timer);
    pCtx->stDecStatics[0].total_done_time += CodecTimespecDiffNs(&timer_start, &timer);
    pCtx->stDecStatics[1].total_done_time += CodecTimespecDiffNs(&timer_start, &timer);
    pDoneStart->total_frame[0]++;
    pDoneStart->total_frame[1]++;
    pCtx->stFWDecPfStat[6].uSeekTime += FWDecPerformace.uSeekTime;
    pCtx->stFWDecPfStat[6].uParsingTime += FWDecPerformace.uParsingTime;
    pCtx->stFWDecPfStat[6].uDecodingTime += FWDecPerformace.uDecodingTime;
    pCtx->stFWDecPfStat[6].uTotalTime += FWDecPerformace.uTotalTime;
    pCtx->stFWDecPfStat[6].uTimeParseStartToDecStart += FWDecPerformace.uTimeParseStartToDecStart;
    pCtx->stFWDecPfStat[8].uSeekTime += FWDecPerformace.uSeekTime;
    pCtx->stFWDecPfStat[8].uParsingTime += FWDecPerformace.uParsingTime;
    pCtx->stFWDecPfStat[8].uDecodingTime += FWDecPerformace.uDecodingTime;
    pCtx->stFWDecPfStat[8].uTotalTime += FWDecPerformace.uTotalTime;
    pCtx->stFWDecPfStat[8].uTimeParseStartToDecStart += FWDecPerformace.uTimeParseStartToDecStart;

    if (pCtx->ePicType == PIC_TYPE_I)
    {
        pCtx->stDecStatics[0].total_i_frame++;
        pCtx->stDecStatics[1].total_i_frame++;
        pCtx->stDecStatics[0].total_i_isr_done_time += pDevStat->decode_total_ns0;
        pCtx->stDecStatics[1].total_i_isr_done_time += pDevStat->decode_total_ns0;
    }
    else
    {
        pCtx->stDecStatics[0].total_p_frame++;
        pCtx->stDecStatics[1].total_p_frame++;
        pCtx->stDecStatics[0].total_p_isr_done_time += pDevStat->decode_total_ns0;
        pCtx->stDecStatics[1].total_p_isr_done_time += pDevStat->decode_total_ns0;
    }

    pDevStat->decode_total_ns0 = 0;

    CamOsGetMonotonicTime(&timer);
    if (CodecTimespecDiffNs(&pDoneStart->start[0], &timer) > 1000000000ULL && pDoneStart->total_frame[0])
    {
        pDoneStart->start[0] = timer;
        pDoneStart->av_time[0] =
            CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000, &g_uiremainder);
        pDoneStart->total_time[0] = 0;
        pDoneStart->total_frame[0] = 0;
    }

    if (CodecTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
    {
        pDoneStart->start[1] = timer;
        pDoneStart->av_time[1] =
            CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000, &g_uiremainder);
        pDoneStart->total_time[1] = 0;
        pDoneStart->total_frame[1] = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = CodecTimespecDiffNs(&pCtx->stDecStatics[0].rc_calc_start, &timer);
    if (timer_ns_diff > 1000000000ULL && pCtx->stDecStatics[0].total_frame)
    {
        pCtx->stDecStatics[0].rc_calc_start = timer;
        pCtx->stDecStatics[0].fps_x100 =
            CamOsMathDivU64(pCtx->stDecStatics[0].total_frame * 100000000000ULL, timer_ns_diff, &g_uiremainder);
        pCtx->stDecStatics[0].av_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[0].total_time, pCtx->stDecStatics[0].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[0].av_fire_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[0].total_fire_time, pCtx->stDecStatics[0].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[0].av_isr_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[0].total_isr_time, pCtx->stDecStatics[0].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[0].av_done_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[0].total_done_time, pCtx->stDecStatics[0].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[0].av_isr_done_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[0].total_isr_done_time, pCtx->stDecStatics[0].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[0].av_done_start_time_ms = pDoneStart->av_time[0];
        if (pCtx->stDecStatics[0].total_i_frame)
        {
            pCtx->stDecStatics[0].av_i_isr_time_ms =
                CamOsMathDivU64(pCtx->stDecStatics[0].total_i_isr_done_time,
                                pCtx->stDecStatics[0].total_i_frame * 10000, &g_uiremainder);
            pCtx->stDecStatics[0].total_i_frame = 0;
            pCtx->stDecStatics[0].total_i_isr_done_time = 0;
        }
        if (pCtx->stDecStatics[0].total_p_frame)
        {
            pCtx->stDecStatics[0].av_p_isr_time_ms =
                CamOsMathDivU64(pCtx->stDecStatics[0].total_p_isr_done_time,
                                pCtx->stDecStatics[0].total_p_frame * 10000, &g_uiremainder);
        }

        pCtx->stFWDecPfStat[5].uSeekTime = pCtx->stFWDecPfStat[6].uSeekTime / pCtx->stDecStatics[0].total_frame;
        pCtx->stFWDecPfStat[5].uParsingTime = pCtx->stFWDecPfStat[6].uParsingTime / pCtx->stDecStatics[0].total_frame;
        pCtx->stFWDecPfStat[5].uDecodingTime =
            pCtx->stFWDecPfStat[6].uDecodingTime / pCtx->stDecStatics[0].total_frame;
        pCtx->stFWDecPfStat[5].uTotalTime = pCtx->stFWDecPfStat[6].uTotalTime / pCtx->stDecStatics[0].total_frame;
        pCtx->stFWDecPfStat[5].uTimeParseStartToDecStart =
            pCtx->stFWDecPfStat[6].uTimeParseStartToDecStart / pCtx->stDecStatics[0].total_frame;
        pCtx->stFWDecPfStat[6].uSeekTime = 0;
        pCtx->stFWDecPfStat[6].uParsingTime = 0;
        pCtx->stFWDecPfStat[6].uDecodingTime = 0;
        pCtx->stFWDecPfStat[6].uTotalTime = 0;
        pCtx->stFWDecPfStat[6].uTimeParseStartToDecStart = 0;

        pCtx->stDecStatics[0].total_frame = 0;
        pCtx->stDecStatics[0].total_time = 0;
        pCtx->stDecStatics[0].total_fire_time = 0;
        pCtx->stDecStatics[0].total_isr_time = 0;
        pCtx->stDecStatics[0].total_done_time = 0;
        pCtx->stDecStatics[0].total_isr_done_time = 0;
        pCtx->stDecStatics[0].total_p_frame = 0;
        pCtx->stDecStatics[0].total_p_isr_done_time = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = CodecTimespecDiffNs(&pCtx->stDecStatics[1].rc_calc_start, &timer);
    if (timer_ns_diff > 3000000000ULL && pCtx->stDecStatics[1].total_frame)
    {
        pCtx->stDecStatics[1].rc_calc_start = timer;
        pCtx->stDecStatics[1].fps_x100 =
            CamOsMathDivU64(pCtx->stDecStatics[1].total_frame * 100000000000ULL, timer_ns_diff, &g_uiremainder);
        pCtx->stDecStatics[1].av_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[1].total_time, pCtx->stDecStatics[1].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[1].av_fire_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[1].total_fire_time, pCtx->stDecStatics[1].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[1].av_isr_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[1].total_isr_time, pCtx->stDecStatics[1].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[1].av_done_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[1].total_done_time, pCtx->stDecStatics[1].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[1].av_isr_done_time_ms = CamOsMathDivU64(
            pCtx->stDecStatics[1].total_isr_done_time, pCtx->stDecStatics[1].total_frame * 10000, &g_uiremainder);
        pCtx->stDecStatics[1].av_done_start_time_ms = pDoneStart->av_time[1];
        if (pCtx->stDecStatics[1].total_i_frame)
        {
            pCtx->stDecStatics[1].av_i_isr_time_ms =
                CamOsMathDivU64(pCtx->stDecStatics[1].total_i_isr_done_time,
                                pCtx->stDecStatics[1].total_i_frame * 10000, &g_uiremainder);
            pCtx->stDecStatics[1].total_i_frame = 0;
            pCtx->stDecStatics[1].total_i_isr_done_time = 0;
        }
        if (pCtx->stDecStatics[1].total_p_frame)
        {
            pCtx->stDecStatics[1].av_p_isr_time_ms =
                CamOsMathDivU64(pCtx->stDecStatics[1].total_p_isr_done_time,
                                pCtx->stDecStatics[1].total_p_frame * 10000, &g_uiremainder);
        }

        pCtx->stFWDecPfStat[7].uSeekTime = pCtx->stFWDecPfStat[8].uSeekTime / pCtx->stDecStatics[1].total_frame;
        pCtx->stFWDecPfStat[7].uParsingTime = pCtx->stFWDecPfStat[8].uParsingTime / pCtx->stDecStatics[1].total_frame;
        pCtx->stFWDecPfStat[7].uDecodingTime =
            pCtx->stFWDecPfStat[8].uDecodingTime / pCtx->stDecStatics[1].total_frame;
        pCtx->stFWDecPfStat[7].uTotalTime = pCtx->stFWDecPfStat[8].uTotalTime / pCtx->stDecStatics[1].total_frame;
        pCtx->stFWDecPfStat[7].uTimeParseStartToDecStart =
            pCtx->stFWDecPfStat[8].uTimeParseStartToDecStart / pCtx->stDecStatics[1].total_frame;
        pCtx->stFWDecPfStat[8].uSeekTime = 0;
        pCtx->stFWDecPfStat[8].uParsingTime = 0;
        pCtx->stFWDecPfStat[8].uDecodingTime = 0;
        pCtx->stFWDecPfStat[8].uTotalTime = 0;
        pCtx->stFWDecPfStat[8].uTimeParseStartToDecStart = 0;

        pCtx->stDecStatics[1].total_frame = 0;
        pCtx->stDecStatics[1].total_time = 0;
        pCtx->stDecStatics[1].total_fire_time = 0;
        pCtx->stDecStatics[1].total_isr_time = 0;
        pCtx->stDecStatics[1].total_done_time = 0;
        pCtx->stDecStatics[1].total_isr_done_time = 0;
        pCtx->stDecStatics[1].total_p_frame = 0;
        pCtx->stDecStatics[1].total_p_isr_done_time = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = CodecTimespecDiffNs(&pCtx->stDecStatics[2].rc_calc_start, &timer);
    if (timer_ns_diff > 5000000000ULL)
    {
        pCtx->stDecStatics[2].rc_calc_start = timer;
        pCtx->stDecStatics[2].fps_x100 =
            CamOsMathDivU64(pCtx->stDecStatics[2].total_frame * 100000000000ULL, timer_ns_diff, &g_uiremainder);
        pCtx->stDecStatics[2].total_frame = 0;
    }

    CamOsGetMonotonicTime(&timer);
    timer_ns_diff = CodecTimespecDiffNs(&pCtx->stDecStatics[3].rc_calc_start, &timer);
    if (timer_ns_diff > 10000000000ULL)
    {
        pCtx->stDecStatics[3].rc_calc_start = timer;
        pCtx->stDecStatics[3].fps_x100 =
            CamOsMathDivU64(pCtx->stDecStatics[3].total_frame * 100000000000ULL, timer_ns_diff, &g_uiremainder);
        pCtx->stDecStatics[3].total_frame = 0;
    }

    CamOsGetMonotonicTime(&pDevStat->utilization_end);

    return 0;
}

MS_S32 MHAL_VDEC_AddVlcBuffer(MHAL_VDEC_INST_HANDLE hInst)
{
    MhalVdecCtx *pCtx = (MhalVdecCtx *)hInst;
    VLCBufInfo info = {0};
    RetType ret;
    VlcBuffer *vlcBuf;
    codec_status_e eOriginalStatus;

    if (pCtx == NULL)
    {
        VDEC_ERR("In %s parameter pCtx is null! pCtx=%p\n", __FUNCTION__, pCtx);
        return E_MHAL_ERR_NULL_PTR;
    }

    if (pCtx->eStatus != CODEC_STATE_INSUFF_VLCBUF)
    {
        VDEC_ERR("inst[%d] going wrong AddVlcBuffer at status:%x !\n", pCtx->u8CtxId, pCtx->eStatus);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    ret = VPU_GiveCmdDec(pCtx->pHandle, DEC_GET_VLC_INFO, &info);
    if (ret != RETCODE_SUCCESS)
    {
        VDEC_ERR("<%s> Failed to DEC_GET_VLC_INFO(err:%d)\n", __FUNCTION__, ret);
        return E_MHAL_ERR_BUSY;
    }

    VDEC_INFO("<%s> VLC BUFFER : <%p, 0x%x>\n", __FUNCTION__, (void *)info.vlcBufBase, info.requiedVlcBufSize);

    vlcBuf = FindVlcBuffer(info.vlcBufBase);
    if (vlcBuf == NULL)
        return E_MHAL_ERR_ILLEGAL_PARAM;

    if (ReallocVlcBuffer(0, vlcBuf, info.requiedVlcBufSize))
    {
        SetVlcBufferState(vlcBuf, VLC_BUFFER_STATE_USING);

        info.vlcBufBase = vlcBuf->vb.phys_addr;
        info.requiedVlcBufSize = vlcBuf->vb.size;
        eOriginalStatus = pCtx->eStatus;
        pCtx->eStatus = CODEC_STATE_BUSY;
        ret = VPU_GiveCmdDec(pCtx->pHandle, DEC_UPDATE_VLC_INFO, &info);
        if (ret != RETCODE_SUCCESS)
        {
            VDEC_ERR("<%s> Failed to DEC_UPDATE_VLC_INFO(err:%d)\n", __FUNCTION__, ret);
            pCtx->eStatus = eOriginalStatus;
            return E_MHAL_ERR_BUSY;
        }

        VDEC_INFO("<%s> (%p, 0x%x)\n", __FUNCTION__, (void *)info.vlcBufBase, info.requiedVlcBufSize);
        return 0;
    }

    return E_MHAL_ERR_BUSY;
}

MS_S32 MHAL_VDEC_QueryBufSize(MHAL_VDEC_INST_HANDLE hInst, MHAL_VDEC_InternalBuf_t *pstParam)
{
    VDEC_ERR("MHAL_VDEC_QueryBufSize not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_VDEC_GetEngStatus(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VCODEC_Status_t *pstParam)
{
    VDEC_ERR("MHAL_VDEC_GetEngStatus not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_VDEC_DecodeAddInBuff(MHAL_VDEC_DEV_HANDLE hDev, MHAL_VDEC_AddInBuf_t *pstAddInBuf)
{
    VDEC_ERR("MHAL_VDEC_DecodeAddOutBuff not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_VDEC_DecodeCancel(MHAL_VDEC_INST_HANDLE hInst)
{
    VDEC_ERR("MHAL_VDEC_DecodeCancel not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_VDEC_CheckInstanceStatus(MHAL_VDEC_INST_HANDLE hInst, MHAL_VCODEC_InstanceStatus_e *penStatus)
{
    VDEC_ERR("MHAL_VDEC_CheckInstanceStatus not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}
