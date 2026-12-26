#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_log.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_devtree.h"
#include "drv_vif_utils.h"
#include "reg_isp1.h"
#include "reg_isp_dmag.h"
#include "reg_isp_xvr.h"
#include "reg_sgdma.h"
#include "reg_vif_ai0.h"
#include "reg_af0_common.h"
#include "reg_af1_common.h"
#include "hal_vif_sta_datatype.h"
#include "hal_vif_ai_datatype.h"
#include "hal_vif_wdma.h"
#include "hal_vif_sta.h"
#include "hal_vif_ai.h"
#include "hal_vif_pub.h"
#include "hal_vif.h"
#include "hal_vif_if.h"
#include "hal_vif_interrupt.h"
#include "vif_macros.h"

#define VIF_IF_SNR_PAD_MAX        3
#define VIF_IF_BAYER_MAX          4
#define VIF_IF_PIPE_MAX           5
#define VIF_IF_PIPE_ID_INVALID    0xFF
#define VIF_IF_WFF_UNIT           0x80
#define VIF_IF_WDMA_QUEUE_DEPTH   4
#define VIF_IF_WDMA_RESET_RETRY   1000
#define VIF_IF_WDMA_PUSH_RETRY    20000
#define VIF_IF_STA_WDMA_FIRST     16
#define VIF_IF_STA_WDMA_NUM       4
#define VIF_IF_STA_BLK_NUM        32
#define VIF_IF_STA_SRC_P3         13
#define VIF_IF_AF_WIN_NUM         16
#define VIF_IF_AF_STA_SIZE        464
#define VIF_IF_AF_BLK_MAX         15

#define VIF_IF_WDMA_PHY_ID(sw_id) DRV_VIF_SwIdMappingPhyId(sw_id, 1, 4, 0x07)
#define VIF_IF_WDMA_SW_ID(phy_id) DRV_VIF_PhyIdMappingSwId(phy_id, 1, 4, 0x07)
#define VIF_IF_PIPE_PHY_ID(sw_id) DRV_VIF_SwIdMappingPhyId(sw_id, 2, 4, 0x8F)
#define VIF_IF_PIPE_SW_ID(phy_id) DRV_VIF_PhyIdMappingSwId(phy_id, 2, 4, 0x8F)

#define VIF_IF_LOCK(lock)               \
    do                                  \
    {                                   \
        if (DRV_VIF_InIrq())            \
            CamOsSpinLock(lock);        \
        else                            \
            CamOsSpinLockIrqSave(lock); \
    } while (0)

#define VIF_IF_UNLOCK(lock)                  \
    do                                       \
    {                                        \
        if (DRV_VIF_InIrq())                 \
            CamOsSpinUnlock(lock);           \
        else                                 \
            CamOsSpinUnlockIrqRestore(lock); \
    } while (0)

static u32            g_vifInitFlag;
static CamOsSpinlock_t gp_staUpdateLock;
static CamOsSpinlock_t gp_wdmaMultipushLock;
static CamOsSpinlock_t gp_pipeAllocLock;

extern u32 g_pushCnt;
u32 g_vifDeviceNum[E_VIF_DEVICE_TYPE_MAX] = {8, 4, 5, 3, 2, 1, 4};

static DRV_VIF_StaCrcCheck_t g_vifStaUpdateCheck[VIF_IF_SNR_PAD_MAX];
static VifCus3aStaParam_t    g_vifStaParam[VIF_IF_SNR_PAD_MAX];
static u8                    g_normalPipeId[VIF_IF_SNR_PAD_MAX] = {0, 1, 2};

typedef struct
{
    u16 pipe;
    u16 flag;
    u16 grpId;
} PIPE_ATTR;

static PIPE_ATTR       g_pipeArray[VIF_IF_PIPE_MAX] = {{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {3, 0, 0}, {7, 0, 0}};
static VIF_CfaSetCfg_t g_cfaCfgTab[VIF_IF_SNR_PAD_MAX];

static void _HAL_VIF_IfPipeTabInit(void)
{
    u32 cnt;

    for (cnt = 0; cnt < VIF_IF_PIPE_MAX; cnt++)
    {
        g_pipeArray[cnt].pipe = cnt;
        if (cnt == 4)
        {
            g_pipeArray[4].pipe = 7;
        }
        g_pipeArray[cnt].flag  = 0;
        g_pipeArray[cnt].grpId = 0;
    }
}

u32 HAL_VIF_IfGetDevNum(VifDeviceType_e dev_type)
{
    return g_vifDeviceNum[dev_type];
}

static s32 _HAL_VIF_IfChnInit(VifSubdev_t *sd)
{
    VifChnParams_t *params = sd->subdev_priv;

    params->fps    = 0;
    params->source = E_VIF_GROUP_SRC_NONE;
    HAL_VIF_SensorMask(sd->subdev_id, E_VIF_ENABLE);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_DISABLE);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_ENABLE);
    return 0;
}

static void _HAL_VIF_IfChnDeInit(VifSubdev_t *sd)
{
    HAL_VIF_SensorMask(sd->subdev_id, E_VIF_ENABLE);
}

static s32 _HAL_VIF_IfAfifoInit(VifSubdev_t *sd)
{
    VifAfifoParams_t *params = sd->subdev_priv;

    params->src_grp_id = 0xFF;
    params->src_chn_id = 0xFF;
    HAL_VIF_FifoMuxSelect(sd->subdev_id, sd->grp_id, 1);
    return 0;
}

static void _HAL_VIF_IfAfifoDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IfPipeInit(VifSubdev_t *sd)
{
    u32              pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);
    VifPipeParams_t *params = sd->subdev_priv;

    params->src_afifo_id = 0xFF;
    params->src_chn_id   = 0xFF;
    HAL_VIF_VcMux2PipeSelectMask(pipeId, 0, 0, 0, E_VIF_AFIFO_TYPE_COMBINED);
    return 0;
}

static void _HAL_VIF_IfPipeDeInit(VifSubdev_t *sd)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    HAL_VIF_VcMux2PipeSelectMask(pipeId, 0, 0, 0, E_VIF_AFIFO_TYPE_COMBINED);
}

static s32 _HAL_VIF_IfWdmaInit(VifSubdev_t *sd)
{
    VifWdmaParams_t *params = sd->subdev_priv;
    u32              wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);
    u32              fristWdmaId;
    u32              fifoNum;

    HAL_VIF_GetFristWdmaIdbyGroup(sd->grp_id, &fristWdmaId);
    if (fristWdmaId == wdmaId)
    {
        HAL_VIF_GetWdmaWffNum(sd->grp_id, &fifoNum);
        if (params->grp_wff_info)
        {
            CamOsMemset(params->grp_wff_info, 0, fifoNum * sizeof(VifWdmaFifoBuffInfo_t));
        }
        else
        {
            params->grp_wff_info = CamOsMemCalloc(fifoNum, sizeof(VifWdmaFifoBuffInfo_t));
            if (!params->grp_wff_info)
            {
                return -1;
            }
        }
    }
    else
    {
        VifSubdev_t *    fristSd       = DRV_VIF_GetSubDevHandle(sd->owner->device_type, VIF_IF_WDMA_SW_ID(fristWdmaId));
        VifWdmaParams_t *fristSdParams = fristSd->subdev_priv;

        params->grp_wff_info = fristSdParams->grp_wff_info;
    }
    HAL_VIF_WinfoPopMode(wdmaId, 1);
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    HAL_VIF_RealtimeToIspCfg(wdmaId, 0);
    return 0;
}

static void _HAL_VIF_IfWdmaDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IfIspInit(VifSubdev_t *sd)
{
    VifIspParams_t *params = sd->subdev_priv;

    params->vif_pipe_id = VIF_IF_PIPE_SW_ID(HAL_VIF_GetVifToIspRealtimePipe(sd->subdev_id));
    return 0;
}

static void _HAL_VIF_IfIspDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IfSclInit(VifSubdev_t *sd)
{
    VifSclParams_t *params = sd->subdev_priv;

    params->vif_pipe_id = VIF_IF_PIPE_SW_ID(HAL_VIF_GetVifToSclRealtimePipe(sd->subdev_id));
    return 0;
}

static void _HAL_VIF_IfSclDeInit(VifSubdev_t *sd)
{
    WINDOW_SIZE size;

    size.u16Width  = 1920;
    size.u16Height = 1080;
    HAL_VIF_RealtimeToSclCfg(size, 0);
}

static s32 _HAL_VIF_IfStaWdmaInit(VifSubdev_t *sd)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    ai0Handle->reg_vif_ai_reg_upd_sync_sig = 1;
    return 0;
}

static void _HAL_VIF_IfStaWdmaDeInit(VifSubdev_t *sd)
{
    HAL_VIF_IfStaWdmaDeInit();
}

static s32 _HAL_VIF_IfStaWdmaReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IfStaWdmaEnable(VifSubdev_t *sd)
{
    HAL_VIF_IspDmaUnMaskInt3(0xF);
    return 0;
}

static void _HAL_VIF_IfStaWdmaDisable(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_GetWdmaInfo(VifSubdev_t *sd, u8 sel, VifIspDmaInfo_t *WdmaInfo);

static s32 _HAL_VIF_IfChnReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IfAfifoReset(VifSubdev_t *sd)
{
    HAL_VIF_AffReset(sd->subdev_id);
    return 0;
}

static s32 _HAL_VIF_IfPipeReset(VifSubdev_t *sd)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    HAL_VIF_PipeReset(pipeId);
    return 0;
}

static s32 _HAL_VIF_IfWdmaReset(VifSubdev_t *sd)
{
    u16                     sel     = 0;
    u32                     sgdmaId = 0, sentCnt = 0, responseCnt = 0, axiOut = 0, readCnt = VIF_IF_WDMA_RESET_RETRY, idleCnt = 0;
    VifIspDmaInfo_t         info;
    volatile reg_isp_sgdma *sgdma;
    volatile reg_isp_dmag * dma;

    sgdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);
    sgdma   = HAL_VIF_SgdmaBase(sgdmaId);
    dma     = HAL_VIF_WdmaBase(sgdmaId);
    switch (sgdmaId % 4)
    {
        case 0:
            sel = 0x60;
            break;
        case 1:
            sel = 0x61;
            break;
        case 2:
            sel = 0x62;
            break;
        case 3:
            sel = 0x63;
            break;
        default:
            break;
    }
    HAL_VIF_WdmaGateClkEn(sgdmaId, 0);

    sgdma->reg_wdma_en   = 0;
    sgdma->reg_wreq_rst  = 1;
    dma->reg_axitest_sel = sel;
    while (1)
    {
        axiOut = dma->reg_axitest_out_0 + (dma->reg_axitest_out_1 << 16);
        _HAL_VIF_GetWdmaInfo(sd, 12, &info);
        sentCnt = info.req_sent_cnt;
        _HAL_VIF_GetWdmaInfo(sd, 13, &info);
        responseCnt = info.req_valid_cnt;

        if (sentCnt == 0 && responseCnt == 0 && axiOut == 0)
        {
            idleCnt++;
        }
        else
        {
            idleCnt = 0;
        }
        if (readCnt-- == 0)
        {
            VIF_DRV_ERR("\n~wdma %d request not idle, axitest_out:0x%04x sentCnt:0x%04x responseCnt:0x%04x\n", sgdmaId, axiOut,
                        sentCnt, responseCnt);
            break;
        }
        CamOsUsDelay(1);
        if (idleCnt > 2)
        {
            sgdma->reg_swrst_eng  = 1;
            sgdma->reg_swrst_axi  = 1;
            sgdma->reg_swrst_top  = 1;
            sgdma->reg_swrst_glue = 1;
            CamOsUsDelay(1);
            sgdma->reg_swrst_eng  = 0;
            sgdma->reg_swrst_axi  = 0;
            sgdma->reg_swrst_top  = 0;
            sgdma->reg_swrst_glue = 0;
            break;
        }
    }
    sgdma->reg_wreq_rst    = 0;
    sgdma->reg_wstatus_clr = 1;
    sgdma->reg_wevent_clr  = 0xFF;
    sgdma->reg_wdma_en     = 0;
    HAL_VIF_WdmaGateClkEn(sgdmaId, 1);
    return 0;
}

static s32 _HAL_VIF_IfIspReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IfSclReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IfChnEnable(VifSubdev_t *sd)
{
    HAL_VIF_IspVifIntUnMask(sd->subdev_id, 0xF);
    return 0;
}

