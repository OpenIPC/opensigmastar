#define _HAL_DISP_IF_C_

#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../pub/disp_debug.h"
#include "../../pub/hal_disp_st.h"
#include "../inc/hal_disp_clk.h"
#include "../inc/hal_disp_color.h"
#include "../inc/hal_disp_mop.h"
#include "../inc/hal_disp_util.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../inc/hal_disp_mace.h"
#include "../../pub/hal_disp_irq.h"
#include "../inc/hal_disp_picture_if.h"
#include "../../../../common/mhal_common.h"
#include "hal_disp_vga_timing_tbl.h"
#include "hal_disp_cvbs_timing_tbl.h"
#include "hal_disp_hdmitx_atop_tbl.h"
#include "../inc/hal_disp_mop_if.h"
#include "../inc/hal_disp_dma_if.h"
#include "../inc/hal_disp_op2.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../inc/hal_disp_hpq.h"

#define HAL_DISP_INTF_HDMI      (0x00000001)
#define HAL_DISP_INTF_CVBS      (0x00000002)
#define HAL_DISP_INTF_VGA       (0x00000004)
#define HAL_DISP_INTF_YPBPR     (0x00000008)
#define HAL_DISP_INTF_LCD       (0x00000010)
#define HAL_DISP_INTF_TTL       (0x00010000)
#define HAL_DISP_INTF_MIPIDSI   (0x00020000)
#define HAL_DISP_INTF_BT656     (0x00040000)
#define HAL_DISP_INTF_BT601     (0x00080000)
#define HAL_DISP_INTF_BT1120    (0x00100000)
#define HAL_DISP_INTF_MCU       (0x00200000)
#define HAL_DISP_INTF_SRGB      (0x00400000)
#define HAL_DISP_INTF_MCU_NOFLM (0x00800000)
#define HAL_DISP_INTF_HW_LCD    (0x00FD0000)

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DEVICE_MAX  2

#define HAL_DISP_VIDLAYER_ID_0 0
#define HAL_DISP_VIDLAYER_ID_1 1
#define HAL_DISP_VIDLAYER_ID_2 2
#define HAL_DISP_VIDLAYER_ID_3 3
#define HAL_DISP_VIDLAYER_MAX  4

#define HAL_DISP_MOPG_GWIN_NUM 16
#define HAL_DISP_MOPS_GWIN_NUM 1

#define HAL_DISP_COLOR_CSC_ID 1

#define HAL_DISP_CLK_NUM 4
#define HAL_DISP_CLK_NAME \
    {                     \
        "mop0",           \
        "mop1",           \
        "disp432",        \
        "disp216",        \
    }

#define HAL_DISP_CLK_MUX_ATTR \
    {                         \
        0, 0, 0, 0,           \
    }

#define CMDQ_POLL_EQ_MODE 1

#define E_HAL_DISP_PQ_FLAG_NONE       0x0000
#define E_HAL_DISP_PQ_FLAG_LOAD_BIN   0x0001
#define E_HAL_DISP_PQ_FLAG_SET_SRC_ID 0x0002
#define E_HAL_DISP_PQ_FLAG_PROCESS    0x0003

#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE 0
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_NEGATIVE 1
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE   2
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE   3

#define HAL_DISP_VGA_ID_480_60P        0x00
#define HAL_DISP_VGA_ID_576_50P        0x01
#define HAL_DISP_VGA_ID_720_50P        0x02
#define HAL_DISP_VGA_ID_720_60P        0x03
#define HAL_DISP_VGA_ID_1080_24P       0x04
#define HAL_DISP_VGA_ID_1080_25P       0x05
#define HAL_DISP_VGA_ID_1080_30P       0x06
#define HAL_DISP_VGA_ID_1080_50P       0x07
#define HAL_DISP_VGA_ID_1080_60P       0x08
#define HAL_DISP_VGA_ID_2560x1440_30P  0x0E
#define HAL_DISP_VGA_ID_3840x2160_30P  0x12
#define HAL_DISP_VGA_ID_800x600_60P    0x14
#define HAL_DISP_VGA_ID_1024x768_60P   0x15
#define HAL_DISP_VGA_ID_1280x800_60P   0x16
#define HAL_DISP_VGA_ID_1280x1024_60P  0x17
#define HAL_DISP_VGA_ID_1366x768_60P   0x18
#define HAL_DISP_VGA_ID_1440x900_60P   0x19
#define HAL_DISP_VGA_ID_1680x1050_60P  0x1A
#define HAL_DISP_VGA_ID_1600x1200_60P  0x1B
#define HAL_DISP_VGA_ID_1920x1200_60P  0x1C
#define HAL_DISP_VGA_ID_NUM            0x1D

#define HAL_DISP_CVBS_ID_NTSC 0x0
#define HAL_DISP_CVBS_ID_PAL  0x1
#define HAL_DISP_CVBS_ID_NUM  0x2

#define HAL_DISP_VGA_TAB_IDAC_ATOP         0
#define HAL_DISP_VGA_COMMON_TAB_IDAC_ATOP  1
#define HAL_DISP_VGA_TAB_SYNTH_SET_HDMITX  2
#define HAL_DISP_VGA_TAB_SYNTH_SET_VGA     3

#define HAL_DISP_HDMITX_TAB_ATOP        0
#define HAL_DISP_HDMITX_COMMON_TAB_ATOP 1

#define HAL_DISP_CVBS_TAB_NUM 4

#define REG_DISP_TOP_0_BASE     0x115000UL
#define REG_DISP_TOP_1_BASE     0x116000UL
#define REG_LCD_BASE            0x115400UL
#define REG_LCD_MISC_BASE       0x115600UL
#define REG_DISP_DMA_BASE       0x115800UL
#define REG_DISP_MOPG_BK02_BASE 0x117200UL
#define REG_DISP_MOPG_BK12_BASE 0x117700UL

#define REG_DISP_TOP_0_00_L     (REG_DISP_TOP_0_BASE + 0x00)
#define REG_DISP_TOP_0_02_L     (REG_DISP_TOP_0_BASE + 0x04)
#define REG_DISP_TOP_0_30_L     (REG_DISP_TOP_0_BASE + 0x60)
#define REG_DISP_TOP_0_40_L     (REG_DISP_TOP_0_BASE + 0x80)
#define REG_DISP_TOP_0_41_L     (REG_DISP_TOP_0_BASE + 0x82)
#define REG_DISP_TOP_0_42_L     (REG_DISP_TOP_0_BASE + 0x84)
#define REG_DISP_TOP_1_00_L     (REG_DISP_TOP_1_BASE + 0x00)
#define REG_DISP_TOP_1_02_L     (REG_DISP_TOP_1_BASE + 0x04)
#define REG_DISP_TOP_1_30_L     (REG_DISP_TOP_1_BASE + 0x60)
#define REG_DISP_TOP_1_40_L     (REG_DISP_TOP_1_BASE + 0x80)
#define REG_DISP_TOP_1_41_L     (REG_DISP_TOP_1_BASE + 0x82)
#define REG_DISP_TOP_1_42_L     (REG_DISP_TOP_1_BASE + 0x84)
#define REG_LCD_00_L            (REG_LCD_BASE + 0x00)
#define REG_LCD_09_L            (REG_LCD_BASE + 0x12)
#define REG_LCD_0B_L            (REG_LCD_BASE + 0x16)
#define REG_LCD_0D_L            (REG_LCD_BASE + 0x1A)
#define REG_LCD_MISC_00_L       (REG_LCD_MISC_BASE + 0x00)
#define REG_LCD_MISC_23_L       (REG_LCD_MISC_BASE + 0x46)
#define REG_DISP_DMA_01_L       (REG_DISP_DMA_BASE + 0x02)
#define REG_DISP_DMA_4D_L       (REG_DISP_DMA_BASE + 0x9A)
#define REG_DISP_MOPG_BK02_0F_L (REG_DISP_MOPG_BK02_BASE + 0x1E)
#define REG_DISP_MOPG_BK02_1F_L (REG_DISP_MOPG_BK02_BASE + 0x3E)
#define REG_DISP_MOPG_BK12_0F_L (REG_DISP_MOPG_BK12_BASE + 0x1E)
#define REG_DISP_MOPG_BK12_1F_L (REG_DISP_MOPG_BK12_BASE + 0x3E)

#define HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(id)  ((id) == 0 ? REG_DISP_TOP_0_40_L : REG_DISP_TOP_1_40_L)
#define HAL_DISP_UTILITY_DISP_TO_CMDQ_MASK(id)   ((id) == 0 ? REG_DISP_TOP_0_41_L : REG_DISP_TOP_1_41_L)
#define HAL_DISP_UTILITY_DISP_TO_CMDQ_STATUS(id) ((id) == 0 ? REG_DISP_TOP_0_42_L : REG_DISP_TOP_1_42_L)
#define HAL_DISP_UTILITY_DISP_TOP_RST(id)        ((id) == 0 ? REG_DISP_TOP_0_00_L : REG_DISP_TOP_1_00_L)
#define HAL_DISP_UTILITY_DISP_IRQ_FLAG(id)       ((id) == 0 ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L)

#define REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(id) ((id) == 0 ? REG_DISP_MOPG_BK02_0F_L : REG_DISP_MOPG_BK12_0F_L)
#define REG_CMDQ_IN_PROCESS_MSK                  (0x0100)
#define REG_CMDQ_IN_PROCESS_ON                   (0x0100)
#define REG_CMDQ_IN_PROCESS_OFF                  (0x0000)

#define REG_HAL_DISP_UTILITY_CMDQ_WAIT_CNT(id) ((id) == 0 ? REG_DISP_MOPG_BK02_1F_L : REG_DISP_MOPG_BK12_1F_L)
#define REG_CMDQ_WAIT_CNT_MSK                  (0xFF00)
#define REG_CMDQ_WAIT_CNT_SHIFT                (8)

#define HAL_DISP_UTILITY_POLL_TIME (2000000000)

#define HAL_DISP_UTILITY_CMDQ_CNT_MAX  (0xFFFF)
#define HAL_DISP_UTILITY_CNT_ADD(x, y) (x = (x + y) >= HAL_DISP_UTILITY_CMDQ_CNT_MAX ? 1 : (x + y))

typedef struct
{
    HalDispQueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    u16 u16CfgSize;
} HalDispQueryCallBackFunc_t;

unsigned char              gbDispHwIfInit = 0;
HalDispQueryCallBackFunc_t gpDispCbTbl[E_HAL_DISP_QUERY_MAX];
HalDispInternalConfig_t    gstInterCfg[HAL_DISP_DEVICE_MAX] = {
    {0, 0, HAL_DISP_COLOR_CSC_ID},
    {0, 0, HAL_DISP_COLOR_CSC_ID},
};

s16 tVideoColorCorrectionMatrix[] = {
    0x0400,  0x0000, 0x0000,  0x0000,  0x0400, 0x0000,  0x0000,  0x0000,
    0x0400,  -0x034B, 0x0196, -0x068B, 0x03C9, -0x0439, 0x0032,  -0x0004,
    -0x07EE, 0x04E7, 0x07CB,  -0x04C3, 0x0404, 0x023B,  -0x023E, 0x01D5,
    -0x0831, 0x0100, -0x0102, 0x0101,  -0x0101, 0x0000, 0x0000,  0x0000,
};

u16                       gau16VgaDacTrimDefault[3];
HalDispDrvTurningConfig_t gstVgaDacTrimCfg;

u16 __HalDispIfGetTblId(HalDispDeviceTiming_e eTimeType)
{
    u16 u16TblId;

    switch (eTimeType)
    {
        case E_HAL_DISP_OUTPUT_1080P24:
            u16TblId = HAL_DISP_VGA_ID_1080_24P;
            break;
        case E_HAL_DISP_OUTPUT_1080P25:
            u16TblId = HAL_DISP_VGA_ID_1080_25P;
            break;
        case E_HAL_DISP_OUTPUT_1080P30:
            u16TblId = HAL_DISP_VGA_ID_1080_30P;
            break;
        case E_HAL_DISP_OUTPUT_720P50:
            u16TblId = HAL_DISP_VGA_ID_720_50P;
            break;
        case E_HAL_DISP_OUTPUT_720P60:
            u16TblId = HAL_DISP_VGA_ID_720_60P;
            break;
        case E_HAL_DISP_OUTPUT_1080P50:
            u16TblId = HAL_DISP_VGA_ID_1080_50P;
            break;
        case E_HAL_DISP_OUTPUT_1080P60:
            u16TblId = HAL_DISP_VGA_ID_1080_60P;
            break;
        case E_HAL_DISP_OUTPUT_576P50:
            u16TblId = HAL_DISP_VGA_ID_576_50P;
            break;
        case E_HAL_DISP_OUTPUT_480P60:
            u16TblId = HAL_DISP_VGA_ID_480_60P;
            break;
        case E_HAL_DISP_OUTPUT_800x600_60:
            u16TblId = HAL_DISP_VGA_ID_800x600_60P;
            break;
        case E_HAL_DISP_OUTPUT_1024x768_60:
            u16TblId = HAL_DISP_VGA_ID_1024x768_60P;
            break;
        case E_HAL_DISP_OUTPUT_1280x1024_60:
            u16TblId = HAL_DISP_VGA_ID_1280x1024_60P;
            break;
        case E_HAL_DISP_OUTPUT_1366x768_60:
            u16TblId = HAL_DISP_VGA_ID_1366x768_60P;
            break;
        case E_HAL_DISP_OUTPUT_1440x900_60:
            u16TblId = HAL_DISP_VGA_ID_1440x900_60P;
            break;
        case E_HAL_DISP_OUTPUT_1280x800_60:
            u16TblId = HAL_DISP_VGA_ID_1280x800_60P;
            break;
        case E_HAL_DISP_OUTPUT_1680x1050_60:
            u16TblId = HAL_DISP_VGA_ID_1680x1050_60P;
            break;
        case E_HAL_DISP_OUTPUT_1600x1200_60:
            u16TblId = HAL_DISP_VGA_ID_1600x1200_60P;
            break;
        case E_HAL_DISP_OUTPUT_1920x1200_60:
            u16TblId = HAL_DISP_VGA_ID_1920x1200_60P;
            break;
        case E_HAL_DISP_OUTPUT_2560x1440_30:
            u16TblId = HAL_DISP_VGA_ID_2560x1440_30P;
            break;
        case E_HAL_DISP_OUTPUT_3840x2160_30:
            u16TblId = HAL_DISP_VGA_ID_3840x2160_30P;
            break;
        case E_HAL_DISP_OUTPUT_PAL:
            u16TblId = HAL_DISP_CVBS_ID_PAL;
            break;
        case E_HAL_DISP_OUTPUT_NTSC:
            u16TblId = HAL_DISP_CVBS_ID_NTSC;
            break;
        case E_HAL_DISP_OUTPUT_960H_PAL:
        case E_HAL_DISP_OUTPUT_960H_NTSC:
        case E_HAL_DISP_OUTPUT_1080I50:
        case E_HAL_DISP_OUTPUT_1080I60:
        case E_HAL_DISP_OUTPUT_640x480_60:
        case E_HAL_DISP_OUTPUT_1920x2160_30:
        case E_HAL_DISP_OUTPUT_2560x1600_60:
        case E_HAL_DISP_OUTPUT_3840x2160_60:
        case E_HAL_DISP_OUTPUT_USER:
        case E_HAL_DISP_OUTPUT_MAX:
        default:
            u16TblId = HAL_DISP_VGA_ID_NUM;
            break;
    }

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, TblId:%d\n", __FUNCTION__, 174, u16TblId);
    return u16TblId;
}

void __HalDispIfDumpSynthSetTbl(void *pCtx, u16 u16TblId)
{
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HAL_DISP_VGA_INFO *        pstTblInfo    = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    if (u16TblId == HAL_DISP_VGA_ID_NUM)
    {
        DISP_ERR("%s %d, TblId (%d) is not correct\n", __FUNCTION__, 189, u16TblId);
    }

    pstTblInfo = &stHAL_DISP_VGA_TIMING_TBL[HAL_DISP_VGA_TAB_SYNTH_SET_HDMITX];
    HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, HAL_DISP_VGA_ID_NUM, u16TblId);

    if (pstDevContain->u32Interface == HAL_DISP_INTF_VGA)
    {
        pstTblInfo = &stHAL_DISP_VGA_TIMING_TBL[HAL_DISP_VGA_TAB_SYNTH_SET_VGA];
        HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, HAL_DISP_VGA_ID_NUM, u16TblId);
    }
}

