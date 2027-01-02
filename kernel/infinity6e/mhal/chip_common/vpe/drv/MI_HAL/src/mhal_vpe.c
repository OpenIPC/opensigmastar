#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../../scl/inc/linux/drv_scl_os.h"
#include "../../scl/inc/scl_dbg.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../../scl/inc/drv_scl_interface.h"

unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg);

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

unsigned char MHalVpeCreateIqInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclWinSize_t *pstMaxWin, MHalVpeTopInputMode_e eMode, void **pCtx);
unsigned char MHalVpeDestroyIqInstance(void *pCtx);
unsigned char MHalVpeIqProcess(void *pCtx, const MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeIqDbgLevel(void *p);
unsigned char MHalVpeIqConfig(void *pCtx, const MHalVpeIqConfig_t *pCfg);
unsigned char MHalVpeIqOnOff(void *pCtx, const MHalVpeIqOnOff_t *pCfg);
unsigned char MHalVpeIqGetWdrRoiHist(void *pCtx, MHalVpeIqWdrRoiReport_t *pstRoiReport);
unsigned char MHalVpeIqRead3DNRTbl(void *pCtx);
unsigned char MHalVpeIqSetWdrRoiHist(void *pCtx, const MHalVpeIqWdrRoiHist_t *pCfg);
unsigned char MHalVpeIqSetWdrRoiMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeIqSetDnrTblMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvCtx);
unsigned char MHalVpeDestroySclInstance(void *pvCtx);
unsigned char MHalVpeSclDbgLevel(void *p);
unsigned char MHalVpeSclCropConfig(void *pvCtx, const MHalVpeSclCropConfig_t *pstCropCfg);
unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char MHalVpeSclInputConfig(void *pvCtx, const MHalVpeSclInputSizeConfig_t *pstInputCfg);
unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg);
unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclSetSwTriggerIrq(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);
void MHalVpeGetCaps(MHalVpeGetCap_t *pstCaps);
unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram);
unsigned char MHalVpeSclGetIrqNum(long unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclClearIrq(long unsigned int u32MhalIrqMode);
MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
unsigned char MHalVpeDeInit(void);
unsigned char MHalVpeSclReset(void *pvCtx);

unsigned char gbDbgLevel[3];

unsigned char MHalVpeCreateIqInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclWinSize_t *pstMaxWin, MHalVpeTopInputMode_e eMode, void **pCtx)
{
    return 1;
}

unsigned char MHalVpeDestroyIqInstance(void *pCtx)
{
    return 1;
}

unsigned char MHalVpeIqProcess(void *pCtx, const MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    return 1;
}

unsigned char MHalVpeIqDbgLevel(void *p)
{
    gbDbgLevel[2] = *(u8 *)p;
    return 1;
}

unsigned char MHalVpeIqConfig(void *pCtx, const MHalVpeIqConfig_t *pCfg)
{
    return 1;
}

unsigned char MHalVpeIqOnOff(void *pCtx, const MHalVpeIqOnOff_t *pCfg)
{
    return 1;
}

unsigned char MHalVpeIqGetWdrRoiHist(void *pCtx, MHalVpeIqWdrRoiReport_t *pstRoiReport)
{
    return 1;
}

unsigned char MHalVpeIqRead3DNRTbl(void *pCtx)
{
    return 1;
}

unsigned char MHalVpeIqSetWdrRoiHist(void *pCtx, const MHalVpeIqWdrRoiHist_t *pCfg)
{
    return 1;
}

unsigned char MHalVpeIqSetWdrRoiMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    return 1;
}

unsigned char MHalVpeIqSetDnrTblMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    return 1;
}

unsigned char MHalVpeCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvCtx)
{
    u8 uVar1;
    void * local_1c;

    local_1c = NULL;
    uVar1 = DrvSclIfCreateSclInstance(pstAlloc,pstCreateCfg,&local_1c);
    if (uVar1 == 1)
    {
        *ppvCtx = local_1c;
        uVar1 = 1;
        if (gbDbgLevel[0] & 0x2)
            CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] Create Inst OK, InstCtx [%lx] InstType [%d] TopIn [%d] Input [%d] OutMode [%x]\n" : "\0014[%s] [%s @ %d] Create Inst OK, InstCtx [%lx] InstType [%d] TopIn [%d] Input [%d] OutMode [%x]\n","MHAL_SCL",__FUNCTION__,0x6a,ppvCtx, pstCreateCfg->enSclInstance,pstCreateCfg->enTopIn,pstCreateCfg->enInputPortMode, pstCreateCfg->enOutmode);
    }
    else
    {
        *ppvCtx = NULL;
        uVar1 = 0;
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Create Inst Fail, InstType [%d] TopIn [%d] Input [%d] OutMode [%x]\n\033[m", "MHAL_SCL", __FUNCTION__, 0x79, pstCreateCfg->enSclInstance, pstCreateCfg->enTopIn, pstCreateCfg->enInputPortMode, pstCreateCfg->enOutmode);
    }
    return uVar1;
}