static s32 _HAL_VIF_IfAfifoEnable(VifSubdev_t *sd)
{
    HAL_VIF_AffClkEnable(sd->subdev_id, 1);
    HAL_VIF_IspDmaUnMaskInt5(1 << sd->subdev_id);
    return 0;
}

static s32 _HAL_VIF_IfPipeEnable(VifSubdev_t *sd)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaPipeClkEn(wdmaId, 1);
    HAL_VIF_PipeReset(wdmaId);
    return 0;
}

static s32 _HAL_VIF_IfWdmaEnable(VifSubdev_t *sd)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaPipeClkEn(wdmaId, 1);
    HAL_VIF_IspDmaUnMaskInt1(wdmaId, 0xF);
    return 0;
}

static s32 _HAL_VIF_IfIspEnable(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IfSclEnable(VifSubdev_t *sd)
{
    return 0;
}

static void _HAL_VIF_IfChnDisable(VifSubdev_t *sd)
{
    HAL_VIF_IspVifIntMask(sd->subdev_id, 0xFFFF);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_DISABLE);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_ENABLE);
}

static void _HAL_VIF_IfAfifoDisable(VifSubdev_t *sd)
{
    HAL_VIF_IspDmaMaskInt5(1 << sd->subdev_id);
    HAL_VIF_AffClkEnable(sd->subdev_id, 0);
}

static void _HAL_VIF_IfPipeDisable(VifSubdev_t *sd)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaPipeClkEn(pipeId, 0);
}

static void _HAL_VIF_IfWdmaDisable(VifSubdev_t *sd)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_IspDmaMaskInt1(wdmaId, 0xF);
    HAL_VIF_WdmaFifoBaseClr(wdmaId);
    HAL_VIF_SetStaDisable(wdmaId);
    HAL_VIF_IspDmaMaskInt3(0xF);
}

static void _HAL_VIF_IfIspDisable(VifSubdev_t *sd)
{
}

static void _HAL_VIF_IfSclDisable(VifSubdev_t *sd)
{
}

