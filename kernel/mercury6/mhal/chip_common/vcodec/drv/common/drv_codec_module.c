#include "cam_os_wrapper.h"
#include "inc/drv_venc_sys.h"
#include "../../hal/m6/common/inc/mhve_def.h"
#include "../../hal/m6/fwVPU_if.h"
#include "../../hal/m6/mhve_ios.h"
#include "../sstar_v2/vdi/vdi.h"
#include "../sstar_v2/vpuapi/vpuapi.h"
#include "../sstar_v2/inc/drv_codec40_common.h"
#include "inc/drv_venc_module.h"
#include "inc/drv_vcodec_common.h"
#include "../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vcodec.h"
#include "../pub/mhal_venc.h"
#include "../jpe/common/inc/drv_jpe_module.h"
#include "inc/drv_venc_clk.h"
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include "cam_sysfs.h"

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_KMSG(fmt, args...)                                         \
    do                                                                 \
    {                                                                  \
        if (VEN_LOG_LEVEL > 1)                                         \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args);      \
        else if (VEN_LOG_LEVEL == 1)                                   \
            CamOsPrintf("\0017[ven-k][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_ASSERT(cond, line, msg)                                     \
    do                                                                  \
    {                                                                   \
        if (!(cond))                                                    \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg); \
    } while (0)

#define INREG16(x)     (*(volatile unsigned short *)(x))
#define OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define BRIGE_ENC_GP_CTRL_BASE 0xFD2C5200

#define W5_VPU_VINT_REASON_CLR         0x0034
#define W5_VPU_VINT_CLEAR              0x003C
#define W5_VPU_VPU_INT_STS             0x0044
#define W5_VPU_VINT_REASON             0x004C
#define W5_RET_BS_EMPTY_INST           0x01E4
#define W5_RET_QUEUE_CMD_DONE_INST     0x01E8
#define W5_RET_VLC_BUF_INST            0x01F0
#define W5_RET_SEQ_DONE_INSTANCE_INFO  0x01FC

#define INT_WAVE5_INIT_SEQ          6
#define INT_WAVE5_ENC_PIC           8
#define INT_WAVE5_ENC_SET_PARAM     9
#define INT_WAVE5_INSUFF_VLC_BUFFER 11
#define INT_WAVE5_ENC_TIMEOUT       12
#define INT_WAVE5_ENC_LOW_LATENCY   13
#define INT_WAVE5_BSBUF_FULL        15

#define MAX_CODEC_INST_NUM 32

static inline u32 get_inst_idx(u32 reg_val);
static inline u32 get_vpu_inst_idx(u32 *reason, u32 empty_inst, u32 vlc_inst, u32 done_inst, u32 other_inst);
struct MhalCodecDev_t *codec_irq_handler(int irq, MHAL_VCODEC_Status_t *pstStatus, codec_status_e *penStatus);
int codec_isr_process(int irq, void *priv);
int codec_dev_resume(void);
int codec_dev_reset(MhalCodecDev *mdev, CodecResetType_e eResetType);
void codec_module_func_reserve(void);
static int codec_probe(struct platform_device *pdev);
static int codec_remove(struct platform_device *pdev);
int drv_venc_init(void);
void drv_venc_exit(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

unsigned int clk_gating = 1;

module_param(clk_gating, uint, 0644);

int ven_mem_allc_release_cnt = 0;
ven_tag_entry ven_log_filters[VEN_LOG_TAG_MAX_NUM] = {
    {VEN_LOG_TAG_MHE_DEFAULT, "mhe", 1},
    {VEN_LOG_TAG_MFE_DEFAULT, "mfe", 1},
    {VEN_LOG_TAG_SYS, "sys", 1},
    {VEN_LOG_TAG_JPE_DEFAULT, "jpeg", 1},
    {VEN_LOG_TAG_JPE, "jpeg", 1},
    {VEN_LOG_TAG_JPE_IOS, "jios", 1},
    {VEN_LOG_TAG_JPE_OPS, "jops", 1},
    {VEN_LOG_TAG_JPE_DEV, "jdev", 1},
    {VEN_LOG_TAG_JPE_CTX, "jctx", 1},
    {VEN_LOG_TAG_JPE_ENC, "jenc", 1},
    {VEN_LOG_TAG_WRAPPER, "wrap", 1},
    {VEN_LOG_TAG_VPUAPI, "dbg", 1},
    {VEN_LOG_TAG_VPUAPI, "vapi", 1},
    {VEN_LOG_TAG_VPUFUN, "vfun", 1},
    {VEN_LOG_TAG_WAVE5, "waves", 1},
    {VEN_LOG_TAG_PRODUCT, "prod", 1},
    {VEN_LOG_TAG_VDI, "vdi", 1},
    {VCODEC_LOG_TAG_UT, "ut", 1},
    {VCODEC_LOG_TAG_DEFAULT, "vcodec", 1},
    {VDE_LOG_TAG_MHAL_DEFAULT, "vdec", 1},
};

static inline u32 get_inst_idx(u32 reg_val)
{
    u32 slot;

    for (slot = 0; slot < 3; slot++)
    {
        if (reg_val & (1 << (24 + slot)))
        {
            u32 inst_idx = (reg_val >> (slot * 8)) & 0xFF;

            if (inst_idx < MAX_CODEC_INST_NUM)
                return inst_idx;
            break;
        }
    }

    VEN_KMSG("error no instance in 0x%x\n", reg_val);
    return 0;
}

static inline u32 release_inst_slot(u32 reg_val, u32 inst_idx)
{
    u32 slot;

    for (slot = 0; slot < 3; slot++)
    {
        if ((reg_val & (1 << (24 + slot))) && ((reg_val >> (slot * 8)) & 0xFF) == inst_idx)
        {
            reg_val |= 0xFF << (slot * 8);
            reg_val = (reg_val & ~(3 << 28)) | (slot << 28);
            return reg_val & ~(1 << (24 + slot));
        }
    }
    return reg_val;
}

static inline u32 get_vpu_inst_idx(u32 *reason, u32 empty_inst, u32 vlc_inst, u32 done_inst, u32 other_inst)
{
    u32 inst_idx;
    u32 reg_val;
    u32 int_reason = *reason;
    const u32 max_inst_val = MAX_CODEC_INST_NUM - 1;

    if (int_reason & (1 << INT_WAVE5_BSBUF_FULL))
    {
        reg_val = empty_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_BSBUF_FULL);
    }
    else if (int_reason & (1 << INT_WAVE5_INSUFF_VLC_BUFFER))
    {
        reg_val = vlc_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_INSUFF_VLC_BUFFER);
    }
    else if (int_reason & (1 << INT_WAVE5_ENC_TIMEOUT))
    {
        reg_val = done_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_ENC_TIMEOUT);
    }
    else if (int_reason & (1 << INT_WAVE5_INIT_SEQ))
    {
        reg_val = done_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_INIT_SEQ);
    }
    else if (int_reason & (1 << INT_WAVE5_ENC_PIC))
    {
        reg_val = done_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_ENC_PIC);
    }
    else if (int_reason & (1 << INT_WAVE5_ENC_SET_PARAM))
    {
        reg_val = done_inst;
        inst_idx = get_inst_idx(reg_val);
        *reason = (1 << INT_WAVE5_ENC_SET_PARAM);
    }
    else if (int_reason & (1 << INT_WAVE5_ENC_LOW_LATENCY))
    {
        if (other_inst > max_inst_val)
            VEN_KMSG("%s:%dError inst:0x%x, 0x%x, 0x%x, 0x%x!!!!!.\n", __FUNCTION__, 162, empty_inst, vlc_inst,
                     done_inst, other_inst);
        inst_idx = other_inst & max_inst_val;
        *reason = (1 << INT_WAVE5_ENC_LOW_LATENCY);
    }
    else
    {
        VEN_WRN("int_reason 0x%x is not included in %s, and will use other_inst 0x%x\n", int_reason, __FUNCTION__,
                other_inst & 0xFF);
        inst_idx = other_inst & max_inst_val;
    }

    return inst_idx;
}

