#include "../../pub/disp_debug.h"
#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../pub/hal_disp_irq.h"
#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../inc/hal_disp_util.h"
#include "../../../../common/mhal_common.h"

typedef struct
{
    HalDispQueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    short unsigned int u16CfgSize;
} HalDispQueryCallBackFunc_t;

HalDispTimeZoneType_e __HalDispIfGetTimeZoneType(DrvDispCtxConfig_t *pstDispCtxCfg);
void __HalDispIfGetVPeriod(HalDispDeviceTimingConfig_t *pstDevTimingCfg, HalDispTimeZoneConfig_t *pstTimeZoneCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceInit(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceInit(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceDeInit(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceDeInit(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceEnable(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceEnable(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceAttach(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceAttach(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceDetach(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceDetach(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceBackGroundColor(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceBackGroundColor(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceInterface(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceInterface(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceOutpuTiming(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceOutputTiming(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParam(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceVgaParam(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParam(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceHdmiParam(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDeviceCvbsParam(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceCvbsParam(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZone(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceTimeZone(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZoneConfig(void *pCtx, void *pCfg);
void _HalDispIfSetDeviceTimeZoneConfig(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerInit(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerInit(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerEnable(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerEnable(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerBind(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerBind(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerUnBind(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerUnBind(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerAttr(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerAttr(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerCompress(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerComporess(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerPriority(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerPriority(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerBufferFire(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerBufferFire(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoVidLayerCheckFire(void *pCtx, void *pCfg);
void _HalDispIfSetVidLayerCheckFire(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortInit(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortInit(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortAttr(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortShow(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortShow(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortHide(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortHide(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortBegin(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortBegin(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortEnd(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortEnd(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortFlip(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortFlip(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoRegAccess(void *pCtx, void *pCfg);
void _HalDispIfSetRegAccess(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortRotate(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortRotate(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoInputPortCrop(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortCrop(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoClkSet(void *pCtx, void *pCfg);
void _HalDispIfSetClkSet(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoClkGet(void *pCtx, void *pCfg);
void _HalDispIfSetClkGet(void *pCtx, void *pCfg);
unsigned char _HalDispIfGetCallBack(DrvDispCtxConfig_t *pstDispCfg, HalDispQueryConfig_t *pstQueryCfg);
unsigned char HalDispIfInit(void);
unsigned char HalDispIfDeInit(void);
unsigned char HalDispIfQuery(void *pCtx, void *pCfg);
#define _HAL_DISP_IF_C_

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

#define HAL_DISP_VIDLAYER_ID_0 0
#define HAL_DISP_VIDLAYER_ID_1 1
#define HAL_DISP_VIDLAYER_ID_2 2
#define HAL_DISP_VIDLAYER_ID_3 3

#define HAL_DISP_MOPG_GWIN_NUM 16
#define HAL_DISP_MOPS_GWIN_NUM 1

#define HAL_DISP_COLOR_CSC_ID 1

#define HAL_DISP_CLK_NUM 1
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

unsigned char gbDispHwIfInit;
HalDispQueryCallBackFunc_t gpDispCbTbl[53];

HalDispTimeZoneType_e __HalDispIfGetTimeZoneType(DrvDispCtxConfig_t *pstDispCtxCfg)
{
    DrvDispCtxDeviceContain_t *  pstDeviceContain = NULL;
    HalDispIrqTimeZoneStatus_t   stTimeZoneStatus;
    HalDispTimeZoneType_e        enTimeZoneType;
    HalDispDeviceTimingConfig_t *pstTimeCfg;
    u64                          u64TimeDiff, u64PeriodTime;
    HalDispIrqIoctlConfig_t      stIrqIoctlCfg;

    stIrqIoctlCfg.enIoctlType = E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS;
    stIrqIoctlCfg.enIrqType   = E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE | E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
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
    else if (stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE || stTimeZoneStatus.u32IrqFlags == (E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE | E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE))
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp()
        - stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE];
        u64PeriodTime = pstTimeCfg->u32VActivePeriod;
        enTimeZoneType = (u64TimeDiff > u64PeriodTime) ? E_HAL_DISP_TIMEZONE_FRONTPORCH : E_HAL_DISP_TIMEZONE_ACTIVE;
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
    DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, "%s %d, IrqFlag=%lx Zone:%-12s T(%5lld, %5lld), (%10lld %10lld %10lld)\n", __FUNCTION__, 107, stTimeZoneStatus.u32IrqFlags, PARSING_HAL_TIMEZONE(enTimeZoneType), u64PeriodTime, u64TimeDiff, stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE], stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE], stTimeZoneStatus.u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE]);
    return enTimeZoneType;
}

void __HalDispIfGetVPeriod(HalDispDeviceTimingConfig_t *pstDevTimingCfg, HalDispTimeZoneConfig_t *pstTimeZoneCfg)
{
    u16 uVar2;
    u32 uVar5;
    u32 uVar6;

    uVar5 = ((u32)(1000000) / (u32)(pstDevTimingCfg->u16Fps));
    uVar2 = pstTimeZoneCfg->u16InvalidArea[1];
    uVar6 = ((u32)(uVar5 * pstDevTimingCfg->u16VsyncWidth) / (u32)((pstDevTimingCfg->u16Vtotal)));
    pstDevTimingCfg->u32VSyncPeriod = (uVar6 * (100 - uVar2)) / 100;
    uVar2 = pstTimeZoneCfg->u16InvalidArea[2];
    uVar6 = ((u32)(uVar5 * pstDevTimingCfg->u16VsyncBackPorch) / (u32)((pstDevTimingCfg->u16Vtotal)));
    pstDevTimingCfg->u32VBackPorchPeriod = (uVar6 * (100 - uVar2)) / 100;
    uVar2 = pstTimeZoneCfg->u16InvalidArea[3];
    uVar6 = ((u32)(uVar5 * pstDevTimingCfg->u16Vactive) / (u32)((pstDevTimingCfg->u16Vtotal)));
    pstDevTimingCfg->u32VActivePeriod = ((100 - uVar2) * uVar6) / 100;
    uVar5 = ((u32)(uVar5 * ((((pstDevTimingCfg->u16Vtotal) - pstDevTimingCfg->u16VsyncWidth) - pstDevTimingCfg->u16VsyncBackPorch) - pstDevTimingCfg->u16Vactive & 0xffff)) / (u32)((pstDevTimingCfg->u16Vtotal)));
    pstDevTimingCfg->u32VFrontPorchPeriod = (uVar5 * (100 - pstTimeZoneCfg->u16InvalidArea[4])) / 100;
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInit(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetDeviceInit(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDeviceDeInit(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceDeInit(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceEnable(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceEnable(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceAttach(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceAttach(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceDetach(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceDetach(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceBackGroundColor(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInterface(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceInterface(void *pCtx, void *pCfg)
{
    HalDispSetInterface(*(unsigned long *)pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceOutpuTiming(void *pCtx, void *pCfg)
{
    u32 *puVar1;
    int iVar2;
    u32 *puVar3;
    u32 *puVar4;

    iVar2 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 4);
    puVar1 = (u32 *)(iVar2 + 0x14);
    puVar3 = (u32 *)((int)pCfg + 4);
    do
    {
        puVar4 = puVar3 + 1;
        *puVar1 = *puVar3;
        puVar1 = puVar1 + 1;
        puVar3 = puVar4;
    } while (puVar4 != (u32 *)((int)pCfg + 0x30));
    if (_gu32DispDbgLevel & 0x2)
    {
        CamOsPrintf("\0017%s %d, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d Peroid(%d %d %d %d)\n", __FUNCTION__, 0xe8, *(u16 *)(iVar2 + 0x14), *(u16 *)(iVar2 + 0x16), *(u16 *)(iVar2 + 0x18), *(u16 *)(iVar2 + 0x1a), *(u16 *)(iVar2 + 0x1c), *(u16 *)(iVar2 + 0x1e), *(u16 *)(iVar2 + 0x20), *(u16 *)(iVar2 + 0x22), *(u16 *)(iVar2 + 0x24), *(u16 *)(iVar2 + 0x26), *(u16 *)(iVar2 + 0x28), *(u32 *)(iVar2 + 0x30), *(u32 *)(iVar2 + 0x34), *(u32 *)(iVar2 + 0x38), *(u32 *)(iVar2 + 0x3c));
        return E_HAL_DISP_QUERY_RET_OK;
    }
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetDeviceOutputTiming(void *pCtx, void *pCfg)
{
    unsigned long uVar1;
    char *pcVar2;
    u16 u16Val;
    u16 uVar4;
    int iVar5;

    if (_gu32DispDbgLevel & 0x2)
    {
        uVar1 = HalDispGetInterface();
        iVar5 = *(int *)pCfg;
        if (iVar5 == 0)
        {
            pcVar2 = "PAL";
        }
        else if (iVar5 == 1)
        {
            pcVar2 = "NTSC";
        }
        else if (iVar5 == 2)
        {
            pcVar2 = "960H_PAL";
        }
        else if (iVar5 == 3)
        {
            pcVar2 = "960H_NTSC";
        }
        else if (iVar5 == 4)
        {
            pcVar2 = "1080P24";
        }
        else if (iVar5 == 5)
        {
            pcVar2 = "1080P25";
        }
        else if (iVar5 == 6)
        {
            pcVar2 = "1080P30";
        }
        else if (iVar5 == 7)
        {
            pcVar2 = "720P50";
        }
        else if (iVar5 == 8)
        {
            pcVar2 = "720P60";
        }
        else if (iVar5 == 9)
        {
            pcVar2 = "1080I50";
        }
        else if (iVar5 == 10)
        {
            pcVar2 = "1080I60";
        }
        else if (iVar5 == 0xb)
        {
            pcVar2 = "1080P50";
        }
        else if (iVar5 == 0xc)
        {
            pcVar2 = "1080P60";
        }
        else if (iVar5 == 0xd)
        {
            pcVar2 = "576P50";
        }
        else if (iVar5 == 0xe)
        {
            pcVar2 = "480P60";
        }
        else if (iVar5 == 0xf)
        {
            pcVar2 = "640x480_60";
        }
        else if (iVar5 == 0x10)
        {
            pcVar2 = "800x600_60";
        }
        else if (iVar5 == 0x11)
        {
            pcVar2 = "1024x768_60";
        }
        else if (iVar5 == 0x12)
        {
            pcVar2 = "1280x1024_60";
        }
        else if (iVar5 == 0x13)
        {
            pcVar2 = "1366x768_60";
        }
        else if (iVar5 == 0x14)
        {
            pcVar2 = "1440x900_60";
        }
        else if (iVar5 == 0x15)
        {
            pcVar2 = "1280x800_60";
        }
        else if (iVar5 == 0x16)
        {
            pcVar2 = "1680x1050_60";
        }
        else if (iVar5 == 0x17)
        {
            pcVar2 = "1920x2160_30";
        }
        else if (iVar5 == 0x18)
        {
            pcVar2 = "1600x1200_60";
        }
        else if (iVar5 == 0x19)
        {
            pcVar2 = "1920x1200_60";
        }
        else if (iVar5 == 0x1a)
        {
            pcVar2 = "2560x1440_30";
        }
        else if (iVar5 == 0x1b)
        {
            pcVar2 = "2560x1600_60";
        }
        else if (iVar5 == 0x1c)
        {
            pcVar2 = "3840x2160_30";
        }
        else if (iVar5 != 0x1d)
        {
            pcVar2 = "USER";
            if (iVar5 != 0x1e)
                pcVar2 = "UNKNOWN";
        }
        else
            pcVar2 = "3840x2160_60";
        CamOsPrintf("\0017%s %d, Interface:%x, TimingId:%s\n", __FUNCTION__, 0x102, uVar1, pcVar2);
    }
    uVar1 = HalDispGetInterface();
    if (uVar1 & 0x40000)
    {
        if (_gu32DispDbgLevel & 0x2)
            CamOsPrintf("\0017%s %d, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d\n", __FUNCTION__, 0x108, *(u16 *)((int)pCfg + 4), *(u16 *)((int)pCfg + 6), *(u16 *)((int)pCfg + 8), *(u16 *)((int)pCfg + 10), *(u16 *)((int)pCfg + 0xc), *(u16 *)((int)pCfg + 0xe), *(u16 *)((int)pCfg + 0x10), *(u16 *)((int)pCfg + 0x12), *(u16 *)((int)pCfg + 0x14), *(u16 *)((int)pCfg + 0x16));
        uVar4 = *(u16 *)((int)pCfg + 0x12);
        u16Val = ((uVar4 != 0) ? uVar4 - *(short *)((int)pCfg + 0xe) : *(short *)((int)pCfg + 0x16) - *(short *)((int)pCfg + 0xe)) - *(short *)((int)pCfg + 0x10);
        HalDispSetVSyncSt(u16Val);
        HalDispSetVSyncEnd((*(short *)((int)pCfg + 0xe) + u16Val) - 1);
        HalDispSetVfdeSt(uVar4);
        HalDispSetVfdeEnd((*(short *)((int)pCfg + 0x14) + uVar4) - 1);
        HalDispSetVdeSt(uVar4);
        HalDispSetVdeEnd((*(short *)((int)pCfg + 0x14) + uVar4) - 1);
        HalDispSetVtt(*(short *)((int)pCfg + 0x16) - 1);
        HalDispSetHSyncSt(0);
        HalDispSetHSyncEnd(*(short *)((int)pCfg + 4) * 2 - 1);
        uVar4 = (*(u16 *)((int)pCfg + 0xc) - *(u16 *)((int)pCfg + 10)) * 2;
        HalDispSetHfdeSt(uVar4);
        HalDispSetHfdeEnd(*(u16 *)((int)pCfg + 0xc) * 2 - 1);
        HalDispSetHdeSt(uVar4);
        HalDispSetHdeEnd(*(u16 *)((int)pCfg + 0xc) * 2 - 1);
        HalDispSetHtt(*(u16 *)((int)pCfg + 0xc) * 2 - 1);
        HalDispResetOdclk(1);
        HalDispResetOdclk(0);
        return;
    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceVgaParam(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceHdmiParam(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceCvbsParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceCvbsParam(void *pCtx, void *pCfg)
{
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
    DrvDispCtxConfig_t *pstDispCtx = pCtx;
    HalDispTimeZoneConfig_t *pstCfg = pCfg;
    u8 *pDevCtx = *(u8 **)((int)pstDispCtx->pstCtxContain + pstDispCtx->u32Idx * 4 + 4);
    HalDispTimeZoneConfig_t *pstZone = (HalDispTimeZoneConfig_t *)(pDevCtx + 0xac);
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    u16 *pu16Area = pCfg;
    int i;

    for (i = 0; i < 5; i++)
    {
        if (pu16Area[i] > 100)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            CamOsPrintf("\x1b[1;31m%s %d, The data is out of Range\n\x1b[m", __FUNCTION__, 0x17b);
            break;
        }
    }
    if (i == 5)
    {
        *pstZone = *pstCfg;
        __HalDispIfGetVPeriod((HalDispDeviceTimingConfig_t *)(pDevCtx + 0x14), pstZone);
    }
    if (_gu32DispDbgLevel & 2)
        CamOsPrintf("\0017%s %d, InvalidArea(%d %d %d %d %d), Period(%d %d %d %d)\n", __FUNCTION__, 0x187, pu16Area[0], pu16Area[1], pu16Area[2], pu16Area[3], pu16Area[4], *(u32 *)(pDevCtx + 0x30), *(u32 *)(pDevCtx + 0x34), *(u32 *)(pDevCtx + 0x38), *(u32 *)(pDevCtx + 0x3c));
    return enRet;
}

void _HalDispIfSetDeviceTimeZoneConfig(void *pCtx, void *pCfg)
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
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerBind(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerUnBind(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerUnBind(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerAttr(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerAttr(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCompress(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerComporess(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerPriority(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerPriority(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerBufferFire(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerBufferFire(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCheckFire(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetVidLayerCheckFire(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortInit(void *pCtx, void *pCfg)
{
    *(u16 *)(*(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc) + 0x70) = 0;
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInputPortInit(void *pCtx, void *pCfg)
{
    HalDipSetBaseNum(1);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    if ((*(char *)(iVar1 + 8) == 0) && (*(char *)pCfg == 1))
        *(u16 *)(iVar1 + 0x70) = 0;
    *(u8 *)(iVar1 + 8) = *(u8 *)pCfg;
    if (_gu32DispDbgLevel & 0x2)
        CamOsPrintf("\0017%s %d, En:%d\n", __FUNCTION__, 0x224, *(u8 *)pCfg);
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispSetOutPutOnOff(*(u8 *)pCfg);
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    *(u32 *)(iVar1 + 0x48) = *(u32 *)pCfg;
    *(u32 *)(iVar1 + 0x4c) = *(u32 *)((int)pCfg + 4);
    *(u32 *)(iVar1 + 0x50) = *(u32 *)((int)pCfg + 8);
    if (_gu32DispDbgLevel & 0x2)
    {
        CamOsPrintf("\0017%s %d, Disp(%d %d %d %d) Src(%d %d)\n", __FUNCTION__, 0x23f, *(u16 *)pCfg, *(u16 *)((int)pCfg + 2), *(u16 *)((int)pCfg + 4), *(u16 *)((int)pCfg + 6), *(u16 *)((int)pCfg + 8), *(u16 *)((int)pCfg + 10));
        return E_HAL_DISP_QUERY_RET_OK;
    }
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInputPortAttr(void *pCtx, void *pCfg)
{
    HalDispSetOutputWidth(*(u16 *)((int)pCfg + 4));
    HalDispSetOutputHeight(*(u16 *)((int)pCfg + 6));
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortShow(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortShow(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortHide(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortHide(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortBegin(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortBegin(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortEnd(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortEnd(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    u32 *puVar2;
    u32 *puVar3;
    int iVar4;
    u32 *puVar5;
    char *pcVar7;
    int iVar8;
    HalDispQueryRet_e HVar9;
    u32 *puVar6;

    iVar8 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    if (__HalDispIfGetTimeZoneType(pCtx) != E_HAL_DISP_TIMEZONE_FRONTPORCH)
    {
        puVar3 = (u32 *)(iVar8 + 0x10);
        puVar5 = pCfg;
        do
        {
            puVar6 = puVar5 + 1;
            *puVar3 = *puVar5;
            puVar3 = puVar3 + 1;
            puVar5 = puVar6;
        } while (puVar6 != (u32 *)((int)pCfg + 0x38));
        if ((*(int *)pCfg == 0) || (*(int *)pCfg == 7))
        {
            iVar4 = 0;
            puVar2 = (u32 *)(iVar8 + 0x38);
            do
            {
                *puVar2 = *puVar2 >> 1;
                if (iVar4 == 1)
                {
                    *(u32 *)(iVar8 + 0x28) = *(u32 *)(iVar8 + 0x20) + 0x10;
                    *(u32 *)(iVar8 + 0x2c) = *(int *)(iVar8 + 0x24) + (u32)(0xffffffef < *(u32 *)(iVar8 + 0x20));
                }
                iVar4 = iVar4 + 1;
                puVar2 = puVar2 + 1;
            } while (iVar4 != 3);
        }
        HVar9 = E_HAL_DISP_QUERY_RET_OK;
        if ((_gu32DispDbgLevel & 2) != 0)
        {
            iVar4 = *(int *)(iVar8 + 0x10);
            if (iVar4 == 0)
            {
                pcVar7 = "YUV422_YUYV";
            }
            else if (iVar4 == 1)
            {
                pcVar7 = "ARGB8888";
            }
            else if (iVar4 == 2)
            {
                pcVar7 = "ABGR8888";
            }
            else if (iVar4 == 3)
            {
                pcVar7 = "BGRA8888";
            }
            else if (iVar4 == 4)
            {
                pcVar7 = "RGB565";
            }
            else if (iVar4 == 5)
            {
                pcVar7 = "ARGB1555";
            }
            else if (iVar4 == 6)
            {
                pcVar7 = "ARGB4444";
            }
            else if (iVar4 == 7)
            {
                pcVar7 = "YUV_SEMIPLANAR_422";
            }
            else if (iVar4 != 8)
            {
                pcVar7 = "YUV_MST_420";
                if (iVar4 != 9)
                    pcVar7 = "UNKNOWN";
            }
            else
                pcVar7 = "YUV_SEMIPLANAR_420";
            HVar9 = E_HAL_DISP_QUERY_RET_OK;
            CamOsPrintf("\0017%s %d, Fmt:%s, PhyAddr(%08llx, %08llx, %08llx), Stride(%d %d %d)\n", __FUNCTION__, 0x2a4, pcVar7, *(u64 *)(iVar8 + 0x20), *(u64 *)(iVar8 + 0x28), *(u64 *)(iVar8 + 0x30), *(u32 *)(iVar8 + 0x38), *(u32 *)(iVar8 + 0x3c), *(u32 *)(iVar8 + 0x40));
        }
    }
    else
    {
        *(short *)(iVar8 + 0x70) = *(short *)(iVar8 + 0x70) + 1;
        HVar9 = E_HAL_DISP_QUERY_RET_IMPLICIT_ERR;
        if (_gu32DispDbgLevel & 0x2)
            CamOsPrintf("\0017%s %d, Flip at FrontPorch\n", __FUNCTION__, 0x28e);
    }
    return HVar9;
}

void _HalDispIfSetInputPortFlip(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    HalDispSetColorFormat(*(HalDispPixelFormat_e *)(iVar1 + 0x10));
    HalDispSetBaseAddr(*(unsigned long *)(iVar1 + 0x20),*(unsigned long *)(iVar1 + 0x28),0);
}

HalDispQueryRet_e _HalDispIfGetInfoRegAccess(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetRegAccess(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortRotate(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortRotate(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortCrop(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetInputPortCrop(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoClkSet(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)((int)pCfg + 8);
    if (iVar1 == 1)
        return (u32)(iVar1 != 1);
    CamOsPrintf("\x1b[1;31m%s %d, Clk Num is not Correct %ld != %d\n\x1b[m", __FUNCTION__, 0x2e0, iVar1, 1);
    return (u32)(iVar1 != 1);
}

void _HalDispIfSetClkSet(void *pCtx, void *pCfg)
{
    u32 uVar1;
    void *pvVar2;

    pvVar2 = pCfg;
    for (uVar1 = 0; uVar1 < *(u32 *)((int)pCfg + 8); uVar1 = uVar1 + 1)
    {
        if (_gu32DispDbgLevel & 0x2)
            CamOsPrintf("\0017%s %d, odclk(%d, %ld)\n", __FUNCTION__, 0x2ee, *(u8 *)pCfg, *(u32 *)((int)pCfg + 4));
    }
}

HalDispQueryRet_e _HalDispIfGetInfoClkGet(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetClkGet(void *pCtx, void *pCfg)
{
}

unsigned char _HalDispIfGetCallBack(DrvDispCtxConfig_t *pstDispCfg, HalDispQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalDispQueryOutConfig_t));
    if (pstQueryCfg->stInCfg.u32CfgSize != gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Query:%s, Size %d != %d\n", __FUNCTION__, 779, PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType), pstQueryCfg->stInCfg.u32CfgSize, gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            DISP_ERR("%s %d, Query:%s, SetFunc Empty\n", __FUNCTION__, 792, PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType));
        }
        else
            pstQueryCfg->stOutCfg.enQueryRet = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstDispCfg, pstQueryCfg->stInCfg.pInCfg);
    }
    return 1;
}

unsigned char HalDispIfInit(void)
{
    u32 *puVar1;

    if (gbDispHwIfInit == 0)
    {
        puVar1 = memset(gpDispCbTbl,0,0x27c);
        *puVar1 = _HalDispIfGetInfoDeviceInit;
        puVar1[3] = _HalDispIfGetInfoDeviceInit;
        puVar1[4] = _HalDispIfSetDeviceInit;
        puVar1[1] = _HalDispIfSetDeviceInit;
        *(u16 *)(puVar1 + 8) = 1;
        *(u16 *)(puVar1 + 0x20) = 1;
        puVar1[6] = _HalDispIfGetInfoDeviceEnable;
        puVar1[7] = _HalDispIfSetDeviceEnable;
        puVar1[9] = _HalDispIfGetInfoDeviceAttach;
        puVar1[10] = _HalDispIfSetDeviceAttach;
        *(u16 *)(puVar1 + 0xb) = 4;
        *(u16 *)(puVar1 + 0xe) = 4;
        *(u16 *)(puVar1 + 0x11) = 4;
        puVar1[0xc] = _HalDispIfGetInfoDeviceDetach;
        *(u16 *)(puVar1 + 0x14) = 4;
        puVar1[0xd] = _HalDispIfSetDeviceDetach;
        puVar1[0xf] = _HalDispIfGetInfoDeviceBackGroundColor;
        puVar1[0x10] = _HalDispIfSetDeviceBackGroundColor;
        puVar1[0x12] = _HalDispIfGetInfoDeviceInterface;
        puVar1[0x13] = _HalDispIfSetDeviceInterface;
        puVar1[0x15] = _HalDispIfGetInfoDeviceOutpuTiming;
        puVar1[0x16] = _HalDispIfSetDeviceOutputTiming;
        *(u16 *)(puVar1 + 0x17) = 0x30;
        puVar1[0x18] = _HalDispIfGetInfoDeviceVgaParam;
        puVar1[0x19] = _HalDispIfSetDeviceVgaParam;
        *(u16 *)(puVar1 + 0x1a) = 0x1c;
        puVar1[0x1e] = _HalDispIfGetInfoDeviceCvbsParam;
        puVar1[0x1f] = _HalDispIfSetDeviceCvbsParam;
        puVar1[0x21] = _HalDispIfGetInfoDeviceHdmiParam;
        puVar1[0x22] = _HalDispIfSetDeviceHdmiParam;
        *(u16 *)(puVar1 + 0x23) = 0x18;
        puVar1[0x2a] = _HalDispIfGetInfoDevicTimeZone;
        puVar1[0x2b] = _HalDispIfSetDeviceTimeZone;
        *(u16 *)(puVar1 + 0x2c) = 4;
        *(u16 *)(puVar1 + 0x3b) = 4;
        puVar1[0x30] = _HalDispIfGetInfoDevicTimeZoneConfig;
        *(u16 *)(puVar1 + 0x3e) = 4;
        *(u16 *)(puVar1 + 0x47) = 4;
        puVar1[0x31] = _HalDispIfSetDeviceTimeZoneConfig;
        *(u16 *)(puVar1 + 0x32) = 10;
        *(u16 *)(puVar1 + 0x38) = 1;
        puVar1[0x33] = _HalDispIfGetInfoVidLayerInit;
        puVar1[0x48] = _HalDispIfGetInfoVidLayerBufferFire;
        puVar1[0x34] = _HalDispIfSetVidLayerInit;
        puVar1[0x49] = _HalDispIfSetVidLayerBufferFire;
        puVar1[0x36] = _HalDispIfGetInfoVidLayerEnable;
        puVar1[0x4b] = _HalDispIfGetInfoVidLayerCheckFire;
        puVar1[0x37] = _HalDispIfSetVidLayerEnable;
        puVar1[0x4c] = _HalDispIfSetVidLayerCheckFire;
        puVar1[0x39] = _HalDispIfGetInfoVidLayerBind;
        puVar1[0x4e] = _HalDispIfGetInfoInputPortInit;
        puVar1[0x3a] = _HalDispIfSetVidLayerBind;
        puVar1[0x4f] = _HalDispIfSetInputPortInit;
        puVar1[0x3c] = _HalDispIfGetInfoVidLayerUnBind;
        puVar1[0x51] = _HalDispIfGetInfoInputPortEnable;
        puVar1[0x3d] = _HalDispIfSetVidLayerUnBind;
        puVar1[0x52] = _HalDispIfSetInputPortEnable;
        *(u16 *)(puVar1 + 0x44) = 1;
        puVar1[0x3f] = _HalDispIfGetInfoVidLayerAttr;
        puVar1[0x40] = _HalDispIfSetVidLayerAttr;
        *(u16 *)(puVar1 + 0x41) = 0x14;
        puVar1[0x42] = _HalDispIfGetInfoVidLayerCompress;
        puVar1[0x43] = _HalDispIfSetVidLayerComporess;
        puVar1[0x45] = _HalDispIfGetInfoVidLayerPriority;
        puVar1[0x46] = _HalDispIfSetVidLayerPriority;
        *(u16 *)(puVar1 + 0x53) = 1;
        puVar1[0x66] = _HalDispIfGetInfoInputPortRotate;
        puVar1[0x57] = _HalDispIfGetInfoInputPortShow;
        puVar1[0x54] = _HalDispIfGetInfoInputPortAttr;
        puVar1[0x58] = _HalDispIfSetInputPortShow;
        puVar1[0x67] = _HalDispIfSetInputPortRotate;
        puVar1[0x5a] = _HalDispIfGetInfoInputPortHide;
        puVar1[0x69] = _HalDispIfGetInfoInputPortCrop;
        puVar1[0x5b] = _HalDispIfSetInputPortHide;
        puVar1[0x55] = _HalDispIfSetInputPortAttr;
        puVar1[0x5d] = _HalDispIfGetInfoInputPortBegin;
        *(u16 *)(puVar1 + 0x56) = 0xc;
        puVar1[0x6a] = _HalDispIfSetInputPortCrop;
        puVar1[0x5e] = _HalDispIfSetInputPortBegin;
        *(u16 *)(puVar1 + 0x71) = 0xc;
        *(u16 *)(puVar1 + 0x74) = 0xc;
        puVar1[0x60] = _HalDispIfGetInfoInputPortEnd;
        gbDispHwIfInit = 1;
        puVar1[0x61] = _HalDispIfSetInputPortEnd;
        puVar1[99] = _HalDispIfGetInfoInputPortFlip;
        puVar1[100] = _HalDispIfSetInputPortFlip;
        *(u16 *)(puVar1 + 0x65) = 0x38;
        puVar1[0x84] = _HalDispIfGetInfoRegAccess;
        puVar1[0x85] = _HalDispIfSetRegAccess;
        *(u16 *)(puVar1 + 0x86) = 8;
        *(u16 *)(puVar1 + 0x6b) = 8;
        puVar1[0x6f] = _HalDispIfGetInfoClkSet;
        puVar1[0x70] = _HalDispIfSetClkSet;
        puVar1[0x72] = _HalDispIfGetInfoClkGet;
        puVar1[0x73] = _HalDispIfSetClkGet;
    }
    return 1;
}

unsigned char HalDispIfDeInit(void)
{
    bool bVar1;

    bVar1 = gbDispHwIfInit != 0;
    if (!bVar1)
    {
        CamOsPrintf("\x1b[1;31m%s %d, HalIf not init\n\x1b[m", __FUNCTION__, 0x3ca);
    }
    else
    {
        gbDispHwIfInit = 0;
        memset(gpDispCbTbl,0,0x27c);
    }
    return bVar1;
}

unsigned char HalDispIfQuery(void *pCtx, void *pCfg)
{
    if (pCtx == NULL)
    {
        DISP_ERR("%s %d, Input Ctx is Empty\n", __FUNCTION__, 984);
        return 0;
    }
    if (pCfg == NULL)
    {
        DISP_ERR("%s %d, Input Cfg is Empty\n", __FUNCTION__, 989);
        return 0;
    }
    return _HalDispIfGetCallBack((DrvDispCtxConfig_t *)pCtx, (HalDispQueryConfig_t *)pCfg);
}
