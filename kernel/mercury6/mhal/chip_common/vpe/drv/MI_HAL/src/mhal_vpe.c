#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../../scl/inc/linux/drv_scl_os.h"
#include "../../scl/inc/scl_dbg.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../../scl/inc/drv_scl_interface.h"

DrvSclOsInitType_e genScinit;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MHAL_SCL_DBG_LV_CONFIG  0x01
#define MHAL_SCL_DBG_LV_INST    0x02
#define MHAL_SCL_DBG_LV_PROCESS 0x08

#define MHAL_SCL_MSG_PREFIX "[%s] [%s @ %d] "

#define MHAL_SCL_DBG(lv, line, fmt, args...)                                                           \
    do                                                                                                 \
    {                                                                                                  \
        if (gbDbgLevel & (lv))                                                                         \
        {                                                                                              \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING MHAL_SCL_MSG_PREFIX fmt                       \
                                          : KERN_DEBUG MHAL_SCL_MSG_PREFIX fmt,                        \
                        "MHAL_SCL", __FUNCTION__, line, ##args);                                       \
        }                                                                                              \
    } while (0)

#define MHAL_SCL_INFO(line, fmt, args...) \
    CamOsPrintf(KERN_DEBUG MHAL_SCL_MSG_PREFIX fmt, "MHAL_SCL", __FUNCTION__, line, ##args)

#define MHAL_SCL_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m" MHAL_SCL_MSG_PREFIX fmt "\033[m", "MHAL_SCL", __FUNCTION__, line, ##args)

unsigned char MHalVpeCreateSclInstance(void **ppvCtx);
unsigned char MHalVpeDestroySclInstance(void *pvCtx);
MS_BOOL MHalVpeSclInstanceAttach(void *pCtx, const MHalVpeSclAttach_t *pstCreateCfg);
MS_BOOL MHalVpeSclInstanceDetach(void *pCtx);
unsigned char MHalVpeSclDbgLevel(void *p);
unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);
unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);
unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);
unsigned char MHalVpeSclGetIrqNum(unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclClearIrq(unsigned int u32MhalIrqMode);
MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
unsigned char MHalVpeSclDeInit(void);
unsigned char MHalVpeSclReset(void *pvCtx);
unsigned char MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);
unsigned char MHalVpeSclReceiveSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);

unsigned char gbDbgLevel;

unsigned char MHalVpeCreateSclInstance(void **ppvCtx)
{
    unsigned char bRet;
    void *pvScHandler = NULL;

    if (DrvSclIfCreateSclInstance(&pvScHandler) == TRUE)
    {
        *ppvCtx = pvScHandler;
        MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 50, "Create Inst OK, InstCtx [%p] MI:[%p]\n", pvScHandler, ppvCtx);
        bRet = TRUE;
    }
    else
    {
        *ppvCtx = NULL;
        MHAL_SCL_ERR(61, "Create Inst Fail\n");
        bRet = FALSE;
    }
    return bRet;
}

unsigned char MHalVpeDestroySclInstance(void *pvCtx)
{
    unsigned char bRet;

    if (DrvSclIfDestroySclInstance(pvCtx) == TRUE)
    {
        MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 75, "Destroy Inst OK, InstCtx [%p]\n", pvCtx);
        bRet = TRUE;
    }
    else
    {
        MHAL_SCL_ERR(85, "Destroy Inst Fail\n");
        bRet = FALSE;
    }
    return bRet;
}

MS_BOOL MHalVpeSclInstanceAttach(void *pCtx, const MHalVpeSclAttach_t *pstCreateCfg)
{
    unsigned char bRet;

    if (DrvSclIfAttachSclInstance(pstCreateCfg, pCtx) == TRUE)
    {
        MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 96, "Attach Inst OK, InstCtx [%p] Input [%d] InputDev [%d] OutMode [%x]\n",
                     pCtx, pstCreateCfg->enInputPortMode, pstCreateCfg->enInputDevNum, pstCreateCfg->enOutmode);
        bRet = TRUE;
    }
    else
    {
        MHAL_SCL_ERR(109, "Attach Inst Fail, Input [%d] InputDev [%d] OutMode [%x]\n",
                     pstCreateCfg->enInputPortMode, pstCreateCfg->enInputDevNum, pstCreateCfg->enOutmode);
        bRet = FALSE;
    }
    return bRet;
}

MS_BOOL MHalVpeSclInstanceDetach(void *pCtx)
{
    unsigned char bRet;

    if (DrvSclIfDetachSclInstance(pCtx) == TRUE)
    {
        MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 126, "Detach Inst OK, InstCtx [%p]\n", pCtx);
        bRet = TRUE;
    }
    else
    {
        MHAL_SCL_ERR(136, "Detach Inst Fail InstCtx [%p]\n", pCtx);
        bRet = FALSE;
    }
    return bRet;
}

