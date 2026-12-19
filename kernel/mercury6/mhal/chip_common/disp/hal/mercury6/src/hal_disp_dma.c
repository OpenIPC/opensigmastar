#define _HAL_DISP_DMA_C_

#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"

#define REG_DISP_DMA_BASE       0x115800UL
#define REG_DISP_TOP_0_BASE     0x115000UL
#define REG_DISP_TOP_OP2_0_BASE 0x115100UL
#define REG_DISP_TOP_1_BASE     0x116000UL
#define REG_DISP_TOP_OP2_1_BASE 0x116100UL
#define REG_DISP_LPLL_BASE      0x103700UL

#define REG_DISP_DMA_01_L (REG_DISP_DMA_BASE + 0x02)
#define REG_DISP_DMA_02_L (REG_DISP_DMA_BASE + 0x04)
#define REG_DISP_DMA_03_L (REG_DISP_DMA_BASE + 0x06)
#define REG_DISP_DMA_04_L (REG_DISP_DMA_BASE + 0x08)
#define REG_DISP_DMA_05_L (REG_DISP_DMA_BASE + 0x0A)
#define REG_DISP_DMA_08_L (REG_DISP_DMA_BASE + 0x10)
#define REG_DISP_DMA_09_L (REG_DISP_DMA_BASE + 0x12)
#define REG_DISP_DMA_10_L (REG_DISP_DMA_BASE + 0x20)
#define REG_DISP_DMA_11_L (REG_DISP_DMA_BASE + 0x22)
#define REG_DISP_DMA_15_L (REG_DISP_DMA_BASE + 0x2A)
#define REG_DISP_DMA_18_L (REG_DISP_DMA_BASE + 0x30)
#define REG_DISP_DMA_19_L (REG_DISP_DMA_BASE + 0x32)
#define REG_DISP_DMA_21_L (REG_DISP_DMA_BASE + 0x42)
#define REG_DISP_DMA_22_L (REG_DISP_DMA_BASE + 0x44)
#define REG_DISP_DMA_23_L (REG_DISP_DMA_BASE + 0x46)
#define REG_DISP_DMA_24_L (REG_DISP_DMA_BASE + 0x48)
#define REG_DISP_DMA_30_L (REG_DISP_DMA_BASE + 0x60)
#define REG_DISP_DMA_31_L (REG_DISP_DMA_BASE + 0x62)
#define REG_DISP_DMA_32_L (REG_DISP_DMA_BASE + 0x64)
#define REG_DISP_DMA_37_L (REG_DISP_DMA_BASE + 0x6E)
#define REG_DISP_DMA_38_L (REG_DISP_DMA_BASE + 0x70)
#define REG_DISP_DMA_39_L (REG_DISP_DMA_BASE + 0x72)
#define REG_DISP_DMA_3A_L (REG_DISP_DMA_BASE + 0x74)
#define REG_DISP_DMA_3B_L (REG_DISP_DMA_BASE + 0x76)
#define REG_DISP_DMA_3C_L (REG_DISP_DMA_BASE + 0x78)
#define REG_DISP_DMA_3D_L (REG_DISP_DMA_BASE + 0x7A)
#define REG_DISP_DMA_3E_L (REG_DISP_DMA_BASE + 0x7C)
#define REG_DISP_DMA_3F_L (REG_DISP_DMA_BASE + 0x7E)
#define REG_DISP_DMA_42_L (REG_DISP_DMA_BASE + 0x84)
#define REG_DISP_DMA_43_L (REG_DISP_DMA_BASE + 0x86)
#define REG_DISP_DMA_44_L (REG_DISP_DMA_BASE + 0x88)
#define REG_DISP_DMA_45_L (REG_DISP_DMA_BASE + 0x8A)
#define REG_DISP_DMA_46_L (REG_DISP_DMA_BASE + 0x8C)
#define REG_DISP_DMA_47_L (REG_DISP_DMA_BASE + 0x8E)
#define REG_DISP_DMA_48_L (REG_DISP_DMA_BASE + 0x90)
#define REG_DISP_DMA_49_L (REG_DISP_DMA_BASE + 0x92)
#define REG_DISP_DMA_4A_L (REG_DISP_DMA_BASE + 0x94)
#define REG_DISP_DMA_4D_L (REG_DISP_DMA_BASE + 0x9A)
#define REG_DISP_DMA_5F_L (REG_DISP_DMA_BASE + 0xBE)
#define REG_DISP_DMA_60_L (REG_DISP_DMA_BASE + 0xC0)
#define REG_DISP_DMA_61_L (REG_DISP_DMA_BASE + 0xC2)
#define REG_DISP_DMA_62_L (REG_DISP_DMA_BASE + 0xC4)
#define REG_DISP_DMA_63_L (REG_DISP_DMA_BASE + 0xC6)
#define REG_DISP_DMA_64_L (REG_DISP_DMA_BASE + 0xC8)
#define REG_DISP_DMA_65_L (REG_DISP_DMA_BASE + 0xCA)
#define REG_DISP_DMA_6F_L (REG_DISP_DMA_BASE + 0xDE)
#define REG_DISP_DMA_70_L (REG_DISP_DMA_BASE + 0xE0)
#define REG_DISP_DMA_71_L (REG_DISP_DMA_BASE + 0xE2)
#define REG_DISP_DMA_72_L (REG_DISP_DMA_BASE + 0xE4)
#define REG_DISP_DMA_73_L (REG_DISP_DMA_BASE + 0xE6)
#define REG_DISP_DMA_74_L (REG_DISP_DMA_BASE + 0xE8)
#define REG_DISP_DMA_75_L (REG_DISP_DMA_BASE + 0xEA)
#define REG_DISP_DMA_76_L (REG_DISP_DMA_BASE + 0xEC)
#define REG_DISP_DMA_77_L (REG_DISP_DMA_BASE + 0xEE)
#define REG_DISP_DMA_78_L (REG_DISP_DMA_BASE + 0xF0)
#define REG_DISP_DMA_79_L (REG_DISP_DMA_BASE + 0xF2)
#define REG_DISP_DMA_7A_L (REG_DISP_DMA_BASE + 0xF4)
#define REG_DISP_DMA_7B_L (REG_DISP_DMA_BASE + 0xF6)
#define REG_DISP_DMA_7C_L (REG_DISP_DMA_BASE + 0xF8)
#define REG_DISP_DMA_7D_L (REG_DISP_DMA_BASE + 0xFA)
#define REG_DISP_DMA_7E_L (REG_DISP_DMA_BASE + 0xFC)
#define REG_DISP_DMA_7F_L (REG_DISP_DMA_BASE + 0xFE)