__inline void __HalDispIfSetDelayWait(HalDispUtilityCmdqContext_t *pCmdqCtx, long unsigned int u32WaitDoneCnt)
{
    long unsigned int i;

    if (HalDispUtilityGetRegAccessMode(pCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        for (i = 0; i < u32WaitDoneCnt; i++)
        {
            HalDispUtilityWriteWaitDoneCmd((void *)pCmdqCtx);
            HalDispUtilityW2BYTEMSK(HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(pCmdqCtx->s32CmdqId), 0xFFFF, 0xFFFF,
                                    (void *)pCmdqCtx);
        }
    }
    else
    {
        DrvDispOsMsDelay(u32WaitDoneCnt * 16);
    }
}

void __HalDispIfSetTgenRest(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    HalDispUtilityCmdqContext_t *pCmdqCtx      = NULL;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    HalDispGetCmdqByCtx((void *)pstDispCtxCfg, (void **)&pCmdqCtx);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DevId:%ld, Interface:%s(%lx)\n", __FUNCTION__, 232,
             pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, PARSING_HAL_INTERFACE(pstDevContain->u32Interface),
             pstDevContain->u32Interface);

    if (pstDevContain->u32Interface & HAL_DISP_INTF_TTL)
    {
        HalDispSetLcdAffReset(1, (void *)pstDispCtxCfg);

        HalDispUtilityWriteDelayCmd(10, (void *)pCmdqCtx);

        HalDispSetLcdAffReset(0, (void *)pstDispCtxCfg);
    }

    if (pstDevContain->u32Interface & HAL_DISP_INTF_VGA)
    {
        HalDispSetDacTestMode((void *)pstDispCtxCfg);

        if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1 && CamOsChipRevision() == 1)
        {
            HalDispClearDisp0SwReset((void *)pstDispCtxCfg);
        }

        if (pstDevContain->u32Interface == (HAL_DISP_INTF_VGA | HAL_DISP_INTF_HDMI))
        {
            long unsigned int u32PhaseErrCnt;

            HalDispSetDacFpllRst(1, (void *)pstDispCtxCfg);

            __HalDispIfSetDelayWait(pCmdqCtx, 5);

            HalDispSetDacFpllRst(0, (void *)pstDispCtxCfg);

            HalDispSetSwReste(0, (void *)pstDispCtxCfg);

            for (u32PhaseErrCnt = 0; u32PhaseErrCnt < 10; u32PhaseErrCnt++)
            {
                __HalDispIfSetDelayWait(pCmdqCtx, 5);
                if (HalDispGetPhaeErr((void *)pstDispCtxCfg) != 0x7FFF)
                {
                    break;
                }
                HalDispSetSwReste(1, (void *)pstDispCtxCfg);
                __HalDispIfSetDelayWait(pCmdqCtx, 1);
                HalDispSetSwReste(0, (void *)pstDispCtxCfg);
            }

            HalDispSetDacFpllEn(1, (void *)pstDispCtxCfg);

            HalDispPollDacFpllLock((void *)pstDispCtxCfg);
        }

        if (pstDevContain->u32Interface == HAL_DISP_INTF_VGA)
        {
            HalDispUtilityWriteDelayCmd(200, (void *)pCmdqCtx);
        }

        HalDispSetDacAffReset(1, (void *)pstDispCtxCfg);
        __HalDispIfSetDelayWait(pCmdqCtx, 2);
        HalDispSetDacAffReset(0, (void *)pstDispCtxCfg);

        HalDispSetVgaHVsyncPad((void *)pstDispCtxCfg, 1);

        if (pstDevContain->u32Interface == (HAL_DISP_INTF_VGA | HAL_DISP_INTF_HDMI))
        {
            u16 u16LockDummy = pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0 ? 0x0001 : 0x0002;

            HalDispClearDacFpllUnLock((void *)pstDispCtxCfg);
            HalDispSetFrameLockDummy(u16LockDummy, u16LockDummy, (void *)pstDispCtxCfg);
        }
    }
}

void __HalDispIfSetRegFlipPreAct(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;
    u16                          u16CmdqInProcess;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    HalDispGetCmdqByCtx((void *)pstDispCtxCfg, (void **)&pstCmdqCtx);

    u16CmdqInProcess = HalDispUtilityR2BYTEMaskDirect(REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(pstCmdqCtx->s32CmdqId),
                                                      REG_CMDQ_IN_PROCESS_MSK);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        if (u16CmdqInProcess == 0
            && !(pstDevContain->u32Interface & (HAL_DISP_INTF_MCU | HAL_DISP_INTF_MCU_NOFLM)))
        {
            HalDispUtilityW2BYTEMSK(REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(pstCmdqCtx->s32CmdqId),
                                    REG_CMDQ_IN_PROCESS_ON, REG_CMDQ_IN_PROCESS_MSK, (void *)pstCmdqCtx);

            HalDispUtilityPollWait(pstCmdqCtx->pvCmdqInf, HAL_DISP_UTILITY_DISP_TO_CMDQ_STATUS(pstCmdqCtx->s32CmdqId),
                                   0x0008, 0x0008, HAL_DISP_UTILITY_POLL_TIME, CMDQ_POLL_EQ_MODE);
        }

        HAL_DISP_UTILITY_CNT_ADD(pstCmdqCtx->u16RegFlipCnt, 1);
    }
}

void __HalDispIfSetRegFlipPostAct(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;

    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    HalDispGetCmdqByCtx((void *)pstDispCtxCfg, (void **)&pstCmdqCtx);

    HalDispMopIfSetDdbfWr((void *)pstDispCtxCfg);

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);
    }
}

__inline void __HalDispIfSetWaitDonePreAct(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    u16 u16CmdqInProcess;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        u16CmdqInProcess = HalDispUtilityR2BYTEMaskDirect(
            REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(pstCmdqCtx->s32CmdqId), REG_CMDQ_IN_PROCESS_MSK);

        if (u16CmdqInProcess == 0 && pstCmdqCtx->bEnSyncCnt == 0)
        {
            pstCmdqCtx->bEnSyncCnt = 1;
        }

        HAL_DISP_UTILITY_CNT_ADD(pstCmdqCtx->u16WaitDoneCnt, 1);
    }
}

__inline void __HalDispIfSetWaitDonePostAct(HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        HalDispUtilityW2BYTEMSK(REG_HAL_DISP_UTILITY_CMDQ_WAIT_CNT(pstCmdqCtx->s32CmdqId),
                                (pstCmdqCtx->u16WaitDoneCnt << REG_CMDQ_WAIT_CNT_SHIFT), REG_CMDQ_WAIT_CNT_MSK,
                                (void *)pstCmdqCtx);

        HalDispUtilityAddW2BYTEMSK(HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(pstCmdqCtx->s32CmdqId), 0x0002, 0x0002,
                                   (void *)pstCmdqCtx);

        HalDispUtilityAddW2BYTEMSK(HAL_DISP_UTILITY_DISP_TO_CMDQ_MASK(pstCmdqCtx->s32CmdqId), 0xFFFD, 0xFFFF,
                                   (void *)pstCmdqCtx);

        HalDispUtilityAddWaitCmd((void *)pstCmdqCtx);

        HalDispUtilityAddW2BYTEMSK(HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(pstCmdqCtx->s32CmdqId), 0x0002, 0x0002,
                                   (void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSK(REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(pstCmdqCtx->s32CmdqId), REG_CMDQ_IN_PROCESS_OFF,
                                REG_CMDQ_IN_PROCESS_MSK, (void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);
    }
}

__inline void __HalDispIfSetWaitDonePostActForMcuFrameDone(long unsigned int            u32Interface,
                                                           HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    static u8 u8FrameDonecount = 0;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        u8FrameDonecount++;
        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_0_30_L, u8FrameDonecount << 12, 0xF000);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_0D_L, 0x0001, 0x0001);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, HAL_DISP_UTILITY_DISP_TOP_RST(pstCmdqCtx->s32CmdqId),
                                          0x0100, 0x0100);

        if (u32Interface & HAL_DISP_INTF_MCU_NOFLM)
        {
            HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_09_L, 0x0200, 0x0200);
        }

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx,
                                          REG_HAL_DISP_UTILIYT_CMDQ_IN_PROCESS(pstCmdqCtx->s32CmdqId),
                                          REG_CMDQ_IN_PROCESS_OFF, REG_CMDQ_IN_PROCESS_MSK);

        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);
    }
}

__inline void __HalDispIfSetWaitDonePostActForMcuFlm(long unsigned int u32Interface, HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    static u8 u8flmcount = 0;

    if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
        && pstCmdqCtx->pvCmdqInf)
    {
        if (u32Interface & HAL_DISP_INTF_MCU_NOFLM)
        {
            HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_09_L, 0x0000, 0x0200);
        }

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_0D_L, 0x0200, 0x0200);

        u8flmcount++;
        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_0_30_L, u8flmcount << 8, 0x0F00);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, HAL_DISP_UTILITY_DISP_TOP_RST(pstCmdqCtx->s32CmdqId),
                                          0x0000, 0x1100);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_MISC_00_L, 0x0001, 0x0001);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_MISC_00_L, 0x0000, 0x0001);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_1_30_L, u8flmcount << 8, 0x0F00);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_1_30_L, u8flmcount << 8, 0x0F00);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_1_30_L, u8flmcount << 8, 0x0F00);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_1_30_L, u8flmcount << 8, 0x0F00);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_DISP_TOP_1_30_L, u8flmcount << 8, 0x0F00);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispUtilityW2BYTEMSKDirectCmdq((void *)pstCmdqCtx, REG_LCD_00_L, 0x0042, 0x0042);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);
    }
}

unsigned char __HalDispIfUpdateMaceConfig(HalDispPqConfig_t *pstPqCfg, void *pCtx)
{
    unsigned char           bRet         = 1;
    HalDispMaceHwContext_t *pstHwMaceCfg = NULL;
    HalDispMaceHwContext_t *pstInMaceCfg = NULL;

    if (pstPqCfg->u32DataSize == sizeof(HalDispMaceHwContext_t))
    {
        if (pstPqCfg->u32PqFlags & 0x800001FF)
        {
            HalDispMaceGetHwCtx(&pstHwMaceCfg, pCtx);
            pstInMaceCfg = (HalDispMaceHwContext_t *)pstPqCfg->pData;
            if (pstHwMaceCfg && pstInMaceCfg)
            {
                memcpy(pstHwMaceCfg, pstInMaceCfg, sizeof(HalDispMaceHwContext_t));
            }
            else
            {
                bRet = 0;
                DISP_ERR("%s %d, NULL Point, pstHwMaceCfg:%p, pstInMaceCfg:%p \n", __FUNCTION__, 635, pstHwMaceCfg,
                         pstInMaceCfg);
            }
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, PQ Type is not Correctd: %lx\n", __FUNCTION__, 643, pstPqCfg->u32PqFlags);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Pq Size is not Correct, InSize:%ld != %d\n", __FUNCTION__, 650, pstPqCfg->u32DataSize,
                 sizeof(HalDispMaceHwContext_t));
    }
    return bRet;
}

void __HalDispIfSetTgenConfig(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDevContain      = NULL;
    HalDispDeviceTimingConfig_t *pstDeviceTimingCfg = NULL;
    u16                          u16HsyncSt, u16VsyncSt;
    u16                          u16HdeSt, u16VdeSt;

    pstDevContain      = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDeviceTimingCfg = &pstDevContain->stDevTimingCfg;

    u16HdeSt = pstDeviceTimingCfg->u16Hstart;
    u16VdeSt = pstDeviceTimingCfg->u16Vstart;

    u16HsyncSt = (u16HdeSt) ? pstDeviceTimingCfg->u16Hstart - pstDeviceTimingCfg->u16HsyncWidth
                                  - pstDeviceTimingCfg->u16HsyncBackPorch
                            : pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16HsyncWidth
                                  - pstDeviceTimingCfg->u16HsyncBackPorch;

    u16VsyncSt = (u16VdeSt) ? pstDeviceTimingCfg->u16Vstart - pstDeviceTimingCfg->u16VsyncWidth
                                  - pstDeviceTimingCfg->u16VsyncBackPorch
                            : pstDeviceTimingCfg->u16Vtotal - pstDeviceTimingCfg->u16VsyncWidth
                                  - pstDeviceTimingCfg->u16VsyncBackPorch;

    DISP_DBG(DISP_DBG_LEVEL_HAL,
             "%s %d, Hsync(%d %d), Vsync(%d %d) SyncStart(%d %d), DeStart(%d, %d) Size(%d %d), Total(%d %d)\n",
             __FUNCTION__, 679, pstDeviceTimingCfg->u16HsyncWidth, pstDeviceTimingCfg->u16HsyncBackPorch,
             pstDeviceTimingCfg->u16VsyncWidth, pstDeviceTimingCfg->u16VsyncBackPorch, u16HsyncSt, u16VsyncSt,
             u16HdeSt, u16VdeSt, pstDeviceTimingCfg->u16Hactive, pstDeviceTimingCfg->u16Vactive,
             pstDeviceTimingCfg->u16Htotal, pstDeviceTimingCfg->u16Vtotal);

    if (pstDevContain->u32Interface & HAL_DISP_INTF_MIPIDSI)
    {
        HalDispSetTgenVsyncSt(u16VsyncSt, (void *)pstDispCtxCfg);
        HalDispSetTgenVsyncEnd(u16VsyncSt + pstDeviceTimingCfg->u16VsyncWidth - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVfdeSt(u16VdeSt + 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVfdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive, (void *)pstDispCtxCfg);

        HalDispSetTgenVdeSt(u16VdeSt + 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive, (void *)pstDispCtxCfg);
        HalDispSetTgenVtt(pstDeviceTimingCfg->u16Vtotal, (void *)pstDispCtxCfg);

        HalDispSetTgenHsyncSt(u16HsyncSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1, (void *)pstDispCtxCfg);

        u16HdeSt = u16HdeSt > 58 ? u16HdeSt - 58 : u16HdeSt;

        HalDispSetTgenHfdeSt(u16HdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHfdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenHdeSt(u16HdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenHtt(pstDeviceTimingCfg->u16Htotal - 1, (void *)pstDispCtxCfg);
    }
    else
    {
        HalDispSetTgenVsyncSt(u16VsyncSt, (void *)pstDispCtxCfg);
        HalDispSetTgenVsyncEnd(u16VsyncSt + pstDeviceTimingCfg->u16VsyncWidth - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVfdeSt(u16VdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenVfdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVdeSt(u16VdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenVdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenVtt(pstDeviceTimingCfg->u16Vtotal - 1, (void *)pstDispCtxCfg);

        HalDispSetTgenHsyncSt(u16HsyncSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenHfdeSt(u16HdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHfdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenHdeSt(u16HdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenHdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenHtt(pstDeviceTimingCfg->u16Htotal - 1, (void *)pstDispCtxCfg);
    }

    if (pstDevContain->u32Interface & HAL_DISP_INTF_VGA)
    {
        HalDispSetTgenDacHsyncSt(u16HsyncSt, (void *)pstDispCtxCfg);
        HalDispSetTgenDacHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenDacHdeSt(u16HdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenDacHdeEnd(u16HdeSt + pstDeviceTimingCfg->u16Hactive - 1, (void *)pstDispCtxCfg);
        HalDispSetTgenDacVdeSt(u16VdeSt, (void *)pstDispCtxCfg);
        HalDispSetTgenDacVdeEnd(u16VdeSt + pstDeviceTimingCfg->u16Vactive - 1, (void *)pstDispCtxCfg);
    }
}

void __HalDispIfSetInitWithoutCmdq(DrvDispCtxConfig_t *pstDispCtx)
{
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    long unsigned int          u32OrigAccessMode;
    long int                   s32CmdqId;

    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];
    HalDispGetCmdqIdByDevId(pstDevContain->u32DevId, &s32CmdqId);
    u32OrigAccessMode = HalDispUtilityGetRegAccessMode(s32CmdqId);

    HalDispUtilitySetRegAccessMode(s32CmdqId, E_DISP_UTILITY_REG_ACCESS_CPU);
    HalDispSetCmdqIntMask(0xFFFD, (void *)pstDispCtx);
    HalDispSetMaceSrcSel(0x0001, (void *)pstDispCtx);
    HalDispUtilitySetRegAccessMode(s32CmdqId, u32OrigAccessMode);
}

HalDispTimeZoneType_e __HalDispIfGetTimeZoneType(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDeviceContain = NULL;
    HalDispIrqTimeZoneStatus_t   stTimeZoneStatus;
    HalDispTimeZoneType_e        enTimeZoneType;
    HalDispDeviceTimingConfig_t *pstTimeCfg;
    u64                          u64TimeDiff, u64PeriodTime;
    HalDispIrqIoctlConfig_t      stIrqIoctlCfg;

    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS;
    stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
    stIrqIoctlCfg.pDispCtx    = (void *)pstDispCtxCfg;
    stIrqIoctlCfg.pParam      = (void *)&stTimeZoneStatus;
    HalDispIrqIoCtl(&stIrqIoctlCfg);

    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstTimeCfg       = &pstDeviceContain->stDevTimingCfg;

    if (stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE)
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp()
                      - stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE];
        u64PeriodTime  = pstTimeCfg->u32VBackPorchPeriod;
        enTimeZoneType = E_HAL_DISP_TIMEZONE_BACKPORCH;
    }
    else if (stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE
             || stTimeZoneStatus.u32IrqFlags
                    == (E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE | E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE))
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp()
                      - stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE];
        u64PeriodTime = pstTimeCfg->u32VActivePeriod;
        if (u64TimeDiff > u64PeriodTime)
        {
            enTimeZoneType = E_HAL_DISP_TIMEZONE_FRONTPORCH;
        }
        else
        {
            enTimeZoneType = E_HAL_DISP_TIMEZONE_ACTIVE;
        }
    }
    else if (stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp()
                      - stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE];
        u64PeriodTime  = pstTimeCfg->u32VFrontPorchPeriod;
        enTimeZoneType = E_HAL_DISP_TIMEZONE_FRONTPORCH;
    }
    else
    {
        u64TimeDiff    = 0;
        u64PeriodTime  = 0;
        enTimeZoneType = E_HAL_DISP_TIMEZONE_NONE;
    }

    DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, "%s %d, IrqFlag=%lx Zone:%-12s T(%5lld, %5lld), (%10lld %10lld %10lld)\n",
             __FUNCTION__, 810, stTimeZoneStatus.u32IrqFlags, PARSING_HAL_TIMEZONE(enTimeZoneType), u64PeriodTime,
             u64TimeDiff, stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE],
             stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE],
             stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE]);

    return enTimeZoneType;
}