struct MhalCodecDev_t *codec_irq_handler(int irq, MHAL_VCODEC_Status_t *pstStatus, codec_status_e *penStatus)
{
    unsigned short val;
    unsigned int intr_reason = 0;
    unsigned int intr_inst_index;
    unsigned int empty_inst;
    unsigned int vlc_inst;
    unsigned int done_inst;
    unsigned int other_inst;
    struct MhalCodecDev_t *pDev = NULL;
    CodecDevStatic_t *pDevStat;
    MhalVencCtx *pEncCtx = NULL;
    MhalVdecCtx *pDecCtx = NULL;
    struct MhalCodecDev_t *mhal_vdec_dev = MHAL_VDEC_Get_GDev();
    struct MhalCodecDev_t *mhal_venc_dev = MHAL_VENC_Get_GDev();
    PhyAddr paRdPtr;
    PhyAddr paWrPtr;
    int size;
    ENC_QUERY_WRPTR_SEL encWrPtrSel = GET_ENC_PIC_DONE_WRPTR;

    pstStatus->eIrqSts = E_MHAL_VCODEC_OTHERS;
    pstStatus->phyCurrInBuf = 0;
    pstStatus->phyCurrOutBuf = 0;
    pstStatus->u32CurrOutBufSize = 0;

    val = INREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C);
    OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C, val | 0x1);
    OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C, val & ~0x1);

    VEN_DBG("irq intr_reason=0x%x status=0x%x.\n", codec3_read_register(0, W5_VPU_VINT_REASON),
            codec3_read_register(0, W5_VPU_VPU_INT_STS));

    if (codec3_read_register(0, W5_VPU_VPU_INT_STS))
    {
        intr_reason = codec3_read_register(0, W5_VPU_VINT_REASON);
        empty_inst = codec3_read_register(0, W5_RET_BS_EMPTY_INST);
        vlc_inst = codec3_read_register(0, W5_RET_VLC_BUF_INST);
        done_inst = codec3_read_register(0, W5_RET_QUEUE_CMD_DONE_INST);
        other_inst = codec3_read_register(0, W5_RET_SEQ_DONE_INSTANCE_INFO);

        intr_inst_index = get_vpu_inst_idx(&intr_reason, empty_inst, vlc_inst, done_inst, other_inst);

        if (mhal_venc_dev && mhal_venc_dev->p_mctx[intr_inst_index])
        {
            pEncCtx = (MhalVencCtx *)mhal_venc_dev->p_mctx[intr_inst_index];
            pDev = mhal_venc_dev;
            pDevStat = &pDev->dev_stat;
        }
        else if (mhal_vdec_dev && mhal_vdec_dev->p_mctx[intr_inst_index])
        {
            pDecCtx = (MhalVdecCtx *)mhal_vdec_dev->p_mctx[intr_inst_index];
            pDev = mhal_vdec_dev;
            pDevStat = &pDev->dev_stat;
        }
        else
        {
            VEN_KMSG(
                "error No codec inst exist: intr_reason=0x%x empty_inst=0x%x vlc_inst=0x%x done_inst=0x%x "
                "other_inst=0x%x intr_inst_index=0x%x.\n",
                intr_reason, empty_inst, vlc_inst, done_inst, other_inst, intr_inst_index);
            codec3_write_register(0, W5_VPU_VINT_REASON_CLR, intr_reason);
            codec3_write_register(0, W5_VPU_VINT_CLEAR, 1);
            return NULL;
        }

        VEN_DBG(
            "pEncCtx=%p intr_reason=0x%x empty_inst=0x%x vlc_inst=0x%x done_inst=0x%x other_inst=0x%x "
            "intr_inst_index=0x%x.\n",
            pEncCtx, intr_reason, empty_inst, vlc_inst, done_inst, other_inst, intr_inst_index);

        if (intr_reason == (1 << INT_WAVE5_BSBUF_FULL))
        {
            empty_inst = release_inst_slot(empty_inst, intr_inst_index);
            codec3_write_register(0, W5_RET_BS_EMPTY_INST, empty_inst);

            if (pEncCtx)
            {
                if (pEncCtx->eStatus != CODEC_STATE_BUSY)
                    VEN_KMSG("inst[%d] going wrong INT_BSBUF_FULL at status:%x !\n", intr_inst_index);

                pstStatus->eIrqSts = E_MHAL_VCODEC_BUF_RDY_UNDER_RUN;
                pEncCtx->eStatus = CODEC_STATE_OUTBUF_FULL;
                *penStatus = CODEC_STATE_OUTBUF_FULL;

                encWrPtrSel = GET_ENC_BSBUF_FULL_WRPTR;
                VPU_EncGiveCommand(pEncCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
                VPU_BitstreamBufGet(pEncCtx->pHandle, &paRdPtr, &paWrPtr, &size);
                pstStatus->phyCurrInBuf = pEncCtx->encParam.sourceFrame->bufY;
                pstStatus->phyCurrOutBuf = paRdPtr;
                pstStatus->u32CurrOutBufSize = size;
                pEncCtx->uEncodedSize += size;
                pEncCtx->u_isrcnt++;
                if (size != pEncCtx->encParam.picStreamBufferSize)
                    VEN_KMSG("inst[%d] picStreamBufferSize:0x%x != BufFullSzie:0x%x\n", intr_inst_index,
                             pEncCtx->encParam.picStreamBufferSize, size);
            }
            else if (pDecCtx)
            {
                if (pDecCtx->eStatus != CODEC_STATE_BUSY && pDecCtx->eStatus != CODEC_STATE_BSBUF_EMPTY)
                    VEN_KMSG("inst[%d] going wrong INT_BSBUF_FULL at status:%x !\n", intr_inst_index);

                pstStatus->eIrqSts = E_MHAL_VCODEC_BUF_RDY_UNDER_RUN;
                *penStatus = CODEC_STATE_BSBUF_EMPTY;

                VPU_DecGetBitstreamBuffer(pDecCtx->pHandle, &paRdPtr, &paWrPtr, &size);
                pstStatus->phyCurrInBuf = paRdPtr;
                pstStatus->phyCurrOutBuf = pDecCtx->decParam.addrLinearBufY;
                pDecCtx->u_isrcnt++;
            }
        }
        else if (intr_reason == (1 << INT_WAVE5_INSUFF_VLC_BUFFER))
        {
            vlc_inst = release_inst_slot(vlc_inst, intr_inst_index);
            codec3_write_register(0, W5_RET_VLC_BUF_INST, vlc_inst);

            if (pDecCtx)
            {
                pstStatus->eIrqSts = E_MHAL_VCODEC_INSUFF_VLC;
                pDecCtx->eStatus = CODEC_STATE_INSUFF_VLCBUF;
                *penStatus = CODEC_STATE_INSUFF_VLCBUF;
                pDecCtx->u_isrcnt++;
            }
            else if (pEncCtx)
            {
                pstStatus->eIrqSts = E_MHAL_VCODEC_RE_ENCODE;
                VPU_BitstreamBufGet(pEncCtx->pHandle, &paRdPtr, &paWrPtr, &size);
                pstStatus->phyCurrInBuf = pEncCtx->encParam.sourceFrame->bufY;
                pEncCtx->u_isrcnt++;
            }
        }
        else if (intr_reason == (1 << INT_WAVE5_INIT_SEQ) || intr_reason == (1 << INT_WAVE5_ENC_SET_PARAM))
        {
            done_inst = release_inst_slot(done_inst, intr_inst_index);
            codec3_write_register(0, W5_RET_QUEUE_CMD_DONE_INST, done_inst);

            if (intr_reason == (1 << INT_WAVE5_ENC_SET_PARAM))
            {
                if (pEncCtx)
                {
                    pEncCtx->u_isrcnt++;
                    pDev = NULL;
                }
            }
            else if (intr_reason == (1 << INT_WAVE5_INIT_SEQ) && pDecCtx)
            {
                pstStatus->eIrqSts = E_MHAL_VCODEC_INIT_SEQ;
                *penStatus = CODEC_STATE_HEADER_DONE;
                pDecCtx->u_isrcnt++;
                pDecCtx->u_seqinit_isrCnt++;
            }
        }
        else if (intr_reason & (1 << INT_WAVE5_ENC_PIC))
        {
            done_inst = release_inst_slot(done_inst, intr_inst_index);
            codec3_write_register(0, W5_RET_QUEUE_CMD_DONE_INST, done_inst);
            pstStatus->eIrqSts = E_MHAL_VCODEC_FRM_DONE;
            if (pEncCtx)
            {
                *penStatus = CODEC_STATE_DONE;
                pEncCtx->u_isrcnt++;
                pEncCtx->u_done_isrCnt++;

                CamOsGetMonotonicTime(&pDevStat->isr_end_time);
                pDevStat->encode_total_ns0 = CodecTimespecDiffNs(&pDevStat->encode_start_time, &pDevStat->isr_end_time);
            }
            else if (pDecCtx)
            {
                *penStatus = CODEC_STATE_DONE;
                pDecCtx->u_isrcnt++;
                pDecCtx->u_done_isrCnt++;

                CamOsGetMonotonicTime(&pDevStat->isr_end_time);
                pDevStat->decode_total_ns0 = CodecTimespecDiffNs(&pDevStat->decode_start_time, &pDevStat->isr_end_time);
            }
        }
        else if (intr_reason == (1 << INT_WAVE5_ENC_LOW_LATENCY))
        {
            done_inst = release_inst_slot(done_inst, intr_inst_index);
            codec3_write_register(0, W5_RET_QUEUE_CMD_DONE_INST, done_inst);

            encWrPtrSel = GET_ENC_LOW_LATENCY_WRPTR;
            VPU_EncGiveCommand(pEncCtx->pHandle, ENC_WRPTR_SEL, &encWrPtrSel);
            VPU_BitstreamBufGet(pEncCtx->pHandle, &paRdPtr, &paWrPtr, &size);
            pstStatus->phyCurrInBuf = pEncCtx->encParam.sourceFrame->bufY;
            pstStatus->phyCurrOutBuf = paRdPtr;
            pstStatus->u32CurrOutBufSize = size;
            pstStatus->eIrqSts = E_MHAL_VCODEC_SLICE_DONE;
            pEncCtx->eStatus = CODEC_STATE_SLICE_DONE;
            *penStatus = CODEC_STATE_SLICE_DONE;
            pEncCtx->u_isrcnt++;

            VEN_DBG("INT_WAVE5_ENC_LOW_LATENCY ll=%d, u_firecnt=0x%x, %p, %p, %x, in=0x%x,0x%x\n",
                    pEncCtx->encParam.vcpuHostLowLatencyEn, pEncCtx->u_firecnt, (void *)paRdPtr, (void *)paWrPtr, size,
                    pEncCtx->encParam.picStreamBufferAddr, pEncCtx->encParam.picStreamBufferSize);
        }
        else if (intr_reason == (1 << INT_WAVE5_ENC_TIMEOUT))
        {
            done_inst = release_inst_slot(done_inst, intr_inst_index);

            pstStatus->eIrqSts = E_MHAL_VCODEC_HW_TIMEOUT;
            if (pEncCtx)
            {
                *penStatus = CODEC_STATE_HW_TIMEOUT;
                pEncCtx->u_isrcnt++;
                pEncCtx->u_hwerr_isrCnt++;
                pDev->enErrState = CODEC_ERR_ENC;
                pEncCtx->enCtxErrState = CODEC_ERR_ENC;
            }
            else if (pDecCtx)
            {
                *penStatus = CODEC_STATE_HW_TIMEOUT;
                pDecCtx->u_isrcnt++;
                pDecCtx->u_hwerr_isrCnt++;
                pDev->enErrState = CODEC_ERR_DEC;
                pDecCtx->enCtxErrState = CODEC_ERR_DEC;
            }

            codec3_write_register(0, W5_RET_QUEUE_CMD_DONE_INST, done_inst);

            VEN_KMSG("instance %d error\n", intr_inst_index);
        }
        else
        {
            if (pEncCtx)
                pEncCtx->u_isrcnt++;
            else if (pDecCtx)
                pDecCtx->u_isrcnt++;
        }

        if (pEncCtx)
            pstStatus->phInst = pEncCtx;
        else
            pstStatus->phInst = pDecCtx;
    }

    codec3_write_register(0, W5_VPU_VINT_REASON_CLR, intr_reason);
    codec3_write_register(0, W5_VPU_VINT_CLEAR, 1);

    return pDev;
}

