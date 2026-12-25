#include "cam_os_wrapper.h"
#include "../../hal/common/inc/mhve_def.h"
#include "../../hal/common/inc/hal_vcodec_common.h"
#include "../../hal/i6c/fwVPU_if.h"
#include "../../hal/i6c/mhve_ios.h"
#include "../sstar_v2/vdi/vdi.h"
#include "../sstar_v2/vpuapi/vpuapi.h"
#include "../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../sstar_v2/inc/drv_codec40_common.h"
#include "inc/drv_codec_module.h"
#include "inc/drv_venc_module.h"
#include "inc/drv_vcodec_common.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_vcodec.h"
#include "inc/drv_venc_clk.h"
#include "../jpe/common/inc/drv_jpe_module.h"
#include <linux/module.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include "cam_sysfs.h"

#define VEN_ERR(fmt, args...)  CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_KMSG(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_INREG16(x)     (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y) (*(volatile unsigned short *)(x) = (y))

#define VENC_REG_ADDR(virt, off) ((unsigned long)(virt) + (off)*4)

#define VCODEC_ISR_BUS_REQ_REG 0xFD240248
#define VCODEC_VCPU_BUS_REQ_REG 0xFD24024C
#define VCODEC_RESET_BANK0     0xFD2CD000
#define VCODEC_RESET_BANK1     0xFD2CD200

#define W5_VPU_VINT_REASON_CLR        0x0034
#define W5_VPU_VINT_CLEAR             0x003C
#define W5_VPU_VPU_INT_STS            0x0044
#define W5_VPU_VINT_REASON            0x004C
#define W5_RET_BS_EMPTY_INST          0x01E4
#define W5_RET_QUEUE_CMD_DONE_INST    0x01E8
#define W5_RET_VLC_BUF_INST           0x01F0
#define W5_RET_SEQ_DONE_INSTANCE_INFO 0x01FC

#define INT_WAVE5_INIT_SEQ          6
#define INT_WAVE5_ENC_PIC           8
#define INT_WAVE5_ENC_SET_PARAM     9
#define INT_WAVE5_INSUFF_VLC_BUFFER 11
#define INT_WAVE5_ENC_TIMEOUT       12
#define INT_WAVE5_ENC_LOW_LATENCY   13
#define INT_WAVE5_BSBUF_FULL        15

#define MAX_CODEC_INST_NUM 64