s32 (*g_vifSdInit[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IfChnInit, _HAL_VIF_IfAfifoInit, _HAL_VIF_IfPipeInit,    _HAL_VIF_IfWdmaInit,
    _HAL_VIF_IfIspInit, _HAL_VIF_IfSclInit,   _HAL_VIF_IfStaWdmaInit,
};

void (*g_vifSdDeinit[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IfChnDeInit, _HAL_VIF_IfAfifoDeInit, _HAL_VIF_IfPipeDeInit,    _HAL_VIF_IfWdmaDeInit,
    _HAL_VIF_IfIspDeInit, _HAL_VIF_IfSclDeInit,   _HAL_VIF_IfStaWdmaDeInit,
};

s32 (*g_vifSdReset[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IfChnReset, _HAL_VIF_IfAfifoReset, _HAL_VIF_IfPipeReset,    _HAL_VIF_IfWdmaReset,
    _HAL_VIF_IfIspReset, _HAL_VIF_IfSclReset,   _HAL_VIF_IfStaWdmaReset,
};

s32 (*g_vifSdEnable[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IfChnEnable, _HAL_VIF_IfAfifoEnable, _HAL_VIF_IfPipeEnable,    _HAL_VIF_IfWdmaEnable,
    _HAL_VIF_IfIspEnable, _HAL_VIF_IfSclEnable,   _HAL_VIF_IfStaWdmaEnable,
};

void (*g_vifSdDisable[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IfChnDisable, _HAL_VIF_IfAfifoDisable, _HAL_VIF_IfPipeDisable,    _HAL_VIF_IfWdmaDisable,
    _HAL_VIF_IfIspDisable, _HAL_VIF_IfSclDisable,   _HAL_VIF_IfStaWdmaDisable,
};

static s32 _HAL_VIF_IfCoreInit(VifSubdev_t *sd)
{
    s32 ret = 0;

    if (g_vifSdInit[sd->owner->device_type])
    {
        ret = g_vifSdInit[sd->owner->device_type](sd);
    }
    return ret;
}

static void _HAL_VIF_IfCoreDeInit(VifSubdev_t *sd)
{
    if (g_vifSdDeinit[sd->owner->device_type])
    {
        g_vifSdDeinit[sd->owner->device_type](sd);
    }
}

static s32 _HAL_VIF_IfCoreReset(VifSubdev_t *sd)
{
    s32 ret = 0;

    if (g_vifSdReset[sd->owner->device_type])
    {
        ret = g_vifSdReset[sd->owner->device_type](sd);
    }
    return ret;
}

static s32 _HAL_VIF_IfCoreEnable(VifSubdev_t *sd)
{
    s32 ret = 0;

    if (g_vifSdEnable[sd->owner->device_type])
    {
        ret = g_vifSdEnable[sd->owner->device_type](sd);
    }
    return ret;
}

static void _HAL_VIF_IfCoreDisable(VifSubdev_t *sd)
{
    if (g_vifSdDisable[sd->owner->device_type])
    {
        g_vifSdDisable[sd->owner->device_type](sd);
    }
}

static s32 _HAL_VIF_IfChnSetSource(VifSubdev_t *sd, VifIntfMode_e intf)
{
    s32             ret    = 0;
    VifPclk_e       eClk   = E_VIF_PCLK_MIPI_00;
    VifChnParams_t *params = sd->subdev_priv;

    HAL_VIF_PatTgenEn(sd->grp_id, E_VIF_DISABLE);
    HAL_VIF_PatDgenEn(sd->grp_id, E_VIF_DISABLE);
    switch (intf)
    {
        case E_DRV_VIF_MODE_MIPI:
            HAL_VIF_SelectSource(sd->grp_id, E_VIF_GROUP_SRC_MIPI_0);
            params->source = E_VIF_GROUP_SRC_MIPI_0;
            break;
        case E_DRV_VIF_MODE_PATGEN:
            HAL_VIF_SelectSource(sd->grp_id, E_VIF_GROUP_SRC_PATTERN_GEN);
            params->source = E_VIF_GROUP_SRC_PATTERN_GEN;
            break;
        default:
            params->source = E_VIF_GROUP_SRC_NONE;
            ret            = -1;
            break;
    }
    HAL_VIF_GetPclkSource(sd->grp_id, params->source, &eClk);
    HAL_VIF_SetPclkSource(sd->grp_id, eClk, 0, 0);
    return ret;
}

static void _HAL_VIF_IfChnGetSource(VifSubdev_t *sd, VifIntfMode_e *intf)
{
    VifChnParams_t *params = sd->subdev_priv;

    switch (params->source)
    {
        case E_VIF_GROUP_SRC_PARALLEL_SENSOR_0:
            *intf = E_DRV_VIF_MODE_DIGITAL_CAMERA;
            break;
        case E_VIF_GROUP_SRC_MIPI_0:
            *intf = E_DRV_VIF_MODE_MIPI;
            break;
        case E_VIF_GROUP_SRC_PATTERN_GEN:
            *intf = E_DRV_VIF_MODE_PATGEN;
            break;
        case E_VIF_GROUP_SRC_BT656:
            *intf = E_DRV_VIF_MODE_BT656;
            break;
        case E_VIF_GROUP_SRC_BT1120:
            *intf = E_DRV_VIF_MODE_BT1120_STANDARD;
            break;
        default:
            *intf = E_DRV_VIF_MODE_MAX;
            break;
    }
}

static void _HAL_VIF_IfChnSourceOnoff(VifSubdev_t *sd, u8 enable)
{
    if (enable)
    {
        HAL_VIF_IrqClkEn(sd->grp_id, 1);
        HAL_VIF_SensorChannelEnable(sd->grp_id, E_VIF_ENABLE);
    }
    else
    {
        HAL_VIF_SensorChannelEnable(sd->grp_id, E_VIF_DISABLE);
        HAL_VIF_IrqClkEn(sd->grp_id, 0);
    }
}

static void _HAL_VIF_IfChnSetCnt(VifSubdev_t *sd, u32 linecnt0, u32 linecnt1, u32 total_pixelcnt)
{
    HAL_VIF_Vif2IspLineCnt0(sd->subdev_id, linecnt0);
    HAL_VIF_Vif2IspLineCnt1(sd->subdev_id, linecnt1);
    HAL_VIF_Vif2IspPixCnt(sd->subdev_id, total_pixelcnt);
}

static void _HAL_VIF_IfChnSetCrop(VifSubdev_t *sd, u8 crop_en, WINDOW_RECT rect)
{
    VifChnParams_t *params = sd->subdev_priv;

    if (crop_en)
    {
        HAL_VIF_Crop(sd->subdev_id, rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
        HAL_VIF_CropEnable(sd->subdev_id, E_VIF_ENABLE);
        CamOsMemcpy(&params->crop_rect, &rect, sizeof(WINDOW_RECT));
    }
    else
    {
        HAL_VIF_CropEnable(sd->subdev_id, E_VIF_DISABLE);
        CamOsMemset(&params->crop_rect, 0, sizeof(WINDOW_RECT));
    }
}

static void _HAL_VIF_IfChnSetFormat(VifSubdev_t *sd, VifChnFormat_t format)
{
    VifSensorFormat_e sensorFormat = E_VIF_SENSOR_FORMAT_16BIT;

    switch (format.pixel_width)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            sensorFormat = E_VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            sensorFormat = E_VIF_SENSOR_FORMAT_10BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            sensorFormat = E_VIF_SENSOR_FORMAT_12BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            format.pixel_shift = E_VIF_SENSOR_PIXEL_SHIFT_2BIT;
            sensorFormat       = E_VIF_SENSOR_FORMAT_16BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            sensorFormat = E_VIF_SENSOR_FORMAT_16BIT;
            break;
        default:
            VIF_DRV_ERR("pixel type %d Error!!", format.pixel_width);
            break;
    }
    HAL_VIF_SensorFormatGroup(sd->subdev_id, format.pixel_shift, format.bit_mode, sensorFormat);
}

static void _HAL_VIF_IfChnStream(VifSubdev_t *sd, u8 enable, u8 frame_sync_en)
{
    HAL_VIF_MaskFrameSync(sd->subdev_id, frame_sync_en);
    HAL_VIF_SensorMask(sd->subdev_id, enable ? E_VIF_DISABLE : E_VIF_ENABLE);
}

static void _HAL_VIF_IfChnStreamSel(VifSubdev_t *sd, u8 mode)
{
    HAL_VIF_SensorMaskSel(sd->subdev_id, mode);
}

static void _HAL_VIF_IfChnGetSizeInfo(VifSubdev_t *sd, VifInfo_t *info)
{
    VifHalInfo_t halInfo;

    HAL_VIF_GetInfo(sd->subdev_id, &halInfo);
    info->uReceiveHeight = halInfo.nRecvTotalH;
    info->uReceiveWidth  = halInfo.nRecvTotalW;
}

static void _HAL_VIF_IfGetChnStreamState(VifSubdev_t *sd, u8 *enable_status)
{
    *enable_status = !HAL_VIF_GetSensorMask(sd->subdev_id);
}

static s32 _HAL_VIF_IfAfifoSelChn(VifSubdev_t *sd, VifSubdev_t *chn_sd, VifCmdqIf_t *VifCmdqHd, VifCmdqParam_t *cmdqParam)
{
    s32               ret    = 0;
    VifAfifoParams_t *params = sd->subdev_priv;

    if (params->transfer_mode == E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN)
    {
        if (VifCmdqHd)
        {
            HAL_VIF_FifoMuxSelectWM(VifCmdqHd, sd->subdev_id, chn_sd->subdev_id, 0);
        }
        else
        {
            HAL_VIF_FifoMuxSelect(sd->subdev_id, chn_sd->subdev_id, 0);
        }
        params->src_chn_id = chn_sd->subdev_id;
    }
    else
    {
        if (VifCmdqHd)
        {
            HAL_VIF_FifoMuxSelectWM(VifCmdqHd, sd->subdev_id, chn_sd->grp_id * 4, 1);
        }
        else
        {
            HAL_VIF_FifoMuxSelect(sd->subdev_id, chn_sd->grp_id * 4, 1);
        }
        params->src_chn_id = 0xFF;
    }
    HAL_VIF_AffMerge(sd->subdev_id, params->merge_en);
    params->src_grp_id = chn_sd->grp_id;
    return ret;
}

static s32 _HAL_VIF_IfAfifoSetgrpBuffSize(VifSubdev_t *sd, u32 buff_size)
{
    return 0;
}

static u32 _HAL_VIF_IfPipeGetSelChn(VifSubdev_t *sd)
{
    VifPipeParams_t *pipePa = sd->subdev_priv;

    return pipePa->src_chn_id;
}

static s32 _HAL_VIF_IfPipeSelSource(VifSubdev_t *sd, VifSubdev_t *afifo_sd, u32 chn_id)
{
    VifAfifoParams_t *afifoPa = afifo_sd->subdev_priv;
    VifPipeParams_t * pipePa  = sd->subdev_priv;
    u32               pipeId  = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    if (afifo_sd->subdev_id != pipePa->src_afifo_id || pipePa->src_chn_id != chn_id)
    {
        VIF_DRV_MSG("Pipe %u Select Change afifo %u chn %u", sd->subdev_id, afifo_sd->subdev_id, chn_id);
        HAL_VIF_VcMux2PipeSelectMask(pipeId, 1, afifo_sd->subdev_id, chn_id, afifoPa->afifo_type);
        pipePa->src_afifo_id = afifo_sd->subdev_id;
        pipePa->src_chn_id   = chn_id;
    }
    return 0;
}

static int _HAL_VIF_PipeEncClkEn(u32 pipeId, u8 bEn)
{
    volatile reg_isp_xvr *xvrCfg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (pipeId)
    {
        case 0:
            if (xvrCfg->reg_isp_xvr_p0_enc_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p0_enc_clk_en = bEn;
            }
            break;
        case 1:
            if (xvrCfg->reg_isp_xvr_p1_enc_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p1_enc_clk_en = bEn;
            }
            break;
        case 2:
            if (xvrCfg->reg_isp_xvr_p2_enc_clk_en != bEn)
            {
                xvrCfg->reg_isp_xvr_p2_enc_clk_en = bEn;
            }
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num!\n", __FUNCTION__);
            return -1;
    }
    return 0;
}

static s32 _HAL_VIF_IfPipeSetCrop(VifSubdev_t *sd, u8 crop_en, WINDOW_RECT rect)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    if (crop_en)
    {
        _HAL_VIF_PipeEncClkEn(pipeId, 1);
        HAL_VIF_PipeCropEnable(pipeId, 1);
        HAL_VIF_PipeCrop(pipeId, rect.u16X, rect.u16Width, rect.u16Y, rect.u16Height);
        VIF_DRV_MSG("[vif]Pipe %u crop en (%u,%u,%u,%u)", pipeId, rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
    }
    else
    {
        HAL_VIF_PipeCropEnable(pipeId, 0);
        _HAL_VIF_PipeEncClkEn(pipeId, 0);
    }
    return 0;
}

static s32 _HAL_VIF_IfPipeHdn(VifSubdev_t *sd, u8 enable)
{
    return 0;
}

static s32 _HAL_VIF_IfPipeY2B(VifSubdev_t *sd, u8 enable)
{
    return 0;
}

static s32 _HAL_VIF_IfPipeGetOutSize(VifSubdev_t *sd, WINDOW_SIZE *size)
{
    return 0;
}

static void _HAL_VIF_IfSetWdmaFifoBuffInfo(VifSubdev_t *sd, u32 wdmaOffset, VifWdmaFifoBuffInfo_t WffInfo)
{
    VifWdmaParams_t *params = sd->subdev_priv;

    params->grp_wff_info[wdmaOffset].WffStart = WffInfo.WffStart;
    params->grp_wff_info[wdmaOffset].WffSize  = WffInfo.WffSize;
}

static void _HAL_VIF_IfGetWdmaFifoBuffInfo(VifSubdev_t *sd, u32 wdmaOffset, VifWdmaFifoBuffInfo_t *WffInfo)
{
    VifWdmaParams_t *params = sd->subdev_priv;

    WffInfo->WffStart = params->grp_wff_info[wdmaOffset].WffStart;
    WffInfo->WffSize  = params->grp_wff_info[wdmaOffset].WffSize;
}

static int _HAL_VIF_IfWffCalMaxBuffSize(u32 u32Maskbit, u32 wffNum, u16 *u16WffStart, u16 *u16MaxWffSize)
{
    u16 i = 0, lastWffstart = 0, lastMaxWffSize = 0, u16tempWffSize = 0, u16tempWffstart = 0;
    u32 u32tempbit = 0, u32prvbit = 0;

    for (i = 0; i < wffNum; i++)
    {
        u32prvbit  = u32tempbit;
        u32tempbit = u32Maskbit & (1 << i);
        if (u32tempbit == 0)
        {
            if (u32prvbit != 0)
            {
                u16tempWffstart = i;
                u16tempWffSize  = VIF_IF_WFF_UNIT;
            }
            else
            {
                u16tempWffSize += VIF_IF_WFF_UNIT;
            }
        }
        if (u16tempWffSize > lastMaxWffSize)
        {
            lastWffstart   = u16tempWffstart;
            lastMaxWffSize = u16tempWffSize;
        }
    }
    *u16WffStart   = lastWffstart;
    *u16MaxWffSize = lastMaxWffSize;
    return 0;
}

void HAL_VIF_IfPipeCfaCfgTabSet(u8 snr_pad, u8 cfa_en, u8 in_bayer_id, u8 out_bayer_id)
{
    if (snr_pad < VIF_IF_SNR_PAD_MAX)
    {
        g_cfaCfgTab[snr_pad].cfa_en = cfa_en;
        if (in_bayer_id < VIF_IF_BAYER_MAX)
        {
            g_cfaCfgTab[snr_pad].in_bayer_id = in_bayer_id;
        }
        if (out_bayer_id < VIF_IF_BAYER_MAX)
        {
            g_cfaCfgTab[snr_pad].out_bayer_id = out_bayer_id;
        }
    }
    else
    {
        VIF_DRV_ERR("snr_pad id error!\n");
    }
}

int HAL_VIF_IfPipeLogicIdToPhyId(u8 logic_id, u8 *phy_id)
{
    int ret = 0;

    if (logic_id == 5)
    {
        *phy_id = 2;
    }
    else if (logic_id == 3 || logic_id == 4)
    {
        *phy_id = logic_id - 3;
    }
    else if (logic_id < 3)
    {
        *phy_id = logic_id;
    }
    else
    {
        VIF_DRV_ERR("[ERROR] %s %d pipe logic id(%u) error!\n", __func__, 955, logic_id);
        *phy_id = VIF_IF_PIPE_ID_INVALID;
        ret     = -1;
    }
    return ret;
}

s32 HAL_VIF_IfPipeSetCfaTrans(VifSubdev_t *sd, u8 cfa_trans_en, u8 src_format, u8 dst_format)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);
    u8  snrPad;

    HAL_VIF_IfPipeIdToSnrPad(pipeId, &snrPad);
    HAL_VIF_IfPipeCfaCfgTabSet(snrPad, cfa_trans_en, src_format, dst_format);
    HAL_VIF_CfaTransFormatSet(0, NULL, pipeId, src_format, dst_format);
    HAL_VIF_CfaTransEnable(0, NULL, pipeId, cfa_trans_en);
    return 0;
}

void HAL_VIF_IfPipeCfaCfgTabGet(u8 snr_pad, u8 *cfa_en, u8 *in_bayer_id, u8 *out_bayer_id)
{
    if (snr_pad < VIF_IF_SNR_PAD_MAX)
    {
        *cfa_en       = g_cfaCfgTab[snr_pad].cfa_en;
        *in_bayer_id  = g_cfaCfgTab[snr_pad].in_bayer_id;
        *out_bayer_id = g_cfaCfgTab[snr_pad].out_bayer_id;
    }
    else
    {
        *cfa_en       = 0;
        *in_bayer_id  = 0;
        *out_bayer_id = 0;
        VIF_DRV_ERR("snr_pad id error!\n");
    }
}

static void _HAL_VIF_IfPipeFmtSet(VifSubdev_t *sd, WINDOW_RECT rect)
{
    u32 pipeId = VIF_IF_PIPE_PHY_ID(sd->subdev_id);
    u8  snrPad, cfaEn, inBayerId, outBayerId, dstFmt;

    HAL_VIF_IfPipeIdToSnrPad(pipeId, &snrPad);
    HAL_VIF_IfPipeCfaCfgTabGet(snrPad, &cfaEn, &inBayerId, &outBayerId);
    dstFmt = cfaEn ? outBayerId : inBayerId;
    HAL_VIF_AiPipeFmtSet(pipeId, dstFmt, rect.u16Width, rect.u16Height);
}

static int _HAL_VIF_IfWdmaWffAlloc(VifSubdev_t *sd, u16 u16WffSize)
{
    u16                   u16tempWffstart = 0, u16tempWffSize = 0;
    u32                   i, wdmaOffset, wffNum, wdmaGrpId, groupMaxsize, tempWdmaId, maskBit = 0, usedSize = 0;
    VifWdmaFifoBuffInfo_t tempWffInfo;
    u32                   wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    wdmaGrpId  = sd->grp_id;
    tempWdmaId = HAL_VIF_GetFristWdmaIdbyGroup(wdmaGrpId, &tempWdmaId);
    wdmaOffset = wdmaId - tempWdmaId;

    tempWffInfo.WffStart = 0;
    tempWffInfo.WffSize  = 0;
    _HAL_VIF_IfSetWdmaFifoBuffInfo(sd, wdmaOffset, tempWffInfo);

    HAL_VIF_GetWdmaWffNum(wdmaGrpId, &wffNum);
    for (i = 0; i < wffNum; i++)
    {
        _HAL_VIF_IfGetWdmaFifoBuffInfo(sd, i, &tempWffInfo);
        u16tempWffstart = tempWffInfo.WffStart;
        u16tempWffSize  = tempWffInfo.WffSize;
        usedSize += u16tempWffSize;
        if (u16tempWffSize != 0)
        {
            maskBit |= (1 << (u16tempWffSize / VIF_IF_WFF_UNIT - 1)) << u16tempWffstart;
        }
    }

    HAL_VIF_GetWdmaWffMaxSize(wdmaGrpId, &groupMaxsize);
    if (groupMaxsize - usedSize < u16WffSize)
    {
        VIF_DRV_ERR("[%s] groupMaxsize:%d usedSize%d wffSize not enough", __FUNCTION__, groupMaxsize, usedSize);
        return -1;
    }

    _HAL_VIF_IfWffCalMaxBuffSize(maskBit, wffNum, &u16tempWffstart, &u16tempWffSize);
    if (u16tempWffSize < u16WffSize)
    {
        VIF_DRV_ERR("[%s] u16tempWffSize:%d u16WffSize%d continuous buff size not enough", __FUNCTION__, u16tempWffSize, u16WffSize);
        return -1;
    }

    tempWffInfo.WffStart = u16tempWffstart;
    tempWffInfo.WffSize  = u16WffSize;
    _HAL_VIF_IfSetWdmaFifoBuffInfo(sd, wdmaOffset, tempWffInfo);
    HAL_VIF_SetWdmaWffStart(wdmaId, u16tempWffstart * VIF_IF_WFF_UNIT);
    HAL_VIF_SetWdmaWffSize(wdmaId, u16WffSize);
    return 0;
}

static s32 _HAL_VIF_IfWdmaConfig(u32 wdmaId, u32 width, u32 height, VifIspDataPrecision_e inPrec)
{
    VifIspDataPrecision_e eOutPrec;
    VifIspWdmaCfg_t       tWdmaCfg;

    switch (inPrec)
    {
        case E_ISP_DATAPRECISION_8:
            eOutPrec = E_ISP_DATAPRECISION_1T4P_8;
            break;
        case E_ISP_DATAPRECISION_10:
            eOutPrec = E_ISP_DATAPRECISION_1T4P_10;
            break;
        case E_ISP_DATAPRECISION_12:
            eOutPrec = E_ISP_DATAPRECISION_1T4P_12;
            break;
        case E_ISP_DATAPRECISION_16:
            eOutPrec = E_ISP_DATAPRECISION_1T4P_16;
            break;
        case E_ISP_DATAPRECISION_FBC_12:
            eOutPrec = E_ISP_DATAPRECISION_FBC_12;
            break;
        case E_ISP_DATAPRECISION_CE:
            eOutPrec = E_ISP_DATAPRECISION_CE;
            break;
        default:
            return -1;
    }

    HAL_VIF_Wdmanofifoemptyirq(wdmaId, 1);
    HAL_VIF_PipeRawStoreMode(wdmaId, E_ISP_DMA_POSITION_HEAD, 1);
    HAL_VIF_WdmaSetPitch(wdmaId, width, height, eOutPrec);
    HAL_VIF_WdmaDataPrecision(wdmaId, eOutPrec);
    if (eOutPrec == E_ISP_DATAPRECISION_1T4P_8 || eOutPrec == E_ISP_DATAPRECISION_1T4P_10 || eOutPrec == E_ISP_DATAPRECISION_1T4P_12 || eOutPrec == E_ISP_DATAPRECISION_FBC_12)
    {
        HAL_VIF_4PixelDataPakAtMsbToWdma(wdmaId, 1);
    }
    else
    {
        HAL_VIF_4PixelDataPakAtMsbToWdma(wdmaId, 0);
    }
    HAL_VIF_WdmaGetMiuReqParam(wdmaId, &tWdmaCfg, width, height, eOutPrec);
    HAL_VIF_WdmaSetHighPri(wdmaId, 0);
    HAL_VIF_WdmaReqThd(wdmaId, tWdmaCfg.u8MiuReqThrd, 4);
    HAL_VIF_WdmaReqHighPriThd(wdmaId, 0xF);
    HAL_VIF_WdmaReqBustNum(wdmaId, tWdmaCfg.u8MiuReqMax);
    HAL_VIF_WdmaStatusClear(wdmaId);
    HAL_VIF_WdmaFifoBaseClr(wdmaId);
    HAL_VIF_SetWffMode(wdmaId, 1);
    HAL_VIF_SetWdmaWffNum(wdmaId, 3);
    HAL_VIF_WdmaTimerEnable(wdmaId, 1);
    return 0;
}

static s32 _HAL_VIF_IfWdmaCfg(VifSubdev_t *sd, WINDOW_SIZE size, DATA_PRECISION pixel_width, COMPRESS_MODE compress)
{
    u32                   wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);
    s32                   ret    = 0;
    u16                   capW   = size.u16Width;
    u16                   capH   = size.u16Height;
    VifIspDataPrecision_e inPrec;
    VifIspDataPrecision_e precTransTable[5] = {E_ISP_DATAPRECISION_8, E_ISP_DATAPRECISION_10, E_ISP_DATAPRECISION_12,
                                               E_ISP_DATAPRECISION_16, E_ISP_DATAPRECISION_16};

    inPrec = precTransTable[pixel_width];
    HAL_VIF_WdmaGateClkEn(wdmaId, 0);
    switch (compress)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            HAL_VIF_WdmaFbcEnable(wdmaId, 0);
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            HAL_VIF_WdmaFbcEnable(wdmaId, 1);
            HAL_VIF_WdmaFbcWidth(wdmaId, capW);
            inPrec = E_ISP_DATAPRECISION_FBC_12;
            break;
        default:
            HAL_VIF_WdmaGateClkEn(wdmaId, 1);
            return -1;
    }
    HAL_VIF_WdmaSetLineCntHit(wdmaId, 1);
    _HAL_VIF_IfWdmaConfig(wdmaId, capW, capH, inPrec);
    ret = _HAL_VIF_IfWdmaWffAlloc(sd, VIF_IF_WFF_UNIT);
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    return ret;
}

static s32 _HAL_VIF_IfRealtimeToIspCfg(VifSubdev_t *sd)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    return HAL_VIF_RealtimeToIspCfg(wdmaId, 1);
}