unsigned char MHalVpeDestroySclInstance(void *pvCtx)
{
    u8 uVar1;

    uVar1 = DrvSclIfDestroySclInstance(pvCtx);
    if (uVar1 == 1)
    {
        uVar1 = 1;
        if (gbDbgLevel[0] & 0x2)
            CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] Destroy Inst OK, InstCtx [%lx]\n" : "\0014[%s] [%s @ %d] Destroy Inst OK, InstCtx [%lx]\n","MHAL_SCL",__FUNCTION__,0x8b,pvCtx);
    }
    else
    {
        uVar1 = 0;
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Destroy Inst Fail\n\033[m", "MHAL_SCL", __FUNCTION__, 0x95);
    }
    return uVar1;
}

unsigned char MHalVpeSclDbgLevel(void *p)
{
    gbDbgLevel[0] = *(u8 *)p;
    return 1;
}

unsigned char MHalVpeSclCropConfig(void *pvCtx, const MHalVpeSclCropConfig_t *pstCropCfg)
{
    bool bVar1;
    MS_U16 MVar2;
    MS_U16 MVar3;
    u8 *puVar5;

    if ((pvCtx == NULL) || (pstCropCfg == NULL))
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0xaa, pvCtx, pstCropCfg);
    }
    else
    {
        MVar2 = (pstCropCfg->stCropWin).u16Height;
        if ((MVar2 != 0) && (MVar3 = (pstCropCfg->stCropWin).u16Width, MVar3 != 0))
        {
            if (gbDbgLevel[0] & 0x1)
            {
                puVar5 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] CropXYWH (%hu, %hu, %hu, %hu) En [%d]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] CropXYWH (%hu, %hu, %hu, %hu) En [%d]\n";
                CamOsPrintf(puVar5,"MHAL_SCL",__FUNCTION__,0xba,pvCtx,(pstCropCfg->stCropWin).u16X ,(pstCropCfg->stCropWin).u16Y,MVar3,MVar2,pstCropCfg->bCropEn);
            }
            bVar1 = DrvSclIfCropConfig(pvCtx,pstCropCfg) != 0;
            if (!bVar1)
                CamOsPrintf("\0017[%s] [%s @ %d] Crop Config Fail\n", "MHAL_SCL", __FUNCTION__, 200);
            if (!(gbDbgLevel[0] & 0x2))
                return bVar1;
            puVar5 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar5,"MHAL_SCL",__FUNCTION__,0xca,pvCtx,bVar1);
            return bVar1;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Crop size is 0\n\033[m", "MHAL_SCL", __FUNCTION__, 0xb6);
    }
    return 0;
}

unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    bool bVar1;
    MS_U16 MVar2;
    u8 *puVar4;

    if ((pvCtx == NULL) || (pstPreCropCfg == NULL))
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0xd5, pvCtx, pstPreCropCfg);
    }
    else
    {
        MVar2 = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        if (((MVar2 != 0) && ((pstPreCropCfg->stCropInfo).stCropWin.u16Width != 0)) || ((pstPreCropCfg->stCropInfo).bCropEn == 0))
        {
            if (gbDbgLevel[0] & 0x1)
            {
                puVar4 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Port [%d] CropXYWH (%hu, %hu, %hu, %hu) En [%d]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Port [%d] CropXYWH (%hu, %hu, %hu, %hu) En [%d]\n";
                CamOsPrintf(puVar4,"MHAL_SCL",__FUNCTION__,0xe6,pvCtx,pstPreCropCfg->enPort, (pstPreCropCfg->stCropInfo).stCropWin.u16X, (pstPreCropCfg->stCropInfo).stCropWin.u16Y, (pstPreCropCfg->stCropInfo).stCropWin.u16Width,MVar2, (pstPreCropCfg->stCropInfo).bCropEn);
            }
            bVar1 = DrvSclIfPreCropConfig(pvCtx,pstPreCropCfg) != 0;
            if (!bVar1)
                CamOsPrintf("\0017[%s] [%s @ %d] PreCrop Config Fail\n", "MHAL_SCL", __FUNCTION__, 0xf5);
            if (!(gbDbgLevel[0] & 0x2))
                return bVar1;
            puVar4 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar4,"MHAL_SCL",__FUNCTION__,0xf7,pvCtx,bVar1);
            return bVar1;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Port [%d] PreCrop size is 0\n\033[m", "MHAL_SCL", __FUNCTION__, 0xe2, pstPreCropCfg->enPort);
    }
    return 0;
}