MhalCodecDev *DrvVcodecIrqHandler(int s32Irq, MHAL_VCODEC_Status_t *pstStatus, codec_status_e *peStatus);
int DrvVcodecModuleInit(void);
void DrvVcodecModuleExit(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

int g_s32VenMemAllcReleaseCnt = 0;
ven_tag_entry g_stVenLogFilters[VEN_LOG_TAG_MAX_NUM] = {
    {VEN_LOG_TAG_MHE_DEFAULT, "mhe", 1},
    {VEN_LOG_TAG_MFE_DEFAULT, "mfe", 1},
    {VEN_LOG_TAG_SYS, "sys", 1},
    {VEN_LOG_TAG_JPE_DEFAULT, "jpeg", 1},
    {VEN_LOG_TAG_JPE_IOS, "jios", 1},
    {VEN_LOG_TAG_JPE_OPS, "jops", 1},
    {VEN_LOG_TAG_JPE_DEV, "jdev", 1},
    {VEN_LOG_TAG_JPE_CTX, "jctx", 1},
    {VEN_LOG_TAG_JPE_ENC, "jenc", 1},
    {VEN_LOG_TAG_WRAPPER, "wrap", 1},
    {VEN_LOG_TAG_DEBUG, "dbg", 1},
    {VEN_LOG_TAG_VPUAPI, "vapi", 1},
    {VEN_LOG_TAG_VPUFUN, "vfun", 1},
    {VEN_LOG_TAG_WAVE5, "waves", 1},
    {VEN_LOG_TAG_PRODUCT, "prod", 1},
    {VEN_LOG_TAG_VDI, "vdi", 1},
    {VEN_LOG_TAG_OPS, "vops", 1},
    {VCODEC_LOG_TAG_UT, "ut", 1},
    {VCODEC_LOG_TAG_DEFAULT, "vcodec", 1},
    {VDE_LOG_TAG_MHAL_DEFAULT, "vdec", 1},
};

static inline s32 _DrvVcodecClearInstReg(uint32 u32InternalCodec3DevId, u32 u32RegInstVal, u32 u32InstIdx,
                                         u32 u32ValidInstBits, u32 u32RegAddr)
{
    volatile U_RegInstIrq uRegVal;

    uRegVal.u32RegInstVal = u32RegInstVal;

    if (u32ValidInstBits == 0x1)
    {
        uRegVal.stRegInstVal.u32Inst0 = 0xFF;
        uRegVal.stRegInstVal.u32RdPtr = 0;
        uRegVal.stRegInstVal.u32ValidBits &= ~0x1;
    }
    else if (u32ValidInstBits == 0x2)
    {
        uRegVal.stRegInstVal.u32Inst1 = 0xFF;
        uRegVal.stRegInstVal.u32RdPtr = 1;
        uRegVal.stRegInstVal.u32ValidBits &= ~0x2;
    }
    else if (u32ValidInstBits == 0x4)
    {
        uRegVal.stRegInstVal.u32Inst2 = 0xFF;
        uRegVal.stRegInstVal.u32RdPtr = 2;
        uRegVal.stRegInstVal.u32ValidBits &= ~0x4;
    }
    else
    {
        VEN_ERR("pu32ValidInstBits error:0x%x,0x%x,0x%x,0x%x,0x%x.\n", u32RegInstVal, u32InstIdx, u32ValidInstBits,
                u32RegAddr, MAX_CODEC_INST_NUM);
        return 0;
    }

    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, u32RegAddr, uRegVal.u32RegInstVal);

    return 0;
}

static inline u32 _DrvVcodecGetInstIdx(u32 u32RegVal, u32 *pu32ValidInstBits)
{
    u32 u32InstIdx = 0;
    U_RegInstIrq uRegVal;

    *pu32ValidInstBits = 0;
    uRegVal.u32RegInstVal = u32RegVal;

    if (uRegVal.stRegInstVal.u32ValidBits & 0x1)
    {
        u32InstIdx = uRegVal.stRegInstVal.u32Inst0;
        *pu32ValidInstBits = 0x1;
    }
    else if (uRegVal.stRegInstVal.u32ValidBits & 0x2)
    {
        u32InstIdx = uRegVal.stRegInstVal.u32Inst1;
        *pu32ValidInstBits = 0x2;
    }
    else if (uRegVal.stRegInstVal.u32ValidBits & 0x4)
    {
        u32InstIdx = uRegVal.stRegInstVal.u32Inst2;
        *pu32ValidInstBits = 0x4;
    }
    else
    {
        VEN_KMSG("error channel index overflow:0x%x,0x%x.\n", u32RegVal, MAX_CODEC_INST_NUM);
    }

    return u32InstIdx;
}