static s32 _HAL_VIF_IfRealtimeToSclCfg(VifSubdev_t *sd, WINDOW_SIZE size)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_RealtimeToSclCfg(size, 1);
    return HAL_VIF_PipeRawStoreMode(wdmaId, E_ISP_DMA_POSITION_HEAD, 0);
}

static s32 _HAL_VIF_GetWdmaInfo(VifSubdev_t *sd, u8 sel, VifIspDmaInfo_t *WdmaInfo)
{
    s32 ret    = 0;
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    VIF_IF_LOCK(&sd->owner->lock);
    ret = HAL_VIF_WdmaGetInfo(wdmaId, sel, WdmaInfo);
    VIF_IF_UNLOCK(&sd->owner->lock);
    return ret;
}

static s32 _HAL_VIF_FrameGetValidCnt(VifSubdev_t *sd, u8 *ValidCnt)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret       = _HAL_VIF_GetWdmaInfo(sd, 3, &uWdmaInfo);
    *ValidCnt = uWdmaInfo.valid_cnt;
    return ret;
}

static s32 _HAL_VIF_FrameGetWptrm(VifSubdev_t *sd, u8 *Wptrm)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret    = _HAL_VIF_GetWdmaInfo(sd, 14, &uWdmaInfo);
    *Wptrm = uWdmaInfo.wptrm;
    return ret;
}

static s32 _HAL_VIF_FrameGetWdmaInactive(VifSubdev_t *sd, u8 *u8WdmaInactive)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret             = _HAL_VIF_GetWdmaInfo(sd, 7, &uWdmaInfo);
    *u8WdmaInactive = uWdmaInfo.a_skip;
    return ret;
}

static int _HAL_VIF_FrameGetCurrentTime(VifSubdev_t *sd, u32 *u32CurrentTime)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret             = _HAL_VIF_GetWdmaInfo(sd, 10, &uWdmaInfo);
    *u32CurrentTime = uWdmaInfo.wdma_current_time;
    return ret;
}

s32 HAL_VIF_IfWdmaCheckRoom(VifSubdev_t *sd)
{
    u8 vaildCnt = 0;
    u8 wdmaId   = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaGateClkEn(wdmaId, 0);
    _HAL_VIF_FrameGetValidCnt(sd, &vaildCnt);
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    if (vaildCnt > VIF_IF_WDMA_QUEUE_DEPTH)
    {
        VIF_DRV_MSG("QueueFrameBuffer%d Fifo oversize, valid %d\n", wdmaId, vaildCnt);
        return -3;
    }
    return 0;
}

static s32 _HAL_VIF_IfWdmaQueueBuff(VifSubdev_t **sd, VifBufConf_t *buff_cfg)
{
    u8  u8CusFrameId, wdmaId, cnt;
    u32 u32Stride;
    u64 u64Addr;
    u8  wptrm;
    u8  lastWptrm;
    s32 ret = 0;

    for (cnt = 0; cnt < buff_cfg->MultiPushSel.PipeNum; cnt++)
    {
        ret = HAL_VIF_IfWdmaCheckRoom(sd[cnt]);
        if (ret)
        {
            return ret;
        }
    }

    for (cnt = 0; cnt < buff_cfg->MultiPushSel.PipeNum; cnt++)
    {
        u16 retryCnt = VIF_IF_WDMA_PUSH_RETRY;

        u8CusFrameId = buff_cfg->CusFrameId;
        u32Stride    = buff_cfg->Stride[cnt];
        u64Addr      = buff_cfg->PhyAddr[cnt];
        wdmaId       = VIF_IF_WDMA_PHY_ID(sd[cnt]->subdev_id);

        buff_cfg->MultiPushSel.PipeSel[cnt] = wdmaId;
        _HAL_VIF_FrameGetWptrm(sd[cnt], &wptrm);
        lastWptrm = wptrm;
        HAL_VIF_WdmaGateClkEn(wdmaId, 0);

        if (buff_cfg->eFieldType == E_MI_SYS_FIELDTYPE_BOTH)
        {
            HAL_VIF_Wdma2FieldTrigEnable(wdmaId, 1, 1);
            HAL_VIF_WdmaBase1Addr(wdmaId, u64Addr + u32Stride, buff_cfg->u8SkipFrame);
            HAL_VIF_WdmaUpdatePitch(wdmaId, u32Stride / 8);
        }
        else
        {
            HAL_VIF_Wdma2FieldTrigEnable(wdmaId, 0, 0);
            HAL_VIF_WdmaUpdatePitch(wdmaId, u32Stride / 16);
        }
        HAL_VIF_WdmaEnable(wdmaId, 1);
        HAL_VIF_WdmaSetCrcMode(wdmaId, buff_cfg->eCrcMode);
        HAL_VIF_WdmaBaseAddr(wdmaId, u64Addr, buff_cfg->u8SkipFrame);
        HAL_VIF_WdmaCusFrameId(wdmaId, u8CusFrameId);

        if (buff_cfg->MultiPushSel.MultiPushAct == 0)
        {
            HAL_VIF_WdmaFifoPush(wdmaId);
            while (retryCnt)
            {
                _HAL_VIF_FrameGetWptrm(sd[cnt], &wptrm);
                if (wptrm != lastWptrm)
                {
                    break;
                }
                retryCnt--;
            }
            if (retryCnt == 0)
            {
                VIF_DRV_ERR("wdma %d queue buffer:%d fail wptrm:%d last:%d", wdmaId, buff_cfg->CusFrameId, wptrm, lastWptrm);
            }
        }
        else
        {
            buff_cfg->MultiPushSel.Addr[cnt] = buff_cfg->PhyAddr[cnt];
        }
        HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    }
    ret = HAL_VIF_IfStaWdmaQueueBuff(buff_cfg);
    return ret;
}

s32 HAL_VIF_IfMultiPushSet(VIF_MultiPush_t cfg)
{
    u8 pCnt;

    if (g_vifInitFlag == 0)
    {
        return -1;
    }
    VIF_IF_LOCK(&gp_wdmaMultipushLock);
    for (pCnt = 0; pCnt < cfg.PipeNum; pCnt++)
    {
        HAL_VIF_WdmaGateClkEn(cfg.PipeSel[pCnt], 0);
    }
    HAL_VIF_MultiPushSet(cfg);
    for (pCnt = 0; pCnt < cfg.PipeNum; pCnt++)
    {
        HAL_VIF_WdmaGateClkEn(cfg.PipeSel[pCnt], 1);
    }
    VIF_IF_UNLOCK(&gp_wdmaMultipushLock);
    return 0;
}

static s32 _HAL_VIF_FrameGetCurWriteAddr(VifSubdev_t *sd, u32 *u32CurrentWrite)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret              = _HAL_VIF_GetWdmaInfo(sd, 9, &uWdmaInfo);
    *u32CurrentWrite = uWdmaInfo.q_addr;
    return ret;
}

static s32 _HAL_VIF_FrameGetDVAddr(VifSubdev_t *sd, u32 *u32DVAddr)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret        = _HAL_VIF_GetWdmaInfo(sd, 1, &uWdmaInfo);
    *u32DVAddr = uWdmaInfo.wdma_dv_done_base;
    return ret;
}

static s32 _HAL_VIF_FrameGetDoneBase(VifSubdev_t *sd, u32 *u32DoneBase)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret          = _HAL_VIF_GetWdmaInfo(sd, 0, &uWdmaInfo);
    *u32DoneBase = uWdmaInfo.wdma_done_base;
    return ret;
}

static s32 _HAL_VIF_FrameGetFinishTime(VifSubdev_t *sd, u32 *u32FinishTime)
{
    int             ret;
    VifIspDmaInfo_t uWdmaInfo;

    ret            = _HAL_VIF_GetWdmaInfo(sd, 2, &uWdmaInfo);
    *u32FinishTime = uWdmaInfo.wdma_finish_time;
    return ret;
}

static s32 _HAL_VIF_IfWdmaGetBuffInfo(VifSubdev_t *sd, DRV_VIF_FrameInfo_t *buff_info)
{
    u32 u32CurrentWrite, u32DoneBase, u32DVAddr, u32FinishTime, u32CurrenTime;
    u8  u8ValidCnt, u8WdmaInactive;
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaGateClkEn(wdmaId, 0);
    _HAL_VIF_FrameGetDoneBase(sd, &u32DoneBase);
    _HAL_VIF_FrameGetDVAddr(sd, &u32DVAddr);
    _HAL_VIF_FrameGetValidCnt(sd, &u8ValidCnt);
    _HAL_VIF_FrameGetCurWriteAddr(sd, &u32CurrentWrite);
    _HAL_VIF_FrameGetFinishTime(sd, &u32FinishTime);
    _HAL_VIF_FrameGetWdmaInactive(sd, &u8WdmaInactive);
    _HAL_VIF_FrameGetCurrentTime(sd, &u32CurrenTime);
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);

    buff_info->u8ValidCnt      = u8ValidCnt;
    buff_info->u64CurrentWrite = (u64)u32CurrentWrite << 4;
    buff_info->u64DoneBase     = (u64)u32DoneBase << 4;
    buff_info->u64DVAddr       = (u64)u32DVAddr << 4;
    buff_info->finishTime      = u32FinishTime;
    buff_info->u64MetaData     = (u64)(wdmaId << 16) << 32;
    buff_info->u8WdmaInactive  = u8WdmaInactive;
    buff_info->currentTime     = u32CurrenTime;
    buff_info->u32Custom       = 0;
    return 0;
}

