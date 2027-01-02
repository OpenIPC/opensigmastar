#include "../../pub/hal_disp_st.h"
#include "../../pub/disp_debug.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../../../common/mhal_common.h"
#include "../../../drv/disp/inc/drv_disp_os.h"

void HalDispSetY2RMatrix(void);
void HalDispSetOutputWidth(short unsigned int u16Val);
void HalDispSetOutputHeight(short unsigned int u16Val);
void HalDispSetBaseAddr(long unsigned int u32YBase, long unsigned int u32CBase, short unsigned int u16FrameIdx);
void HalDipSetBaseNum(short unsigned int u16BaseNum);
void HalDispSetOutPutOnOff(unsigned char bEn);
void HalDispSetColorFormat(HalDispPixelFormat_e enPixeFmt);

static long unsigned int m_u32Interface;
#define _HAL_DISP_C_

#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE0 0
#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE1 1
#define HAL_DISP_UTILITY_CMDQ_ID_DMA     2

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DMA_ID_0    0

void HalDispSetY2RMatrix(void)
{
    (*(volatile u16 *)0xFD243464) = 0x1001;
    (*(volatile u16 *)0xFD243468) = 0x8080;
    (*(volatile u16 *)0xFD24346C) = 0xcc4;
    (*(volatile u16 *)0xFD243470) = 0x950;
    (*(volatile u16 *)0xFD243474) = 0x3ffc;
    (*(volatile u16 *)0xFD243478) = 0x397e;
    (*(volatile u16 *)0xFD24347C) = 0x950;
    (*(volatile u16 *)0xFD243480) = 0x3cde;
    (*(volatile u16 *)0xFD243484) = 0x3ffe;
    (*(volatile u16 *)0xFD243488) = 0x950;
    (*(volatile u16 *)0xFD24348C) = 0x1024;
}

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
    unsigned short u16Sel;
    if (enPixeFmt == E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV || enPixeFmt == E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        u16Sel = 1;
    else
        u16Sel = 0;
    (*(volatile u16 *)0xFD242608) = ((*(volatile u16 *)0xFD242608) & 0xbfff) | u16Sel << 0xe;
    (*(volatile u16 *)0xFD2426D8) = ((*(volatile u16 *)0xFD2426D8) & 0) | (u16Sel ? 0xc6 : 0x46);
}