static inline u32 _DrvVcodecGetVpuInstIdx(u32 *pu32Reason, u32 u32EmptyInst, u32 u32VlcInst, u32 u32DoneInst,
                                          u32 u32HwPendingInst, u32 *pu32ValidInstBits)
{
    u32 u32InstIdx;
    u32 u32RegVal;
    u32 u32IntReason = *pu32Reason;
    const u32 u32MaxInstVal = 0x1F;

    *pu32ValidInstBits = 0;

    if (u32IntReason & (1 << INT_WAVE5_BSBUF_FULL))
    {
        u32RegVal = u32EmptyInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_BSBUF_FULL);
    }
    else if (u32IntReason & (1 << INT_WAVE5_INSUFF_VLC_BUFFER))
    {
        u32RegVal = u32VlcInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_INSUFF_VLC_BUFFER);
    }
    else if (u32IntReason & (1 << INT_WAVE5_ENC_TIMEOUT))
    {
        u32RegVal = u32DoneInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_ENC_TIMEOUT);
    }
    else if (u32IntReason & (1 << INT_WAVE5_INIT_SEQ))
    {
        u32RegVal = u32DoneInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_INIT_SEQ);
    }
    else if (u32IntReason & (1 << INT_WAVE5_ENC_PIC))
    {
        u32RegVal = u32DoneInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_ENC_PIC);
    }
    else if (u32IntReason & (1 << INT_WAVE5_ENC_SET_PARAM))
    {
        u32RegVal = u32DoneInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_ENC_SET_PARAM);
    }
    else if (u32IntReason & (1 << INT_WAVE5_ENC_LOW_LATENCY))
    {
        u32RegVal = u32HwPendingInst;
        u32InstIdx = _DrvVcodecGetInstIdx(u32RegVal, pu32ValidInstBits);
        *pu32Reason = (1 << INT_WAVE5_ENC_LOW_LATENCY);
    }
    else
    {
        u32InstIdx = u32HwPendingInst & u32MaxInstVal;
    }

    return u32InstIdx;
}

void DrvVcodecResetMiu(int s32ResetClientIdNum)
{
    unsigned int u32ResetOffset[5] = {0x1C, 0x2C, 0x11, 0x21, 0x22};
    unsigned int u32PollOffset[5] = {0x30, 0x31, 0x30, 0x31, 0x31};
    unsigned int u32BankBaseAddr = VCODEC_RESET_BANK0;
    int32 s32TimeoutCnt;
    int32 i;
    volatile unsigned short u16RegValue;

    for (i = 0; i < s32ResetClientIdNum && i < 5; i++)
    {
        if (i > 1)
            u32BankBaseAddr = VCODEC_RESET_BANK1;

        s32TimeoutCnt = 100;

        VEN_OUTREG16(u32BankBaseAddr + u32ResetOffset[i] * 4, VEN_INREG16(u32BankBaseAddr + u32ResetOffset[i] * 4) | 0x1);

        do
        {
            u16RegValue = VEN_INREG16(u32BankBaseAddr + u32PollOffset[i] * 4);

            if (i < 2)
                u16RegValue &= 0x1000;
            else if (i == 4)
                u16RegValue &= 0x4;
            else
                u16RegValue &= 0x2;

            if (u16RegValue == 0)
                break;

            CamOsUsSleep(1000);
        } while (s32TimeoutCnt--);

        VEN_OUTREG16(u32BankBaseAddr + u32ResetOffset[i] * 4, VEN_INREG16(u32BankBaseAddr + u32ResetOffset[i] * 4) & ~0x1);
    }
}