static s32 _HAL_VIF_IfWdmaGetStsInfo(VifSubdev_t *sd, VifFramesInfo_t *buff_info)
{
    VifIspDmaStsInfo_t stsInfo;
    u32                wdmaId  = VIF_IF_WDMA_PHY_ID(sd->subdev_id);
    u32                buffCnt = 0;

    for (buffCnt = 0; buffCnt < 4; buffCnt++)
    {
        HAL_VIF_WdmaGateClkEn(wdmaId, 0);
        _HAL_VIF_FrameGetCurrentTime(sd, &buff_info->cur_time);
        HAL_VIF_GetWdmaStsReady(wdmaId, &stsInfo);
        if (!stsInfo.sts_misc.sts2dst_rdy)
        {
            HAL_VIF_WdmaGateClkEn(wdmaId, 1);
            break;
        }
        HAL_VIF_GetWdmaStsInfo(wdmaId, &stsInfo);

        buff_info->buff_cnt++;
        buff_info->info[buffCnt].buff_addr   = (u64)stsInfo.sts_addr << 4;
        buff_info->info[buffCnt].customer    = stsInfo.sts_misc.sts_custom;
        buff_info->info[buffCnt].finish_time = stsInfo.sts_time;
        if (stsInfo.sts_misc.sts_overwrite_frame)
        {
            buff_info->info[buffCnt].is_os = 1;
        }
        if (stsInfo.sts_misc.sts_double_frame)
        {
            buff_info->info[buffCnt].is_dv = 1;
        }
        if (stsInfo.sts_misc.sts_eof_frame)
        {
            buff_info->info[buffCnt].is_done = 1;
        }
        HAL_VIF_WInfoPop(wdmaId);
        HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    }
    return 0;
}

static s32 _HAL_VIF_IfWdmaGetSizeInfo(VifSubdev_t *sd, VifWdmaInfo_t *info)
{
    u32 wdmaId = VIF_IF_WDMA_PHY_ID(sd->subdev_id);

    HAL_VIF_WdmaGetSizeInfo(wdmaId, info);
    _HAL_VIF_FrameGetValidCnt(sd, &info->valid_cnt);
    _HAL_VIF_FrameGetWdmaInactive(sd, &info->inactive);
    return 0;
}

s32 HAL_VIF_IfStaWdmaCfg(void)
{
    u32 staWdmaId;
    u32 pad;

    for (pad = 0; pad < VIF_IF_SNR_PAD_MAX; pad++)
    {
        g_vifStaUpdateCheck[pad].sta_update_flag = 1;
    }
    for (staWdmaId = VIF_IF_STA_WDMA_FIRST; staWdmaId < VIF_IF_STA_WDMA_FIRST + VIF_IF_STA_WDMA_NUM; staWdmaId++)
    {
        HAL_VIF_StaWdmaCfgInit(staWdmaId);
        HAL_VIF_SetWdmaSkipMd(staWdmaId, 0);
    }
    return 0;
}

s32 HAL_VIF_IfInit(void)
{
    if (HAL_VIF_Init())
    {
        return -1;
    }
    if (HAL_VIF_WdmaInit())
    {
        HAL_VIF_DeInit();
        return -1;
    }
    g_vifInitFlag = 1;
    CamOsMemset(g_vifStaUpdateCheck, 0, sizeof(g_vifStaUpdateCheck));
    CamOsSpinInit(&gp_staUpdateLock);
    CamOsSpinInit(&gp_wdmaMultipushLock);
    CamOsSpinInit(&gp_pipeAllocLock);
    _HAL_VIF_IfPipeTabInit();
    g_pushCnt = 0;
    return 0;
}

void HAL_VIF_IfDeInit(void)
{
    g_vifInitFlag = 0;
    HAL_VIF_WdmaDeinit();
    HAL_VIF_DeInit();
    CamOsSpinDeinit(&gp_staUpdateLock);
    CamOsSpinDeinit(&gp_wdmaMultipushLock);
    CamOsSpinDeinit(&gp_pipeAllocLock);
}

u32 HAL_VIF_IfGetDevCap(u32 dev_id, VifDeviceType_e dev_type)
{
    return 0xFFFF;
}

static s32 _HAL_VIF_IfStaPipeSetPath(VifSubdev_t *sd, VifStaAttr_t sta_attr, WINDOW_RECT rect)
{
    s32 ret       = 0;
    u32 sensorPad = 0;
    u32 pipeId    = VIF_IF_PIPE_PHY_ID(sd->subdev_id);

    if (sta_attr.meta_mask && sta_attr.bind_type == E_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (sta_attr.hdr_mode == 0)
        {
            HAL_VIF_StaPipeSetForLinear(pipeId);
        }
        else
        {
            if ((sta_attr.ai_bnr_type == E_VIF_AI_BNR_TYPE_NONE || sta_attr.ai_bnr_type == E_VIF_AI_BNR_TYPE_HDR_FUSION)
                && sta_attr.ai_hdr_type == 0)
            {
                HAL_VIF_StaPipeSetForHdr(pipeId);
            }
        }
    }
    else
    {
        HAL_VIF_StaPipeSetForDefault(pipeId);
    }

    if (sta_attr.dev_id < 4)
    {
        sensorPad = 0;
    }
    else if (sta_attr.dev_id >= 8 && sta_attr.dev_id < 12)
    {
        sensorPad = 1;
    }
    else if (sta_attr.dev_id >= 4 && sta_attr.dev_id < 8)
    {
        sensorPad = 2;
    }

    if (g_vifStaUpdateCheck[sensorPad].sta_update_flag == 0)
    {
        HAL_VIF_IfStaParamInit(sensorPad, rect.u16Width, rect.u16Height, sta_attr.bind_type);
    }
    if (sta_attr.meta_mask)
    {
        HAL_VIF_IfStaParamGetAndUpdate(sensorPad);
    }
    return ret;
}

static s32 _HAL_VIF_IfAfifoGetSelChn(VifSubdev_t *sd, u32 *chn_id)
{
    volatile reg_isp1 *pstIsp1HandleC0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    s32                ret             = 0;
    u32                afifoId         = sd->subdev_id;
    u32                vifGrpId        = 0;

    switch (afifoId)
    {
        case 0:
            vifGrpId = pstIsp1HandleC0->reg_aff0_vif_sel & 3;
            break;
        case 1:
            vifGrpId = pstIsp1HandleC0->reg_aff1_vif_sel & 3;
            break;
        default:
            ret = -1;
            return ret;
    }
    *chn_id = vifGrpId * 4;
    return ret;
}

void HAL_VIF_IfSetPrivOps(VifDeviceType_e dev_type, struct DRV_VIF_SubdevOps_s *ops)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            ops->chn->s_source       = _HAL_VIF_IfChnSetSource;
            ops->chn->s_source_en    = _HAL_VIF_IfChnSourceOnoff;
            ops->chn->s_cnt          = _HAL_VIF_IfChnSetCnt;
            ops->chn->s_crop         = _HAL_VIF_IfChnSetCrop;
            ops->chn->s_format       = _HAL_VIF_IfChnSetFormat;
            ops->chn->s_stream       = _HAL_VIF_IfChnStream;
            ops->chn->s_stream_sel   = _HAL_VIF_IfChnStreamSel;
            ops->chn->g_stream_state = _HAL_VIF_IfGetChnStreamState;
            ops->chn->g_size_info    = _HAL_VIF_IfChnGetSizeInfo;
            ops->chn->g_source       = _HAL_VIF_IfChnGetSource;
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            ops->afifo->s_chn_sel       = _HAL_VIF_IfAfifoSelChn;
            ops->afifo->g_chn_sel       = _HAL_VIF_IfAfifoGetSelChn;
            ops->afifo->s_grp_buff_size = _HAL_VIF_IfAfifoSetgrpBuffSize;
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            ops->pipe->g_sel_chn       = _HAL_VIF_IfPipeGetSelChn;
            ops->pipe->s_afifo_chn_sel = _HAL_VIF_IfPipeSelSource;
            ops->pipe->s_crop          = _HAL_VIF_IfPipeSetCrop;
            ops->pipe->s_hdn_en        = _HAL_VIF_IfPipeHdn;
            ops->pipe->s_y2b_en        = _HAL_VIF_IfPipeY2B;
            ops->pipe->g_out_size      = _HAL_VIF_IfPipeGetOutSize;
            ops->pipe->s_pipe_fmt_set  = _HAL_VIF_IfPipeFmtSet;
            ops->pipe->s_cfa_trans     = HAL_VIF_IfPipeSetCfaTrans;
            ops->pipe->s_sta_chn_set   = _HAL_VIF_IfStaPipeSetPath;
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            ops->wdma->s_window    = _HAL_VIF_IfWdmaCfg;
            ops->wdma->q_buff      = _HAL_VIF_IfWdmaQueueBuff;
            ops->wdma->g_sts_info  = _HAL_VIF_IfWdmaGetStsInfo;
            ops->wdma->g_buff_info = _HAL_VIF_IfWdmaGetBuffInfo;
            ops->wdma->g_size_info = _HAL_VIF_IfWdmaGetSizeInfo;
            break;
        case E_VIF_DEVICE_TYPE_STA_WDMA:
            ops->sta->s_window = HAL_VIF_IfStaWdmaCfg;
            ops->sta->q_buff   = HAL_VIF_IfStaWdmaQueueBuff;
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            ops->isp->s_connect = _HAL_VIF_IfRealtimeToIspCfg;
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            ops->scl->s_connect = _HAL_VIF_IfRealtimeToSclCfg;
            break;
        default:
            VIF_DRV_ERR("not support Device type %s", DRV_VIF_Dev2Str(dev_type));
            break;
    }
}

void HAL_VIF_IfSubdevInit(VifSubdev_t *sd)
{
    sd->grp_id             = HAL_VIF_GetGrpId(sd->subdev_id, sd->owner->device_type);
    sd->subdev_cap         = HAL_VIF_IfGetDevCap(sd->subdev_id, sd->owner->device_type);
    sd->ops->core->init    = _HAL_VIF_IfCoreInit;
    sd->ops->core->deinit  = _HAL_VIF_IfCoreDeInit;
    sd->ops->core->reset   = _HAL_VIF_IfCoreReset;
    sd->ops->core->enable  = _HAL_VIF_IfCoreEnable;
    sd->ops->core->disable = _HAL_VIF_IfCoreDisable;
    HAL_VIF_IfSetPrivOps(sd->owner->device_type, sd->ops);
}

void HAL_VIF_IfSubdevDeInit(VifSubdev_t *sd)
{
    VifWdmaParams_t *params = sd->subdev_priv;
    u32              fristWdmaId;

    if (sd->owner->device_type != E_VIF_DEVICE_TYPE_WDMA)
    {
        return;
    }
    HAL_VIF_GetFristWdmaIdbyGroup(sd->grp_id, &fristWdmaId);
    if (fristWdmaId == VIF_IF_WDMA_PHY_ID(sd->subdev_id))
    {
        CamOsMemRelease(params->grp_wff_info);
        params->grp_wff_info = NULL;
    }
}