int codec_isr_process(int irq, void *priv)
{
    struct venc_device *venc_dev = (struct venc_device *)priv;
    struct MhalCodecDev_t *pDev;
    MHAL_VCODEC_Status_t status;
    codec_status_e codec_status = CODEC_STATE_NULL;
    MhalVencCtx *pEncCtx;
    MhalVdecCtx *pDecCtx;
    struct MhalCodecDev_t *mhal_venc_dev = MHAL_VENC_Get_GDev();
    struct MhalCodecDev_t *mhal_vdec_dev = MHAL_VDEC_Get_GDev();

    if ((mhal_venc_dev && mhal_venc_dev->venc_dev == venc_dev)
        || (mhal_vdec_dev && mhal_vdec_dev->venc_dev == venc_dev))
    {
        if (venc_dev->mhe_irq != irq)
            return -1;

        CamOsAtomicSet(&venc_dev->tIsrHandling, 1);

        pDev = codec_irq_handler(irq, &status, &codec_status);
        if (pDev)
        {
            if (status.eIrqSts == E_MHAL_VCODEC_HW_TIMEOUT)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.phInst = status.phInst;

                if (mhal_venc_dev == pDev)
                    stResetSts.eResetSts = E_MHAL_VCODEC_TASK_RESET;
                else
                    stResetSts.eResetSts = E_MHAL_VCODEC_TASK_TIMEOUT;

                if (mhal_venc_dev && mhal_venc_dev->RESET_CB && mhal_venc_dev->i_users > 0)
                    mhal_venc_dev->RESET_CB(irq, &stResetSts);

                stResetSts.eResetSts = (stResetSts.eResetSts == E_MHAL_VCODEC_TASK_RESET) ? E_MHAL_VCODEC_TASK_TIMEOUT
                                                                                          : E_MHAL_VCODEC_TASK_RESET;
                if (mhal_vdec_dev && mhal_vdec_dev->RESET_CB && mhal_vdec_dev->i_users > 0)
                    mhal_vdec_dev->RESET_CB(irq, &stResetSts);
            }
            else
            {
                if (pDev->ISR_CB)
                    pDev->ISR_CB(irq, &status);
            }

            if (mhal_venc_dev == pDev)
            {
                pEncCtx = (MhalVencCtx *)status.phInst;
                if (pEncCtx && codec_status != CODEC_STATE_OUTBUF_FULL && codec_status != CODEC_STATE_SLICE_DONE)
                    pEncCtx->eStatus = codec_status;
            }
            else if (mhal_vdec_dev == pDev)
            {
                pDecCtx = (MhalVdecCtx *)status.phInst;
                if (pDecCtx && codec_status != CODEC_STATE_INSUFF_VLCBUF)
                    pDecCtx->eStatus = codec_status;
            }
        }

        CamOsAtomicSet(&venc_dev->tIsrHandling, 0);
    }

    return 0;
}