MhalCodecDev *DrvVcodecIrqHandler(int s32Irq, MHAL_VCODEC_Status_t *pstStatus, codec_status_e *peStatus)
{
    unsigned short u16Val;
    unsigned int u32IntrReason = 0;
    unsigned int u32IntrInstIndex;
    unsigned int u32EmptyInst;
    unsigned int u32VlcInst;
    unsigned int u32DoneInst;
    unsigned int u32HwPendingInst;
    MhalCodecDev *pstMhalCodecDev = NULL;
    MhalVencCtx *pstEncCtx = NULL;
    struct venc_device *pstVencDev = NULL;
    uint32 u32InternalCodec3DevId;
    MhalCodecDev *pstMhalVencDev = NULL, *pstMhalVdecDev = NULL;
    PhyAddr u64RdPtr;
    PhyAddr u64WrPtr;
    uint32 u32Size;
    ENC_QUERY_WRPTR_SEL eEncWrPtrSel = GET_ENC_PIC_DONE_WRPTR;
    uint32 u32ValidInstBits = 0;
    uint32 u32BusRetry = 1000;

    pstStatus->eIrqSts = E_MHAL_VCODEC_OTHERS;
    pstStatus->phyCurrInBuf = 0;
    pstStatus->phyCurrOutBuf = 0;
    pstStatus->u32CurrOutBufSize = 0;
    pstStatus->stResolution.u32Width = 0;
    pstStatus->stResolution.u32Height = 0;
    pstStatus->stResolution.eFmt = 0;

    u32InternalCodec3DevId = DrvVcodec40IrqNum2InternalDevId(s32Irq, &pstMhalVencDev, &pstMhalVdecDev);

    if (pstMhalVencDev && pstMhalVencDev->pstVencDev)
        pstVencDev = pstMhalVencDev->pstVencDev;
    else if (pstMhalVdecDev && pstMhalVdecDev->pstVencDev)
        pstVencDev = pstMhalVdecDev->pstVencDev;

    u16Val = VEN_INREG16(VENC_REG_ADDR(pstVencDev->regBase[E_VENC_GP_REG_IDX], pstVencDev->regOffset[8]));
    VEN_OUTREG16(VENC_REG_ADDR(pstVencDev->regBase[E_VENC_GP_REG_IDX], pstVencDev->regOffset[8]), u16Val | 0x1);
    VEN_OUTREG16(VENC_REG_ADDR(pstVencDev->regBase[E_VENC_GP_REG_IDX], pstVencDev->regOffset[8]), u16Val & ~0x1);

    while (1)
    {
        VEN_OUTREG16(VCODEC_ISR_BUS_REQ_REG, VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) | 0x1);
        if (VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) & 0x1)
            break;
        if (--u32BusRetry == 0)
        {
            VEN_KMSG("wait bus request timeout\n");
            return NULL;
        }
        CamOsUsDelay(10);
    }

    if (DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_VPU_VPU_INT_STS))
    {
        u32IntrReason = DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_VPU_VINT_REASON);
        u32EmptyInst = DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_RET_BS_EMPTY_INST);
        u32VlcInst = DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_RET_VLC_BUF_INST);
        u32DoneInst = DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_RET_QUEUE_CMD_DONE_INST);
        u32HwPendingInst = DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_RET_SEQ_DONE_INSTANCE_INFO);

        u32IntrInstIndex = _DrvVcodecGetVpuInstIdx(&u32IntrReason, u32EmptyInst, u32VlcInst, u32DoneInst,
                                                   u32HwPendingInst, &u32ValidInstBits);

        if (u32IntrInstIndex < MAX_CODEC_INST_NUM && pstMhalVencDev && pstMhalVencDev->pCtx[u32IntrInstIndex])
        {
            pstEncCtx = (MhalVencCtx *)pstMhalVencDev->pCtx[u32IntrInstIndex];
            pstMhalCodecDev = pstMhalVencDev;
        }
        else
        {
            VEN_KMSG(
                "error No codec inst exist: u32IntrReason=0x%x u32EmptyInst=0x%x u32VlcInst=0x%x u32DoneInst=0x%x "
                "u32HwPendingInst=0x%x u32IntrInstIndex=0x%x.\n",
                u32IntrReason, u32EmptyInst, u32VlcInst, u32DoneInst, u32HwPendingInst, u32IntrInstIndex);
            if (u32ValidInstBits)
            {
                if (u32IntrReason == (1 << INT_WAVE5_BSBUF_FULL))
                    _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32EmptyInst, u32IntrInstIndex, u32ValidInstBits,
                                           W5_RET_BS_EMPTY_INST);
                else if (u32IntrReason == (1 << INT_WAVE5_INSUFF_VLC_BUFFER))
                    _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32VlcInst, u32IntrInstIndex, u32ValidInstBits,
                                           W5_RET_VLC_BUF_INST);
                else if (u32IntrReason == (1 << INT_WAVE5_ENC_LOW_LATENCY))
                    _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32HwPendingInst, u32IntrInstIndex, u32ValidInstBits,
                                           W5_RET_SEQ_DONE_INSTANCE_INFO);
                else
                    _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32DoneInst, u32IntrInstIndex, u32ValidInstBits,
                                           W5_RET_QUEUE_CMD_DONE_INST);
            }
            goto CLEAR;
        }

        if (u32IntrReason == (1 << INT_WAVE5_BSBUF_FULL))
        {
            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32EmptyInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_BS_EMPTY_INST);

            if (pstEncCtx->eStatus != CODEC_STATE_BUSY)
                VEN_KMSG("inst[%d] going wrong INT_BSBUF_FULL at stStatus:%x !\n", u32IntrInstIndex, pstEncCtx->eStatus);

            pstStatus->eIrqSts = E_MHAL_VCODEC_BUF_RDY_UNDER_RUN;
            pstEncCtx->eStatus = CODEC_STATE_OUTBUF_FULL;
            *peStatus = CODEC_STATE_OUTBUF_FULL;

            eEncWrPtrSel = GET_ENC_BSBUF_FULL_WRPTR;
            DrvVcodecVpuApiEncGiveCommand(pstEncCtx->pHandle, ENC_WRPTR_SEL, &eEncWrPtrSel);
            DrvVcodecVpuApiBitstreamBufGet(pstEncCtx->pHandle, &u64RdPtr, &u64WrPtr, &u32Size, 1);
            pstStatus->phyCurrInBuf = pstEncCtx->encParam.sourceFrame->bufY;
            pstStatus->phyCurrOutBuf = u64RdPtr;
            pstStatus->u32CurrOutBufSize = u32Size;
            pstEncCtx->uEncodedSize += u32Size;
            pstEncCtx->u32IsrCnt++;
            if (u32Size != pstEncCtx->encParam.picStreamBufferSize)
                VEN_KMSG("inst[%d] picStreamBufferSize:0x%x != BufFullSzie:0x%x\n", u32IntrInstIndex,
                         pstEncCtx->encParam.picStreamBufferSize, u32Size);
        }
        else if (u32IntrReason == (1 << INT_WAVE5_INSUFF_VLC_BUFFER))
        {
            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32VlcInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_VLC_BUF_INST);

            pstStatus->eIrqSts = E_MHAL_VCODEC_RE_ENCODE;
            pstStatus->phyCurrInBuf = pstEncCtx->encParam.sourceFrame->bufY;
            pstEncCtx->u32IsrCnt++;
        }
        else if (u32IntrReason == (1 << INT_WAVE5_INIT_SEQ) || u32IntrReason == (1 << INT_WAVE5_ENC_SET_PARAM))
        {
            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32DoneInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_QUEUE_CMD_DONE_INST);

            if (u32IntrReason == (1 << INT_WAVE5_ENC_SET_PARAM))
            {
                pstEncCtx->u32IsrCnt++;
                pstMhalCodecDev = NULL;
            }
        }
        else if (u32IntrReason & (1 << INT_WAVE5_ENC_PIC))
        {
            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32DoneInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_QUEUE_CMD_DONE_INST);

            pstStatus->eIrqSts = E_MHAL_VCODEC_FRM_DONE;
            *peStatus = CODEC_STATE_DONE;
            pstEncCtx->u32IsrCnt++;
            pstEncCtx->u32DoneIsrCnt++;
            CamOsGetMonotonicTime(&pstEncCtx->stVencStat.stIsrEndTime);
        }
        else if (u32IntrReason == (1 << INT_WAVE5_ENC_LOW_LATENCY))
        {
            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32HwPendingInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_SEQ_DONE_INSTANCE_INFO);

            eEncWrPtrSel = GET_ENC_LOW_LATENCY_WRPTR;
            DrvVcodecVpuApiEncGiveCommand(pstEncCtx->pHandle, ENC_WRPTR_SEL, &eEncWrPtrSel);
            DrvVcodecVpuApiBitstreamBufGet(pstEncCtx->pHandle, &u64RdPtr, &u64WrPtr, &u32Size, 1);
            pstStatus->phyCurrInBuf = pstEncCtx->encParam.sourceFrame->bufY;
            pstStatus->phyCurrOutBuf = u64RdPtr;
            pstStatus->u32CurrOutBufSize = u32Size;
            pstStatus->eIrqSts = E_MHAL_VCODEC_SLICE_DONE;
            pstEncCtx->eStatus = CODEC_STATE_SLICE_DONE;
            *peStatus = CODEC_STATE_SLICE_DONE;
            pstEncCtx->u32IsrCnt++;
        }
        else if (u32IntrReason == (1 << INT_WAVE5_ENC_TIMEOUT))
        {
            pstStatus->eIrqSts = E_MHAL_VCODEC_HW_TIMEOUT;
            *peStatus = CODEC_STATE_HW_TIMEOUT;
            pstEncCtx->u32IsrCnt++;
            pstEncCtx->u32HwErrIsrCnt++;
            pstMhalCodecDev->enErrState = CODEC_ERR_ENC;
            pstEncCtx->enCtxErrState = CODEC_ERR_ENC;

            _DrvVcodecClearInstReg(u32InternalCodec3DevId, u32DoneInst, u32IntrInstIndex, u32ValidInstBits,
                                   W5_RET_QUEUE_CMD_DONE_INST);

            VEN_KMSG("instance %d error pstMhalCodecDev=0x%x,0x%x,0x%X\n", u32IntrInstIndex,
                     pstMhalCodecDev->enErrState, pstMhalCodecDev->s32MagicNum,
                     pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId);
        }
        else
        {
            pstEncCtx->u32IsrCnt++;
        }

        pstStatus->phInst = pstEncCtx;
    }