s32 HAL_VIF_IfStaWdmaQueueBuff(VifBufConf_t *buff_cfg)
{
    u32 aePipe, afPipe;

    if (buff_cfg->PhyAddrAe == 0 || buff_cfg->PhyAddrAf == 0)
    {
        return 0;
    }

    if (buff_cfg->MultiPushSel.PipeSel[0] == 1 || buff_cfg->MultiPushSel.PipeSel[1] == 1)
    {
        buff_cfg->MultiPushSel.StaPipeSel[0] = 16;
        buff_cfg->MultiPushSel.StaPipeSel[1] = 17;
    }
    else if (buff_cfg->MultiPushSel.PipeSel[0] == 2 || buff_cfg->MultiPushSel.PipeSel[1] == 2)
    {
        buff_cfg->MultiPushSel.StaPipeSel[0] = 18;
        buff_cfg->MultiPushSel.StaPipeSel[1] = 19;
    }

    buff_cfg->MultiPushSel.StaAddr[0] = buff_cfg->PhyAddrAe;
    buff_cfg->MultiPushSel.StaAddr[1] = buff_cfg->PhyAddrAf;

    aePipe = buff_cfg->MultiPushSel.StaPipeSel[0];
    afPipe = buff_cfg->MultiPushSel.StaPipeSel[1];
    if (aePipe < 16 || aePipe > 19 || afPipe < 16 || afPipe > 19)
    {
        VIF_DRV_ERR("sta pipe config err ae:%d af:%d", aePipe, afPipe);
        return -1;
    }
    if (buff_cfg->PhyAddrAe && buff_cfg->StrideAe)
    {
        HAL_VIF_WdmaEnable(aePipe, 1);
        HAL_VIF_SetWdmaWffStart(aePipe, (aePipe - 16) * VIF_IF_WFF_UNIT);
        HAL_VIF_WdmaSetPitchDirect(aePipe, buff_cfg->StrideAe / 16, 1, 0);
        HAL_VIF_WdmaBaseAddr(aePipe, buff_cfg->PhyAddrAe, 0);
    }
    if (buff_cfg->PhyAddrAf && buff_cfg->StrideAf)
    {
        HAL_VIF_WdmaEnable(afPipe, 1);
        HAL_VIF_SetWdmaWffStart(afPipe, (afPipe - 16) * VIF_IF_WFF_UNIT);
        HAL_VIF_WdmaSetPitchDirect(afPipe, buff_cfg->StrideAf / 16, 1, 0);
        HAL_VIF_WdmaBaseAddr(afPipe, buff_cfg->PhyAddrAf, 0);
    }
    if (buff_cfg->MultiPushSel.MultiPushAct)
    {
        HAL_VIF_IfMultiPushSet(buff_cfg->MultiPushSel);
        buff_cfg->MultiPushSel.MultiPushAct = 0;
    }
    else
    {
        VIF_DRV_ERR("ERROR: sta pipe %u not do multipush!\n", aePipe);
        return -1;
    }
    return 0;
}

void HAL_VIF_IfSetStaRegUpdateMode(VIF_StaUpdateCfg_t *sta_cfg)
{
    if (g_vifInitFlag == 0)
    {
        return;
    }
    HAL_VIF_IqCfgUpdateMode(sta_cfg);
}

s32 HAL_VIF_IfStaSetUpdate(void *pIspVifStaParam)
{
    VifCus3aStaParam_t *pstIspVifStaParam = pIspVifStaParam;

    if (g_vifInitFlag == 0)
    {
        return 0;
    }
    VIF_IF_LOCK(&gp_staUpdateLock);
    if (pstIspVifStaParam->sensorPad >= VIF_IF_SNR_PAD_MAX)
    {
        VIF_DRV_ERR("%s %d VIF sta input sensorpad(%u) error!\n", __func__, 1833, pstIspVifStaParam->sensorPad);
        VIF_IF_UNLOCK(&gp_staUpdateLock);
        return -1;
    }
    if (g_vifStaUpdateCheck[pstIspVifStaParam->sensorPad].sta_crc32_val
        != DRV_VIF_Crc32Check((u8 *)pstIspVifStaParam, sizeof(VifCus3aStaParam_t)))
    {
        g_vifStaUpdateCheck[pstIspVifStaParam->sensorPad].sta_crc32_val =
            DRV_VIF_Crc32Check((u8 *)pstIspVifStaParam, sizeof(VifCus3aStaParam_t));
        CamOsMemcpy(&g_vifStaParam[pstIspVifStaParam->sensorPad], pstIspVifStaParam, sizeof(VifCus3aStaParam_t));
        g_vifStaUpdateCheck[pstIspVifStaParam->sensorPad].sta_update_flag = 1;
    }
    VIF_IF_UNLOCK(&gp_staUpdateLock);
    return 0;
}

void HAL_VIF_IfStaParamUpdate(u32 chn_id, VifEventType_e eType, void *pPrivateData)
{
    u32 u32SensorPad = 0;

    if (chn_id == 0)
    {
        u32SensorPad = 0;
    }
    else if (chn_id == 8)
    {
        u32SensorPad = 1;
    }
    else if (chn_id == 4)
    {
        u32SensorPad = 2;
    }
    else
    {
        return;
    }
    HAL_VIF_IfStaParamGetAndUpdate(u32SensorPad);
}

void HAL_VIF_IfStaParamInit(u32 sensorPad, u32 width, u32 height, DRV_VIF_BindType_e bind_mode)
{
    int                idx;
    VifCus3aStaParam_t stStaParam;

    CamOsMemset(&stStaParam, 0, sizeof(VifCus3aStaParam_t));
    stStaParam.sensorPad = sensorPad;

    stStaParam.aeWin.blkNumX  = VIF_IF_STA_BLK_NUM;
    stStaParam.aeWin.blkNumY  = VIF_IF_STA_BLK_NUM;
    stStaParam.aeWin.blkSizeX = width / VIF_IF_STA_BLK_NUM;
    stStaParam.aeWin.blkSizeY = height / VIF_IF_STA_BLK_NUM;
    stStaParam.aeWin.blkOfstH = 0;
    stStaParam.aeWin.blkOfstV = 0;

    stStaParam.aeRect.w    = width;
    stStaParam.aeRect.h    = height;
    stStaParam.aeRectMax.w = width;
    stStaParam.aeRectMax.h = height;

    stStaParam.afRect.w                  = width;
    stStaParam.afRect.h                  = height;
    stStaParam.afWin.u16AfRoiMode        = E_VIF_AF_ROI_MODE_NORMAL;
    stStaParam.afWin.u16VerticalBlockNum = 1;

    for (idx = 0; idx < VIF_IF_AF_WIN_NUM; idx++)
    {
        stStaParam.afWin.afSubWin[idx].startX = idx % 4 * 256;
        stStaParam.afWin.afSubWin[idx].endX   = idx % 4 * 256 + 255;
        stStaParam.afWin.afSubWin[idx].startY = idx / 4 * 256;
        stStaParam.afWin.afSubWin[idx].endY   = idx / 4 * 256 + 255;
    }

    stStaParam.afGMode.gmode_en = 0;
    if (bind_mode == E_SYS_BIND_TYPE_FRAME_BASE)
    {
        stStaParam.aeEnable = 1;
        stStaParam.afEnable = 1;
        stStaParam.aeSrc    = VIF_IF_STA_SRC_P3;
        stStaParam.afSrc    = VIF_IF_STA_SRC_P3;
    }
    HAL_VIF_IfStaSetUpdate(&stStaParam);
}

s32 HAL_VIF_IfGetMetaDataSize(u8 u8DevId, MI_U32 *pu32MetaDataSize)
{
    VifCus3aStaParam_t *stStaParam = NULL;
    int                 ret        = 0;
    u8                  u8AfBlkNum = 0;

    if (u8DevId < 4)
    {
        stStaParam = HAL_VIF_IfStaParamGet(0);
    }
    else if (u8DevId >= 8 && u8DevId < 12)
    {
        stStaParam = HAL_VIF_IfStaParamGet(1);
    }
    else if (u8DevId >= 4 && u8DevId < 8)
    {
        stStaParam = HAL_VIF_IfStaParamGet(2);
    }

    if (stStaParam)
    {
        if (stStaParam->aeWin.blkNumX == 0 || stStaParam->aeWin.blkNumY == 0)
        {
            stStaParam->aeWin.blkNumX = VIF_IF_STA_BLK_NUM;
            stStaParam->aeWin.blkNumY = VIF_IF_STA_BLK_NUM;
        }
        pu32MetaDataSize[2] = (stStaParam->aeWin.blkNumX * stStaParam->aeWin.blkNumY * 4 + 15) / 16 * 16;

        if (stStaParam->afWin.u16VerticalBlockNum <= 2)
        {
            u8AfBlkNum = 1;
        }
        else
        {
            u8AfBlkNum = stStaParam->afWin.u16VerticalBlockNum - 1 >= VIF_IF_AF_BLK_MAX ? VIF_IF_AF_BLK_MAX
                                                                                        : stStaParam->afWin.u16VerticalBlockNum - 1;
        }
        pu32MetaDataSize[4] = stStaParam->afWin.u16AfRoiMode == E_VIF_AF_ROI_MODE_NORMAL ? VIF_IF_AF_STA_SIZE
                                                                                         : VIF_IF_AF_STA_SIZE * u8AfBlkNum;
    }
    else
    {
        pu32MetaDataSize[2] = 0;
        pu32MetaDataSize[4] = 0;
        ret                 = -1;
    }
    return ret;
}

int HAL_VIF_IfIqParamSet(u8 snrpad, VIF_IqCfg_t *cfg)
{
    u32 vifGrp = HAL_VIF_IfGrpIdToSnrPad(snrpad);
    u8  refCnt = g_pipeArray[3].flag + g_pipeArray[4].flag;

    if (g_vifInitFlag == 0)
    {
        return -1;
    }
    if (refCnt < 2)
    {
        HAL_VIF_IqUpdateStopP23(1);
    }
    if (g_pipeArray[3].flag && g_pipeArray[3].grpId == vifGrp)
    {
        HAL_VIF_AeGainSetP3(cfg->aegcfg1);
        HAL_VIF_WbGainSetP3(cfg->wbgcfg1);
        HAL_VIF_OgoCfgSetP3(cfg->ogocfg1);
    }
    if (g_pipeArray[4].flag && g_pipeArray[4].grpId == vifGrp)
    {
        HAL_VIF_AeGainSetP7(cfg->aegcfg1);
        HAL_VIF_WbGainSetP7(cfg->wbgcfg1);
        HAL_VIF_OgoCfgSetP7(cfg->ogocfg1);
    }
    if (refCnt < 2)
    {
        HAL_VIF_IqUpdateStopP23(0);
    }
    return 0;
}

void HAL_VIF_IfSaclerDownSet(u16 wdmaId, scalercfg_t *cfg)
{
}

void HAL_VIF_IfLog12to8Set(u16 wdmaId, log12to8cfg_t *cfg)
{
}