int codec_dev_resume(void)
{
    if (VPU_SWReset(0, SW_RESET_SAFETY, NULL) != RETCODE_SUCCESS)
        VEN_WRN("vcpu recover fail\n");

    {
        struct MhalCodecDev_t *mhal_venc_dev = MHAL_VENC_Get_GDev();

        struct MhalCodecDev_t *mhal_vdec_dev = MHAL_VDEC_Get_GDev();

        MHAL_VCODEC_Reset_Status_t stRestSts;
        stRestSts.eResetSts = E_MHAL_VCODEC_TASK_NORMAL;

        if (mhal_venc_dev && mhal_venc_dev->RESET_CB)
            mhal_venc_dev->RESET_CB(mhal_venc_dev->venc_dev->mhe_irq, &stRestSts);

        if (mhal_vdec_dev && mhal_vdec_dev->RESET_CB)
            mhal_vdec_dev->RESET_CB(mhal_vdec_dev->venc_dev->mhe_irq, &stRestSts);
    }

    return 0;
}

int codec_dev_reset(MhalCodecDev *mdev, CodecResetType_e eResetType)
{
    struct venc_device *venc_dev = mdev->venc_dev;
    RetType ret;
    unsigned short val;
    uint32 u32Temp;
    int32 s32TimeoutCnt = 100;
    uint8 i;
    MhalVencCtx *pstEncCtx;
    MhalVdecCtx *pstDecCtx;
    MhalCodecDev *pstMhalVdecDev = MHAL_VDEC_Get_GDev();
    MhalCodecDev *pstMhalVencDev = MHAL_VENC_Get_GDev();
    shm_dev_t *pshm_dev_info;
    codec3_info_t *pstCodec3Device = codec3_get_device_info(0);

    u32Temp = CodecDevGetRegVirt(E_VENC_GP_REG_IDX);
    VEN_ASSERT(u32Temp == BRIGE_ENC_GP_CTRL_BASE, 558, "neq BRIGE_ENC_GP_CTRL_BASE");

    if (eResetType == CODEC_VENC_RESET || eResetType == CODEC_VDEC_RESET)
    {
        if (eResetType == CODEC_VENC_RESET)
        {
            if (pstMhalVencDev && pstMhalVencDev->inst_cnt)
            {
                for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                {
                    pstEncCtx = (MhalVencCtx *)pstMhalVencDev->p_mctx[i];
                    if (pstEncCtx && pstEncCtx->state != ENCODER_STATE_READY)
                    {
                        VEN_WRN("venc ctx:%p %d state %d error for reset\n", pstEncCtx, pstEncCtx->u8CtxId,
                                pstEncCtx->state);
                        return 2;
                    }
                }
            }

            if (!pstCodec3Device->bDoResetHandShake && pstMhalVdecDev && pstMhalVdecDev->inst_cnt)
            {
                for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                {
                    pstDecCtx = (MhalVdecCtx *)pstMhalVdecDev->p_mctx[i];
                    if (pstDecCtx && pstDecCtx->state != CODEC_STATE_STREAM_OFF && pstDecCtx->state != CODEC_STATE_READY)
                    {
                        VEN_WRN("vdec ctx %p %d state %d error for reset\n", pstDecCtx, pstDecCtx->u8CtxId,
                                pstDecCtx->state);
                        return 2;
                    }
                }
            }
        }
        else
        {
            if (pstMhalVdecDev && pstMhalVdecDev->inst_cnt)
            {
                for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                {
                    pstDecCtx = (MhalVdecCtx *)pstMhalVdecDev->p_mctx[i];
                    if (pstDecCtx && pstDecCtx->state != CODEC_STATE_STREAM_OFF && pstDecCtx->state != CODEC_STATE_READY)
                    {
                        VEN_WRN("vdec ctx %p %d state %d error for reset\n", pstDecCtx, pstDecCtx->u8CtxId,
                                pstDecCtx->state);
                        return 2;
                    }
                }
            }

            if (!pstCodec3Device->bDoResetHandShake && pstMhalVencDev && pstMhalVencDev->inst_cnt)
            {
                for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                {
                    pstEncCtx = (MhalVencCtx *)pstMhalVencDev->p_mctx[i];
                    if (pstEncCtx && pstEncCtx->state != ENCODER_STATE_READY)
                    {
                        VEN_WRN("venc ctx:%p %d state %d error for reset\n", pstEncCtx, pstEncCtx->u8CtxId,
                                pstEncCtx->state);
                        return 2;
                    }
                }
            }
        }

        if (CamOsAtomicIncReturn(&venc_dev->tFwReset) != 2 && pstCodec3Device->bDoResetHandShake)
        {
            if (eResetType == CODEC_VENC_RESET)
            {
                if (pstMhalVdecDev && pstMhalVdecDev->inst_cnt)
                    return 1;
            }
            else
            {
                if (pstMhalVencDev && pstMhalVencDev->inst_cnt)
                    return 1;
            }
        }

        venc_clock_on(venc_dev, 1);

        val = INREG16(u32Temp + 0x8C);
        OUTREG16(u32Temp + 0x8C, val | 0x1);
        OUTREG16(u32Temp + 0x8C, val & ~0x1);

        codec_dev_preset();

        if (codec_load_firmware() < 0)
        {
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>venc reload firmware fail<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            return -1;
        }

        pshm_dev_info = (shm_dev_t *)pstCodec3Device->devshm_vdb.virt_addr;

        if (pstMhalVencDev)
        {
            pstMhalVencDev->pshm_dev_info = pshm_dev_info;
        }

        if (pstMhalVdecDev)
        {
            pstMhalVdecDev->pshm_dev_info = pshm_dev_info;
        }

        if (eResetType == CODEC_VENC_RESET)
        {
            if (pstMhalVdecDev && pstMhalVdecDev->inst_cnt && pstMhalVdecDev->RESET_CB)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.eResetSts = E_MHAL_VCODEC_DEV_RESET_SUCCEED;
                stResetSts.phInst = NULL;
                pstMhalVdecDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);
            }
        }
        else
        {
            if (pstMhalVencDev && pstMhalVencDev->inst_cnt && pstMhalVencDev->RESET_CB)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.eResetSts = E_MHAL_VCODEC_DEV_RESET_SUCCEED;
                stResetSts.phInst = NULL;
                pstMhalVencDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);
            }
        }

        CamOsAtomicSet(&venc_dev->tPreReset, 0);
        CamOsAtomicSet(&venc_dev->tFwReset, 0);
    }
    else
    {
        if (CamOsAtomicIncReturn(&venc_dev->tPreReset) != 2 && pstCodec3Device->bDoResetHandShake)
        {
            if (eResetType == CODEC_VENC_PRE_RESET)
            {
                if (pstMhalVdecDev && pstMhalVdecDev->inst_cnt && pstMhalVdecDev->RESET_CB)
                {
                    MHAL_VCODEC_Reset_Status_t stResetSts;

                    stResetSts.phInst = NULL;
                    stResetSts.eResetSts = E_MHAL_VCODEC_DEV_HANG;
                    pstMhalVdecDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);

                    if (stResetSts.eResetSts != E_MHAL_VCODEC_DEV_PRE_RESET_SUCCEED)
                        return 1;

                    for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                    {
                        pstDecCtx = (MhalVdecCtx *)pstMhalVdecDev->p_mctx[i];
                        if (pstDecCtx && pstDecCtx->eStatus)
                            VEN_WRN("vdec ctx %p %d eStatus %d error for no handshake pre reset\n", pstDecCtx,
                                    pstDecCtx->u8CtxId, pstDecCtx->eStatus);
                    }

                    pstCodec3Device->bDoResetHandShake = 0;
                }
            }
            else if (eResetType == CODEC_VDEC_PRE_RESET)
            {
                if (pstMhalVencDev && pstMhalVencDev->inst_cnt && pstMhalVencDev->RESET_CB)
                {
                    MHAL_VCODEC_Reset_Status_t stResetSts;

                    stResetSts.eResetSts = E_MHAL_VCODEC_DEV_HANG;
                    stResetSts.phInst = NULL;
                    pstMhalVencDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);

                    if (stResetSts.eResetSts != E_MHAL_VCODEC_DEV_PRE_RESET_SUCCEED)
                        return 1;

                    for (i = 0; i < MAX_CODEC_INST_NUM; i++)
                    {
                        pstEncCtx = (MhalVencCtx *)pstMhalVencDev->p_mctx[i];
                        if (pstEncCtx && pstEncCtx->eStatus)
                            VEN_WRN("venc ctx:%p %d eStatus %d error for no handshake pre reset\n", pstEncCtx,
                                    pstEncCtx->u8CtxId, pstEncCtx->eStatus);
                    }

                    pstCodec3Device->bDoResetHandShake = 0;
                }
            }
        }

        pstCodec3Device->bVencDevReset = 1;

        val = INREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C);
        OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C, val | 0x1);
        OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x8C, val & ~0x1);

        OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x88, 0xFF);

        OUTREG16(BRIGE_ENC_GP_CTRL_BASE + 0x84, INREG16(BRIGE_ENC_GP_CTRL_BASE + 0x84) | 0xFE);

        while (CamOsAtomicRead(&venc_dev->tIsrHandling))
        {
            CamOsUsSleep(1000);
            s32TimeoutCnt--;
            if (s32TimeoutCnt == 0)
            {
                VEN_ERR("pre reset wait isr handler done tiemout\n");
                return 2;
            }
        }

        venc_clock_on(venc_dev, 0);

        ret = VPU_DeInit(0);
        if (ret != RETCODE_SUCCESS)
        {
            VEN_ERR("Failed to vpu deinit at %s, ret: 0x%08x.\n", __FUNCTION__, ret);
            return -1;
        }

        if (eResetType == CODEC_VENC_PRE_RESET)
        {
            if (pstMhalVdecDev && pstMhalVdecDev->inst_cnt && pstMhalVdecDev->RESET_CB)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.phInst = NULL;
                stResetSts.eResetSts = E_MHAL_VCODEC_DEV_PRE_RESET_SUCCEED;
                pstMhalVdecDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);
            }
        }
        else if (eResetType == CODEC_VDEC_PRE_RESET)
        {
            if (pstMhalVencDev && pstMhalVencDev->inst_cnt && pstMhalVencDev->RESET_CB)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.phInst = NULL;
                stResetSts.eResetSts = E_MHAL_VCODEC_DEV_PRE_RESET_SUCCEED;
                pstMhalVencDev->RESET_CB(venc_dev->mhe_irq, &stResetSts);
            }
        }
    }

    return 0;
}