CLEAR:
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_VPU_VINT_REASON_CLR, u32IntrReason);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_VPU_VINT_CLEAR, 1);

    VEN_OUTREG16(VCODEC_ISR_BUS_REQ_REG, VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) & ~0x1);

    return pstMhalCodecDev;
}

int DrvVcodecIsrProcess(int s32Irq, void *pPriv)
{
    struct venc_device *pstVencDev = (struct venc_device *)pPriv;
    MhalCodecDev *pstMhalCodecDev;
    MHAL_VCODEC_Status_t stStatus;
    codec_status_e eCodecStatus = CODEC_STATE_NULL;
    MhalVencCtx *pstEncCtx;
    MhalCodecDev *pstMhalVencDev = NULL, *pstMhalVdecDev = NULL;

    DrvVcodec40IrqNum2InternalDevId(s32Irq, &pstMhalVencDev, &pstMhalVdecDev);

    if ((pstMhalVencDev && pstMhalVencDev->pstVencDev == pstVencDev)
        || (pstMhalVdecDev && pstMhalVdecDev->pstVencDev == pstVencDev))
    {
        if (pstVencDev->mheIrq != s32Irq)
            return -1;

        CamOsAtomicSet(&pstVencDev->tIsrHandling, 1);

        pstMhalCodecDev = DrvVcodecIrqHandler(s32Irq, &stStatus, &eCodecStatus);
        if (pstMhalCodecDev)
        {
            if (stStatus.eIrqSts == E_MHAL_VCODEC_HW_TIMEOUT)
            {
                MHAL_VCODEC_Reset_Status_t stResetSts;

                stResetSts.phInst = stStatus.phInst;
                stResetSts.eResetSts = E_MHAL_VCODEC_TASK_RESET;

                if (pstMhalCodecDev->RESET_CB && pstMhalCodecDev->s32Users > 0)
                    pstMhalCodecDev->RESET_CB(s32Irq, &stResetSts);
            }
            else
            {
                if (pstMhalCodecDev->ISR_CB)
                    pstMhalCodecDev->ISR_CB(s32Irq, &stStatus);
            }

            if (pstMhalVencDev == pstMhalCodecDev)
            {
                pstEncCtx = (MhalVencCtx *)stStatus.phInst;
                if (pstEncCtx && eCodecStatus != CODEC_STATE_OUTBUF_FULL && eCodecStatus != CODEC_STATE_SLICE_DONE)
                    pstEncCtx->eStatus = eCodecStatus;
            }
        }

        CamOsAtomicSet(&pstVencDev->tIsrHandling, 0);
    }

    return 0;
}