unsigned char MHalVpeSclDbgLevel(void *p)
{
    unsigned char bRet = TRUE;

    gbDbgLevel = *(unsigned char *)p;
    return bRet;
}

unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstPreCropCfg == NULL)
    {
        MHAL_SCL_INFO(157, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstPreCropCfg);
        return FALSE;
    }
    if ((pstPreCropCfg->stCropInfo.stCropWin.u16Height == 0 || pstPreCropCfg->stCropInfo.stCropWin.u16Width == 0)
        && pstPreCropCfg->stCropInfo.bCropEn)
    {
        MHAL_SCL_ERR(170, "Port [%d] PreCrop size is 0\n", pstPreCropCfg->enPort);
        return FALSE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_CONFIG, 174, "InstCtx [%p] Port [%d] CropXYWH (%hu, %hu, %hu, %hu) En [%d]\n", pvCtx,
                 pstPreCropCfg->enPort, pstPreCropCfg->stCropInfo.stCropWin.u16X, pstPreCropCfg->stCropInfo.stCropWin.u16Y,
                 pstPreCropCfg->stCropInfo.stCropWin.u16Width, pstPreCropCfg->stCropInfo.stCropWin.u16Height,
                 pstPreCropCfg->stCropInfo.bCropEn);
    if (DrvSclIfPreCropConfig(pvCtx, pstPreCropCfg) == FALSE)
    {
        MHAL_SCL_INFO(189, "PreCrop Config Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 191, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstSizeCfg == NULL)
    {
        MHAL_SCL_INFO(202, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstSizeCfg);
        return FALSE;
    }
    if (pstSizeCfg->u16Height == 0 || pstSizeCfg->u16Width == 0)
    {
        MHAL_SCL_ERR(214, "Port [%d] Dma size is 0\n", pstSizeCfg->enPort);
        return FALSE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_CONFIG, 218, "InstCtx [%p] Port [%d] WH (%hu, %hu)\n", pvCtx, pstSizeCfg->enPort,
                 pstSizeCfg->u16Width, pstSizeCfg->u16Height);
    if (DrvSclIfPortSizeConfig(pvCtx, pstSizeCfg) == FALSE)
    {
        MHAL_SCL_INFO(230, "Port Size Config Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 232, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstRotCfg == NULL)
    {
        MHAL_SCL_INFO(243, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstRotCfg);
        return FALSE;
    }
    if (DrvSclIfRotationConfig(pvCtx, pstRotCfg) == FALSE)
    {
        MHAL_SCL_INFO(256, "Port Rot Config Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 258, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstMFCfg == NULL)
    {
        MHAL_SCL_INFO(269, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstMFCfg);
        return FALSE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_CONFIG, 279, "InstCtx [%p] Port [%d] Mirror [%d] Flip [%d]\n", pvCtx,
                 pstMFCfg->enOutPort, pstMFCfg->bMirror, pstMFCfg->bFlip);
    if (DrvSclIfMirrorFlipConfig(pvCtx, pstMFCfg) == FALSE)
    {
        MHAL_SCL_INFO(291, "Port Mirror/Flip Config Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 293, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstDmaCfg == NULL)
    {
        MHAL_SCL_INFO(304, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstDmaCfg);
        return FALSE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_CONFIG, 314, "InstCtx [%p] Port [%d] Compress [%d] OutFormat [%d] MatchV [%hu]\n", pvCtx,
                 pstDmaCfg->enPort, pstDmaCfg->enCompress, pstDmaCfg->enFormat, pstDmaCfg->u16MatchLine);
    if (DrvSclIfDmaPortConfig(pvCtx, pstDmaCfg) == FALSE)
    {
        MHAL_SCL_INFO(327, "Port Attr Config Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 329, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    unsigned char bRet;

    if (pvCtx == NULL || pstBuffer == NULL)
    {
        MHAL_SCL_INFO(340, "Input Data Empty, InstCtx [%p] Cfg [%p]\n", pvCtx, pstBuffer);
        bRet = FALSE;
    }
    else if (DrvSclIfProcess(pvCtx, pstCmdQInf, pstBuffer) == FALSE)
    {
        MHAL_SCL_ERR(353, "Process All Port Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 356, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait)
{
    unsigned char bRet;

    if (pvCtx == NULL)
    {
        MHAL_SCL_INFO(367, "Input Data Empty, InstCtx [%p] Cmdq [%p]\n", pvCtx, pstCmdQInf);
        bRet = FALSE;
    }
    else if (DrvSclIfSetWaitDone(pvCtx, pstCmdQInf, enWait) == FALSE)
    {
        MHAL_SCL_INFO(380, "Wait Done Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 383, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram)
{
    unsigned char bRet;
    unsigned int u32QpHistogram = 0;

    if (pvCtx == NULL)
    {
        MHAL_SCL_INFO(394, "Input Data Empty, Port [%d]\n", enMhalPortId);
        bRet = FALSE;
    }
    else if (DrvSclIfGetQpHistogram(pvCtx, enMhalPortId, &u32QpHistogram) == FALSE)
    {
        MHAL_SCL_INFO(406, "Get QP Hist Fail\n");
        bRet = FALSE;
    }
    else
    {
        if (pu32QpHistogram)
        {
            *pu32QpHistogram = u32QpHistogram;
        }
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_INST, 417, "Port [%u] QP [%u] Ret [%hhd]\n", enMhalPortId, u32QpHistogram, bRet);
    return bRet;
}

unsigned char MHalVpeSclGetIrqNum(unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg)
{
    unsigned char bRet = TRUE;
    unsigned int u32IrqNum;

    u32IrqNum = DrvSclIfGetIrqNum(pCfg->enInputMode, pCfg->enInputDevNum);
    if (piIrqNum)
    {
        *piIrqNum = u32IrqNum;
        bRet = u32IrqNum ? TRUE : FALSE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 437, "IntMode [%x] IrqNum [%u] Ret [%hhd]\n", pCfg->enIrqMode, u32IrqNum, bRet);
    return bRet;
}

unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg)
{
    unsigned char bRet;

    bRet = DrvSclIfEnableIrq(pCfg);
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 447, "IntMode [%x] Ret [%hhd]\n", pCfg->enIrqMode, bRet);
    return bRet;
}

unsigned char MHalVpeSclClearIrq(unsigned int u32MhalIrqMode)
{
    return TRUE;
}

MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg)
{
    MHalVpeIrqStatus_e eMhalIrqStat;

    eMhalIrqStat = DrvSclIfCheckIrq(pCfg->enInputMode, pCfg->enInputDevNum);
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 462, "IntMode [%x] IrqStat [%hhd]\n", pCfg->enIrqMode, eMhalIrqStat);
    return eMhalIrqStat;
}

unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    unsigned char bRet = TRUE;

    if (pstBuffer)
    {
        bRet = DrvSclIfGetActiveBuf(pstBuffer);
    }
    return bRet;
}

unsigned char MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    unsigned char bRet = TRUE;

    if (genScinit != E_SCLOS_INIT_BY_CREATE)
    {
        DrvSclIfInit(pstAlloc, pstCmdQInf);
        genScinit = E_SCLOS_INIT_BY_CREATE;
    }
    return bRet;
}

unsigned char MHalVpeSclDeInit(void)
{
    if (genScinit == E_SCLOS_INIT_BY_CREATE)
    {
        DrvSclIfDeInit();
        genScinit = E_SCLOS_INIT_DEINIT;
    }
    return TRUE;
}

unsigned char MHalVpeSclReset(void *pvCtx)
{
    unsigned char bRet;

    if (pvCtx == NULL)
    {
        MHAL_SCL_INFO(506, "Input Data Empty, InstCtx [%p]\n", pvCtx);
        bRet = FALSE;
    }
    else if (DrvSclIfReset(pvCtx) == FALSE)
    {
        MHAL_SCL_ERR(518, "Reset Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 521, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL)
    {
        MHAL_SCL_INFO(530, "Input Data Empty, InstCtx [%p]\n", pvCtx);
        bRet = FALSE;
    }
    else if (DrvSclIfSendSwMessage(pvCtx, pCfg) == FALSE)
    {
        MHAL_SCL_ERR(542, "Send Sw Message Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 545, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}

unsigned char MHalVpeSclReceiveSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg)
{
    unsigned char bRet;

    if (pvCtx == NULL)
    {
        MHAL_SCL_INFO(554, "Input Data Empty, InstCtx [%p]\n", pvCtx);
        bRet = FALSE;
    }
    else if (DrvSclIfReceiveSwMessage(pvCtx, pCfg) == FALSE)
    {
        MHAL_SCL_ERR(566, "Receive Sw Message Fail\n");
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE;
    }
    MHAL_SCL_DBG(MHAL_SCL_DBG_LV_PROCESS, 569, "InstCtx [%p] Ret [%hhd]\n", pvCtx, bRet);
    return bRet;
}
