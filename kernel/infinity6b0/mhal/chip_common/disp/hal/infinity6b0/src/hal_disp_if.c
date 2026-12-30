#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../pub/disp_debug.h"
#include "cam_os_wrapper.h"
#include "../../pub/hal_disp_irq.h"
#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../../../common/mhal_common.h"

typedef struct
{
    HalDispQueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    short unsigned int u16CfgSize;
} HalDispQueryCallBackFunc_t;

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
HalDispQueryRet_e _HalDispIfGetInfoClkGet(void *pCtx, void *pCfg);
void _HalDispIfSetClkGet(void *pCtx, void *pCfg);
HalDispQueryRet_e _HalDispIfGetInfoClkSet(void *pCtx, void *pCfg);
void _HalDispIfSetClkSet(void *pCtx, void *pCfg);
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
inline HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg);
void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg);
inline HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg);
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
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
}

void _HalDispIfSetDeviceAttach(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceDetach(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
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
    if ((int)(_gu32DispDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("%s %d, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d\n", __FUNCTION__, 0x9a, *(u16 *)(iVar2 + 0x14), *(u16 *)(iVar2 + 0x16), *(u16 *)(iVar2 + 0x18), *(u16 *)(iVar2 + 0x1a), *(u16 *)(iVar2 + 0x1c), *(u16 *)(iVar2 + 0x1e), *(u16 *)(iVar2 + 0x20), *(u16 *)(iVar2 + 0x22), *(u16 *)(iVar2 + 0x24), *(u16 *)(iVar2 + 0x26), *(u16 *)(iVar2 + 0x28));
        return E_HAL_DISP_QUERY_RET_NONEED;
    }
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetDeviceOutputTiming(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
}

void _HalDispIfSetDeviceVgaParam(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
}

void _HalDispIfSetDeviceHdmiParam(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceCvbsParam(void *pCtx, void *pCfg)
{
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
}

void _HalDispIfSetDeviceCvbsParam(void *pCtx, void *pCfg)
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
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInputPortInit(void *pCtx, void *pCfg)
{
    HalDipSetBaseNum(1);
    HalDispSetY2RMatrix();
}

inline HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    *(u8 *)(*(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc) + 8) = *(u8 *)pCfg;
    if ((int)(_gu32DispDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("%s %d, En:%d\n", __FUNCTION__, 0x160, *(u8 *)pCfg);
        return E_HAL_DISP_QUERY_RET_OK;
    }
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispSetOutPutOnOff(*(u8 *)pCfg);
}

inline HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    *(u32 *)(iVar1 + 0x48) = *(u32 *)pCfg;
    *(u32 *)(iVar1 + 0x4c) = *(u32 *)((int)pCfg + 4);
    *(u32 *)(iVar1 + 0x50) = *(u32 *)((int)pCfg + 8);
    if ((int)(_gu32DispDbgLevel << 0x1e) < 0)
    {
        CamOsPrintf("%s %d, Disp(%d %d %d %d) Src(%d %d)\n", __FUNCTION__, 0x183, *(u16 *)pCfg, *(u16 *)((int)pCfg + 2), *(u16 *)((int)pCfg + 4), *(u16 *)((int)pCfg + 6), *(u16 *)((int)pCfg + 8), *(u16 *)((int)pCfg + 10));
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
    int iVar1;
    u32 *puVar2;
    u32 *puVar3;
    u32 *puVar4;
    int iVar6;
    char *a3;
    u32 *puVar5;

    iVar1 = *(int *)(*(int *)((int)pCtx + 8) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    puVar2 = (u32 *)(iVar1 + 0x10);
    puVar4 = pCfg;
    do
    {
        puVar5 = puVar4 + 1;
        *puVar2 = *puVar4;
        puVar2++;
        puVar4 = puVar5;
    } while (puVar5 != (u32 *)((int)pCfg + 0x38));
    if ((*(int *)pCfg == 0) || (*(int *)pCfg == 7))
    {
        puVar3 = (u32 *)(iVar1 + 0x34);
        iVar6 = 0;
        do
        {
            puVar3++;
            *puVar3 = *puVar3 >> 1;
            if (iVar6 == 1)
            {
                *(u32 *)(iVar1 + 0x28) = *(u32 *)(iVar1 + 0x20) + 0x10;
                *(u32 *)(iVar1 + 0x2c) = *(int *)(iVar1 + 0x24) + (u32)(0xffffffef < *(u32 *)(iVar1 + 0x20));
            }
            iVar6++;
        } while (iVar6 != 3);
    }
    if (_gu32DispDbgLevel & 0x2)
    {
        iVar6 = *(int *)(iVar1 + 0x10);
        if (iVar6 == 0)
        {
            a3 = "YUV422_YUYV";
        }
        else if (iVar6 == 1)
        {
            a3 = "ARGB8888";
        }
        else if (iVar6 == 2)
        {
            a3 = "ABGR8888";
        }
        else if (iVar6 == 3)
        {
            a3 = "BGRA8888";
        }
        else if (iVar6 == 4)
        {
            a3 = "RGB565";
        }
        else if (iVar6 == 5)
        {
            a3 = "ARGB1555";
        }
        else if (iVar6 == 6)
        {
            a3 = "ARGB4444";
        }
        else if (iVar6 == 7)
        {
            a3 = "YUV_SEMIPLANAR_422";
        }
        else if (iVar6 == 8)
        {
            a3 = "YUV_SEMIPLANAR_420";
        }
        else if (iVar6 == 9)
        {
            a3 = "YUV_MST_420";
        }
        else
        {
            a3 = "UNKNOWN";
        }
        CamOsPrintf("%s %d, Fmt:%s, PhyAddr(%08llx, %08llx, %08llx), Stride(%d %d %d)\n", __FUNCTION__,0x1e3,a3,*(u64 *)(iVar1 + 0x20), *(u64 *)(iVar1 + 0x28),*(u64 *)(iVar1 + 0x30),*(int *)(iVar1 + 0x38), *(int *)(iVar1 + 0x3c),*(int *)(iVar1 + 0x40));
    }
    return E_HAL_DISP_QUERY_RET_OK;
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
    return E_HAL_DISP_QUERY_RET_NONEED;
}

void _HalDispIfSetClkSet(void *pCtx, void *pCfg)
{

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
        DISP_ERR("%s %d, Query:%s, Size %d != %d\n", __FUNCTION__, 547, PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType), pstQueryCfg->stInCfg.u32CfgSize, gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            DISP_ERR("%s %d, Query:%s, SetFunc Empty\n", __FUNCTION__, 558, PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType));
        }
        else
            pstQueryCfg->stOutCfg.enQueryRet = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstDispCfg, pstQueryCfg->stInCfg.pInCfg);
    }
    return 1;
}

unsigned char HalDispIfInit(void)
{
    if (gbDispHwIfInit == 0)
    {
        __memzero(gpDispCbTbl,0x27c);
        gpDispCbTbl[0].u16CfgSize = 0;
        gpDispCbTbl[4].pGetInfoFunc = _HalDispIfGetInfoDeviceDetach;
        gpDispCbTbl[0].pGetInfoFunc = _HalDispIfGetInfoDeviceInit;
        gpDispCbTbl[4].pSetFunc = _HalDispIfSetDeviceDetach;
        gpDispCbTbl[0].pSetFunc = _HalDispIfSetDeviceInit;
        gpDispCbTbl[5].pGetInfoFunc = _HalDispIfGetInfoDeviceBackGroundColor;
        gpDispCbTbl[1].pGetInfoFunc = _HalDispIfGetInfoDeviceDeInit;
        gpDispCbTbl[5].pSetFunc = _HalDispIfSetDeviceBackGroundColor;
        gpDispCbTbl[1].pSetFunc = _HalDispIfSetDeviceDeInit;
        gpDispCbTbl[6].pGetInfoFunc = _HalDispIfGetInfoDeviceInterface;
        gpDispCbTbl[2].pGetInfoFunc = _HalDispIfGetInfoDeviceEnable;
        gpDispCbTbl[6].pSetFunc = _HalDispIfSetDeviceInterface;
        gpDispCbTbl[2].pSetFunc = _HalDispIfSetDeviceEnable;
        gpDispCbTbl[7].pGetInfoFunc = _HalDispIfGetInfoDeviceOutpuTiming;
        gpDispCbTbl[3].pGetInfoFunc = _HalDispIfGetInfoDeviceAttach;
        gpDispCbTbl[7].pSetFunc = _HalDispIfSetDeviceOutputTiming;
        gpDispCbTbl[7].u16CfgSize = 0x30;
        gpDispCbTbl[3].pSetFunc = _HalDispIfSetDeviceAttach;
        gpDispCbTbl[1].u16CfgSize = 0;
        gpDispCbTbl[8].pGetInfoFunc = _HalDispIfGetInfoDeviceVgaParam;
        gpDispCbTbl[3].u16CfgSize = 4;
        gpDispCbTbl[4].u16CfgSize = 4;
        gpDispCbTbl[8].pSetFunc = _HalDispIfSetDeviceVgaParam;
        gpDispCbTbl[8].u16CfgSize = 0x1c;
        gpDispCbTbl[5].u16CfgSize = 4;
        gpDispCbTbl[6].u16CfgSize = 4;
        gpDispCbTbl[10].pGetInfoFunc = _HalDispIfGetInfoDeviceCvbsParam;
        gpDispCbTbl[2].u16CfgSize = 1;
        gpDispCbTbl[10].u16CfgSize = 1;
        gpDispCbTbl[10].pSetFunc = _HalDispIfSetDeviceCvbsParam;
        gpDispCbTbl[0xb].pGetInfoFunc = _HalDispIfGetInfoDeviceHdmiParam;
        gpDispCbTbl[0xb].pSetFunc = _HalDispIfSetDeviceHdmiParam;
        gpDispCbTbl[0xb].u16CfgSize = 0x18;
        gpDispCbTbl[0x11].pGetInfoFunc = _HalDispIfGetInfoVidLayerInit;
        gpDispCbTbl[0x13].u16CfgSize = 4;
        gpDispCbTbl[0x14].u16CfgSize = 4;
        gpDispCbTbl[0x11].pSetFunc = _HalDispIfSetVidLayerInit;
        gpDispCbTbl[0x17].u16CfgSize = 4;
        gpDispCbTbl[0x12].pGetInfoFunc = _HalDispIfGetInfoVidLayerEnable;
        gpDispCbTbl[0x18].pGetInfoFunc = _HalDispIfGetInfoVidLayerBufferFire;
        gpDispCbTbl[0x12].pSetFunc = _HalDispIfSetVidLayerEnable;
        gpDispCbTbl[0x18].pSetFunc = _HalDispIfSetVidLayerBufferFire;
        gpDispCbTbl[0x13].pGetInfoFunc = _HalDispIfGetInfoVidLayerBind;
        gpDispCbTbl[0x19].pGetInfoFunc = _HalDispIfGetInfoVidLayerCheckFire;
        gpDispCbTbl[0x13].pSetFunc = _HalDispIfSetVidLayerBind;
        gpDispCbTbl[0x19].pSetFunc = _HalDispIfSetVidLayerCheckFire;
        gpDispCbTbl[0x14].pGetInfoFunc = _HalDispIfGetInfoVidLayerUnBind;
        gpDispCbTbl[0x1a].pGetInfoFunc = _HalDispIfGetInfoInputPortInit;
        gpDispCbTbl[0x14].pSetFunc = _HalDispIfSetVidLayerUnBind;
        gpDispCbTbl[0x1a].pSetFunc = _HalDispIfSetInputPortInit;
        gpDispCbTbl[0x15].pGetInfoFunc = _HalDispIfGetInfoVidLayerAttr;
        gpDispCbTbl[0x1b].pGetInfoFunc = _HalDispIfGetInfoInputPortEnable;
        gpDispCbTbl[0x15].pSetFunc = _HalDispIfSetVidLayerAttr;
        gpDispCbTbl[0x15].u16CfgSize = 0x14;
        gpDispCbTbl[0x1b].pSetFunc = _HalDispIfSetInputPortEnable;
        gpDispCbTbl[0x16].pGetInfoFunc = _HalDispIfGetInfoVidLayerCompress;
        gpDispCbTbl[0x1c].pGetInfoFunc = _HalDispIfGetInfoInputPortAttr;
        gpDispCbTbl[0x16].pSetFunc = _HalDispIfSetVidLayerComporess;
        gpDispCbTbl[0x11].u16CfgSize = 0;
        gpDispCbTbl[0x12].u16CfgSize = 1;
        gpDispCbTbl[0x17].pGetInfoFunc = _HalDispIfGetInfoVidLayerPriority;
        gpDispCbTbl[0x16].u16CfgSize = 1;
        gpDispCbTbl[0x18].u16CfgSize = 0;
        gpDispCbTbl[0x17].pSetFunc = _HalDispIfSetVidLayerPriority;
        gpDispCbTbl[0x19].u16CfgSize = 0;
        gpDispCbTbl[0x1a].u16CfgSize = 0;
        gpDispCbTbl[0x1b].u16CfgSize = 1;
        gpDispCbTbl[0x1c].pSetFunc = _HalDispIfSetInputPortAttr;
        gpDispCbTbl[0x1d].pGetInfoFunc = _HalDispIfGetInfoInputPortShow;
        gpDispCbTbl[0x1c].u16CfgSize = 0xc;
        gpDispCbTbl[0x25].u16CfgSize = 0xc;
        gpDispCbTbl[0x1d].pSetFunc = _HalDispIfSetInputPortShow;
        gpDispCbTbl[0x26].u16CfgSize = 0xc;
        gpDispCbTbl[0x1e].pGetInfoFunc = _HalDispIfGetInfoInputPortHide;
        gpDispCbTbl[0x2c].pGetInfoFunc = _HalDispIfGetInfoRegAccess;
        gpDispCbTbl[0x1e].pSetFunc = _HalDispIfSetInputPortHide;
        gpDispCbTbl[0x2c].pSetFunc = _HalDispIfSetRegAccess;
        gpDispCbTbl[0x1d].u16CfgSize = 0;
        gpDispCbTbl[0x1f].pGetInfoFunc = _HalDispIfGetInfoInputPortBegin;
        gpDispCbTbl[0x1e].u16CfgSize = 0;
        gpDispCbTbl[0x1f].u16CfgSize = 0;
        gpDispCbTbl[0x1f].pSetFunc = _HalDispIfSetInputPortBegin;
        gpDispCbTbl[0x20].u16CfgSize = 0;
        gpDispCbTbl[0x2c].u16CfgSize = 8;
        gpDispCbTbl[0x20].pGetInfoFunc = _HalDispIfGetInfoInputPortEnd;
        gpDispCbTbl[0x22].u16CfgSize = 0;
        gpDispCbTbl[0x23].u16CfgSize = 8;
        gpDispCbTbl[0x20].pSetFunc = _HalDispIfSetInputPortEnd;
        gbDispHwIfInit = 1;
        gpDispCbTbl[0x21].pGetInfoFunc = _HalDispIfGetInfoInputPortFlip;
        gpDispCbTbl[0x21].pSetFunc = _HalDispIfSetInputPortFlip;
        gpDispCbTbl[0x21].u16CfgSize = 0x38;
        gpDispCbTbl[0x25].pGetInfoFunc = _HalDispIfGetInfoClkSet;
        gpDispCbTbl[0x25].pSetFunc = _HalDispIfSetClkSet;
        gpDispCbTbl[0x26].pGetInfoFunc = _HalDispIfGetInfoClkGet;
        gpDispCbTbl[0x26].pSetFunc = _HalDispIfSetClkGet;
        gpDispCbTbl[0x22].pGetInfoFunc = _HalDispIfGetInfoInputPortRotate;
        gpDispCbTbl[0x22].pSetFunc = _HalDispIfSetInputPortRotate;
        gpDispCbTbl[0x23].pGetInfoFunc = _HalDispIfGetInfoInputPortCrop;
        gpDispCbTbl[0x23].pSetFunc = _HalDispIfSetInputPortCrop;
    }
    return 1;
}

unsigned char HalDispIfDeInit(void)
{
    bool bVar1;

    bVar1 = gbDispHwIfInit != 0;
    if (!bVar1)
    {
        CamOsPrintf("\x1b[1;31m%s %d, HalIf not init\n\x1b[m", __FUNCTION__, 727);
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
        DISP_ERR("%s %d, Input Ctx is Empty\n", __FUNCTION__, 741);
        return 0;
    }
    if (pCfg == NULL)
    {
        DISP_ERR("%s %d, Input Cfg is Empty\n", __FUNCTION__, 746);
        return 0;
    }
    return _HalDispIfGetCallBack((DrvDispCtxConfig_t *)pCtx, (HalDispQueryConfig_t *)pCfg);
}