void __HalDispIfDumpIdacTbl(void *pCtx, u16 u16TblId)
{
    HAL_DISP_VGA_INFO *pstTblInfo = NULL;

    if (u16TblId == HAL_DISP_VGA_ID_NUM)
    {
        DISP_ERR("%s %d, TblId (%d) is not correct\n", __FUNCTION__, 828, u16TblId);
    }
    pstTblInfo = &stHAL_DISP_VGA_TIMING_TBL[HAL_DISP_VGA_COMMON_TAB_IDAC_ATOP];
    HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, 1, 0);

    pstTblInfo = &stHAL_DISP_VGA_TIMING_TBL[HAL_DISP_VGA_TAB_IDAC_ATOP];
    HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, HAL_DISP_VGA_ID_NUM, u16TblId);
}

void __HalDispIfDumpHdmitxAtopTbl(void *pCtx, u16 u16TblId)
{
    HAL_DISP_HDMITX_INFO *pstTblInfo = NULL;

    if (u16TblId == HAL_DISP_VGA_ID_NUM)
    {
        DISP_ERR("%s %d, TblId (%d) is not correct\n", __FUNCTION__, 843, u16TblId);
    }
    pstTblInfo = &stHAL_DISP_HDMITX_ATOP_TBL[HAL_DISP_HDMITX_COMMON_TAB_ATOP];
    HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, 1, 0);

    pstTblInfo = &stHAL_DISP_HDMITX_ATOP_TBL[HAL_DISP_HDMITX_TAB_ATOP];
    HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, HAL_DISP_VGA_ID_NUM, u16TblId);
}

void __HalDispIfDumpCvbsTbl(void *pCtx, u16 u16TblId)
{
    HAL_DISP_CVBS_INFO *pstTblInfo = NULL;
    u8                  i;

    if (u16TblId == HAL_DISP_CVBS_ID_NUM)
    {
        DISP_ERR("%s %d, TblId (%d) is not correct\n", __FUNCTION__, 859, u16TblId);
    }

    for (i = 0; i < HAL_DISP_CVBS_TAB_NUM; i++)
    {
        pstTblInfo = &stHAL_DISP_CVBS_TIMING_TBL[i];

        if (pstTblInfo->enIPType == HAL_DISP_CVBS_IP_COMMON)
        {
            HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, 1, 0);
        }
        else
        {
            HalDispDumpRegTab(pCtx, pstTblInfo->pData, pstTblInfo->u16RegNum, HAL_DISP_CVBS_ID_NUM, u16TblId);
        }
    }
}

__inline void __HalDispIfGetDefautDacTrim(u16 *pu16Trim, void *pCtx)
{
    if (pu16Trim[0] == 0 && pu16Trim[1] == 0)
    {
        HalDispGetDacTriming(&pu16Trim[0], &pu16Trim[1], &pu16Trim[2], pCtx);
    }
}

void __HalDispIfSetDacTrim(s16 *ps16Trim, s16 s16Val, void *pCtx)
{
    u16 i;

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Trim(0x%02x 0x%02x 0x%02x), Val:%d\n", __FUNCTION__, 889, ps16Trim[0],
             ps16Trim[1], ps16Trim[2], s16Val);

    for (i = 0; i < 3; i++)
    {
        if (ps16Trim[i] & 0x40)
        {
            ps16Trim[i] = ~(ps16Trim[i] & 0x3F);
        }

        ps16Trim[i] = (ps16Trim[i] + s16Val) > 63    ? 63
                      : (ps16Trim[i] + s16Val) < -64 ? -64
                                                     : (ps16Trim[i] + s16Val);

        if (ps16Trim[i] < 0)
        {
            ps16Trim[i] = ~ps16Trim[i] | 0x40;
        }
    }

    HalDispSetDacTrimming(ps16Trim[0], ps16Trim[1], ps16Trim[2], pCtx);

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Trim(0x%02x 0x%02x 0x%02x)\n", __FUNCTION__, 916, ps16Trim[0],
             ps16Trim[1], ps16Trim[2]);
}

void __HalDispIfDmaRegFlip(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    DrvDispCtxDmaContain_t *     ptDmaContain  = NULL;

    HalDispGetCmdqByCtx((void *)pstDispCtxCfg, (void **)&pstCmdqCtx);
    if (pstCmdqCtx)
    {
        ptDmaContain  = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
        pstDevContain = (DrvDispCtxDeviceContain_t *)ptDmaContain->pSrcDevContain;

        if (HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CMDQ
            && pstCmdqCtx->pvCmdqInf)
        {
            if (HalDispUtilityR2BYTEDirect(REG_DISP_DMA_01_L) & 0x8000)
            {
                HalDispUtilityPollWait(pstCmdqCtx->pvCmdqInf, HAL_DISP_UTILITY_DISP_IRQ_FLAG(pstDevContain->u32DevId),
                                       0x0004, 0x0004, HAL_DISP_UTILITY_POLL_TIME, CMDQ_POLL_EQ_MODE);

                HalDispUtilityPollWait(pstCmdqCtx->pvCmdqInf, REG_DISP_DMA_4D_L, ptDmaContain->stOutputCfg.u16Height,
                                       0xFFFF, HAL_DISP_UTILITY_POLL_TIME, CMDQ_POLL_EQ_MODE);
            }

            HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);
        }
    }
}

__inline void __HalDispIfDmaWaitDone(DrvDispCtxConfig_t *pstDispCtxCfg)
{
}

void __HalDispIfGetPictureDataFromPq(void *pCtx, HalDispPicturePqConfig_t *pstPqPictureCfg)
{
    u8 au8Data[32];
    u8 i;

    HalDispHpqLoadData(pCtx, au8Data, 32);

    pstPqPictureCfg->bUpdate = 1;

    pstPqPictureCfg->u16GainR = au8Data[0];
    pstPqPictureCfg->u16GainG = au8Data[1];
    pstPqPictureCfg->u16GainB = au8Data[2];

    pstPqPictureCfg->u16BrightnessR = au8Data[3];
    pstPqPictureCfg->u16BrightnessG = au8Data[4];
    pstPqPictureCfg->u16BrightnessB = au8Data[5];

    pstPqPictureCfg->u16Hue        = au8Data[6];
    pstPqPictureCfg->u16Saturation = au8Data[7];
    pstPqPictureCfg->u16Contrast   = au8Data[8];
    pstPqPictureCfg->u16Sharpness  = au8Data[9];
    pstPqPictureCfg->u16Sharpness1 = au8Data[10];

    for (i = 0; i < 9; i++)
    {
        pstPqPictureCfg->as16Coef[i] = (au8Data[11 + i * 2] | (au8Data[12 + i * 2] << 8));
        if (pstPqPictureCfg->as16Coef[i] & 0x1000)
        {
            pstPqPictureCfg->as16Coef[i] = -(pstPqPictureCfg->as16Coef[i] & 0x0FFF);
        }
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    void *                     pvCmdqCtx     = NULL;
    long int                   s32CmdqId;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    if (HalDispGetCmdqIdByDevId(pstDevContain->u32DevId, &s32CmdqId) == 0)
    {
        DISP_ERR("%s %d, UnSupport Cmdq Id\n", __FUNCTION__, 1005);
    }
    else
    {
        if (HalDispUtilityInit(s32CmdqId) == 0)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxId:%ld, DevId:%ld, Utility Init Fail\n", __FUNCTION__, 1012, pstDispCtxCfg->u32Idx,
                     pstDevContain->u32DevId);
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DevId:%ld\n", __FUNCTION__, 1018, pstDispCtxCfg->u32Idx,
                     pstDevContain->u32DevId);

            if (HalDispUtilityGetCmdqContext(&pvCmdqCtx, s32CmdqId) == 0)
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, Get CmdqContext Fail\n", __FUNCTION__, 1024);
            }
            else
            {
                if (pvCmdqCtx)
                {
                    pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId] = pvCmdqCtx;

                    pstDevContain->stVgaParam.stCsc.eCscMatrix   = E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC;
                    pstDevContain->stVgaParam.stCsc.u32Contrast   = 50;
                    pstDevContain->stVgaParam.stCsc.u32Hue        = 50;
                    pstDevContain->stVgaParam.stCsc.u32Saturation = 50;
                    pstDevContain->stVgaParam.stCsc.u32Luma       = 50;
                    pstDevContain->stVgaParam.u32Gain             = 50;
                    pstDevContain->stVgaParam.u32Sharpness        = 50;

                    pstDevContain->stHdmiParam.stCsc.eCscMatrix   = E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC;
                    pstDevContain->stHdmiParam.stCsc.u32Contrast   = 50;
                    pstDevContain->stHdmiParam.stCsc.u32Hue        = 50;
                    pstDevContain->stHdmiParam.stCsc.u32Saturation = 50;
                    pstDevContain->stHdmiParam.stCsc.u32Luma       = 50;
                    pstDevContain->stHdmiParam.u32Sharpness        = 50;

                    pstDevContain->stLcdParam.stCsc.eCscMatrix   = E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC;
                    pstDevContain->stLcdParam.stCsc.u32Contrast   = 50;
                    pstDevContain->stLcdParam.stCsc.u32Hue        = 50;
                    pstDevContain->stLcdParam.stCsc.u32Saturation = 50;
                    pstDevContain->stLcdParam.stCsc.u32Luma       = 50;
                    pstDevContain->stLcdParam.u32Sharpness        = 50;

                    pstDevContain->u32BgColor = 0;
                    HalDispClkInitGpCtrlCfg(pCtx);
                }
                else
                {
                    enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                    DISP_ERR("%s %d, Get CmdqContext Fail\n", __FUNCTION__, 1060);
                }
            }
        }
    }

    return enRet;
}

void _HalDispIfSetDeviceInit(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *         pstDispCtx    = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;
    HalDispPictureConfig_t       stPictureCfg;

    pstDispCtx    = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];
    HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);

    if (pstCmdqCtx)
    {
        __HalDispIfSetInitWithoutCmdq(pstDispCtx);

        HalDispSetSwReste(0, (void *)pstDispCtx);
        HalDispUtilityW2BYTEMSKDirectCmdqWrite((void *)pstCmdqCtx);

        HalDispSetFrameColor(0x80, 0x00, 0x80, pCtx);
        HalDispSetDispWinColor(0x80, 0x00, 0x80, pCtx);

        HalDispSetDacRgbHpdInit();

        HalDispColorInitVar(pCtx);
        HalDispColorSetColorCorrectMatrix(0, tVideoColorCorrectionMatrix, pCtx);
        HalDispColorSetColorCorrectMatrix(1, tVideoColorCorrectionMatrix, pCtx);
        HalDispColorSeletYuvToRgbMatrix(0, E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL, pCtx);
        HalDispColorSeletYuvToRgbMatrix(1, E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL, pCtx);

        HalDispPictureIfTransNonLinear(pCtx, &pstDevContain->stHdmiParam.stCsc, NULL, &stPictureCfg);

        HalDispColorAdjustHCS(gstInterCfg[pstDevContain->u32DevId].u8ColorId, stPictureCfg.u16Hue,
                              stPictureCfg.u16Saturation, stPictureCfg.u16Contrast, pCtx);

        HalDispColorAdjustBrightness(gstInterCfg[pstDevContain->u32DevId].u8ColorId, stPictureCfg.u16BrightnessR,
                                     stPictureCfg.u16BrightnessG, stPictureCfg.u16BrightnessB, pCtx);

        __HalDispIfGetDefautDacTrim(gau16VgaDacTrimDefault, pCtx);
    }
    else
    {
        DISP_ERR("%s %d, Null Cmdq Ctx\n", __FUNCTION__, 1118);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceDeInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    long int                   s32CmdqId;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    HalDispClkDeInitGpCtrlCfg(pCtx);

    if (HalDispGetCmdqIdByDevId(pstDevContain->u32DevId, &s32CmdqId))
    {
        if (HalDispUtilityDeInit(s32CmdqId) == 0)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxId:%ld, DevId:%ld, Utility DeInit Fail\n", __FUNCTION__, 1139,
                     pstDispCtxCfg->u32Idx, pstDevContain->u32DevId);
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DevId:%ld\n", __FUNCTION__, 1145, pstDispCtxCfg->u32Idx,
                     pstDevContain->u32DevId);

            pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId] = NULL;
        }
    }
    else
    {
        DISP_ERR("%s %d, Get Cmdq Id Fail\n", __FUNCTION__, 1154);
    }

    return enRet;
}

__inline void _HalDispIfSetDeviceDeInit(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    unsigned char *            pbEn;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pbEn          = (unsigned char *)pCfg;

    pstDevContain->bEnable = *pbEn;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DevId:%ld, Enable:%x\n", __FUNCTION__, 1177, pstDispCtxCfg->u32Idx,
             pstDevContain->u32DevId, pstDevContain->bEnable);

    return enRet;
}

void _HalDispIfSetDeviceEnable(void *pCtx, void *pCfg)
{
    unsigned char bEn;
    bEn = *(unsigned char *)pCfg;

    HalDispSetDispWinColorForce(bEn ? 0 : 1, pCtx);
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceAttach(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e   enRet            = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfgDst = NULL;
    DrvDispCtxConfig_t *pstDispCtxCfgSrc = NULL;

    pstDispCtxCfgSrc = (DrvDispCtxConfig_t *)pCtx;
    pstDispCtxCfgDst = (DrvDispCtxConfig_t *)pCfg;

    if (pstDispCtxCfgSrc && pstDispCtxCfgDst)
    {
        pstDispCtxCfgDst->pstCtxContain->pstDevContain[pstDispCtxCfgDst->u32Idx]->pstDevAttachSrc =
            (void *)pstDispCtxCfgSrc->pstCtxContain->pstDevContain[pstDispCtxCfgSrc->u32Idx];

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, SRC(CtxId:%ld, DevId:%ld), DST(CtxId:%ld, DevId:%ld)\n", __FUNCTION__,
                 1207, pstDispCtxCfgSrc->u32Idx,
                 pstDispCtxCfgSrc->pstCtxContain->pstDevContain[pstDispCtxCfgSrc->u32Idx]->u32DevId,
                 pstDispCtxCfgDst->u32Idx,
                 pstDispCtxCfgDst->pstCtxContain->pstDevContain[pstDispCtxCfgDst->u32Idx]->u32DevId);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, SrcCtx:%p, DstCtx:%p\n", __FUNCTION__, 1215, pstDispCtxCfgSrc, pstDispCtxCfgDst);
    }

    return enRet;
}

void _HalDispIfSetDeviceAttach(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceDetach(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetDeviceDetach(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    long unsigned int *        pu32BgColor;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pu32BgColor   = (long unsigned int *)pCfg;

    pstDevContain->u32BgColor = *pu32BgColor;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DevId:%ld, BgColor:%lx\n", __FUNCTION__, 1251,
             pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, pstDevContain->u32BgColor);

    return enRet;
}

void _HalDispIfSetDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    long unsigned int *pu32BgColor;
    u8                 u8R, u8G, u8B;

    pu32BgColor = (long unsigned int *)pCfg;

    u8R = (*pu32BgColor & 0x000000FF);
    u8G = (*pu32BgColor & 0x0000FF00) >> (8);
    u8B = (*pu32BgColor & 0x00FF0000) >> (16);
    HalDispSetFrameColor(u8R, u8G, u8B, pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInterface(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    long unsigned int *        pu32Interface;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pu32Interface = (long unsigned int *)pCfg;

    if (*pu32Interface & (HAL_DISP_INTF_YPBPR | HAL_DISP_INTF_LCD))
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, CtxId:%ld, DevId:%ld, In Intf:%s(%lx) Not Supported\n", __FUNCTION__, 1286,
                 pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, PARSING_HAL_INTERFACE(*pu32Interface), *pu32Interface);
    }
    else
    {
        u8 i, u8Cnt;

        u8Cnt = 0;
        for (i = 0; i < 32; i++)
        {
            u8Cnt = (*pu32Interface & (1 << i)) ? u8Cnt + 1 : u8Cnt;
        }

        if (u8Cnt > 1 && (*pu32Interface != (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA)))
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxId:%ld, DevId:%ld, In Intf:%s(%lx) Not Supported\n", __FUNCTION__, 1304,
                     pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, PARSING_HAL_INTERFACE(*pu32Interface),
                     *pu32Interface);
        }
        else
        {
            pstDevContain->u32Interface = *pu32Interface;
            DISP_DBG(DISP_DBG_LEVEL_HAL | DISP_DBG_LEVEL_IRQ_TIMEZONE,
                     "%s %d, CtxId:%ld, DevId:%ld, In Intf:%s(%lx), Contain Intf:%s(%lx)\n", __FUNCTION__, 1312,
                     pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, PARSING_HAL_INTERFACE(*pu32Interface),
                     *pu32Interface, PARSING_HAL_INTERFACE(pstDevContain->u32Interface), pstDevContain->u32Interface);
        }
    }

    return enRet;
}