int DrvVcodecDevResume(uint32 u32InternalCodec3DevId)
{
    MHAL_VCODEC_Reset_Status_t stRestSts;

    memset(&stRestSts, 0, sizeof(stRestSts));

    DrvVcodecVpuApiSWReset(u32InternalCodec3DevId, SW_RESET_SAFETY);

    if (u32InternalCodec3DevId < E_VCODEC_VENC_DEVICE_ID_MAX)
    {
        uint32 u32DevId = DrvVcodec40CodecDevId2MhalDevId(u32InternalCodec3DevId, 0);
        MhalCodecDev *pstMhalVencDev = DrvVcodecGetVencDev(u32DevId);

        if (pstMhalVencDev && pstMhalVencDev->RESET_CB)
            pstMhalVencDev->RESET_CB(pstMhalVencDev->pstVencDev->mheIrq, &stRestSts);
    }

    return 0;
}

static void _DrvVcodecTakeBusFromVcpu(void)
{
    VEN_OUTREG16(VCODEC_ISR_BUS_REQ_REG, VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) | 0x1);
    if (VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) & 0x1)
        return;

    VEN_OUTREG16(VCODEC_VCPU_BUS_REQ_REG, VEN_INREG16(VCODEC_VCPU_BUS_REQ_REG) & ~0x1);
    VEN_OUTREG16(VCODEC_ISR_BUS_REQ_REG, VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) | 0x1);
    if (!(VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) & 0x1))
        VEN_ERR("vcodec bus is not released\n");
}