#define REG_DISP_TOP_0_02_L (REG_DISP_TOP_0_BASE + 0x04)
#define REG_DISP_TOP_0_10_L (REG_DISP_TOP_0_BASE + 0x20)
#define REG_DISP_TOP_0_11_L (REG_DISP_TOP_0_BASE + 0x22)
#define REG_DISP_TOP_0_21_L (REG_DISP_TOP_0_BASE + 0x42)
#define REG_DISP_TOP_0_30_L (REG_DISP_TOP_0_BASE + 0x60)
#define REG_DISP_TOP_0_40_L (REG_DISP_TOP_0_BASE + 0x80)
#define REG_DISP_TOP_OP2_0_10_L (REG_DISP_TOP_OP2_0_BASE + 0x20)
#define REG_DISP_TOP_OP2_0_2B_L (REG_DISP_TOP_OP2_0_BASE + 0x56)
#define REG_DISP_TOP_OP2_0_2C_L (REG_DISP_TOP_OP2_0_BASE + 0x58)
#define REG_DISP_TOP_1_02_L (REG_DISP_TOP_1_BASE + 0x04)
#define REG_DISP_TOP_1_10_L (REG_DISP_TOP_1_BASE + 0x20)
#define REG_DISP_TOP_1_11_L (REG_DISP_TOP_1_BASE + 0x22)
#define REG_DISP_TOP_1_15_L (REG_DISP_TOP_1_BASE + 0x2A)
#define REG_DISP_TOP_1_17_L (REG_DISP_TOP_1_BASE + 0x2E)
#define REG_DISP_TOP_1_1B_L (REG_DISP_TOP_1_BASE + 0x36)
#define REG_DISP_TOP_1_1C_L (REG_DISP_TOP_1_BASE + 0x38)
#define REG_DISP_TOP_1_1D_L (REG_DISP_TOP_1_BASE + 0x3A)
#define REG_DISP_TOP_1_40_L (REG_DISP_TOP_1_BASE + 0x80)
#define REG_DISP_TOP_OP2_1_10_L (REG_DISP_TOP_OP2_1_BASE + 0x20)
#define REG_DISP_LPLL_4C_L (REG_DISP_LPLL_BASE + 0x98)

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1