void codec_module_func_reserve(void)
{
    VEN_WRN("reserve function for build\n");
}

uint8 mhal_mode = 0;

static int codec_probe(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_probe(pdev);
        return err;
    }

    if (strstr(pdev->name, "venc"))
    {
        err = venc_probe(pdev);
        return err;
    }

    CamOsPrintf("unknow hardware device\n");

    return -EINVAL;
}

static int codec_remove(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_remove(pdev);
        return err;
    }

    if (strstr(pdev->name, "venc"))
    {
        err = venc_remove(pdev);
        return err;
    }

    CamOsPrintf("unknow hardware device\n");

    return -EINVAL;
}

static const struct of_device_id codec_match_table[] = {
    {.compatible = "sstar,cedric-jpe"},
    {.compatible = "sstar,venc"},
    {},
};

struct platform_driver venc_drv = {
    .probe = codec_probe,
    .remove = codec_remove,
    .driver =
        {
            .name = "venc",
            .owner = THIS_MODULE,
            .of_match_table = of_match_ptr(codec_match_table),
        },
};

int __init drv_venc_init(void)
{
    mhal_mode = 1;
    CamPlatformDriverRegister(&venc_drv);

    return 0;
}

void __exit drv_venc_exit(void)
{
    CamPlatformDriverUnregister(&venc_drv);
    mhal_mode = 0;
}

EXPORT_SYMBOL(drv_venc_init);
EXPORT_SYMBOL(drv_venc_exit);
module_init(drv_venc_init);
module_exit(drv_venc_exit);