int DrvVcodecDevReset(MhalCodecDev *pstMhalCodecDev, CodecResetType_e eResetType)
{
    struct venc_device *pstVencDev = pstMhalCodecDev->pstVencDev;
    RetType eRet;
    unsigned short u16Val;
    void *pRegVirtAddr;
    int32 s32TimeoutCnt = 100;
    uint8 i;
    uint32 u32InternalCodec3DevId = pstVencDev->u32InternalCodec3DevId;
    uint32 u32DevId;
    shm_dev_t *pstShmDevInfo;
    MhalVencCtx *pstEncCtx;
    MhalCodecDev *pstMhalVencDev = NULL;
    codec3_info_t *pstCodec3Device;

    if (eResetType == CODEC_VENC_PRE_RESET || eResetType == CODEC_VENC_RESET)
    {
        u32DevId = pstVencDev->u32DevId;
        pstMhalVencDev = DrvVcodecGetVencDev(u32DevId);
    }

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);
    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_GP_REG_IDX, pstVencDev);

    if (eResetType == CODEC_VENC_RESET || eResetType == CODEC_VDEC_RESET)
    {
        if (eResetType == CODEC_VENC_RESET && pstMhalVencDev && pstMhalVencDev->instCnt)
        {
            for (i = 0; i < MAX_CODEC_INST_NUM; i++)
            {
                pstEncCtx = (MhalVencCtx *)pstMhalVencDev->pCtx[i];
                if (pstEncCtx && pstEncCtx->state != ENCODER_STATE_READY)
                    return 2;
            }
        }

        _DrvVcodecTakeBusFromVcpu();
        DrvVencClkOn(pstVencDev, 1);

        u16Val = VEN_INREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]));
        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]), u16Val | 0x1);
        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]), u16Val & ~0x1);

        DrvVcodec40CodecDevPreset(u32InternalCodec3DevId);

        if (DrvVcodec40CodecLoadFirmware(u32InternalCodec3DevId) < 0)
        {
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>venc reload firmware fail<<<<<<<<<<<<<<<<<\n");
            VEN_ERR(">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<\n");
            VEN_OUTREG16(VCODEC_ISR_BUS_REQ_REG, VEN_INREG16(VCODEC_ISR_BUS_REQ_REG) & ~0x1);
            return -1;
        }

        pstShmDevInfo = (shm_dev_t *)pstCodec3Device->stDevShmVdb.pVirtAddr;
        pstMhalCodecDev->pShmDevInfo = pstShmDevInfo;

        CamOsAtomicSet(&pstVencDev->tPreReset, 0);
        CamOsAtomicSet(&pstVencDev->tFwReset, 0);
    }
    else
    {
        if (eResetType == CODEC_VENC_PRE_RESET && pstMhalVencDev && pstMhalVencDev->instCnt)
        {
            for (i = 0; i < MAX_CODEC_INST_NUM; i++)
            {
                pstEncCtx = (MhalVencCtx *)pstMhalVencDev->pCtx[i];
                if (pstEncCtx)
                    pstEncCtx->eStatus = CODEC_STATE_IDLE;
            }
        }

        pstCodec3Device->bVencDevReset = 1;

        pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_GP_REG_IDX, pstVencDev);

        u16Val = VEN_INREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]));
        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]), u16Val | 0x1);
        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[8]), u16Val & ~0x1);

        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[7]), 0xFF);

        VEN_OUTREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[6]),
                 VEN_INREG16(VENC_REG_ADDR(pRegVirtAddr, pstVencDev->regOffset[6])) | 0xFE);

        while (CamOsAtomicRead(&pstVencDev->tIsrHandling))
        {
            CamOsUsSleep(1000);
            s32TimeoutCnt--;
            if (s32TimeoutCnt == 0)
            {
                VEN_ERR("pre reset wait isr handler done tiemout\n");
                return 2;
            }
        }

        DrvVencClkOn(pstVencDev, 0);
        DrvVcodecResetMiu(5);
        _DrvVcodecTakeBusFromVcpu();

        eRet = DrvVcodecVpuApiDeInit(u32InternalCodec3DevId);
        if (eRet != RETCODE_SUCCESS)
        {
            VEN_ERR("Failed to vpu deinit at %s, eRet: 0x%08x.\n", __FUNCTION__, eRet);
            return -1;
        }
    }

    return 0;
}