static DRV_VIF_AiPathCfg_t g_aiPathCfgTab[12] = {
    {E_VIF_AI_BNR_TYPE_LINEAR, E_MI_SYS_BIND_TYPE_REALTIME, 0, 0, VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {E_VIF_AI_BNR_TYPE_LINEAR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0, 1, VIF_IF_PIPE_ID_INVALID, 3, VIF_IF_PIPE_ID_INVALID, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {E_VIF_AI_BNR_TYPE_LINEAR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 0, 5, VIF_IF_PIPE_ID_INVALID, 7, VIF_IF_PIPE_ID_INVALID, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {E_VIF_AI_BNR_TYPE_HDR_FUSION, E_MI_SYS_BIND_TYPE_REALTIME, 1, 0, 1, VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {E_VIF_AI_BNR_TYPE_HDR_FUSION, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 0, 1, VIF_IF_PIPE_ID_INVALID, 3, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {E_VIF_AI_BNR_TYPE_HDR_FUSION, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 4, 5, VIF_IF_PIPE_ID_INVALID, 7, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0},
    {E_VIF_AI_BNR_TYPE_HDR_LONG, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 0, 1, VIF_IF_PIPE_ID_INVALID, 3, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0},
    {E_VIF_AI_BNR_TYPE_HDR_LONG, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 4, 5, VIF_IF_PIPE_ID_INVALID, 7, 0, 1, 0, 1, 0, 1, 1, 1, 1, 0},
    {E_VIF_AI_HDR_TYPE_HDR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 2, 3, VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID, 1, 1, 0, 0, 1, 0, 1, 1, 1, 0},
    {E_VIF_AI_HDR_TYPE_HDR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 6, 7, VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID, 1, 1, 0, 0, 0, 1, 1, 1, 1, 0},
    {E_VIF_AI_HDR_TYPE_HDR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 2, 3, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0},
    {E_VIF_AI_HDR_TYPE_HDR, E_MI_SYS_BIND_TYPE_FRAME_BASE, 1, 6, 7, 4, 5, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0},
};

s32 HAL_VIF_IfNormalWdmaCfg(u16 wdmaId, u16 width, u16 height, VifIspDataPrecision_e in_prec)
{
    s32 ret = 0;

    if (g_vifInitFlag == 0)
    {
        return -1;
    }
    HAL_VIF_WdmaGateClkEn(wdmaId, 0);
    if (in_prec == E_ISP_DATAPRECISION_FBC_12)
    {
        HAL_VIF_WdmaFbcEnable(wdmaId, 1);
        HAL_VIF_WdmaFbcWidth(wdmaId, width);
    }
    else
    {
        HAL_VIF_WdmaFbcEnable(wdmaId, 0);
    }
    HAL_VIF_WdmaSetLineCntHit(wdmaId, 1);
    _HAL_VIF_IfWdmaConfig(wdmaId, width, height, in_prec);
    HAL_VIF_SetWdmaWffSize(wdmaId, VIF_IF_WFF_UNIT);
    HAL_VIF_SetWdmaWffStart(wdmaId, wdmaId % 4 * VIF_IF_WFF_UNIT);
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    return ret;
}

s32 HAL_VIF_IfNormalWdmaQueueBuff(u16 wdmaId, u64 addr, u16 multi_push_en)
{
    if (g_vifInitFlag == 0)
    {
        return -1;
    }
    HAL_VIF_WdmaGateClkEn(wdmaId, 0);
    HAL_VIF_WdmaEnable(wdmaId, 1);
    HAL_VIF_WdmaSetCrcMode(wdmaId, E_NEW_VIF_CRC_OFF);
    HAL_VIF_WdmaBaseAddr(wdmaId, addr, 0);
    HAL_VIF_WdmaCusFrameId(wdmaId, 0);
    if (multi_push_en == 0)
    {
        HAL_VIF_WdmaFifoPush(wdmaId);
    }
    HAL_VIF_WdmaGateClkEn(wdmaId, 1);
    return 0;
}

s32 HAL_VIF_IfGetAiPathCfg(DRV_VIF_AiCfgDesc_t cfg_desc, DRV_VIF_AiPathCfg_t *ai_cfg)
{
    int ret = 0;

    switch (cfg_desc.u8AiType)
    {
        case E_VIF_AI_BNR_TYPE_LINEAR:
            if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_REALTIME && g_aiPathCfgTab[0].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[0], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[0].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[1].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[1], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[1].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[2].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[2], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[2].u8UsedFlag = 1;
            }
            else
            {
                VIF_DRV_ERR("%s %d Linear AI BNR get AiPathCfg failed!\n", __func__, 2152);
                ret = -1;
            }
            break;
        case E_VIF_AI_BNR_TYPE_HDR_FUSION:
            if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_REALTIME && g_aiPathCfgTab[3].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[3], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[3].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[4].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[4], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[4].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[5].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[5], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[5].u8UsedFlag = 1;
            }
            else
            {
                VIF_DRV_ERR("%s %d AI BNR after HDR get AiPathCfg failed!\n", __func__, 2174);
                ret = -1;
            }
            break;
        case E_VIF_AI_BNR_TYPE_HDR_LONG:
            if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[6].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[6], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[6].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[7].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[7], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[7].u8UsedFlag = 1;
            }
            else
            {
                VIF_DRV_ERR("%s %d AI BNR for long get AiPathCfg failed!\n", __func__, 2191);
                ret = -1;
            }
            break;
        case E_VIF_AI_HDR_TYPE_HDR:
            if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[8].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[8], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[8].u8UsedFlag = 1;
            }
            else if (cfg_desc.u8BindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && g_aiPathCfgTab[9].u8UsedFlag != 1)
            {
                CamOsMemcpy(ai_cfg, &g_aiPathCfgTab[9], sizeof(DRV_VIF_AiPathCfg_t));
                g_aiPathCfgTab[9].u8UsedFlag = 1;
            }
            else
            {
                VIF_DRV_ERR("%s %d AI HDR get AiPathCfg failed!\n", __func__, 2208);
                ret = -1;
            }
            break;
        default:
            VIF_DRV_ERR("%s %d Un-supported AI Type(%u)!\n", __func__, 2213, cfg_desc.u8AiType);
            ret = -1;
            break;
    }
    return ret;
}

VifCus3aStaParam_t *HAL_VIF_IfStaParamGet(u32 nSensorPad)
{
    VifCus3aStaParam_t *staParam = NULL;

    VIF_IF_LOCK(&gp_staUpdateLock);
    staParam = &g_vifStaParam[nSensorPad];
    VIF_IF_UNLOCK(&gp_staUpdateLock);
    return staParam;
}

void HAL_VIF_IfStaParamGetAndUpdate(u32 nSensorPad)
{
    VifCus3aStaParam_t *staParam = NULL;

    VIF_IF_LOCK(&gp_staUpdateLock);
    if (g_vifStaUpdateCheck[nSensorPad].sta_update_flag)
    {
        staParam                                        = &g_vifStaParam[nSensorPad];
        g_vifStaUpdateCheck[nSensorPad].sta_update_flag = 0;
    }
    VIF_IF_UNLOCK(&gp_staUpdateLock);
    if (staParam)
    {
        HAL_VIF_IfStaParamSet(nSensorPad, staParam);
    }
}

int HAL_VIF_IfStaParamSet(u32 u32SensorId, VifCus3aStaParam_t *pVifStaParam)
{
    int                      ret     = 0;
    u8                       p3StaEn = 0, p7StaEn = 0;
    u8                       pipeCnt, pipeTmp;
    u8                       pipeId[VIF_IF_PIPE_MAX];
    volatile reg_af0_common *pstAf0Addr = NULL;
    volatile reg_af1_common *pstAf1Addr = NULL;

    HAL_VIF_IfSnrPadToPipeId(u32SensorId, &pipeCnt, pipeId);
    for (pipeTmp = 0; pipeTmp < pipeCnt; pipeTmp++)
    {
        if (pipeId[pipeTmp] == 3)
        {
            p3StaEn = 1;
            p7StaEn = 0;
            VIF_DRV_MSG(KERN_DEBUG "%s %d Update P3 STA setting!\n", __func__, 2344);
        }
        else if (pipeId[pipeTmp] == 7)
        {
            p3StaEn = 0;
            p7StaEn = 1;
            VIF_DRV_MSG(KERN_DEBUG "%s %d Update P7 STA setting!\n", __func__, 2350);
        }
    }

    if (p3StaEn == 0 && p7StaEn == 0)
    {
        VIF_DRV_MSG(KERN_DEBUG "%s %d No STA need setting!\n", __func__, 2356);
        for (pipeTmp = 0; pipeTmp < pipeCnt; pipeTmp++)
        {
            VIF_DRV_MSG(KERN_DEBUG "%s %d pipe:%d!\n", __func__, 2359, pipeId[pipeTmp]);
        }
        ret = -1;
        return ret;
    }

    HAL_VIF_SetStaWdmaClkEn(1);
    if (p3StaEn)
    {
        HAL_VIF_SetIspStaBaseCfg();
        HAL_VIF_SetStaResetP3(E_ISP_VIF_STA_TYPE_AE);
        HAL_VIF_SetAeSrcP3(pVifStaParam->aeSrc);
        HAL_VIF_SetAeWinP3(&pVifStaParam->aeWin, &pVifStaParam->aeRect, &pVifStaParam->aeRectMax);
        HAL_VIF_SetAeWinEnP3(pVifStaParam->aeEnable);
    }
    else if (p7StaEn)
    {
        HAL_VIF_SetAeSrcP7(pVifStaParam->aeSrc);
        HAL_VIF_SetAeWinP7(&pVifStaParam->aeWin, &pVifStaParam->aeRect, &pVifStaParam->aeRectMax);
        HAL_VIF_SetAeWinEnP7(pVifStaParam->aeEnable);
    }

    if (pVifStaParam->afRect.w > 4 && pVifStaParam->afRect.h > 4)
    {
        if (p3StaEn)
        {
            HAL_VIF_SetStaResetP3(E_ISP_VIF_STA_TYPE_AF);
            HAL_VIF_GetStaBaseAddr(3, &pstAf0Addr, &pstAf1Addr);
        }
        else if (p7StaEn)
        {
            HAL_VIF_GetStaBaseAddr(7, &pstAf0Addr, &pstAf1Addr);
        }
        HAL_VIF_SetIspAfSrc(pstAf0Addr, pVifStaParam->afSrc);
        HAL_VIF_SetAfFilterAttrConfig(pstAf0Addr, pstAf1Addr, &pVifStaParam->afFilter);
        HAL_VIF_SetAfFilterSqConfig(pstAf0Addr, pstAf1Addr, &pVifStaParam->afFilterSq);
        HAL_VIF_SetAfBnrConfig(pstAf0Addr, &pVifStaParam->afBnr);
        HAL_VIF_SetAfYParamConfig(pstAf0Addr, &pVifStaParam->afYParam);
        HAL_VIF_SetAfPreFilterConfig(pstAf1Addr, &pVifStaParam->afPreFilter);
        HAL_VIF_SetAfFirFilterConfig(pstAf0Addr, &pVifStaParam->afFirFilter);
        HAL_VIF_SetAfYMapConfig(pstAf1Addr, &pVifStaParam->afYMap);
        HAL_VIF_SetAfLdgConfig(pstAf1Addr, &pVifStaParam->afLdg);
        HAL_VIF_SetAfPeakModeConfig(pstAf1Addr, &pVifStaParam->afPeakMode);
        HAL_VIF_SetAfGModeConfig(pstAf0Addr, &pVifStaParam->afGMode);
        HAL_VIF_SetAfWin(pstAf0Addr, &pVifStaParam->afWin, &pVifStaParam->afRect, pVifStaParam->afSrc,
                         pVifStaParam->afGMode.gmode_en);
        HAL_VIF_SetIspAfStatsEn(pstAf0Addr, pstAf1Addr, pVifStaParam->afEnable);
    }
    return ret;
}

s32 HAL_VIF_ObcParamSet(u32 snr_pad, VifAeObcGain_t *ae_obc_cfg, VifAfObcGain_t *af_obc_cfg)
{
    return 0;
}

static int _HAL_VIF_IfStaAndAiPipeAlloc(u16 group_id, u16 hdr_type, u16 aiType, VifAiPipeMsg_t *pst_pipe_msg)
{
    int ret = 0;

    if (hdr_type == 0)
    {
        if (g_pipeArray[1].flag == 0 && g_pipeArray[3].flag == 0)
        {
            g_pipeArray[1].flag     = 1;
            g_pipeArray[3].flag     = 1;
            g_pipeArray[1].grpId    = group_id;
            g_pipeArray[3].grpId    = group_id;
            pst_pipe_msg->pipe_sef  = 1;
            pst_pipe_msg->pipe_sta0 = 16;
            pst_pipe_msg->pipe_sta1 = 17;
            pst_pipe_msg->pipe_cnt  = 3;
        }
        else if (g_pipeArray[2].flag == 0 && g_pipeArray[4].flag == 0)
        {
            g_pipeArray[2].flag     = 1;
            g_pipeArray[4].flag     = 1;
            g_pipeArray[2].grpId    = group_id;
            g_pipeArray[4].grpId    = group_id;
            pst_pipe_msg->pipe_sef  = 2;
            pst_pipe_msg->pipe_sta0 = 18;
            pst_pipe_msg->pipe_sta1 = 19;
            pst_pipe_msg->pipe_cnt  = 3;
        }
        else
        {
            VIF_DRV_ERR("%s %d frame mode linear pipe(need get sta) alloc failed!\n", __func__, 2503);
            ret = -1;
        }
    }
    else
    {
        if (g_pipeArray[0].flag == 0 && g_pipeArray[1].flag == 0 && g_pipeArray[3].flag == 0)
        {
            g_pipeArray[0].flag     = 1;
            g_pipeArray[1].flag     = 1;
            g_pipeArray[3].flag     = 1;
            g_pipeArray[0].grpId    = group_id;
            g_pipeArray[1].grpId    = group_id;
            g_pipeArray[3].grpId    = group_id;
            pst_pipe_msg->pipe_sef  = 0;
            pst_pipe_msg->pipe_lef  = 1;
            pst_pipe_msg->pipe_sta0 = 16;
            pst_pipe_msg->pipe_sta1 = 17;
            pst_pipe_msg->pipe_cnt  = 4;
        }
        else if (g_pipeArray[0].flag == 0 && g_pipeArray[2].flag == 0 && g_pipeArray[4].flag == 0)
        {
            g_pipeArray[0].flag     = 1;
            g_pipeArray[2].flag     = 1;
            g_pipeArray[4].flag     = 1;
            g_pipeArray[0].grpId    = group_id;
            g_pipeArray[2].grpId    = group_id;
            g_pipeArray[4].grpId    = group_id;
            pst_pipe_msg->pipe_sef  = 0;
            pst_pipe_msg->pipe_lef  = 2;
            pst_pipe_msg->pipe_sta0 = 18;
            pst_pipe_msg->pipe_sta1 = 19;
            pst_pipe_msg->pipe_cnt  = 4;
        }
        else
        {
            int i;

            VIF_DRV_ERR("%s %d frame mode hdr pipe(need get sta) alloc failed!\n", __func__, 2546);
            for (i = 0; i < VIF_IF_PIPE_MAX; i++)
            {
                VIF_DRV_ERR("p%d flag:%d", g_pipeArray[i].pipe, g_pipeArray[i].flag);
            }
            ret = -1;
        }
    }
    return ret;
}

static int _HAL_VIF_IfFrameModePipeAlloc(u16 group_id, u16 hdr_type, VifAiPipeMsg_t *pst_pipe_msg)
{
    int ret = 0;
    u8  i, pipeCnt, tmpCnt = 0;
    u8  tmpPipeId[2] = {VIF_IF_PIPE_ID_INVALID, VIF_IF_PIPE_ID_INVALID};

    if (hdr_type == 0)
    {
        pipeCnt = 1;
    }
    else
    {
        pipeCnt = 2;
    }
    for (i = 0; i < VIF_IF_SNR_PAD_MAX; i++)
    {
        if (g_pipeArray[g_normalPipeId[i]].flag == 0)
        {
            g_pipeArray[g_normalPipeId[i]].flag  = 1;
            g_pipeArray[g_normalPipeId[i]].grpId = group_id;
            tmpPipeId[tmpCnt]                    = g_normalPipeId[i];
            tmpCnt++;
        }
        if (tmpCnt == pipeCnt)
        {
            break;
        }
    }
    if (tmpCnt != pipeCnt)
    {
        VIF_DRV_ERR("%s %d linear or 2hdr pipe(frame mode) alloc failed!\n", __func__, 2591);
        for (i = 0; i < tmpCnt; i++)
        {
            g_pipeArray[tmpPipeId[i]].flag  = 0;
            g_pipeArray[tmpPipeId[i]].grpId = 0;
        }
        ret = -1;
        return ret;
    }
    if (tmpCnt == 1)
    {
        pst_pipe_msg->pipe_sef = tmpPipeId[0];
    }
    else
    {
        pst_pipe_msg->pipe_sef = tmpPipeId[0];
        pst_pipe_msg->pipe_lef = tmpPipeId[1];
    }
    pst_pipe_msg->pipe_cnt = tmpCnt;
    return ret;
}

static int _HAL_VIF_IfNormalPipeAlloc(u16 group_id, u16 bind_mode, u16 hdr_type, u16 scl_en, u8 enable_virt,
                                      VifAiPipeMsg_t *pst_pipe_msg)
{
    int ret = 0;

    if (bind_mode == E_SYS_BIND_TYPE_REALTIME)
    {
        if (hdr_type == 0)
        {
            pst_pipe_msg->pipe_cnt = 1;
            if (scl_en == 0 && (enable_virt || g_pipeArray[0].flag == 0))
            {
                if (g_pipeArray[0].flag == 0)
                {
                    g_pipeArray[0].flag  = 1;
                    g_pipeArray[0].grpId = group_id;
                }
                pst_pipe_msg->pipe_sef = 0;
            }
            else if (scl_en == 1 && g_pipeArray[4].flag == 0)
            {
                g_pipeArray[2].flag    = 1;
                g_pipeArray[2].grpId   = group_id;
                pst_pipe_msg->pipe_sef = 4;
            }
            else
            {
                VIF_DRV_ERR("%s %d realtime linear pipe alloc failed!\n", __func__, 2643);
                ret = -1;
            }
        }
        else
        {
            if (scl_en == 0 && g_pipeArray[0].flag == 0 && g_pipeArray[1].flag == 0)
            {
                g_pipeArray[0].flag    = 1;
                g_pipeArray[1].flag    = 1;
                g_pipeArray[0].grpId   = group_id;
                g_pipeArray[1].grpId   = group_id;
                pst_pipe_msg->pipe_sef = 0;
                pst_pipe_msg->pipe_lef = 1;
                pst_pipe_msg->pipe_cnt = 2;
            }
            else
            {
                VIF_DRV_ERR("%s %d realtime 2f hdr pipe alloc failed!\n", __func__, 2662);
                ret = -1;
            }
        }
    }
    else if (bind_mode == E_SYS_BIND_TYPE_FRAME_BASE)
    {
        ret = _HAL_VIF_IfFrameModePipeAlloc(group_id, hdr_type, pst_pipe_msg);
    }
    else
    {
        VIF_DRV_ERR("%s %d un-supported bind mode!\n", __func__, 2673);
        ret = -1;
    }
    return ret;
}

void HAL_VIF_IfPipePhyIdtoLogicId(u8 *sef_logic_id, u8 *lef_logic_id, u8 sef_phy_id, u8 lef_phy_id, u8 bind_mode, u8 scl_en)
{
    if (bind_mode == E_SYS_BIND_TYPE_REALTIME)
    {
        if (scl_en == 0)
        {
            *sef_logic_id = 3;
            *lef_logic_id = 4;
        }
        else
        {
            *sef_logic_id = 5;
        }
    }
    else if (bind_mode == E_SYS_BIND_TYPE_FRAME_BASE)
    {
        *sef_logic_id = sef_phy_id;
        *lef_logic_id = lef_phy_id;
    }
}

int HAL_VIF_FreePipe(u8 pipeId)
{
    CamOsSpinLockIrqSave(&gp_pipeAllocLock);
    if (pipeId >= VIF_IF_PIPE_MAX)
    {
        VIF_DRV_ERR(KERN_DEBUG "pipeId:%d >= MAX_PIPE_NUM:%d", pipeId, VIF_IF_PIPE_MAX);
        CamOsSpinUnlockIrqRestore(&gp_pipeAllocLock);
        return -1;
    }
    switch (pipeId)
    {
        case 0:
            g_pipeArray[0].flag  = 0;
            g_pipeArray[0].grpId = 0;
            VIF_DRV_ERR(KERN_DEBUG "[%s %d] free pipeId - 0x%02x \n", __func__, 2715, 0);
            break;
        case 1:
            g_pipeArray[1].flag  = 0;
            g_pipeArray[1].grpId = 0;
            if (g_pipeArray[3].flag)
            {
                g_pipeArray[3].flag  = 0;
                g_pipeArray[3].grpId = 0;
            }
            VIF_DRV_ERR(KERN_DEBUG "[%s %d] free pipeId - 0x%02x 0x%02x\n", __func__, 2726, 1,
                        g_pipeArray[3].flag ? 3 : VIF_IF_PIPE_ID_INVALID);
            break;
        case 2:
            g_pipeArray[2].flag  = 0;
            g_pipeArray[2].grpId = 0;
            if (g_pipeArray[4].flag)
            {
                g_pipeArray[4].flag  = 0;
                g_pipeArray[4].grpId = 0;
            }
            VIF_DRV_ERR(KERN_DEBUG "[%s %d] free pipeId - 0x%02x\n", __func__, 2738, 2,
                        g_pipeArray[4].flag ? 4 : VIF_IF_PIPE_ID_INVALID);
            break;
        default:
            VIF_DRV_ERR(KERN_DEBUG "[%s %d] unsupported logic pipe id - %u\n", __func__, 2742, pipeId);
            break;
    }
    CamOsSpinUnlockIrqRestore(&gp_pipeAllocLock);
    return 0;
}

int HAL_VIF_IfGetAiPipeMsg(DRV_VIF_AiPipeParam_t stPipeParam, VifAiPipeMsg_t *pst_pipe_msg)
{
    int ret    = 0;
    u32 aiType = E_VIF_AI_BNR_TYPE_NONE;

    CamOsSpinLockIrqSave(&gp_pipeAllocLock);
    if (stPipeParam.ai_bnr_type == E_VIF_AI_BNR_TYPE_LINEAR && stPipeParam.ai_hdr_en == 0)
    {
        aiType = E_VIF_AI_BNR_TYPE_LINEAR;
    }
    else if (stPipeParam.ai_bnr_type == E_VIF_AI_BNR_TYPE_HDR_FUSION && stPipeParam.ai_hdr_en == 0)
    {
        aiType = E_VIF_AI_BNR_TYPE_HDR_FUSION;
    }
    else if (stPipeParam.ai_bnr_type == E_VIF_AI_BNR_TYPE_HDR_LONG && stPipeParam.ai_hdr_en == 0)
    {
        aiType = E_VIF_AI_BNR_TYPE_HDR_LONG;
    }
    else if (stPipeParam.ai_bnr_type == E_VIF_AI_BNR_TYPE_NONE && stPipeParam.ai_hdr_en != 0)
    {
        aiType = E_VIF_AI_HDR_TYPE_HDR;
    }

    if (stPipeParam.bind_mode == E_SYS_BIND_TYPE_FRAME_BASE && (stPipeParam.sta_mask || aiType != E_VIF_AI_BNR_TYPE_NONE))
    {
        ret = _HAL_VIF_IfStaAndAiPipeAlloc(stPipeParam.grp_id, stPipeParam.hdr_type, aiType, pst_pipe_msg);
    }
    else
    {
        ret = _HAL_VIF_IfNormalPipeAlloc(stPipeParam.grp_id, stPipeParam.bind_mode, stPipeParam.hdr_type, stPipeParam.scl_en,
                                         stPipeParam.enable_virt, pst_pipe_msg);
    }
    CamOsSpinUnlockIrqRestore(&gp_pipeAllocLock);
    return ret;
}

int HAL_VIF_IfSnrPadToPipeId(u16 sensorPad, u8 *pipeCnt, u8 *pipeId)
{
    u16 grpId      = 0;
    u16 pipeTmp    = 0;
    u16 pipeCntTmp = 0;

    CamOsSpinLockIrqSave(&gp_pipeAllocLock);
    switch (sensorPad)
    {
        case 0:
            grpId = 0;
            break;
        case 1:
            grpId = 2;
            break;
        case 2:
            grpId = 1;
            break;
        default:
            VIF_DRV_ERR("%s %d Unsupported sensorPad id %u\n", __func__, 2814, sensorPad);
            break;
    }
    for (pipeTmp = 0; pipeTmp < VIF_IF_PIPE_MAX; pipeTmp++)
    {
        if (g_pipeArray[pipeTmp].flag && g_pipeArray[pipeTmp].grpId == grpId)
        {
            pipeId[pipeCntTmp] = g_pipeArray[pipeTmp].pipe;
            pipeCntTmp++;
        }
    }
    *pipeCnt = pipeCntTmp;
    CamOsSpinUnlockIrqRestore(&gp_pipeAllocLock);
    return 0;
}

int HAL_VIF_IfGetCfaDstFmt(u8 pipe, u8 *dst_fmt)
{
    return HAL_VIF_GetCfaDstFmt(pipe, dst_fmt);
}

u8 HAL_VIF_IfGrpIdToSnrPad(u8 grp_id)
{
    u8 snrPad = 0xFF;

    switch (grp_id)
    {
        case 0:
            snrPad = 0;
            break;
        case 1:
            snrPad = 2;
            break;
        case 2:
            snrPad = 1;
            break;
        default:
            VIF_DRV_ERR("%s %d Group id(%u) error!\n", __func__, 2855, grp_id);
            break;
    }
    return snrPad;
}

void HAL_VIF_IfPipeIdToSnrPad(u8 pipe_id, u8 *sensor_pad)
{
    u32 cnt;

    *sensor_pad = VIF_IF_SNR_PAD_MAX;
    CamOsSpinLockIrqSave(&gp_pipeAllocLock);
    for (cnt = 0; cnt < VIF_IF_PIPE_MAX; cnt++)
    {
        if (g_pipeArray[cnt].pipe == pipe_id)
        {
            *sensor_pad = HAL_VIF_IfGrpIdToSnrPad(g_pipeArray[cnt].grpId);
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&gp_pipeAllocLock);
}

int HAL_VIF_IfGetCfaEnStatus(u8 pipe, u8 *cfa_en)
{
    return HAL_VIF_GetCfaEnStatus(pipe, cfa_en);
}

void HAL_VIF_IfCfaDisable(u8 pipe_id)
{
    u8           snrPad;
    VifSubdev_t *pipeSd  = NULL;
    VifDevice_t *pipeDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_PIPE);

    if (pipeDev)
    {
        pipeSd = DRV_VIF_DeviceGetSubdev(pipeDev, pipe_id);
    }
    HAL_VIF_IfPipeIdToSnrPad(pipe_id, &snrPad);
    HAL_VIF_IfPipeCfaCfgTabSet(snrPad, 0, 0, 0);
    if (pipeSd)
    {
        HAL_VIF_IfPipeSetCfaTrans(pipeSd, 0, 0, 0);
    }
}