unsigned char MHalVpeSclInputConfig(void *pvCtx, const MHalVpeSclInputSizeConfig_t *pstInputCfg)
{
    bool bVar1;
    u8 *puVar3;
    MHalVpeSclInputSizeConfig_t *pMVar4;
    MHalVpeSclInputSizeConfig_t *pMVar6;

    if ((pvCtx == NULL) || (pstInputCfg == NULL))
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x102, pvCtx, pstInputCfg);
    }
    else
    {
        if ((pstInputCfg->u16Height != 0) && (pMVar4 = (MHalVpeSclInputSizeConfig_t *)(u32)pstInputCfg->u16Width, pMVar4 != NULL))
        {
            pMVar6 = pstInputCfg;
            if (gbDbgLevel[0] & 0x1)
            {
                puVar3 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] WH (%hu, %hu) PixelFmt [%d]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] WH (%hu, %hu) PixelFmt [%d]\n";
                CamOsPrintf(puVar3,"MHAL_SCL",__FUNCTION__,0x112,pvCtx,pMVar4, pstInputCfg->u16Height,pstInputCfg->ePixelFormat);
                pMVar6 = pMVar4;
            }
            bVar1 = DrvSclIfInputConfig(pvCtx,pstInputCfg) != 0;
            if (!bVar1)
                CamOsPrintf("\0017[%s] [%s @ %d] Input Config Fail\n", "MHAL_SCL", __FUNCTION__, 0x11e);
            if (!(gbDbgLevel[0] & 0x2))
                return bVar1;
            puVar3 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar3,"MHAL_SCL",__FUNCTION__,0x120,pvCtx,bVar1);
            return bVar1;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Input size is 0\n\033[m", "MHAL_SCL", __FUNCTION__, 0x10e);
    }
    return 0;
}

unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg)
{
    bool bVar1;
    u8 *puVar3;
    MHalVpeSclOutputSizeConfig_t *pMVar4;

    if ((pvCtx == NULL) || (pstSizeCfg == NULL))
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 299, pvCtx, pstSizeCfg);
    }
    else
    {
        if ((pstSizeCfg->u16Height != 0) && (pstSizeCfg->u16Width != 0))
        {
            pMVar4 = pstSizeCfg;
            if (gbDbgLevel[0] & 0x1)
            {
                pMVar4 = (MHalVpeSclOutputSizeConfig_t *)pstSizeCfg->enOutPort;
                puVar3 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Port [%d] WH (%hu, %hu)\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Port [%d] WH (%hu, %hu)\n";
                CamOsPrintf(puVar3,"MHAL_SCL",__FUNCTION__,0x13b,pvCtx,pMVar4, pstSizeCfg->u16Width,pstSizeCfg->u16Height);
            }
            bVar1 = DrvSclIfPortSizeConfig(pvCtx,pstSizeCfg) != 0;
            if (!bVar1)
                CamOsPrintf("\0017[%s] [%s @ %d] Port Size Config Fail\n", "MHAL_SCL", __FUNCTION__, 0x147);
            if (!(gbDbgLevel[0] & 0x2))
                return bVar1;
            puVar3 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar3,"MHAL_SCL",__FUNCTION__,0x149,pvCtx,bVar1);
            return bVar1;
        }
        CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Port [%d] Dma size is 0\n\033[m", "MHAL_SCL", __FUNCTION__, 0x137, pstSizeCfg->enOutPort);
    }
    return 0;
}

unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    if ((pvCtx == NULL) || (pstRotCfg == NULL))
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x154, pvCtx, pstRotCfg);
    }
    else
        CamOsPrintf("\0017[%s] [%s @ %d] Not support Rotation\n", "MHAL_SCL", __FUNCTION__, 0x15f);
    return 0;
}

unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    u8 *puVar2;
    MHalVpeSclPortMirrorFlipConfig_t *pMVar3;
    bool bVar4;

    if ((pvCtx == NULL) || (pstMFCfg == NULL))
    {
        bVar4 = false;
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x16a, pvCtx, pstMFCfg);
    }
    else
    {
        pMVar3 = pstMFCfg;
        if (gbDbgLevel[0] & 0x1)
        {
            pMVar3 = (MHalVpeSclPortMirrorFlipConfig_t *)pstMFCfg->enOutPort;
            puVar2 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Port [%d] Mirror [%d] Flip [%d]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Port [%d] Mirror [%d] Flip [%d]\n";
            CamOsPrintf(puVar2,"MHAL_SCL",__FUNCTION__,0x174,pvCtx,pMVar3, pstMFCfg->bMirror,pstMFCfg->bFlip);
        }
        bVar4 = DrvSclIfMirrorFlipConfig(pvCtx,pstMFCfg) != 0;
        if (!bVar4)
            CamOsPrintf("\0017[%s] [%s @ %d] Port Mirror/Flip Config Fail\n", "MHAL_SCL", __FUNCTION__, 0x180);
        if (gbDbgLevel[0] & 0x2)
        {
            puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar2,"MHAL_SCL",__FUNCTION__,0x182,pvCtx,bVar4);
        }
    }
    return bVar4;
}

unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    u8 *puVar2;
    bool bVar3;

    if ((pvCtx == NULL) || (pstDmaCfg == NULL))
    {
        bVar3 = false;
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x18d, pvCtx, pstDmaCfg);
    }
    else
    {
        if (gbDbgLevel[0] & 0x1)
        {
            puVar2 = (gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Port [%d] Compress [%d] OutFormat [%d] MatchV [%hu]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Port [%d] Compress [%d] OutFormat [%d] MatchV [%hu]\n";
            CamOsPrintf(puVar2,"MHAL_SCL",__FUNCTION__,0x197,pvCtx,pstDmaCfg->enPort, pstDmaCfg->enCompress,pstDmaCfg->enFormat,pstDmaCfg->u16MatchLine);
        }
        bVar3 = DrvSclIfDmaPortConfig(pvCtx,pstDmaCfg) != 0;
        if (!bVar3)
            CamOsPrintf("\0017[%s] [%s @ %d] Port Attr Config Fail\n", "MHAL_SCL", __FUNCTION__, 0x1a4);
        if (gbDbgLevel[0] & 0x2)
        {
            puVar2 = (gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
            CamOsPrintf(puVar2,"MHAL_SCL",__FUNCTION__,0x1a6,pvCtx,bVar3);
        }
    }
    return bVar3;
}

unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    u8 uVar1;

    if ((pvCtx == NULL) || (pstBuffer == NULL))
    {
        uVar1 = 0;
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cfg [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x1b1, pvCtx, pstBuffer);
    }
    else
    {
        uVar1 = DrvSclIfProcess(pvCtx,pstCmdQInf,pstBuffer);
        if (uVar1 == 0)
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Process All Port Fail\n\033[m", "MHAL_SCL", __FUNCTION__, 0x1be);
            uVar1 = 0;
        }
        else
            uVar1 = 1;
    }
    if (gbDbgLevel[0] & 0x8)
    {
        CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n","MHAL_SCL",__FUNCTION__,0x1c1,pvCtx,uVar1,pstBuffer);
        return uVar1;
    }
    return uVar1;
}

unsigned char MHalVpeSclSetSwTriggerIrq(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    return 1;
}

unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait)
{
    u8 uVar1;

    if (pvCtx == NULL)
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx] Cmdq [%lx]\n", "MHAL_SCL", __FUNCTION__, 0x1d0, 0, pstCmdQInf);
        uVar1 = 0;
    }
    else
    {
        uVar1 = DrvSclIfSetWaitDone(pvCtx,pstCmdQInf,enWait);
        if (uVar1 == 0)
        {
            CamOsPrintf("\0017[%s] [%s @ %d] Wait Done Fail\n", "MHAL_SCL", __FUNCTION__, 0x1dd);
            uVar1 = 0;
        }
        else
            uVar1 = 1;
    }
    if (gbDbgLevel[0] & 0x8)
    {
        CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n" : "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n","MHAL_SCL",__FUNCTION__,0x1e0,pvCtx,uVar1,enWait);
        return uVar1;
    }
    return uVar1;
}

void MHalVpeGetCaps(MHalVpeGetCap_t *pstCaps)
{
    if (pstCaps == NULL)
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty\n", "MHAL_SCL", __FUNCTION__, 0x1e8);
        return;
    }
    DrvSclOsMemset(pstCaps,0,2);
    DrvSclOsGetCap((DrvSclOsGetCap_t *)pstCaps);
}

unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram)
{
    u8 uVar1;
    unsigned long local_14;

    local_14 = 0;
    if (pvCtx == NULL)
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, Port [%d]\n", "MHAL_SCL", __FUNCTION__, 0x1fa, enMhalPortId);
        uVar1 = 0;
    }
    else
    {
        uVar1 = DrvSclIfGetQpHistogram(pvCtx,enMhalPortId,&local_14);
        if (uVar1 == 0)
        {
            CamOsPrintf("\0017[%s] [%s @ %d] Get QP Hist Fail\n", "MHAL_SCL", __FUNCTION__, 0x206);
            uVar1 = 0;
        }
        else
        {
            if (pu32QpHistogram != NULL)
                *pu32QpHistogram = local_14;
            uVar1 = 1;
        }
    }
    if (!(gbDbgLevel[0] & 0x2))
        return uVar1;
    CamOsPrintf((gbDbgMessageLv[6] == 0) ? "\0017[%s] [%s @ %d] Port [%lu] QP [%lu] Ret [%hhd]\n" : "\0014[%s] [%s @ %d] Port [%lu] QP [%lu] Ret [%hhd]\n","MHAL_SCL",__FUNCTION__,0x211,enMhalPortId,local_14,uVar1);
    return uVar1;
}

unsigned char MHalVpeSclGetIrqNum(long unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg)
{
    unsigned long uVar1;
    u8 uVar3;

    uVar1 = DrvSclIfGetIrqNum(pCfg->enIrqMode);
    if (piIrqNum != NULL)
    {
        *piIrqNum = uVar1;
        uVar3 = 0;
        if (uVar1 != 0)
            uVar3 = 1;
    }
    else
        uVar3 = 1;
    if (gbDbgLevel[0] & 0x8)
    {
        CamOsPrintf((gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] IntMode [%x] IrqNum [%u] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] IntMode [%x] IrqNum [%u] Ret [%hhd]\n","MHAL_SCL",__FUNCTION__,0x225,pCfg->enIrqMode,uVar1,uVar3);
        return uVar3;
    }
    return uVar3;
}

unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg)
{
    u8 uVar1;

    uVar1 = DrvSclIfEnableIrq(pCfg);
    if (gbDbgLevel[0] & 0x8)
    {
        CamOsPrintf((gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] IntMode [%x] Ret [%hhd]\n" : "\0017[%s] [%s @ %d] IntMode [%x] Ret [%hhd]\n","MHAL_SCL",__FUNCTION__,0x230,pCfg->enIrqMode,uVar1);
        return uVar1;
    }
    return uVar1;
}

unsigned char MHalVpeSclClearIrq(long unsigned int u32MhalIrqMode)
{
    return TRUE;
}

MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg)
{
    MHalVpeIrqStatus_e MVar1;

    MVar1 = DrvSclIfCheckIrq(pCfg->enIrqMode);
    if (gbDbgLevel[0] & 0x8)
    {
        CamOsPrintf((gbDbgMessageLv[6] != 0) ? "\0014[%s] [%s @ %d] IntMode [%x] IrqStat [%hhd]\n" : "\0017[%s] [%s @ %d] IntMode [%x] IrqStat [%hhd]\n","MHAL_SCL",__FUNCTION__,0x240,pCfg->enIrqMode,MVar1);
        return MVar1;
    }
    return MVar1;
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

unsigned char MHalVpeInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    if (genScinit != E_SCLOS_INIT_BY_CREATE)
    {
        DrvSclIfInit(pstAlloc,pstCmdQInf);
        genScinit = E_SCLOS_INIT_BY_CREATE;
    }
    return 1;
}

unsigned char MHalVpeDeInit(void)
{
    if (genScinit == E_SCLOS_INIT_BY_CREATE)
    {
        DrvSclIfDeInit();
        genScinit = E_SCLOS_INIT_DEINIT;
    }
    return 1;
}

unsigned char MHalVpeSclReset(void *pvCtx)
{
    u8 uVar1;
    u8 *puVar2;
    void *pvVar3;

    if (pvCtx == NULL)
    {
        CamOsPrintf("\0017[%s] [%s @ %d] Input Data Empty, InstCtx [%lx]\n","MHAL_SCL",__FUNCTION__,0x26d,0);
        uVar1 = 0;
    }
    else
    {
        pvVar3 = pvCtx;
        uVar1 = DrvSclIfReset(pvCtx);
        if (uVar1 == 0)
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Reset Fail\n\033[m","MHAL_SCL",__FUNCTION__,0x279);
            uVar1 = 0;
        }
        else
        {
            uVar1 = 1;
        }
    }
    if (gbDbgLevel[0] & 0x8)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar2 = "\0017[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
        }
        else
        {
            puVar2 = "\0014[%s] [%s @ %d] InstCtx [%lx] Ret [%hhd]\n";
        }
        CamOsPrintf(puVar2,"MHAL_SCL",__FUNCTION__,0x27c,pvCtx,uVar1);
    }
    return uVar1;
}