uint8 g_bMhalMode = 0;

static inline int _DrvVcodecProbe(struct platform_device *pstPlatformDev)
{
    int s32ErrRet;

    if (strstr(pstPlatformDev->name, "jpe"))
    {
        s32ErrRet = DrvJpeProbe(pstPlatformDev);
        return s32ErrRet;
    }

    if (strstr(pstPlatformDev->name, "venc"))
    {
        s32ErrRet = DrvVencProbe(pstPlatformDev);
        return s32ErrRet;
    }

    VEN_ERR("unknow hardware device\n");

    return -EINVAL;
}

static inline int _DrvVcodecRemove(struct platform_device *pstPlatformDev)
{
    int s32ErrRet;

    if (strstr(pstPlatformDev->name, "jpe"))
    {
        s32ErrRet = DrvJpeRemove(pstPlatformDev);
        return s32ErrRet;
    }

    if (strstr(pstPlatformDev->name, "venc"))
    {
        s32ErrRet = DrvVencRemove(pstPlatformDev);
        return s32ErrRet;
    }

    VEN_ERR("unknow hardware device\n");

    return -EINVAL;
}

static const struct of_device_id g_stVcodecMatchTable[] = {
    {.compatible = "sstar,cedric-jpe"},
    {.compatible = "sstar,venc"},
    {},
};

struct platform_driver g_stVcodecPlatformDrv = {
    .probe = _DrvVcodecProbe,
    .remove = _DrvVcodecRemove,
    .driver =
        {
            .name = "venc",
            .of_match_table = of_match_ptr(g_stVcodecMatchTable),
        },
};

int __init DrvVcodecModuleInit(void)
{
    g_bMhalMode = 1;
    CamPlatformDriverRegister(&g_stVcodecPlatformDrv);

    return 0;
}

void __exit DrvVcodecModuleExit(void)
{
    CamPlatformDriverUnregister(&g_stVcodecPlatformDrv);
    g_bMhalMode = 0;
}

EXPORT_SYMBOL(DrvVcodecModuleInit);
EXPORT_SYMBOL(DrvVcodecModuleExit);
