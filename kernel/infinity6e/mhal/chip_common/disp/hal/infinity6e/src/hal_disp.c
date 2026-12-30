#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_st.h"
#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../../../common/mhal_common.h"
#include "../../../drv/disp/inc/drv_disp_os.h"

void HalDispSetOutputWidth(short unsigned int u16Val);
void HalDispSetOutputHeight(short unsigned int u16Val);
void HalDispSetBaseAddr(long unsigned int u32YBase, long unsigned int u32CBase, short unsigned int u16FrameIdx);
void HalDipSetBaseNum(short unsigned int u16BaseNum);
void HalDispSetOutPutOnOff(unsigned char bEn);
void HalDispSetColorFormat(HalDispPixelFormat_e enPixeFmt);
void HalDispSetVSyncSt(short unsigned int u16Val);
void HalDispSetVSyncEnd(short unsigned int u16Val);
void HalDispSetVfdeSt(short unsigned int u16Val);
void HalDispSetVfdeEnd(short unsigned int u16Val);
void HalDispSetVdeSt(short unsigned int u16Val);
void HalDispSetVdeEnd(short unsigned int u16Val);
void HalDispSetVtt(short unsigned int u16Val);
void HalDispSetHSyncSt(short unsigned int u16Val);
void HalDispSetHSyncEnd(short unsigned int u16Val);
void HalDispSetHfdeSt(short unsigned int u16Val);
void HalDispSetHfdeEnd(short unsigned int u16Val);
void HalDispSetHdeSt(short unsigned int u16Val);
void HalDispSetHdeEnd(short unsigned int u16Val);
void HalDispSetHtt(short unsigned int u16Val);
void HalDispResetOdclk(unsigned char bEn);
void HalDispSetInterface(long unsigned int u32Interface);
long unsigned int HalDispGetInterface(void);
void HalDispSetMaceSrc(unsigned char bExtVideo);
void HalDispSetPatGenMd(unsigned char u8Val);

static long unsigned int m_u32Interface;
#define _HAL_DISP_C_

#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE0 0
#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE1 1
#define HAL_DISP_UTILITY_CMDQ_ID_DMA     2

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DMA_ID_0    0

void HalDispSetOutputWidth(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD2426C8) = u16Val;
}

void HalDispSetOutputHeight(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD2426CC) = u16Val;
}

void HalDispSetBaseAddr(long unsigned int u32YBase, long unsigned int u32CBase, short unsigned int u16FrameIdx)
{
    int iVar1;

    iVar1 = u16FrameIdx * 8;
    *(volatile short *)(iVar1 + -0x2dbd980) = (short)((u32YBase << 0xd) >> 0x10);
    *(volatile u16 *)(iVar1 + -0x2dbd97c) = (u16)(u32YBase >> 0x13);
    *(volatile unsigned long *)(iVar1 + -0x2dbd960) = (u32CBase & 0x7ffff) >> 3;
    *(volatile unsigned long *)(iVar1 + -0x2dbd95c) = u32CBase >> 0x13;
}

void HalDipSetBaseNum(short unsigned int u16BaseNum)
{
    (*(volatile u16 *)0xFD242780) = (u16BaseNum - 1) * 8 & 0x38 | (*(volatile u16 *)0xFD242780) & 0xffc7;
}

void HalDispSetOutPutOnOff(unsigned char bEn)
{
    u16 uVar1;

    uVar1 = 0x8000;
    if (bEn == 0)
        uVar1 = 0;
    (*(volatile u16 *)0xFD242608) = (u16)(((u32)(*(volatile u16 *)0xFD242608) << 0x11) >> 0x11) | uVar1;
}

void HalDispSetColorFormat(HalDispPixelFormat_e enPixeFmt)
{
    u32 uVar1;

    uVar1 = (enPixeFmt == E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV) ? 1 : (enPixeFmt == E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422);
    if (m_u32Interface == 0x10000)
    {
        (*(volatile u16 *)0xFD242608) = (*(volatile u16 *)0xFD242608) & 0xbfff | (u16)(uVar1 << 0xe);
        if (uVar1 == 0)
        {
            (*(volatile u16 *)0xFD2426D8) = ((*(volatile u16 *)0xFD2426D8) & 0) | 0x46;
        }
        else
            (*(volatile u16 *)0xFD2426D8) = ((*(volatile u16 *)0xFD2426D8) & 0) | 0xc6;
    }
    else
    {
        if (m_u32Interface != 0x40000)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Interface is not supported %x\n\x1b[m", __FUNCTION__, 0x72, m_u32Interface);
            return;
        }
        (*(volatile u16 *)0xFD242608) = (*(volatile u16 *)0xFD242608) & 0xbfff | (u16)(uVar1 << 0xe);
        if (uVar1 == 0)
        {
            (*(volatile u16 *)0xFD2426D8) = ((*(volatile u16 *)0xFD2426D8) & 0) | 0x44;
        }
        else
            (*(volatile u16 *)0xFD2426D8) = ((*(volatile u16 *)0xFD2426D8) & 0) | 0xc0;
    }
}

void HalDispSetVSyncSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243404) = (*(volatile u16 *)0xFD243404) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVSyncEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243408) = (*(volatile u16 *)0xFD243408) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVfdeSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD24340C) = (*(volatile u16 *)0xFD24340C) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVfdeEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243410) = (*(volatile u16 *)0xFD243410) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVdeSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243414) = (*(volatile u16 *)0xFD243414) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVdeEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243418) = (*(volatile u16 *)0xFD243418) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetVtt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD24341C) = (*(volatile u16 *)0xFD24341C) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHSyncSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243424) = (*(volatile u16 *)0xFD243424) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHSyncEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243428) = (*(volatile u16 *)0xFD243428) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHfdeSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD24342C) = (*(volatile u16 *)0xFD24342C) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHfdeEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243430) = (*(volatile u16 *)0xFD243430) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHdeSt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243434) = (*(volatile u16 *)0xFD243434) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHdeEnd(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD243438) = (*(volatile u16 *)0xFD243438) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispSetHtt(short unsigned int u16Val)
{
    (*(volatile u16 *)0xFD24343C) = (*(volatile u16 *)0xFD24343C) & 0xf800 | (u16)(((u32)u16Val << 0x15) >> 0x15);
}

void HalDispResetOdclk(unsigned char bEn)
{
    (*(volatile u16 *)0xFD243004) = (*(volatile u16 *)0xFD243004) & 0xfffb | ((bEn != 0) ? 4 : 0);
}

void HalDispSetInterface(long unsigned int u32Interface)
{
    if (_gu32DispDbgLevel & 0x2)
    {
        CamOsPrintf("\0017%s %d, Interface is %x \n",__FUNCTION__,0xc5,u32Interface);
    }
    m_u32Interface = u32Interface;
}

long unsigned int HalDispGetInterface(void)
{
    return m_u32Interface;
}

void HalDispSetMaceSrc(unsigned char bExtVideo)
{

}

void HalDispSetPatGenMd(unsigned char u8Val)
{
}