void _HalDispIfSetDeviceInterface(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *       pstDispCtxCfg   = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain   = NULL;
    HalDispClkGpCtrlConfig_t * pstClkGpCtrlCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstClkGpCtrlCfg =
        (HalDispClkGpCtrlConfig_t *)pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId];

    HalDispSetLcdFpllRefSel(3, pCtx);

    if (pstDevContain->u32Interface == HAL_DISP_INTF_TTL || pstDevContain->u32Interface == HAL_DISP_INTF_BT656
        || pstDevContain->u32Interface == HAL_DISP_INTF_BT601 || pstDevContain->u32Interface == HAL_DISP_INTF_BT1120
        || pstDevContain->u32Interface == HAL_DISP_INTF_SRGB)
    {
        if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
        {
            if (pstDevContain->u32Interface == HAL_DISP_INTF_SRGB)
            {
                HalDispSetLcdFpllDly(0xB4, pCtx);
            }
            else
            {
                HalDispSetLcdFpllDly(0xB8, pCtx);
            }
            HalDispSetLcdSrcMux(1, pCtx);
        }
        else
        {
            if (pstDevContain->u32Interface == HAL_DISP_INTF_SRGB)
            {
                HalDispSetLcdFpllDly(0x33, pCtx);
            }
            else
            {
                HalDispSetLcdFpllDly(0x60, pCtx);
            }
            HalDispSetLcdSrcMux(0, pCtx);
        }

        if (pstDevContain->u32Interface == HAL_DISP_INTF_BT656 || pstDevContain->u32Interface == HAL_DISP_INTF_BT601)
        {
            HalDispSetHdmi2OdClkRate(1, pCtx);
        }
        else if (pstDevContain->u32Interface == HAL_DISP_INTF_SRGB)
        {
            HalDispSetHdmi2OdClkRate(2, pCtx);
        }

        pstClkGpCtrlCfg->bEn   = 1;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_LCD;
    }
    else if (pstDevContain->u32Interface & (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA))
    {
        if (pstDevContain->u32Interface & HAL_DISP_INTF_HDMI)
        {
            if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
            {
                HalDispSetHdmiSrcMux(1, pCtx);
            }
            else
            {
                HalDispSetHdmiSrcMux(0, pCtx);
            }
        }

        if (pstDevContain->u32Interface & HAL_DISP_INTF_VGA)
        {
            if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
            {
                HalDispSetDacSrcMux(1, pCtx);
                HalDispSetDacFpllDly(0xB8, pCtx);
            }
            else
            {
                HalDispSetDacSrcMux(0, pCtx);
                HalDispSetDacFpllDly(0x50, pCtx);
            }

            HalDispSetDacFpllRefSel(3, pCtx);
            HalDispSetDacExtFrmRstEn(1, pCtx);
            HalDispSetDacSynthSetSel(pstDevContain->u32Interface == HAL_DISP_INTF_VGA ? 1 : 0, pCtx);
        }

        pstClkGpCtrlCfg->bEn   = 1;
        pstClkGpCtrlCfg->eType = pstDevContain->u32Interface == HAL_DISP_INTF_VGA    ? E_HAL_DISP_CLK_GP_CTRL_DAC
                                 : pstDevContain->u32Interface == HAL_DISP_INTF_HDMI ? E_HAL_DISP_CLK_GP_CTRL_HDMI
                                                                                     : E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC;
    }
    else if (pstDevContain->u32Interface == HAL_DISP_INTF_CVBS)
    {
        if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
        {
            HalDispSetCvbsSrcMux(1, pCtx);
        }
        else
        {
            HalDispSetCvbsSrcMux(0, pCtx);
        }

        pstClkGpCtrlCfg->bEn   = 1;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_CVBS;
    }
    else if (pstDevContain->u32Interface == HAL_DISP_INTF_MIPIDSI)
    {
        if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
        {
            HalDispSetDsiSrcMux(1, pCtx);
        }
        else
        {
            HalDispSetDsiSrcMux(0, pCtx);
        }

        HalDispSetDsiClkGateEn(1, pCtx);
        HalDispSetTgenExtHsEn(1, pCtx);
        HalDispSetDsiAff(0x6140, pCtx);

        pstClkGpCtrlCfg->bEn   = 1;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_MIPIDSI;
    }
    else if (pstDevContain->u32Interface == HAL_DISP_INTF_MCU || pstDevContain->u32Interface == HAL_DISP_INTF_MCU_NOFLM)
    {
        HalDispMcuLcdCmdqInit(pstDevContain->u32Interface);
        HalDispKeepMcuReset(1, pCtx);

        if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1)
        {
            HalDispSetCmdqMux(1, pCtx);
            HalDispSetLcdSrcMux(1, pCtx);
        }
        else
        {
            HalDispSetCmdqMux(1, pCtx);
            HalDispSetLcdSrcMux(0, pCtx);
        }

        pstClkGpCtrlCfg->bEn   = 1;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_LCD;
    }
    else
    {
        pstClkGpCtrlCfg->bEn   = 0;
        pstClkGpCtrlCfg->eType = E_HAL_DISP_CLK_GP_CTRL_NONE;
    }

    HalDispClkSetGpCtrlCfg(pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceOutputTiming(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    HalDispDeviceTimingInfo_t *pstDeviceTimingCfg;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDispCtxCfg      = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain      = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDeviceTimingCfg = (HalDispDeviceTimingInfo_t *)pCfg;

    pstDevContain->eTimeType = pstDeviceTimingCfg->eTimeType;
    memcpy(&pstDevContain->stDevTimingCfg, &pstDeviceTimingCfg->stDeviceTimingCfg, sizeof(HalDispDeviceTimingConfig_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL | DISP_DBG_LEVEL_IRQ_TIMEZONE,
             "%s %d, CtxId:%ld, DevId:%ld, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d, Ssc(%x %x), Peroid(%ld %ld %ld "
             "%ld)\n",
             __FUNCTION__, 1493, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId,
             pstDevContain->stDevTimingCfg.u16HsyncWidth, pstDevContain->stDevTimingCfg.u16HsyncBackPorch,
             pstDevContain->stDevTimingCfg.u16Hstart, pstDevContain->stDevTimingCfg.u16Hactive,
             pstDevContain->stDevTimingCfg.u16Htotal, pstDevContain->stDevTimingCfg.u16VsyncWidth,
             pstDevContain->stDevTimingCfg.u16VsyncBackPorch, pstDevContain->stDevTimingCfg.u16Vstart,
             pstDevContain->stDevTimingCfg.u16Vactive, pstDevContain->stDevTimingCfg.u16Vtotal,
             pstDevContain->stDevTimingCfg.u16Fps, pstDevContain->stDevTimingCfg.u16SscStep,
             pstDevContain->stDevTimingCfg.u16SscSpan, pstDevContain->stDevTimingCfg.u32VSyncPeriod,
             pstDevContain->stDevTimingCfg.u32VBackPorchPeriod, pstDevContain->stDevTimingCfg.u32VActivePeriod,
             pstDevContain->stDevTimingCfg.u32VFrontPorchPeriod);

    DISP_DBG(DISP_DBG_LEVEL_HAL | DISP_DBG_LEVEL_IRQ_TIMEZONE, "Acess Mode:%s\n",
             PARSING_HAL_REG_ACCESS_TYPE(HalDispUtilityGetRegAccessMode(pstDevContain->u32DevId)));

    return enRet;
}

void _HalDispIfSetDeviceOutputTiming(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    HalDispDeviceTimingInfo_t *pstDeviceTimingCfg;
    DrvDispCtxDeviceContain_t *pstDevContain   = NULL;
    HalDispHwContain_t *       pstHalHwContain = NULL;
    u16                        u16TblId, u16SrcType;

    pstDispCtxCfg      = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain      = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHalHwContain    = pstDispCtxCfg->pstCtxContain->pstHalHwContain;
    pstDeviceTimingCfg = (HalDispDeviceTimingInfo_t *)pCfg;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevId:%ld %ld, Interface:%lx, TimingId:%s\n", __FUNCTION__, 1523,
             pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, pstDevContain->u32Interface,
             PARSING_HAL_TMING_ID(pstDeviceTimingCfg->eTimeType));

    HalDispSetFrameLockDummy(0, pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1 ? 0x0002 : 0x0001, pCtx);

    if (pstDevContain->u32Interface == (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA))
    {
        HalDispSetDacFpllEn(0, pCtx);
        HalDispSetSwReste(1, pCtx);
        HalDispSetDacPllPowerDonw(1, pCtx);
        HalDispSetVgaHVsyncPad(pCtx, 0);
    }
    else if (pstDevContain->u32Interface == HAL_DISP_INTF_CVBS)
    {
        HalDispSetSwReste(1, pCtx);
        HalDispSetCvbsSwRst(0, pCtx);
    }

    __HalDispIfSetTgenConfig(pstDispCtxCfg);

    u16TblId = (pstDevContain->u32Interface & (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA | HAL_DISP_INTF_CVBS))
                   ? __HalDispIfGetTblId(pstDeviceTimingCfg->eTimeType)
                   : 0;

    if (pstDevContain->u32Interface & (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA))
    {
        u8 u8FpllThrd;

        if (pstDevContain->u32Interface & HAL_DISP_INTF_HDMI)
        {
            __HalDispIfDumpHdmitxAtopTbl(pCtx, u16TblId);
        }
        __HalDispIfDumpSynthSetTbl(pCtx, u16TblId);

        if (pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_576P50
            || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_480P60
            || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_800x600_60)
        {
            u8FpllThrd = 8;
        }
        else if (pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_720P50
                 || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_720P60
                 || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_1024x768_60)
        {
            u8FpllThrd = 3;
        }
        else if (pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_1280x1024_60
                 || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_1366x768_60
                 || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_1440x900_60
                 || pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_1280x800_60)
        {
            u8FpllThrd = 2;
        }
        else
        {
            u8FpllThrd = 1;
        }

        HalDispSetDacFpllGain(0xFF, pCtx);
        HalDispSetDacFpllThd(u8FpllThrd, pCtx);
    }

    if (pstDevContain->u32Interface & HAL_DISP_INTF_VGA)
    {
        __HalDispIfDumpIdacTbl(pCtx, u16TblId);
        HalDispSetDacPllPowerDonw(0, pCtx);
    }

    __HalDispIfSetTgenRest(pstDispCtxCfg);

    if (pstDevContain->u32Interface & HAL_DISP_INTF_CVBS)
    {
        if (pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_PAL)
        {
            HalDispSetTgenVsyncSt(0, pCtx);
            HalDispSetTgenVsyncEnd(0x30, pCtx);
            HalDispSetTgenVfdeSt(0x31, pCtx);
            HalDispSetTgenVfdeEnd(0x270, pCtx);
            HalDispSetTgenVdeSt(0x31, pCtx);
            HalDispSetTgenVdeEnd(0x270, pCtx);
            HalDispSetTgenVtt(0x270, pCtx);

            HalDispSetTgenHsyncSt(0, pCtx);
            HalDispSetTgenHsyncEnd(0x8F, pCtx);
            HalDispSetTgenHfdeSt(0x80, pCtx);
            HalDispSetTgenHfdeEnd(0x355, pCtx);
            HalDispSetTgenHdeSt(0x83, pCtx);
            HalDispSetTgenHdeEnd(0x352, pCtx);
            HalDispSetTgenHtt(0x35F, pCtx);
        }
        else if (pstDeviceTimingCfg->eTimeType == E_HAL_DISP_OUTPUT_NTSC)
        {
            HalDispSetTgenVsyncSt(0, pCtx);
            HalDispSetTgenVsyncEnd(0x2C, pCtx);
            HalDispSetTgenVfdeSt(0x2D, pCtx);
            HalDispSetTgenVfdeEnd(0x20C, pCtx);
            HalDispSetTgenVdeSt(0x2D, pCtx);
            HalDispSetTgenVdeEnd(0x20C, pCtx);
            HalDispSetTgenVtt(0x20C, pCtx);

            HalDispSetTgenHsyncSt(0, pCtx);
            HalDispSetTgenHsyncEnd(0x3D, pCtx);
            HalDispSetTgenHfdeSt(0x7A, pCtx);
            HalDispSetTgenHfdeEnd(0x349, pCtx);
            HalDispSetTgenHdeSt(0x7A, pCtx);
            HalDispSetTgenHdeEnd(0x349, pCtx);
            HalDispSetTgenHtt(0x359, pCtx);
        }

        __HalDispIfDumpCvbsTbl(pCtx, u16TblId);
        HalDispSetSwReste(0, pCtx);
        HalDispSetCvbsSwRst(1, pCtx);
    }

    if (HalDispHpqGetSourceIdx(pCtx, &u16SrcType))
    {
        HalDispPicturePqConfig_t stPictureCfg;

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, SrcType:%d\n", __FUNCTION__, 1649, u16SrcType);

        HalDispHpqSetSrcId(pCtx, u16SrcType);

        __HalDispIfGetPictureDataFromPq(pCtx, &stPictureCfg);
        HalDispPictureIfSetPqConfig(pstDevContain->u32DevId, &stPictureCfg);
        HalDispPictureIfApplyPqConfig(pCtx);

        HalDispHqpLoadSetting(pCtx);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispVgaParam_t *        pstVgaParm    = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstVgaParm    = (HalDispVgaParam_t *)pCfg;

    if (pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS
        || pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        || pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
    {
        memcpy(&pstDevContain->stVgaParam, pstVgaParm, sizeof(HalDispVgaParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL,
                 "%s %d, CtxId:%ld, DevId:%ld, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Gain:%ld "
                 "Sharp:%ld\n",
                 __FUNCTION__, 1679, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId,
                 PARSING_HAL_CSC_MATRIX(pstVgaParm->stCsc.eCscMatrix), pstVgaParm->stCsc.u32Luma,
                 pstVgaParm->stCsc.u32Contrast, pstVgaParm->stCsc.u32Hue, pstVgaParm->stCsc.u32Saturation,
                 pstVgaParm->u32Gain, pstVgaParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, 1691, PARSING_HAL_CSC_MATRIX(pstVgaParm->stCsc.eCscMatrix));
    }

    return enRet;
}

__inline void _HalDispIfSetDeviceVgaParam(void *pCtx, void *pCfg)
{
    HalDispVgaParam_t *    pstVgaParm = NULL;
    HalDispPictureConfig_t stPictureCfg;
    s16                    as16TrimVal[3];

    pstVgaParm = (HalDispVgaParam_t *)pCfg;
    if (HalDispPictureIfTransNonLinear(pCtx, &pstVgaParm->stCsc, &pstVgaParm->u32Sharpness, &stPictureCfg))
    {
        HalDispPictureIfSetConfig(pstVgaParm->stCsc.eCscMatrix, &stPictureCfg, pCtx);

        as16TrimVal[0] = gstVgaDacTrimCfg.u16Trim[0];
        as16TrimVal[1] = gstVgaDacTrimCfg.u16Trim[1];
        as16TrimVal[2] = gstVgaDacTrimCfg.u16Trim[2];
        __HalDispIfSetDacTrim(as16TrimVal, pstVgaParm->u32Gain - 50, pCtx);
    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, 1719);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispHdmiParam_t *       pstHdmiParm   = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHdmiParm   = (HalDispHdmiParam_t *)pCfg;

    if (pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS
        || pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        || pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
    {
        memcpy(&pstDevContain->stHdmiParam, pstHdmiParm, sizeof(HalDispHdmiParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL,
                 "%s %d, CtxId:%ld, DevId:%ld, Matrix:%s, Luma:%ld, Contrsat:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
                 __FUNCTION__, 1741, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId,
                 PARSING_HAL_CSC_MATRIX(pstHdmiParm->stCsc.eCscMatrix), pstHdmiParm->stCsc.u32Luma,
                 pstHdmiParm->stCsc.u32Contrast, pstHdmiParm->stCsc.u32Hue, pstHdmiParm->stCsc.u32Saturation,
                 pstHdmiParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, 1752, PARSING_HAL_CSC_MATRIX(pstHdmiParm->stCsc.eCscMatrix));
    }

    return enRet;
}

__inline void _HalDispIfSetDeviceHdmiParam(void *pCtx, void *pCfg)
{
    HalDispPictureConfig_t stPictureCfg;
    HalDispHdmiParam_t *   pstHdmiParm = NULL;

    pstHdmiParm = (HalDispHdmiParam_t *)pCfg;
    if (HalDispPictureIfTransNonLinear(pCtx, &pstHdmiParm->stCsc, &pstHdmiParm->u32Sharpness, &stPictureCfg))
    {
        HalDispPictureIfSetConfig(pstHdmiParm->stCsc.eCscMatrix, &stPictureCfg, pCtx);
    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, 1771);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceLcdParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispLcdParam_t *        pstLcdParm    = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstLcdParm    = (HalDispLcdParam_t *)pCfg;

    if (pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS
        || pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC
        || pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
    {
        memcpy(&pstDevContain->stLcdParam, pstLcdParm, sizeof(HalDispLcdParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL,
                 "%s %d, CtxId:%ld, DevId:%ld, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
                 __FUNCTION__, 1792, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId,
                 PARSING_HAL_CSC_MATRIX(pstLcdParm->stCsc.eCscMatrix), pstLcdParm->stCsc.u32Luma,
                 pstLcdParm->stCsc.u32Contrast, pstLcdParm->stCsc.u32Hue, pstLcdParm->stCsc.u32Saturation,
                 pstLcdParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, 1803, PARSING_HAL_CSC_MATRIX(pstLcdParm->stCsc.eCscMatrix));
    }

    return enRet;
}

__inline void _HalDispIfSetDeviceLcdParam(void *pCtx, void *pCfg)
{
    HalDispLcdParam_t *    pstLcdParm = NULL;
    HalDispPictureConfig_t stPictureCfg;

    pstLcdParm = (HalDispLcdParam_t *)pCfg;
    if (HalDispPictureIfTransNonLinear(pCtx, &pstLcdParm->stCsc, &pstLcdParm->u32Sharpness, &stPictureCfg))
    {
        HalDispPictureIfSetConfig(pstLcdParm->stCsc.eCscMatrix, &stPictureCfg, pCtx);
    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, 1822);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceGammaParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispGammaParam_t *      pstGammaParam = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstGammaParam = (HalDispGammaParam_t *)pCfg;

    if (pstGammaParam->bEn && pstGammaParam->u16EntryNum != 33)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, CtxId:%ld, DevId:%ld ColorEntyr is %d, not 32\n", __FUNCTION__, 1840, pstDispCtxCfg->u32Idx,
                 pstDevContain->u32DevId, pstGammaParam->u16EntryNum);
    }
    else
    {
        if (pstDevContain->stGammaParam.pu8ColorR == NULL && pstDevContain->stGammaParam.pu8ColorB == NULL
            && pstDevContain->stGammaParam.pu8ColorG == NULL)
        {
            pstDevContain->stGammaParam.pu8ColorR = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDevContain->stGammaParam.pu8ColorG = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDevContain->stGammaParam.pu8ColorB = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
        }
        else if (pstDevContain->stGammaParam.u16EntryNum < pstGammaParam->u16EntryNum)
        {
            DrvDispOsMemRelease(pstDevContain->stGammaParam.pu8ColorR);
            DrvDispOsMemRelease(pstDevContain->stGammaParam.pu8ColorG);
            DrvDispOsMemRelease(pstDevContain->stGammaParam.pu8ColorB);
            pstDevContain->stGammaParam.pu8ColorR = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDevContain->stGammaParam.pu8ColorG = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDevContain->stGammaParam.pu8ColorB = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
        }

        if (pstDevContain->stGammaParam.pu8ColorR == NULL || pstDevContain->stGammaParam.pu8ColorG == NULL
            || pstDevContain->stGammaParam.pu8ColorB == NULL)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, Alloc Memory Fail\n", __FUNCTION__, 1871);
        }
        else
        {
            memcpy(pstDevContain->stGammaParam.pu8ColorR, pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
            memcpy(pstDevContain->stGammaParam.pu8ColorG, pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
            memcpy(pstDevContain->stGammaParam.pu8ColorB, pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
            pstDevContain->stGammaParam.u16EntryNum = pstGammaParam->u16EntryNum;
            pstDevContain->stGammaParam.bEn         = pstGammaParam->bEn;
        }
    }
    return enRet;
}

void _HalDispIfSetDeviceGammaParam(void *pCtx, void *pCfg)
{
    HalDispGammaParam_t *    pstGammaParam = NULL;
    HalDispMaceGammaConfig_t stHalPqGammaCfg;

    pstGammaParam = (HalDispGammaParam_t *)pCfg;

    stHalPqGammaCfg.bUpdate = 1;
    stHalPqGammaCfg.u8En    = pstGammaParam->bEn;
    memcpy(stHalPqGammaCfg.u8R, pstGammaParam->pu8ColorR, 33);
    memcpy(stHalPqGammaCfg.u8G, pstGammaParam->pu8ColorG, 33);
    memcpy(stHalPqGammaCfg.u8B, pstGammaParam->pu8ColorB, 33);

    HalDispMaceSetGammaConfig(&stHalPqGammaCfg, pCtx);
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceCvbsParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void _HalDispIfSetDeviceCvbsParam(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceColorTemp(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispColorTemp_t *       pstColorTemp  = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstColorTemp  = (HalDispColorTemp_t *)pCfg;

    memcpy(&pstDevContain->stColorTemp, pstColorTemp, sizeof(HalDispColorTemp_t));

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, CtxId:%ld, DevId:%ld, Offset(%x %x %x) Color(%x %x %x]\n", __FUNCTION__,
             1928, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, pstDevContain->stColorTemp.u16RedOffset,
             pstDevContain->stColorTemp.u16GreenOffset, pstDevContain->stColorTemp.u16BlueOffset,
             pstDevContain->stColorTemp.u16RedColor, pstDevContain->stColorTemp.u16GreenColor,
             pstDevContain->stColorTemp.u16BlueColor);

    return enRet;
}

void _HalDispIfSetDeviceColorTemp(void *pCtx, void *pCfg)
{
    HalDispColorTemp_t *       pstColorTemp  = NULL;
    DrvDispCtxConfig_t *       pstDispCtx    = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDispCtx    = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];

    pstColorTemp = (HalDispColorTemp_t *)pCfg;
    HalDispColorAdjustVideoRGB(gstInterCfg[pstDevContain->u32DevId].u8ColorId, pstColorTemp->u16RedColor,
                               pstColorTemp->u16GreenColor, pstColorTemp->u16BlueColor, pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZone(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e   enRet         = E_HAL_DISP_QUERY_RET_OK;
    HalDispTimeZone_t * pstTimeZone   = NULL;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstTimeZone   = (HalDispTimeZone_t *)pCfg;

    pstTimeZone->enType = __HalDispIfGetTimeZoneType(pstDispCtxCfg);
    return enRet;
}

void _HalDispIfSetDeviceTimeZone(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZoneConfig(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetDeviceTimeZoneConfig(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDevicDisplayInfo(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e            enRet           = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *         pstDispCtxCfg   = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain   = NULL;
    HalDispDeviceTimingConfig_t *pstDevTimingCfg = NULL;
    HalDispDisplayInfo_t *       pstDisplayInfo  = NULL;

    pstDispCtxCfg   = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain   = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDevTimingCfg = &pstDevContain->stDevTimingCfg;
    pstDisplayInfo  = (HalDispDisplayInfo_t *)pCfg;

    pstDisplayInfo->u16Htotal   = pstDevTimingCfg->u16Htotal;
    pstDisplayInfo->u16Vtotal   = pstDevTimingCfg->u16Vtotal;
    pstDisplayInfo->u16HdeStart = pstDevTimingCfg->u16Hstart;
    pstDisplayInfo->u16VdeStart = pstDevTimingCfg->u16Vstart;
    pstDisplayInfo->u16Width    = pstDevTimingCfg->u16Hactive;
    pstDisplayInfo->u16Height   = pstDevTimingCfg->u16Vactive;
    pstDisplayInfo->bInterlace  = 0;
    pstDisplayInfo->bYuvOutput  = 0;

    DISP_DBG(DISP_DBG_LEVEL_HAL,
             "%s %d, CtxId:%ld, DevId:%ld, Total(%d %d) DeSt(%d %d), Size(%d %d), Interlace:%d, Yuv:%d\n",
             __FUNCTION__, 2009, pstDispCtxCfg->u32Idx, pstDevContain->u32DevId, pstDisplayInfo->u16Htotal,
             pstDisplayInfo->u16Vtotal, pstDisplayInfo->u16HdeStart, pstDisplayInfo->u16VdeStart,
             pstDisplayInfo->u16Width, pstDisplayInfo->u16Height, pstDisplayInfo->bInterlace,
             pstDisplayInfo->bYuvOutput);

    return enRet;
}

void _HalDispIfSetDeviceDisplayInfo(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void _HalDispIfSetVidLayerInit(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NONEED;
    return enRet;
}

void _HalDispIfSetVidLayerEnable(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e              enRet                = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *           pstDispVideoLayerCtx = NULL;
    DrvDispCtxConfig_t *           pstDispDevCtx        = NULL;
    DrvDispCtxDeviceContain_t *    pstDevContain        = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain   = NULL;

    pstDispVideoLayerCtx = (DrvDispCtxConfig_t *)pCtx;
    pstDispDevCtx        = (DrvDispCtxConfig_t *)pCfg;
    pstDevContain        = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32Idx];
    pstVidLayerContain   = pstDispVideoLayerCtx->pstCtxContain->pstVidLayerContain[pstDispVideoLayerCtx->u32Idx];

    if (pstDispDevCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE && pstDispVideoLayerCtx->enCtxType == E_DISP_CTX_TYPE_VIDLAYER)
    {
        if (pstVidLayerContain->pstDevCtx)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, VidLayerCtxId:%ld, VidLayerId:%ld,  Arelady Bind The Device\n", __FUNCTION__, 2068,
                     pstDispVideoLayerCtx->u32Idx, pstVidLayerContain->u32VidLayerId);
        }
        else
        {
            if (pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0
                && (pstVidLayerContain->u32VidLayerId == E_HAL_DISP_LAYER_MOPG_VIDEO1_ID
                    || pstVidLayerContain->u32VidLayerId == E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, VidLayerCtxId:%ld, VidLayerId:%ld,  HW Not Supoorted\n", __FUNCTION__, 2079,
                         pstDispVideoLayerCtx->u32Idx, pstVidLayerContain->u32VidLayerId);
            }
            else
            {
                DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevCtxId:%ld, DevId:%ld, VidLayerCtxId:%ld, VidLayerId:%ld\n",
                         __FUNCTION__, 2085, pstDispDevCtx->u32Idx, pstDevContain->u32DevId,
                         pstDispVideoLayerCtx->u32Idx, pstVidLayerContain->u32VidLayerId);

                pstVidLayerContain->pstDevCtx                                 = (void *)pstDevContain;
                pstDevContain->pstVidLayeCtx[pstVidLayerContain->u32VidLayerId] = pstVidLayerContain;
            }
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, DevCtxId:%ld, DevId:%ld(%s), VidLayerCtxId:%ld, VidLayerId:%ld(%s)\n", __FUNCTION__, 2098,
                 pstDispDevCtx->u32Idx, pstDevContain->u32DevId, PARSING_CTX_TYPE(pstDispDevCtx->enCtxType),
                 pstDispVideoLayerCtx->u32Idx, pstVidLayerContain->u32VidLayerId,
                 PARSING_CTX_TYPE(pstDispVideoLayerCtx->enCtxType));
    }

    return enRet;
}

__inline void _HalDispIfSetVidLayerBind(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *       pstDispDevCtx = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    u8                         i, u8VideLayerBindNum;

    pstDispDevCtx = (DrvDispCtxConfig_t *)pCfg;
    pstDevContain = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32Idx];

    u8VideLayerBindNum = 0;
    for (i = 0; i < HAL_DISP_VIDLAYER_MAX; i++)
    {
        if (pstDevContain->pstVidLayeCtx[i])
        {
            u8VideLayerBindNum++;
        }
    }

    if (u8VideLayerBindNum > 2)
    {
        HalDispSetMopWinMerge(1, pCtx);
        HalDispMopIfSetInfoStretchWinMop0Auto(pCtx, 0);
        HalDispClkSetMergeOdClk(pCtx);
    }
    else
    {
        HalDispSetMopWinMerge(0, pCtx);
        HalDispMopIfSetInfoStretchWinMop0Auto(pCtx, 1);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerUnBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e              enRet                = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *           pstDispVideoLayerCtx = NULL;
    DrvDispCtxConfig_t *           pstDispDevCtx        = NULL;
    DrvDispCtxDeviceContain_t *    pstDevContain        = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain   = NULL;

    pstDispVideoLayerCtx = (DrvDispCtxConfig_t *)pCtx;
    pstDispDevCtx        = (DrvDispCtxConfig_t *)pCfg;
    pstDevContain        = pstDispDevCtx->pstCtxContain->pstDevContain[pstDispDevCtx->u32Idx];
    pstVidLayerContain   = pstDispVideoLayerCtx->pstCtxContain->pstVidLayerContain[pstDispVideoLayerCtx->u32Idx];

    if (pstDispDevCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE && pstDispVideoLayerCtx->enCtxType == E_DISP_CTX_TYPE_VIDLAYER)
    {
        if (pstVidLayerContain->pstDevCtx == pstDevContain)
        {
            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevCtxId:%ld, DevId:%ld, VidLayerCtxId:%ld, VidLayrId:%ld\n",
                     __FUNCTION__, 2158, pstDispDevCtx->u32Idx, pstDevContain->u32DevId, pstDispVideoLayerCtx->u32Idx,
                     pstVidLayerContain->u32VidLayerId);

            pstVidLayerContain->pstDevCtx                                 = NULL;
            pstDevContain->pstVidLayeCtx[pstVidLayerContain->u32VidLayerId] = NULL;
        }
        else
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, DevCtxId:%ld, DevId:%ld,(%p) != VidLayerCtxId:%ld, VidLayerId:%ld(%p)\n", __FUNCTION__,
                     2169, pstDispDevCtx->u32Idx, pstDevContain->u32DevId, pstDevContain, pstDispVideoLayerCtx->u32Idx,
                     pstVidLayerContain->u32VidLayerId, pstVidLayerContain->pstDevCtx);
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, DevCtxId:%ld, DevId:%ld(%s), VidLayerCtxId:%ld, VidLayerId:%ld(%s)\n", __FUNCTION__, 2178,
                 pstDispDevCtx->u32Idx, pstDevContain->u32DevId, PARSING_CTX_TYPE(pstDispDevCtx->enCtxType),
                 pstDispVideoLayerCtx->u32Idx, pstVidLayerContain->u32VidLayerId,
                 PARSING_CTX_TYPE(pstDispVideoLayerCtx->enCtxType));
    }

    return enRet;
}

void _HalDispIfSetVidLayerUnBind(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoStretchWinSize(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetVidLayerAttr(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInfoStretchWinSize(pCtx, pCfg);
    HalDispMopIfSetInfoHextSize(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoImiStartAddr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoImiStartAddr(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetImiStartAddr(void *pCtx, void *pCfg)
{
    HalDispMopIfSetImiStartAddr(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCompress(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerComporess(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerPriority(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerPriority(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerBufferFire(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerBufferFire(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCheckFire(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerCheckFire(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;

    enRet = HalDispMopIfGetInfoInputPortInit(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortInit(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortInit(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortEnable(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortEnable(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortAttr(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortAttr(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortAttr(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortShow(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortShow(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortHide(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortHide(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortBegin(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortBegin(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortEnd(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortEnd(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortFlip(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortFlip(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortFlip(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortRotate(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortRotate(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortRotate(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortRotate(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortCrop(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortCrop(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortCrop(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortCrop(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    enRet                   = HalDispMopIfGetInfoInputPortRingBuffAttr(pCtx, pCfg);
    return enRet;
}

void _HalDispIfSetInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
    HalDispMopIfSetInputPortRingBuffAttr(pCtx, pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoClkGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e   enRet        = E_HAL_DISP_QUERY_RET_OK;
    HalDispClkConfig_t *pstClkCfg    = NULL;
    u8                  u8ClkMuxAttr[HAL_DISP_CLK_NUM]  = HAL_DISP_CLK_MUX_ATTR;
    u8                  u8ClkName[HAL_DISP_CLK_NUM][20] = HAL_DISP_CLK_NAME;
    long unsigned int   i;

    pstClkCfg = (HalDispClkConfig_t *)pCfg;

    pstClkCfg->u32Num = HAL_DISP_CLK_NUM;
    HalDispClkGetMop0(&pstClkCfg->bEn[0], &pstClkCfg->u32Rate[0]);
    if (u8ClkMuxAttr[0] == 0)
    {
        pstClkCfg->u32Rate[0] = HalDispClkMapMopToRate(pstClkCfg->u32Rate[0]);
    }

    HalDispClkGetMop1(&pstClkCfg->bEn[1], &pstClkCfg->u32Rate[1]);
    if (u8ClkMuxAttr[1] == 0)
    {
        pstClkCfg->u32Rate[1] = HalDispClkMapMopToRate(pstClkCfg->u32Rate[1]);
    }

    HalDispClkGetDisp432(&pstClkCfg->bEn[2], &pstClkCfg->u32Rate[2]);
    if (u8ClkMuxAttr[2] == 0)
    {
        pstClkCfg->u32Rate[2] = HalDispClkMapDisp432ToRate(pstClkCfg->u32Rate[2]);
    }

    HalDispClkGetDisp216(&pstClkCfg->bEn[3], &pstClkCfg->u32Rate[3]);
    if (u8ClkMuxAttr[3] == 0)
    {
        pstClkCfg->u32Rate[3] = HalDispClkMapDisp216ToRate(pstClkCfg->u32Rate[3]);
    }

    for (i = 0; i < HAL_DISP_CLK_NUM; i++)
    {
        DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d, CLK_%-10s: En:%d, Rate:%ld\n", __FUNCTION__, 2432, u8ClkName[i],
                 pstClkCfg->bEn[i], pstClkCfg->u32Rate[i]);
    }

    return enRet;
}

void _HalDispIfSetClkGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoClkSet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e   enRet     = E_HAL_DISP_QUERY_RET_OK;
    HalDispClkConfig_t *pstClkCfg = NULL;

    pstClkCfg = (HalDispClkConfig_t *)pCfg;

    if (pstClkCfg->u32Num != HAL_DISP_CLK_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Clk Num (%ld) is not match %d\n", __FUNCTION__, 2454, pstClkCfg->u32Num, HAL_DISP_CLK_NUM);
    }
    else
    {
        long unsigned int i;
        u8                au8ClkName[HAL_DISP_CLK_NUM][20] = HAL_DISP_CLK_NAME;

        for (i = 0; i < HAL_DISP_CLK_NUM; i++)
        {
            DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d, CLK_%s: En:%d, Rate:%ld\n", __FUNCTION__, 2465, au8ClkName[i],
                     pstClkCfg->bEn[i], pstClkCfg->u32Rate[i]);
        }
    }

    return enRet;
}

void _HalDispIfSetClkSet(void *pCtx, void *pCfg)
{
    HalDispClkConfig_t *pstClkCfg = NULL;
    u8                  u8ClkMuxAttr[HAL_DISP_CLK_NUM] = HAL_DISP_CLK_MUX_ATTR;
    long unsigned int   u32ClkIdx;

    pstClkCfg = (HalDispClkConfig_t *)pCfg;

    u32ClkIdx = u8ClkMuxAttr[0] ? pstClkCfg->u32Rate[0] : HalDispClkMapMopToIdx(pstClkCfg->u32Rate[0]);
    HalDispClkSetMop0(pstClkCfg->bEn[0], u32ClkIdx);

    u32ClkIdx = u8ClkMuxAttr[1] ? pstClkCfg->u32Rate[1] : HalDispClkMapMopToIdx(pstClkCfg->u32Rate[1]);
    HalDispClkSetMop1(pstClkCfg->bEn[1], u32ClkIdx);

    u32ClkIdx = u8ClkMuxAttr[2] ? pstClkCfg->u32Rate[2] : HalDispClkMapDisp432ToIdx(pstClkCfg->u32Rate[2]);
    HalDispClkSetDisp432(pstClkCfg->bEn[2], u32ClkIdx);

    u32ClkIdx = u8ClkMuxAttr[3] ? pstClkCfg->u32Rate[3] : HalDispClkMapDisp216ToIdx(pstClkCfg->u32Rate[3]);
    HalDispClkSetDisp216(pstClkCfg->bEn[3], u32ClkIdx);
}

HalDispQueryRet_e _HalDispIfGetInfoPqSet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e  enRet    = E_HAL_DISP_QUERY_RET_OK;
    HalDispPqConfig_t *pstPqCfg = NULL;

    pstPqCfg = (HalDispPqConfig_t *)pCfg;

    if (pstPqCfg == NULL)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Null Data\n", __FUNCTION__, 2505);
    }
    else
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Flag: %s\n", __FUNCTION__, 2509,
                 PARSING_HAL_PQ_FLAG_TYPE(pstPqCfg->u32PqFlags));
        if (pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_LOAD_BIN)
        {
            if (pstPqCfg->pData == NULL || pstPqCfg->u32DataSize == 0)
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, pData=%p, Size:%ld\n", __FUNCTION__, 2515, pstPqCfg->pData, pstPqCfg->u32DataSize);
            }
        }
        else if (pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_SET_SRC_ID || pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_PROCESS)
        {
            if (pstPqCfg->u32DataSize != sizeof(long unsigned int) || pstPqCfg->pData == NULL)
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, Data Size(%d) is not correct:%x", __FUNCTION__, 2525, pstPqCfg->u32DataSize);
            }
            else
            {
                DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Data:%x\n", __FUNCTION__, 2530,
                         *(long unsigned int *)pstPqCfg->pData);
            }
        }
        else
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, UnSupport Flag:%x", __FUNCTION__, 2536, pstPqCfg->u32PqFlags);
        }
    }

    return enRet;
}

__inline void _HalDispIfSetPqSet(void *pCtx, void *pCfg)
{
    HalDispPqConfig_t *      pstPqCfg = NULL;
    HalDispPicturePqConfig_t stPictureCfg;
    long unsigned int        u32Data;
    u16                      u16DevId, u16SrcId;

    pstPqCfg = (HalDispPqConfig_t *)pCfg;

    if (pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_LOAD_BIN)
    {
        HalDispHpqLoadBin(pCtx, pCfg);
    }
    else if (pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_SET_SRC_ID)
    {
        if (pstPqCfg->u32DataSize == sizeof(long unsigned int) && pstPqCfg->pData)
        {
            u32Data  = *(long unsigned int *)pstPqCfg->pData;
            u16SrcId = u32Data & 0x0000FFFF;
            u16DevId = (u32Data & 0xFFFF0000) >> 16;

            HalDispHpqSetSrcId(pCtx, u16SrcId);
            HalDispHpqSetPnlId(pCtx, u16DevId);

            __HalDispIfGetPictureDataFromPq(pCtx, &stPictureCfg);
            HalDispPictureIfSetPqConfig(u16DevId, &stPictureCfg);
        }
    }
    else if (pstPqCfg->u32PqFlags == E_HAL_DISP_PQ_FLAG_PROCESS)
    {
        u32Data = *(long unsigned int *)pstPqCfg->pData;

        if (u32Data)
        {
            HalDispHqpLoadSetting(pCtx);
            HalDispPictureIfApplyPqConfig(pCtx);
        }
    }
}

HalDispQueryRet_e _HalDispIfGetInfoPqGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void _HalDispIfSetPqGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDrvTurningSet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet = E_HAL_DISP_QUERY_RET_OK;
    HalDispDrvTurningConfig_t *pstDacTrimCfg;

    pstDacTrimCfg = (HalDispDrvTurningConfig_t *)pCfg;

    if (pstDacTrimCfg->enType != E_HAL_DISP_DRV_TURNING_RGB)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
    }
    else if (pstDacTrimCfg->u16Trim[0] != pstDacTrimCfg->u16Trim[1]
             || pstDacTrimCfg->u16Trim[1] != pstDacTrimCfg->u16Trim[2])
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
    }

    return enRet;
}

void _HalDispIfSetDrvTurningSet(void *pCtx, void *pCfg)
{
    HalDispDrvTurningConfig_t *pstDacTrimCfg;
    s16                        as16TimValue[3];
    u8                         i;

    pstDacTrimCfg = (HalDispDrvTurningConfig_t *)pCfg;

    __HalDispIfGetDefautDacTrim(gau16VgaDacTrimDefault, pCtx);

    for (i = 0; i < 3; i++)
    {
        as16TimValue[i] = gau16VgaDacTrimDefault[i];
    }

    __HalDispIfSetDacTrim(as16TimValue, pstDacTrimCfg->u16Trim[0], pCtx);

    HalDispGetDacTriming(&gstVgaDacTrimCfg.u16Trim[0], &gstVgaDacTrimCfg.u16Trim[1], &gstVgaDacTrimCfg.u16Trim[2],
                         pCtx);
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDrvTurningGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet = E_HAL_DISP_QUERY_RET_OK;
    HalDispDrvTurningConfig_t *pstDacTrimCfg;

    pstDacTrimCfg = (HalDispDrvTurningConfig_t *)pCfg;

    if (pstDacTrimCfg->enType == E_HAL_DISP_DRV_TURNING_RGB)
    {
        HalDispGetDacTriming(&pstDacTrimCfg->u16Trim[0], &pstDacTrimCfg->u16Trim[1], &pstDacTrimCfg->u16Trim[2],
                             pCtx);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
    }

    return enRet;
}

void _HalDispIfSetDrvTurningGet(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDbgmgGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e            enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *         pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;
    HalDispDbgmgConfig_t *       pstDbgmgCfg   = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDbgmgCfg   = (HalDispDbgmgConfig_t *)pCfg;
    HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);

    {
        char tmpstr[1024];

        sprintf(tmpstr, "Cmdq_%ld:: SynCnt:%d, WaitCnt:%d, FlipCnt:%d\n", pstCmdqCtx->s32CmdqId,
                pstCmdqCtx->u16SyncCnt, pstCmdqCtx->u16WaitDoneCnt, pstCmdqCtx->u16RegFlipCnt);
        strcat(pstDbgmgCfg->pData, tmpstr);
    }

    return enRet;
}

void _HalDispIfSetDbgmgGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoRegAccess(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e         enRet           = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *      pstDispCtxCfg   = NULL;
    HalDispRegAccessConfig_t *pstRegAccessCfg = NULL;
    void *                    pstCmdqCtx      = NULL;

    pstDispCtxCfg   = (DrvDispCtxConfig_t *)pCtx;
    pstRegAccessCfg = (HalDispRegAccessConfig_t *)pCfg;

    if (HalDispGetCmdqByCtx(pCtx, &pstCmdqCtx))
    {
        DISP_DBG(DISP_DBG_LEVEL_UTILITY_CMDQ, "%s %d, AccessMode:%s, CmdqHandler:%p\n", __FUNCTION__, 2696,
                 PARSING_HAL_REG_ACCESS_TYPE(((HalDispUtilityCmdqContext_t *)pstCmdqCtx)->s32CmdqId), pstCmdqCtx);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Unknow CTX Type:%d\n", __FUNCTION__, 2704, pstDispCtxCfg->enCtxType);
    }

    return enRet;
}

void _HalDispIfSetRegAccess(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *         pstDispCtxCfg   = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain   = NULL;
    HalDispRegAccessConfig_t *   pstRegAccessCfg = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx      = NULL;

    pstDispCtxCfg   = (DrvDispCtxConfig_t *)pCtx;
    pstRegAccessCfg = (HalDispRegAccessConfig_t *)pCfg;
    pstDevContain   = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);

    if (pstCmdqCtx)
    {
        if (pstRegAccessCfg->pCmdqInf)
        {
            HalDispUtilitySetCmdqInf(pstRegAccessCfg->pCmdqInf, pstCmdqCtx->s32CmdqId);
        }

        if (pstRegAccessCfg->enType == E_HAL_DISP_REG_ACCESS_CMDQ)
        {
            HalDispUtilitySetRegAccessMode(pstCmdqCtx->s32CmdqId, E_DISP_UTILITY_REG_ACCESS_CMDQ);
        }
        else
        {
            HalDispUtilitySetRegAccessMode(pstCmdqCtx->s32CmdqId, E_DISP_UTILITY_REG_ACCESS_CPU);
        }
        HalDispMopIfSetForceWr(pCtx, 0);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoRegFlip(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e            enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *         pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContian = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;
    HalDispRegFlipConfig_t *     pstRegFlipCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDevContian = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstRegFlipCfg = (HalDispRegFlipConfig_t *)pCfg;

    if (HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx))
    {
        if (pstCmdqCtx)
        {
            HalDispUtilitySetCmdqInf(pstRegFlipCfg->pCmdqInf, pstCmdqCtx->s32CmdqId);

            if ((HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CPU)
                || pstRegFlipCfg->pCmdqInf == NULL)
            {
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CtxType:%s, CmdqId:%d, RIU MODE\n", __FUNCTION__, 2763,
                         PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId);
            }
            else
            {
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CtxType:%s, CmdqId:%d, CMDQ MODE\n", __FUNCTION__, 2770,
                         PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId);
            }
        }
        else
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxType:%s, CmdqId:%d, CmdqCtx:%p, CmdqHander:%p \n", __FUNCTION__, 2779,
                     PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId, pstCmdqCtx,
                     pstRegFlipCfg->pCmdqInf);
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Get Cmdq Ctx Fail, CtxType:%s\n", __FUNCTION__, 2788,
                 PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType));
    }

    return enRet;
}

void _HalDispIfSetRegFlip(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    void *                  pstCmdqCtx    = NULL;
    HalDispRegFlipConfig_t *pstRegFlipCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstRegFlipCfg = (HalDispRegFlipConfig_t *)pCfg;

    if (pstDispCtxCfg->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        HalDispGetCmdqByCtx(pCtx, &pstCmdqCtx);

        if (pstRegFlipCfg->bEnable)
        {
            if (pstCmdqCtx)
            {
                __HalDispIfSetRegFlipPreAct(pstDispCtxCfg);

                HalDispUtilityW2BYTEMSKDirectCmdqWrite(pstCmdqCtx);

                __HalDispIfSetRegFlipPostAct(pstDispCtxCfg);
            }
        }
        else
        {
            if (pstCmdqCtx)
            {
                HalDispUtilityResetCmdqCnt(pstCmdqCtx);
            }
        }
    }
    else if (pstDispCtxCfg->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        __HalDispIfDmaRegFlip(pstDispCtxCfg);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoRegWaitDone(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e            enRet             = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *         pstDispCtxCfg     = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx        = NULL;
    HalDispRegWaitDoneConfig_t * pstRegWaitDoneCfg = NULL;

    pstDispCtxCfg     = (DrvDispCtxConfig_t *)pCtx;
    pstRegWaitDoneCfg = (HalDispRegWaitDoneConfig_t *)pCfg;

    if (HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx))
    {
        if (pstCmdqCtx)
        {
            HalDispUtilitySetCmdqInf(pstRegWaitDoneCfg->pCmdqInf, pstCmdqCtx->s32CmdqId);

            if ((HalDispUtilityGetRegAccessMode(pstCmdqCtx->s32CmdqId) == E_DISP_UTILITY_REG_ACCESS_CPU)
                || pstRegWaitDoneCfg->pCmdqInf == NULL)
            {
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CtxType:%s, CmdqId:%d, RIU MODE\n", __FUNCTION__, 2850,
                         PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId);
            }
            else
            {
                DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CtxType:%s, CmdqId:%d, CMDQ MODE\n", __FUNCTION__, 2857,
                         PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId);
            }
        }
        else
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxType:%s, CmdqId:%d, CmdqCtx:%p, CmdqHander:%p \n", __FUNCTION__, 2866,
                     PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstCmdqCtx->s32CmdqId, pstCmdqCtx,
                     pstRegWaitDoneCfg->pCmdqInf);
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Get Cmdq Ctx Fail, CtxType%s\n", __FUNCTION__, 2875,
                 PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType));
    }

    return enRet;
}

void _HalDispIfSetRegWaitDone(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *         pstDispCtxCfg     = NULL;
    HalDispRegWaitDoneConfig_t * pstRegWaitDoneCfg = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain     = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx        = NULL;
    long unsigned int            u32Interface;

    pstDispCtxCfg     = (DrvDispCtxConfig_t *)pCtx;
    pstRegWaitDoneCfg = (HalDispRegWaitDoneConfig_t *)pCfg;

    if (pstDispCtxCfg->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        HalDispGetCmdqByCtx(pCtx, (void **)&pstCmdqCtx);
        pstDevContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
        u32Interface  = pstDevContain->u32Interface;

        if (pstRegWaitDoneCfg->pCmdqInf)
        {
            HalDispUtilitySetCmdqInf(pstRegWaitDoneCfg->pCmdqInf, pstCmdqCtx->s32CmdqId);
        }

        if (!(pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx]->u32Interface
              & (HAL_DISP_INTF_MCU | HAL_DISP_INTF_MCU_NOFLM)))
        {
            __HalDispIfSetWaitDonePreAct(pstCmdqCtx);

            __HalDispIfSetWaitDonePostAct(pstCmdqCtx);

            if (pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx]->u32Interface & HAL_DISP_INTF_HW_LCD)
            {
                HalDispUtilityAddW2BYTEMSK(REG_LCD_MISC_23_L, 0x0000, 0x0010, (void *)pstCmdqCtx);
            }
        }
        else
        {
            __HalDispIfSetWaitDonePreAct(pstCmdqCtx);

            HalDispUtilityPollWait((void *)pstRegWaitDoneCfg->pCmdqInf, REG_LCD_0B_L, 0x0200, 0x0200, 0,
                                   CMDQ_POLL_EQ_MODE);

            __HalDispIfSetWaitDonePostActForMcuFlm(u32Interface, pstCmdqCtx);

            HalDispUtilityPollWait((void *)pstRegWaitDoneCfg->pCmdqInf, REG_LCD_0B_L, 0x0001, 0x0001, 0,
                                   CMDQ_POLL_EQ_MODE);

            __HalDispIfSetWaitDonePostActForMcuFrameDone(u32Interface, pstCmdqCtx);
        }
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDmaInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;
    void *                  pvCmdqCtx     = NULL;
    long int                s32CmdqId;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];

    if (HalDispGetCmdqIdByDmaId(pstDmaContain->u32DmaId, &s32CmdqId))
    {
        if (HalDispUtilityInit(s32CmdqId) == 0)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, Utitiy Init Fail\n", __FUNCTION__, 2962);
        }
        else
        {
            if (HalDispUtilityGetCmdqContext(&pvCmdqCtx, s32CmdqId) == 0)
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, Get CmdqContext Fail\n", __FUNCTION__, 2969);
            }
            else
            {
                if (pvCmdqCtx)
                {
                    pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId] = pvCmdqCtx;
                }
                else
                {
                    enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                    DISP_ERR("%s %d, Get CmdqContext Fail\n", __FUNCTION__, 2980);
                }
            }
        }
    }
    else
    {
        DISP_ERR("%s %d Get Cmdq Id Fail\n", __FUNCTION__, 2987);
    }
    return enRet;
}

void _HalDispIfSetDmaInit(void *pCtx, void *pCfg)
{
    HalDispDmaIfInit(pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDmaDeInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void _HalDispIfSetDmaDeInit(void *pCtx, void *pCfg)
{
    HalDispDmaIfDeInit(pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDmaBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    DrvDispCtxConfig_t *    pstSrcCtxCfg  = NULL;
    DrvDispCtxConfig_t *    pstDestCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;
    HalDispDmaBindConfig_t *pstDmaBindCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
    pstDmaBindCfg = (HalDispDmaBindConfig_t *)pCfg;

    if (pstDmaBindCfg->pDestDevCtx && pstDmaContain->pDestDevContain)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Dest DevContain Already Bind\n", __FUNCTION__, 3025);
    }
    else if (pstDmaBindCfg->pSrcDevCtx && pstDmaContain->pSrcDevContain)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Src DevContain Already Bind\n", __FUNCTION__, 3030);
    }
    else
    {
        pstDestCtxCfg = (DrvDispCtxConfig_t *)pstDmaBindCfg->pDestDevCtx;
        pstSrcCtxCfg  = (DrvDispCtxConfig_t *)pstDmaBindCfg->pSrcDevCtx;

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DmaId:%ld\n", __FUNCTION__, 3037, pstDispCtxCfg->u32Idx,
                 pstDmaContain->u32DmaId);

        if (pstDestCtxCfg && pstSrcCtxCfg)
        {
            if (pstDestCtxCfg->pstCtxContain->pstDevContain[pstDestCtxCfg->u32Idx]->u32DevId
                != pstSrcCtxCfg->pstCtxContain->pstDevContain[pstSrcCtxCfg->u32Idx]->u32DevId)
            {
                pstDmaContain->pDestDevContain = pstDestCtxCfg->pstCtxContain->pstDevContain[pstDestCtxCfg->u32Idx];
                pstDmaContain->pSrcDevContain  = pstSrcCtxCfg->pstCtxContain->pstDevContain[pstSrcCtxCfg->u32Idx];

                DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld DmaId:%ld, SrcDevId:%ld, DestDevId:%ld\n", __FUNCTION__,
                         3049, pstDispCtxCfg->u32Idx, pstDmaContain->u32DmaId,
                         ((DrvDispCtxDeviceContain_t *)pstDmaContain->pSrcDevContain)->u32DevId,
                         ((DrvDispCtxDeviceContain_t *)pstDmaContain->pDestDevContain)->u32DevId);
            }
            else
            {
                enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                DISP_ERR("%s %d, SrcDevId(%ld) == DestDevId(%ld)\n", __FUNCTION__, 3058,
                         pstSrcCtxCfg->pstCtxContain->pstDevContain[pstSrcCtxCfg->u32Idx]->u32DevId,
                         pstDestCtxCfg->pstCtxContain->pstDevContain[pstDestCtxCfg->u32Idx]->u32DevId);
            }
        }
    }

    return enRet;
}

void _HalDispIfSetDmaBind(void *pCtx, void *pCfg)
{
    HalDispDmaIfBind(pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDmaUnBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    DrvDispCtxConfig_t *    pstSrcCtxCfg  = NULL;
    DrvDispCtxConfig_t *    pstDestCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;
    HalDispDmaBindConfig_t *pstDmaBindCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
    pstDmaBindCfg = (HalDispDmaBindConfig_t *)pCfg;

    pstSrcCtxCfg  = (DrvDispCtxConfig_t *)pstDmaBindCfg->pSrcDevCtx;
    pstDestCtxCfg = (DrvDispCtxConfig_t *)pstDmaBindCfg->pDestDevCtx;

    if (pstSrcCtxCfg && pstDestCtxCfg)
    {
        if (pstSrcCtxCfg->pstCtxContain->pstDevContain[pstSrcCtxCfg->u32Idx] != pstDmaContain->pSrcDevContain)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxId:%ld DmaId:%ld, SrcContain Not Match %p != %p\n", __FUNCTION__, 3095,
                     pstDispCtxCfg->u32Idx, pstDmaContain->u32DmaId,
                     pstSrcCtxCfg->pstCtxContain->pstDevContain[pstSrcCtxCfg->u32Idx], pstDmaContain->pSrcDevContain);
        }
        else if (pstDestCtxCfg->pstCtxContain->pstDevContain[pstDestCtxCfg->u32Idx] != pstDmaContain->pDestDevContain)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, CtxId:%ld DmaId:%ld, DestContain Not Match %p != %p\n", __FUNCTION__, 3104,
                     pstDispCtxCfg->u32Idx, pstDmaContain->u32DmaId,
                     pstDestCtxCfg->pstCtxContain->pstDevContain[pstDestCtxCfg->u32Idx],
                     pstDmaContain->pDestDevContain);
        }
        else
        {
            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, CtxId:%ld, DmaId:%ld, SrcDevId:%ld, DestDevId:%ld\n", __FUNCTION__,
                     3112, pstDispCtxCfg->u32Idx, pstDmaContain->u32DmaId,
                     ((DrvDispCtxDeviceContain_t *)pstDmaContain->pSrcDevContain)->u32DevId,
                     ((DrvDispCtxDeviceContain_t *)pstDmaContain->pDestDevContain)->u32DevId);
        }
    }
    else
    {
        DISP_ERR("%s %d, NULL Ctx, SrcCtx:%p, DestCtx:%p \n", __FUNCTION__, 3122, pstSrcCtxCfg, pstDestCtxCfg);
    }

    return enRet;
}

void _HalDispIfSetDmaUnBind(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;

    HalDispDmaIfUnBind(pCtx);

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];

    pstDmaContain->pDestDevContain = NULL;
    pstDmaContain->pSrcDevContain  = NULL;
}

HalDispQueryRet_e _HalDispIfGetInfoDmaAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *    pstDispCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;
    HalDispDmaAttrConfig_t *pstDmaAttrCfg = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
    pstDmaAttrCfg = (HalDispDmaAttrConfig_t *)pCfg;

    if (pstDmaContain->pDestDevContain == NULL || pstDmaContain->pSrcDevContain == NULL)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, DevContain NULL, SrcDevContain:%p, DestDevContain:%p \n", __FUNCTION__, 3158,
                 pstDmaContain->pSrcDevContain, pstDmaContain->pDestDevContain);
    }
    else
    {
        memcpy(&pstDmaContain->stInputCfg, &pstDmaAttrCfg->stInputCfg, sizeof(HalDispDmaInputConfig_t));
        memcpy(&pstDmaContain->stOutputCfg, &pstDmaAttrCfg->stOutputCfg, sizeof(HalDispDmaOutputConfig_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL,
                 "%s %d, SrcDevId:%ld, DestDevId:%ld, In(%s %s %s, %d %d) Out(%s %s %s %s %d %d)\n", __FUNCTION__,
                 3167, ((DrvDispCtxDeviceContain_t *)pstDmaContain->pSrcDevContain)->u32DevId,
                 ((DrvDispCtxDeviceContain_t *)pstDmaContain->pDestDevContain)->u32DevId,
                 PARSING_HAL_DMA_INPUT_TYPE(pstDmaContain->stInputCfg.eType),
                 PARSING_HAL_DMA_PIXEL_FMT(pstDmaContain->stInputCfg.ePixelFormat),
                 PARSING_HAL_COMPRESS_MD(pstDmaContain->stInputCfg.eCompressMode), pstDmaContain->stInputCfg.u16Width,
                 pstDmaContain->stInputCfg.u16Height, PARSING_HAL_DMA_ACCESS_TYPE(pstDmaContain->stOutputCfg.eAccessType),
                 PARSING_HAL_DMA_OUTPUT_MODE(pstDmaContain->stOutputCfg.eMode),
                 PARSING_HAL_DMA_PIXEL_FMT(pstDmaContain->stOutputCfg.ePixelFormat),
                 PARSING_HAL_COMPRESS_MD(pstDmaContain->stOutputCfg.eCompressMode),
                 pstDmaContain->stOutputCfg.u16Width, pstDmaContain->stOutputCfg.u16Height);
    }
    return enRet;
}

void _HalDispIfSetDmaAttr(void *pCtx, void *pCfg)
{
    HalDispDmaIfSetAttr(pCtx);
}

HalDispQueryRet_e _HalDispIfGetInfoDmaBufferAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e             enRet               = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *          pstDispCtxCfg       = NULL;
    DrvDispCtxDmaContain_t *      pstDmaContain       = NULL;
    HalDispDmaBufferAttrConfig_t *pstDmaBufferAttrCfg = NULL;

    pstDispCtxCfg       = (DrvDispCtxConfig_t *)pCtx;
    pstDmaContain       = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
    pstDmaBufferAttrCfg = (HalDispDmaBufferAttrConfig_t *)pCfg;

    if (pstDmaContain->pDestDevContain == NULL || pstDmaContain->pSrcDevContain == NULL)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, DevContain NULL, SrcDevContain:%p, DestDevContain:%p \n", __FUNCTION__, 3203,
                 pstDmaContain->pSrcDevContain, pstDmaContain->pDestDevContain);
    }
    else
    {
        memcpy(&pstDmaContain->stBufferAttrCfg, pstDmaBufferAttrCfg, sizeof(HalDispDmaBufferAttrConfig_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL,
                 "%s %d, En:%d, PhyAddr(%llx %llx %llx) Stride(%ld %ld %ld), RingBuffHeight:%d, RingStartLine:%d, "
                 "FrameIdx:%d\n",
                 __FUNCTION__, 3211, pstDmaContain->stBufferAttrCfg.bEn, pstDmaContain->stBufferAttrCfg.u64PhyAddr[0],
                 pstDmaContain->stBufferAttrCfg.u64PhyAddr[1], pstDmaContain->stBufferAttrCfg.u64PhyAddr[2],
                 pstDmaContain->stBufferAttrCfg.u32Stride[0], pstDmaContain->stBufferAttrCfg.u32Stride[1],
                 pstDmaContain->stBufferAttrCfg.u32Stride[2], pstDmaContain->stBufferAttrCfg.u16RingBuffHeight,
                 pstDmaContain->stBufferAttrCfg.u16RingStartLine, pstDmaContain->stBufferAttrCfg.u16FrameIdx);
    }

    return enRet;
}

void _HalDispIfSetDmaBufferAttr(void *pCtx, void *pCfg)
{
    HalDispDmaIfSetBufferAttr(pCtx);
}

__inline HalDispQueryRet_e _HalDispIfGetInfoHwInfoConfig(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e      enRet        = E_HAL_DISP_QUERY_RET_OK;
    HalDispHwInfoConfig_t *pstHwInfoCfg = (HalDispHwInfoConfig_t *)pCfg;

    if (pstHwInfoCfg->eType == E_HAL_DISP_HW_INFO_DEVICE)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_DEVICE_MAX;
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_HW_INFO_VIDEOLAYER)
    {
        pstHwInfoCfg->u32Count = HAL_DISP_VIDLAYER_MAX;
    }
    else if (pstHwInfoCfg->eType == E_HAL_DISP_HW_INFO_INPUTPORT)
    {
        if (pstHwInfoCfg->u32Id >= HAL_DISP_VIDLAYER_MAX)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, VidLayerId:%ld, is out of range\n", __FUNCTION__, 3247, pstHwInfoCfg->u32Id);
        }
        else
        {
            if (pstHwInfoCfg->u32Id == HAL_DISP_VIDLAYER_ID_0 || pstHwInfoCfg->u32Id == HAL_DISP_VIDLAYER_ID_2)
            {
                pstHwInfoCfg->u32Count = HAL_DISP_MOPG_GWIN_NUM;
            }
            else
            {
                pstHwInfoCfg->u32Count = HAL_DISP_MOPS_GWIN_NUM;
            }
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Unknown Type:%d\n", __FUNCTION__, 3266, pstHwInfoCfg->eType);
    }
    return enRet;
}

void _HalDispIfSetHwInfoConfig(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoClkInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    HalDispClkInitConfig_t *pstClkInitCfg = (HalDispClkInitConfig_t *)pCfg;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, ClkInit:%d\n", __FUNCTION__, 3280, pstClkInitCfg->bEn);
    return enRet;
}

void _HalDispIfSetClkInit(void *pCtx, void *pCfg)
{
    HalDispClkInitConfig_t *pstClkInitCfg = (HalDispClkInitConfig_t *)pCfg;

    HalDispClkInit(pstClkInitCfg->bEn);
}

__inline HalDispQueryRet_e _HalDispIfGetInfoCmdqInf(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e       enRet         = E_HAL_DISP_QUERY_RET_OK;
    HalDispCmdqInfConfig_t *pstCmdqInfCfg = (HalDispCmdqInfConfig_t *)pCfg;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevId:%ld, CmdqInf:%p\n", __FUNCTION__, 3296, pstCmdqInfCfg->u32DevId,
             pstCmdqInfCfg->pCmdqInf);
    return enRet;
}

void _HalDispIfSetCmdqInf(void *pCtx, void *pCfg)
{
    HalDispCmdqInfConfig_t *pstCmdqInfCfg = (HalDispCmdqInfConfig_t *)pCfg;

    if (pstCmdqInfCfg->pCmdqInf)
    {
        HalDispUtilitySetCmdqInf(pstCmdqInfCfg->pCmdqInf, pstCmdqInfCfg->u32DevId);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoInterCfgSet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e        enRet       = E_HAL_DISP_QUERY_RET_OK;
    HalDispInternalConfig_t *pstInterCfg = NULL;
    DrvDispCtxConfig_t *     pstDispCtx  = NULL;

    pstDispCtx  = (DrvDispCtxConfig_t *)pCtx;
    pstInterCfg = (HalDispInternalConfig_t *)pCfg;

    if (pstInterCfg->eType & E_HAL_DISP_INTER_CFG_BOOTLOGO)
    {
        gstInterCfg[pstDispCtx->u32Idx].bBootlogoEn = pstInterCfg->bBootlogoEn;
        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevId:%ld BootLogo En:%d\n", __FUNCTION__, 3324, pstDispCtx->u32Idx,
                 gstInterCfg[pstDispCtx->u32Idx].bBootlogoEn);
    }

    if (pstInterCfg->eType & E_HAL_DISP_INTER_CFG_COLORID)
    {
        gstInterCfg[pstDispCtx->u32Idx].u8ColorId = pstInterCfg->u8ColorId < 2 ? pstInterCfg->u8ColorId : 0;
        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevId:%ld, ColorID:%d\n", __FUNCTION__, 3333, pstDispCtx->u32Idx,
                 gstInterCfg[pstDispCtx->u32Idx].u8ColorId);
    }

    if (pstInterCfg->eType & E_HAL_DISP_INTER_CFG_GOPBLENDID)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support GOP Blend ID\n", __FUNCTION__, 3342);
    }

    if (enRet == E_HAL_DISP_QUERY_RET_OK)
    {
        gstInterCfg[pstDispCtx->u32Idx].eType |= pstInterCfg->eType;
    }
    return enRet;
}

void _HalDispIfSetInterCfgSet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoInterCfgGet(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *     pstDispCtxCfg = NULL;
    HalDispQueryRet_e        enRet         = E_HAL_DISP_QUERY_RET_OK;
    HalDispInternalConfig_t *pstInterCfg   = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInterCfg   = (HalDispInternalConfig_t *)pCfg;

    memcpy(pstInterCfg, &gstInterCfg[pstDispCtxCfg->u32Idx], sizeof(HalDispInternalConfig_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, DevId:%ld, Type:%x, BootLogo:%d, ColorID:%d, GopBlendId:%d\n", __FUNCTION__,
             3368, pstDispCtxCfg->u32Idx, pstInterCfg->eType, pstInterCfg->bBootlogoEn, pstInterCfg->u8ColorId,
             pstInterCfg->u8GopBlendId);
    return enRet;
}

void _HalDispIfSetInterCfgGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParamGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet            = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg    = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispVgaParam_t *        pstVgaParm       = NULL;

    pstDispCtxCfg    = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstVgaParm       = (HalDispVgaParam_t *)pCfg;

    memcpy(pstVgaParm, &pstDeviceContain->stVgaParam, sizeof(HalDispVgaParam_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Gain:%ld Sharp:%ld\n",
             __FUNCTION__, 3393, PARSING_HAL_CSC_MATRIX(pstVgaParm->stCsc.eCscMatrix), pstVgaParm->stCsc.u32Luma,
             pstVgaParm->stCsc.u32Contrast, pstVgaParm->stCsc.u32Hue, pstVgaParm->stCsc.u32Saturation,
             pstVgaParm->u32Gain, pstVgaParm->u32Sharpness);

    return enRet;
}

void _HalDispIfSetDeviceVgaParamGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParamGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet            = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg    = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispHdmiParam_t *       pstHdmiParm      = NULL;

    pstDispCtxCfg    = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHdmiParm      = (HalDispHdmiParam_t *)pCfg;

    memcpy(pstHdmiParm, &pstDeviceContain->stHdmiParam, sizeof(HalDispHdmiParam_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrsat:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
             __FUNCTION__, 3420, PARSING_HAL_CSC_MATRIX(pstHdmiParm->stCsc.eCscMatrix), pstHdmiParm->stCsc.u32Luma,
             pstHdmiParm->stCsc.u32Contrast, pstHdmiParm->stCsc.u32Hue, pstHdmiParm->stCsc.u32Saturation,
             pstHdmiParm->u32Sharpness);

    return enRet;
}

void _HalDispIfSetDeviceHdmiParamGet(void *pCtx, void *pCfg)
{
}

__inline HalDispQueryRet_e _HalDispIfGetInfoDeviceLcdParamGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e          enRet            = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *       pstDispCtxCfg    = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispLcdParam_t *        pstLcdParm       = NULL;

    pstDispCtxCfg    = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstLcdParm       = (HalDispLcdParam_t *)pCfg;

    memcpy(pstLcdParm, &pstDeviceContain->stLcdParam, sizeof(HalDispLcdParam_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
             __FUNCTION__, 3448, PARSING_HAL_CSC_MATRIX(pstLcdParm->stCsc.eCscMatrix), pstLcdParm->stCsc.u32Luma,
             pstLcdParm->stCsc.u32Contrast, pstLcdParm->stCsc.u32Hue, pstLcdParm->stCsc.u32Saturation,
             pstLcdParm->u32Sharpness);

    return enRet;
}

void _HalDispIfSetDeviceLcdParamGet(void *pCtx, void *pCfg)
{
}

unsigned char _HalDispIfGetCallBack(DrvDispCtxConfig_t *pstDispCfg, HalDispQueryConfig_t *pstQueryCfg)
{
    pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_OK;
    pstQueryCfg->stOutCfg.pSetFunc   = NULL;

    if (pstQueryCfg->stInCfg.u32CfgSize != gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Query:%s, Size %ld != %d\n", __FUNCTION__, 3474,
                 PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType), pstQueryCfg->stInCfg.u32CfgSize,
                 gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;

        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            DISP_ERR("%s %d, Query:%s, SetFunc Empty\n", __FUNCTION__, 3487,
                     PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType));
        }
        else
        {
            pstQueryCfg->stOutCfg.enQueryRet =
                gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstDispCfg, pstQueryCfg->stInCfg.pInCfg);
        }
    }

    return 1;
}

unsigned char HalDispIfInit(void)
{
    void *pNull;

    if (gbDispHwIfInit == 0)
    {
        memset(gpDispCbTbl, 0, sizeof(HalDispQueryCallBackFunc_t) * E_HAL_DISP_QUERY_MAX);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].pGetInfoFunc = _HalDispIfGetInfoDeviceInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].pSetFunc     = _HalDispIfSetDeviceInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DEINIT].pGetInfoFunc = _HalDispIfGetInfoDeviceDeInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DEINIT].pSetFunc     = _HalDispIfSetDeviceDeInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DEINIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].pGetInfoFunc = _HalDispIfGetInfoDeviceEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].pSetFunc     = _HalDispIfSetDeviceEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].u16CfgSize   = sizeof(unsigned char);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].pGetInfoFunc = _HalDispIfGetInfoDeviceAttach;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].pSetFunc     = _HalDispIfSetDeviceAttach;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].u16CfgSize   = sizeof(pNull);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].pGetInfoFunc = _HalDispIfGetInfoDeviceDetach;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].pSetFunc     = _HalDispIfSetDeviceDetach;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].u16CfgSize   = sizeof(pNull);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].pGetInfoFunc = _HalDispIfGetInfoDeviceBackGroundColor;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].pSetFunc     = _HalDispIfSetDeviceBackGroundColor;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].u16CfgSize   = sizeof(long unsigned int);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].pGetInfoFunc = _HalDispIfGetInfoDeviceInterface;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].pSetFunc     = _HalDispIfSetDeviceInterface;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].u16CfgSize   = sizeof(long unsigned int);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].pGetInfoFunc = _HalDispIfGetInfoDeviceOutputTiming;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].pSetFunc     = _HalDispIfSetDeviceOutputTiming;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].u16CfgSize   = sizeof(HalDispDeviceTimingInfo_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceVgaParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].pSetFunc     = _HalDispIfSetDeviceVgaParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].u16CfgSize   = sizeof(HalDispVgaParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceCvbsParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].pSetFunc     = _HalDispIfSetDeviceCvbsParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].u16CfgSize   = sizeof(HalDispCvbsParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].pGetInfoFunc = _HalDispIfGetInfoDeviceColorTemp;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].pSetFunc     = _HalDispIfSetDeviceColorTemp;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].u16CfgSize   = sizeof(HalDispColorTemp_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceHdmiParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].pSetFunc     = _HalDispIfSetDeviceHdmiParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].u16CfgSize   = sizeof(HalDispHdmiParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceLcdParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].pSetFunc     = _HalDispIfSetDeviceLcdParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].u16CfgSize   = sizeof(HalDispLcdParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceGammaParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].pSetFunc     = _HalDispIfSetDeviceGammaParam;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].u16CfgSize   = sizeof(HalDispGammaParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].pGetInfoFunc = _HalDispIfGetInfoDevicTimeZone;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].pSetFunc     = _HalDispIfSetDeviceTimeZone;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].u16CfgSize   = sizeof(HalDispTimeZone_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].pGetInfoFunc = _HalDispIfGetInfoDevicTimeZoneConfig;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].pSetFunc     = _HalDispIfSetDeviceTimeZoneConfig;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].u16CfgSize   = sizeof(HalDispTimeZoneConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].pGetInfoFunc = _HalDispIfGetInfoDevicDisplayInfo;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].pSetFunc     = _HalDispIfSetDeviceDisplayInfo;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].u16CfgSize   = sizeof(HalDispDisplayInfo_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].pGetInfoFunc = _HalDispIfGetInfoVidLayerInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].pSetFunc     = _HalDispIfSetVidLayerInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].pGetInfoFunc = _HalDispIfGetInfoVidLayerEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].pSetFunc     = _HalDispIfSetVidLayerEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].u16CfgSize   = sizeof(unsigned char);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].pGetInfoFunc = _HalDispIfGetInfoVidLayerBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].pSetFunc     = _HalDispIfSetVidLayerBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].u16CfgSize   = sizeof(pNull);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].pGetInfoFunc = _HalDispIfGetInfoVidLayerUnBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].pSetFunc     = _HalDispIfSetVidLayerUnBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].u16CfgSize   = sizeof(pNull);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].pGetInfoFunc = _HalDispIfGetInfoVidLayerAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].pSetFunc     = _HalDispIfSetVidLayerAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].u16CfgSize   = sizeof(HalDispVideoLayerAttr_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].pGetInfoFunc = _HalDispIfGetInfoVidLayerCompress;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].pSetFunc     = _HalDispIfSetVidLayerComporess;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].u16CfgSize   = sizeof(HalDispVideoLayerCompressAttr_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].pGetInfoFunc = _HalDispIfGetInfoVidLayerPriority;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].pSetFunc     = _HalDispIfSetVidLayerPriority;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].u16CfgSize   = sizeof(long unsigned int);

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].pGetInfoFunc = _HalDispIfGetInfoVidLayerBufferFire;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].pSetFunc     = _HalDispIfSetVidLayerBufferFire;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].pGetInfoFunc = _HalDispIfGetInfoVidLayerCheckFire;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].pSetFunc     = _HalDispIfSetVidLayerCheckFire;
        gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].pGetInfoFunc = _HalDispIfGetInfoInputPortInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].pSetFunc     = _HalDispIfSetInputPortInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].pGetInfoFunc = _HalDispIfGetInfoInputPortEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].pSetFunc     = _HalDispIfSetInputPortEnable;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].u16CfgSize   = sizeof(unsigned char);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].pGetInfoFunc = _HalDispIfGetInfoInputPortAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].pSetFunc     = _HalDispIfSetInputPortAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].u16CfgSize   = sizeof(HalDispInputPortAttr_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].pGetInfoFunc = _HalDispIfGetInfoInputPortShow;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].pSetFunc     = _HalDispIfSetInputPortShow;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].pGetInfoFunc = _HalDispIfGetInfoInputPortHide;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].pSetFunc     = _HalDispIfSetInputPortHide;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].pGetInfoFunc = _HalDispIfGetInfoInputPortBegin;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].pSetFunc     = _HalDispIfSetInputPortBegin;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].pGetInfoFunc = _HalDispIfGetInfoInputPortEnd;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].pSetFunc     = _HalDispIfSetInputPortEnd;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].pGetInfoFunc = _HalDispIfGetInfoInputPortFlip;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].pSetFunc     = _HalDispIfSetInputPortFlip;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].u16CfgSize   = sizeof(HalDispVideoFrameData_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].pGetInfoFunc = _HalDispIfGetInfoInputPortRotate;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].pSetFunc     = _HalDispIfSetInputPortRotate;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].u16CfgSize   = sizeof(HalDispInputPortRotate_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].pGetInfoFunc = _HalDispIfGetInfoInputPortCrop;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].pSetFunc     = _HalDispIfSetInputPortCrop;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].u16CfgSize   = sizeof(HalDispVidWinRect_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_RING_BUFF_ATTR].pGetInfoFunc = _HalDispIfGetInfoInputPortRingBuffAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_RING_BUFF_ATTR].pSetFunc     = _HalDispIfSetInputPortRingBuffAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_RING_BUFF_ATTR].u16CfgSize   = sizeof(HalDispRingBuffAttr_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_IMIADDR].pGetInfoFunc = _HalDispIfGetInfoImiStartAddr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_IMIADDR].pSetFunc     = _HalDispIfSetImiStartAddr;
        gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_IMIADDR].u16CfgSize   = sizeof(long unsigned int);

        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].pGetInfoFunc = _HalDispIfGetInfoClkSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].pSetFunc     = _HalDispIfSetClkSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].u16CfgSize   = sizeof(HalDispClkConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].pGetInfoFunc = _HalDispIfGetInfoClkGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].pSetFunc     = _HalDispIfSetClkGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].u16CfgSize   = sizeof(HalDispClkConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].pGetInfoFunc = _HalDispIfGetInfoPqSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].pSetFunc     = _HalDispIfSetPqSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].u16CfgSize   = sizeof(HalDispPqConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].pGetInfoFunc = _HalDispIfGetInfoPqGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].pSetFunc     = _HalDispIfSetPqGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].u16CfgSize   = sizeof(HalDispPqConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].pGetInfoFunc = _HalDispIfGetInfoDrvTurningSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].pSetFunc     = _HalDispIfSetDrvTurningSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].u16CfgSize   = sizeof(HalDispDrvTurningConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].pGetInfoFunc = _HalDispIfGetInfoDrvTurningGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].pSetFunc     = _HalDispIfSetDrvTurningGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].u16CfgSize   = sizeof(HalDispDrvTurningConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DBGMG_GET].pGetInfoFunc = _HalDispIfGetInfoDbgmgGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DBGMG_GET].pSetFunc     = _HalDispIfSetDbgmgGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DBGMG_GET].u16CfgSize   = sizeof(HalDispDbgmgConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_REG_ACCESS].pGetInfoFunc = _HalDispIfGetInfoRegAccess;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_ACCESS].pSetFunc     = _HalDispIfSetRegAccess;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_ACCESS].u16CfgSize   = sizeof(HalDispRegAccessConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_REG_FLIP].pGetInfoFunc = _HalDispIfGetInfoRegFlip;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_FLIP].pSetFunc     = _HalDispIfSetRegFlip;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_FLIP].u16CfgSize   = sizeof(HalDispRegFlipConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_REG_WAITDONE].pGetInfoFunc = _HalDispIfGetInfoRegWaitDone;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_WAITDONE].pSetFunc     = _HalDispIfSetRegWaitDone;
        gpDispCbTbl[E_HAL_DISP_QUERY_REG_WAITDONE].u16CfgSize   = sizeof(HalDispRegWaitDoneConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_INIT].pGetInfoFunc = _HalDispIfGetInfoDmaInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_INIT].pSetFunc     = _HalDispIfSetDmaInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_INIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_DEINIT].pGetInfoFunc = _HalDispIfGetInfoDmaDeInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_DEINIT].pSetFunc     = _HalDispIfSetDmaDeInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_DEINIT].u16CfgSize   = 0;

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BIND].pGetInfoFunc = _HalDispIfGetInfoDmaBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BIND].pSetFunc     = _HalDispIfSetDmaBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BIND].u16CfgSize   = sizeof(HalDispDmaBindConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_UNBIND].pGetInfoFunc = _HalDispIfGetInfoDmaUnBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_UNBIND].pSetFunc     = _HalDispIfSetDmaUnBind;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_UNBIND].u16CfgSize   = sizeof(HalDispDmaBindConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_ATTR].pGetInfoFunc = _HalDispIfGetInfoDmaAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_ATTR].pSetFunc     = _HalDispIfSetDmaAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_ATTR].u16CfgSize   = sizeof(HalDispDmaAttrConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BUFFERATTR].pGetInfoFunc = _HalDispIfGetInfoDmaBufferAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BUFFERATTR].pSetFunc     = _HalDispIfSetDmaBufferAttr;
        gpDispCbTbl[E_HAL_DISP_QUERY_DMA_BUFFERATTR].u16CfgSize   = sizeof(HalDispDmaBufferAttrConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_HW_INFO].pGetInfoFunc = _HalDispIfGetInfoHwInfoConfig;
        gpDispCbTbl[E_HAL_DISP_QUERY_HW_INFO].pSetFunc     = _HalDispIfSetHwInfoConfig;
        gpDispCbTbl[E_HAL_DISP_QUERY_HW_INFO].u16CfgSize   = sizeof(HalDispHwInfoConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_INIT].pGetInfoFunc = _HalDispIfGetInfoClkInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_INIT].pSetFunc     = _HalDispIfSetClkInit;
        gpDispCbTbl[E_HAL_DISP_QUERY_CLK_INIT].u16CfgSize   = sizeof(HalDispClkInitConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_CMDQINF].pGetInfoFunc = _HalDispIfGetInfoCmdqInf;
        gpDispCbTbl[E_HAL_DISP_QUERY_CMDQINF].pSetFunc     = _HalDispIfSetCmdqInf;
        gpDispCbTbl[E_HAL_DISP_QUERY_CMDQINF].u16CfgSize   = sizeof(HalDispCmdqInfConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].pGetInfoFunc = _HalDispIfGetInfoInterCfgSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].pSetFunc     = _HalDispIfSetInterCfgSet;
        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].u16CfgSize   = sizeof(HalDispInternalConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].pGetInfoFunc = _HalDispIfGetInfoInterCfgGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].pSetFunc     = _HalDispIfSetInterCfgGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].u16CfgSize   = sizeof(HalDispInternalConfig_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM_GET].pGetInfoFunc = _HalDispIfGetInfoDeviceVgaParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM_GET].pSetFunc     = _HalDispIfSetDeviceVgaParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM_GET].u16CfgSize   = sizeof(HalDispVgaParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM_GET].pGetInfoFunc = _HalDispIfGetInfoDeviceHdmiParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM_GET].pSetFunc     = _HalDispIfSetDeviceHdmiParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM_GET].u16CfgSize   = sizeof(HalDispHdmiParam_t);

        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM_GET].pGetInfoFunc = _HalDispIfGetInfoDeviceLcdParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM_GET].pSetFunc     = _HalDispIfSetDeviceLcdParamGet;
        gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM_GET].u16CfgSize   = sizeof(HalDispLcdParam_t);

        gbDispHwIfInit = 1;
    }

    return 1;
}

unsigned char HalDispIfDeInit(void)
{
    if (gbDispHwIfInit == 0)
    {
        DISP_ERR("%s %d, HalIf not init\n", __FUNCTION__, 3775);
        return 0;
    }
    gbDispHwIfInit = 0;
    memset(gpDispCbTbl, 0, sizeof(HalDispQueryCallBackFunc_t) * E_HAL_DISP_QUERY_MAX);

    HalDispMopIfInputPortDeinit();

    return 1;
}

unsigned char HalDispIfQuery(void *pCtx, void *pCfg)
{
    unsigned char bRet = 1;

    if (pCtx == NULL)
    {
        DISP_ERR("%s %d, Input Ctx is Empty\n", __FUNCTION__, 3792);
        bRet = 0;
    }
    else if (pCfg == NULL)
    {
        DISP_ERR("%s %d, Input Cfg is Empty\n", __FUNCTION__, 3797);
        bRet = 0;
    }
    else
    {
        bRet = _HalDispIfGetCallBack((DrvDispCtxConfig_t *)pCtx, (HalDispQueryConfig_t *)pCfg);
    }

    return bRet;
}