#define WAIT_FPLL_TIMEOUT 2000000000

#define HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(id) ((id) == 0 ? REG_DISP_TOP_0_40_L : REG_DISP_TOP_1_40_L)

typedef enum
{
    E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC,
    E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST,
    E_HAL_DISP_DMA_CMDQ_CTX_TYPE_NUM,
} HalDispDmaCmdqCtxType_e;

void _HalDispDmaGetCmdqCtx(void *pCtx, void **pCmdqCtx, HalDispDmaCmdqCtxType_e eDmaCmdqCtxType)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    long int s32CmdqId;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;

    if (pstDispCtxCfg->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        HalDispGetCmdqByCtx(pCtx, pCmdqCtx);

        if (*pCmdqCtx == NULL)
        {
            DISP_DBG(DISP_DBG_LEVEL_UTILITY_FLIP, "%s %d, CmdqCtx of DMA is Null, Try to find in DevContain\n",
                     __FUNCTION__, 69);

            pstDmaContain = pstDispCtxCfg->pstCtxContain->pstDmaContain[pstDispCtxCfg->u32Idx];
            pstDevContain = (eDmaCmdqCtxType == E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC)
                                ? (DrvDispCtxDeviceContain_t *)pstDmaContain->pSrcDevContain
                                : (DrvDispCtxDeviceContain_t *)pstDmaContain->pDestDevContain;
            if (pstDevContain)
            {
                if (HalDispGetCmdqIdByDevId(pstDevContain->u32DevId, &s32CmdqId))
                {
                    *pCmdqCtx = pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId];
                }
                else
                {
                    *pCmdqCtx = NULL;
                    DISP_ERR("%s %d, CmdqId is Not Support\n", __FUNCTION__, 84);
                }
            }
            else
            {
                *pCmdqCtx = NULL;
                DISP_ERR("%s %d, DevCaontain Null \n", __FUNCTION__, 90);
            }
        }
    }
    else
    {
        *pCmdqCtx = NULL;
        DISP_ERR("%s %d, CtxTpype:%s(%d) is Not Correct\n", __FUNCTION__, 97,
                 PARSING_CTX_TYPE(pstDispCtxCfg->enCtxType), pstDispCtxCfg->enCtxType);
    }
}

void HalDispDmaSetFrmWEn(unsigned char bEn, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_01_L, bEn ? 0x8000 : 0x0000, 0x8000, pCmdqCtx);
    }
}

unsigned char HalDispDmaCheckFrmWEn(void *pCtx)
{
    return (HalDispUtilityR2BYTEDirect(REG_DISP_DMA_01_L) & 0x8000) ? 1 : 0;
}

void HalDispDmaSetFrmWDbEn(unsigned char bEn, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_01_L, bEn ? 0x4000 : 0x0000, 0x4000, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWCFilter(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_02_L, u16Val, 0x0007, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWPixelFormat(short unsigned int u16Val0, short unsigned int u16Val1, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_02_L, u16Val0, 0x43F8, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_03_L, u16Val1, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWVflip(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_02_L, u16Val ? 0x1000 : 0x0000, 0x1000, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWHmirror(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_02_L, u16Val ? 0x2000 : 0x0000, 0x2000, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWSize(short unsigned int u16Width, short unsigned int u16Height, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_04_L, u16Width, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_05_L, u16Height, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmW444Packet(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_15_L, u16Val, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWBaseAddr(long unsigned int *pu32BaseAddr, short unsigned int u16FrameIdx, void *pCtx)
{
    void *pCmdqCtx = NULL;
    long unsigned int u32RegOffset;
    short unsigned int u16BaseAddrY_Hi, u16BaseAddrY_Lo;
    short unsigned int u16BaseAddrC_Hi, u16BaseAddrC_Lo;
    short unsigned int u16BaseAddrV_Hi, u16BaseAddrV_Lo;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);

    if (pCmdqCtx)
    {
        u32RegOffset = ((u16FrameIdx % 4) << 2);

        u16BaseAddrY_Lo = (pu32BaseAddr[0] & 0x0000FFFF);
        u16BaseAddrY_Hi = (pu32BaseAddr[0] & 0xFFFF0000) >> 16;
        u16BaseAddrC_Lo = (pu32BaseAddr[1] & 0x0000FFFF);
        u16BaseAddrC_Hi = (pu32BaseAddr[1] & 0xFFFF0000) >> 16;
        u16BaseAddrV_Lo = (pu32BaseAddr[2] & 0x0000FFFF);
        u16BaseAddrV_Hi = (pu32BaseAddr[2] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_08_L, u16BaseAddrY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_09_L, u16BaseAddrY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_10_L, u16BaseAddrC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_11_L, u16BaseAddrC_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_18_L, u16BaseAddrV_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_19_L, u16BaseAddrV_Hi, 0x0FFF, pCmdqCtx);

        if (u16FrameIdx != 0)
        {
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_08_L + u32RegOffset, u16BaseAddrY_Lo, 0xFFFF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_09_L + u32RegOffset, u16BaseAddrY_Hi, 0x0FFF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_10_L + u32RegOffset, u16BaseAddrC_Lo, 0xFFFF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_11_L + u32RegOffset, u16BaseAddrC_Hi, 0x0FFF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_18_L + u32RegOffset, u16BaseAddrV_Lo, 0xFFFF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(REG_DISP_DMA_19_L + u32RegOffset, u16BaseAddrV_Hi, 0x0FFF, pCmdqCtx);
        }
    }
}

void HalDispDmaSetFrmWReqTh(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_21_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWReqLen(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_21_L, (u16Val << 8), 0xFF00, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWReqThC(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_22_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWReqLenC(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_22_L, (u16Val << 8), 0xFF00, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWMaxLenghtR0(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_23_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWMaxLenghtR1(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_23_L, (u16Val << 8), 0xFF00, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWMaxLenghtAll(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_24_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWLineOffset(unsigned char bEn, short unsigned int *pu16LineOffset, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_30_L, pu16LineOffset[0], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_31_L, pu16LineOffset[1], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_32_L, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWImiEn(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_37_L, u16Val ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWIdxMd(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_37_L, ((u16Val & 0x0007) << 8), 0x0700, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWIdxW(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_37_L, ((u16Val & 0x000F) << 12), 0xF000, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWImiStarAddr(long unsigned int *pu32StartAddr, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16StarAddrY_Lo, u16StarAddrY_Hi;
    short unsigned int u16StarAddrC_Lo, u16StarAddrC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16StarAddrY_Lo = pu32StartAddr[0] & 0x0000FFFF;
        u16StarAddrY_Hi = (pu32StartAddr[0] & 0xFFFF0000) >> 16;
        u16StarAddrC_Lo = pu32StartAddr[1] & 0x0000FFFF;
        u16StarAddrC_Hi = (pu32StartAddr[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_38_L, u16StarAddrY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_39_L, u16StarAddrY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3A_L, u16StarAddrC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3B_L, u16StarAddrC_Hi, 0x0FFF, pCmdqCtx);
    }
}

void HalDispDmaSetFrmWImiOffset(long unsigned int *pu32Offset, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16OffsetY_Lo, u16OffsetY_Hi;
    short unsigned int u16OffsetC_Lo, u16OffsetC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16OffsetY_Lo = pu32Offset[0] & 0x0000FFFF;
        u16OffsetY_Hi = (pu32Offset[0] & 0xFFFF0000) >> 16;
        u16OffsetC_Lo = pu32Offset[1] & 0x0000FFFF;
        u16OffsetC_Hi = (pu32Offset[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3C_L, u16OffsetY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3D_L, u16OffsetY_Hi, 0x01FF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3E_L, u16OffsetC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_3F_L, u16OffsetC_Hi, 0x01FF, pCmdqCtx);
    }
}

void HalDispDmaSetVenModeSel(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_42_L, u16Val, 0x0003, pCmdqCtx);
    }
}

void HalDispDmaSetVenRingStarAddr(long unsigned int *pu32StartAddr, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16StartAddrY_Lo, u16StartAddrY_Hi;
    short unsigned int u16StartAddrC_Lo, u16StartAddrC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16StartAddrY_Lo = pu32StartAddr[0] & 0x0000FFFF;
        u16StartAddrY_Hi = (pu32StartAddr[0] & 0xFFFF0000) >> 16;
        u16StartAddrC_Lo = pu32StartAddr[1] & 0x0000FFFF;
        u16StartAddrC_Hi = (pu32StartAddr[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_43_L, u16StartAddrY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_44_L, u16StartAddrY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_47_L, u16StartAddrC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_48_L, u16StartAddrC_Hi, 0x0FFF, pCmdqCtx);
    }
}

void HalDispDmaSetVenRingEndAddr(long unsigned int *pu32EndAddr, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16EndAddrY_Lo, u16EndAddrY_Hi;
    short unsigned int u16EndAddrC_Lo, u16EndAddrC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16EndAddrY_Lo = pu32EndAddr[0] & 0x0000FFFF;
        u16EndAddrY_Hi = (pu32EndAddr[0] & 0xFFFF0000) >> 16;
        u16EndAddrC_Lo = pu32EndAddr[1] & 0x0000FFFF;
        u16EndAddrC_Hi = (pu32EndAddr[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_45_L, u16EndAddrY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_46_L, u16EndAddrY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_49_L, u16EndAddrC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_4A_L, u16EndAddrC_Hi, 0x0FFF, pCmdqCtx);
    }
}

void HalDispDmaSetDdaHratio(unsigned char bEn, short unsigned int u16Ratio, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_60_L, bEn ? 0x8000 : 0x0000, 0x8000, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_60_L, u16Ratio, 0x1FFF, pCmdqCtx);
    }
}

void HalDispDmaSetDdaVratio(unsigned char bEn, short unsigned int u16Ratio, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_61_L, bEn ? 0x8000 : 0x0000, 0x8000, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_61_L, u16Ratio, 0x1FFF, pCmdqCtx);
    }
}

void HalDispDmaSetDdaInSize(short unsigned int u16Hsize, short unsigned int u16Vsize, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_62_L, u16Hsize, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_63_L, u16Vsize, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetDdaOutSize(short unsigned int u16Hsize, short unsigned int u16Vsize, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_64_L, u16Hsize, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_65_L, u16Vsize, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsRingEn(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_6F_L, u16Val ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsMopMux(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_6F_L, u16Val, 0x0002, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsDest(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_6F_L, u16Val, 0x0004, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsOffsetEn(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_6F_L, u16Val ? 0x0008 : 0x0000, 0x0008, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsImiStartAddr(long unsigned int *pu32StartAddr, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16StarAddrY_Lo, u16StarAddrY_Hi;
    short unsigned int u16StarAddrC_Lo, u16StarAddrC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16StarAddrY_Lo = pu32StartAddr[0] & 0x0000FFFF;
        u16StarAddrY_Hi = (pu32StartAddr[0] & 0xFFFF0000) >> 16;
        u16StarAddrC_Lo = pu32StartAddr[1] & 0x0000FFFF;
        u16StarAddrC_Hi = (pu32StartAddr[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_70_L, u16StarAddrY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_71_L, u16StarAddrY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_72_L, u16StarAddrC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_73_L, u16StarAddrC_Hi, 0x0FFF, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsImiOffset(long unsigned int *pu32Offset, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16OffsetY_Lo, u16OffsetY_Hi;
    short unsigned int u16OffsetC_Lo, u16OffsetC_Hi;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16OffsetY_Lo = pu32Offset[0] & 0x0000FFFF;
        u16OffsetY_Hi = (pu32Offset[0] & 0xFFFF0000) >> 16;
        u16OffsetC_Lo = pu32Offset[1] & 0x0000FFFF;
        u16OffsetC_Hi = (pu32Offset[1] & 0xFFFF0000) >> 16;

        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_74_L, u16OffsetY_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_75_L, u16OffsetY_Hi, 0x0FFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_76_L, u16OffsetC_Lo, 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_77_L, u16OffsetC_Hi, 0x0FFF, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsSize(short unsigned int *pu16Hsize, short unsigned int *pu16Vsize, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_78_L, pu16Hsize[0], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7A_L, pu16Vsize[0], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7C_L, pu16Hsize[1], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7E_L, pu16Vsize[1], 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetCvbsBufSize(short unsigned int *pu16Hsize, short unsigned int *pu16Vsize, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_79_L, pu16Hsize[0], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7B_L, pu16Vsize[0], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7D_L, pu16Hsize[1], 0xFFFF, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_7F_L, pu16Vsize[1], 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetVideoPathFpllDly(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_OP2_0_2C_L, u16Val, 0x1FFF, pCmdqCtx);
    }
}

void HalDispDmaSetVideoPathFpllRefSel(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_OP2_0_2B_L, u16Val, 0x0003, pCmdqCtx);
    }
}

void HalDispDmaSetTgenExtFrmResetMode(short unsigned int u16Val, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDestDevContain = NULL;
    void *pCmdqCtx = NULL;
    long unsigned int u32Reg;
    short unsigned int u16RegVal;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
        pstDestDevContain = (DrvDispCtxDeviceContain_t *)pstDispCtxCfg->pstCtxContain
                                ->pstDmaContain[pstDispCtxCfg->u32Idx]
                                ->pDestDevContain;

        u32Reg    = pstDestDevContain->u32DevId == HAL_DISP_DEVICE_ID_1 ? REG_DISP_TOP_OP2_1_10_L : REG_DISP_TOP_OP2_0_10_L;
        u16RegVal = u16Val ? 0x0001 : 0x0000;

        HalDispUtilityW2BYTEMSK(u32Reg, u16RegVal, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetFpll1SrcMux(unsigned char bEn, short unsigned int u16Mux, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16Val;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u16Val = bEn ? 0x0200 : 0x0000;
        u16Val |= u16Mux == HAL_DISP_DEVICE_ID_1 ? 0x0100 : 0x0000;
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_21_L, u16Val, 0x0300, pCmdqCtx);
    }
}

void HalDispDmaSetDispToMiuMux(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_21_L, u16Val << 6, 0x00C0, pCmdqCtx);
    }
}

void HalDispDmaSetR2Y(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_DMA_5F_L, u16Val ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetHdmiSynthSet(long unsigned int u32Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16Val;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        u16Val = u32Val & 0x0000FFFF;
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_10_L, u16Val, 0xFFFF, pCmdqCtx);
        u16Val = (u32Val & 0xFFFF0000) >> 16;
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_11_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaWaitFpllLock(void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);

    if (pCmdqCtx)
    {
        HalDispUtilityWritePollCmd(REG_DISP_TOP_1_17_L, 0x8000, 0x8000, WAIT_FPLL_TIMEOUT, 1, pCmdqCtx);
        HalDispUtilityWriteWaitDoneCmd(pCmdqCtx);
        HalDispUtilityW2BYTEMSK(
            HAL_DISP_UTILITY_DISP_TO_CMDQ_CLEAR(((HalDispUtilityCmdqContext_t *)pCmdqCtx)->s32CmdqId), 0xFFFF,
            0xFFFF, (void *)pCmdqCtx);
    }
}

void HalDispDmaSetFpllEn(unsigned char u8Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_15_L, u8Val ? 0x0003 : 0x0000, 0x0003, pCmdqCtx);
    }
}

void HalDispDmaSetFpllSwRst(unsigned char u8Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_15_L, u8Val ? 0x0080 : 0x0000, 0x0080, pCmdqCtx);
    }
}

void HalDispDmaSetTvencSynthSet(long unsigned int u32Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16Val;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        u16Val = u32Val & 0x0000FFFF;
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_10_L, u16Val, 0xFFFF, pCmdqCtx);
        u16Val = (u32Val & 0xFFFF0000) >> 16;
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_11_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetTvencSynthSel(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_LPLL_4C_L, u16Val ? 0x0001 : 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaSetFpllGain(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_1B_L, u16Val, 0x00FF, pCmdqCtx);
    }
}

void HalDispDmaSetFpllThd(short unsigned int u16Val, void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_1B_L, u16Val << 8, 0xFF00, pCmdqCtx);
    }
}

void HalDispDmaSetFpllAbsLimit(long unsigned int u32Val, void *pCtx)
{
    void *pCmdqCtx = NULL;
    short unsigned int u16Val;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        u16Val = (u32Val & 0x0000FFFF);
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_1C_L, u16Val, 0xFFFF, pCmdqCtx);
        u16Val = (u32Val >> 16);
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_1_1D_L, u16Val, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaSetDacAffRst(void *pCtx)
{
    void *pCmdqCtx = NULL;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_30_L, 0x0001, 0x0001, pCmdqCtx);
        HalDispUtilityWriteDelayCmd(10, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_TOP_0_30_L, 0x0000, 0x0001, pCmdqCtx);
    }
}

void HalDispDmaClearIrqWriteDone(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DrvDispCtxConfig_t *pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    DrvDispCtxDeviceContain_t *pstSrcDevContain = NULL;
    long unsigned int u32Reg;

    pstSrcDevContain = (DrvDispCtxDeviceContain_t *)pstDispCtxCfg->pstCtxContain
                           ->pstDmaContain[pstDispCtxCfg->u32Idx]
                           ->pSrcDevContain;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u32Reg = pstSrcDevContain->u32DevId == HAL_DISP_DEVICE_ID_0 ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L;
        HalDispUtilityW2BYTEMSK(u32Reg, 0x0004, 0xFFFF, pCmdqCtx);
    }
}

void HalDispDmaPollWriteDone(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DrvDispCtxConfig_t *pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    DrvDispCtxDeviceContain_t *pstSrcDevContain = NULL;
    long unsigned int u32Reg;

    pstSrcDevContain = (DrvDispCtxDeviceContain_t *)pstDispCtxCfg->pstCtxContain
                           ->pstDmaContain[pstDispCtxCfg->u32Idx]
                           ->pSrcDevContain;

    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_SRC);
    if (pCmdqCtx)
    {
        u32Reg = pstSrcDevContain->u32DevId == HAL_DISP_DEVICE_ID_0 ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L;
        HalDispUtilityWritePollCmd(u32Reg, 0x0004, 0x0004, WAIT_FPLL_TIMEOUT, 1, pCmdqCtx);
    }
}

void HalDispDmaPollVWriteCnt(void *pCtx, short unsigned int u16LineCnt)
{
    void *pCmdqCtx = NULL;

    DISP_ERR("%s %d, LineCnt:%d\n", __FUNCTION__, 885, u16LineCnt);
    _HalDispDmaGetCmdqCtx(pCtx, &pCmdqCtx, E_HAL_DISP_DMA_CMDQ_CTX_TYPE_DEST);
    if (pCmdqCtx)
    {
        HalDispUtilityWritePollCmd(REG_DISP_DMA_4D_L, u16LineCnt, 0xFFFF, WAIT_FPLL_TIMEOUT, 1, pCmdqCtx);
    }
}

