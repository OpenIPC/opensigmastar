#define _HAL_DISP_HPQ_C_

#include "../../../../drv/disp/inc/drv_disp_os.h"
#include "../../../pub/disp_debug.h"
#include "../../inc/hal_disp_util.h"
#include "../../../pub/hal_disp_st.h"
#include "../../pub/hal_disp.h"
#include "../../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../inc/hal_disp_hpq.h"
#include "inc/pq/drv_scl_pq_define.h"
#include "inc/pq/drv_scl_pq.h"
#include "inc/pq/drv_disp_pq_bin.h"

#define HAL_DISP_INTF_HDMI    (0x00000001)
#define HAL_DISP_INTF_CVBS    (0x00000002)
#define HAL_DISP_INTF_VGA     (0x00000004)
#define HAL_DISP_INTF_TTL     (0x00010000)
#define HAL_DISP_INTF_MIPIDSI (0x00020000)
#define HAL_DISP_INTF_BT656   (0x00040000)
#define HAL_DISP_INTF_BT601   (0x00080000)
#define HAL_DISP_INTF_BT1120  (0x00100000)
#define HAL_DISP_INTF_MCU     (0x00200000)
#define HAL_DISP_INTF_SRGB    (0x00400000)

#define HAL_DISP_DEVICE_ID_1 1

#define HAL_DISP_HPQ_INTERFACE_NONE    0
#define HAL_DISP_HPQ_INTERFACE_HDMI    1
#define HAL_DISP_HPQ_INTERFACE_VGA     2
#define HAL_DISP_HPQ_INTERFACE_CVBS    3
#define HAL_DISP_HPQ_INTERFACE_BT1120  4
#define HAL_DISP_HPQ_INTERFACE_BT656   5
#define HAL_DISP_HPQ_INTERFACE_BT601   6
#define HAL_DISP_HPQ_INTERFACE_TTL     7
#define HAL_DISP_HPQ_INTERFACE_MIPIDSI 8
#define HAL_DISP_HPQ_INTERFACE_MCU     9
#define HAL_DISP_HPQ_INTERFACE_SRGB    10

#define HAL_DISP_HPQ_PEAKING_IP_IDX 1

#define REG_DISP_HPQ_PEAKING_BASE  0x116F00UL
#define REG_DISP_HPQ_PEAKING_18_L  (REG_DISP_HPQ_PEAKING_BASE + 0x30)
#define REG_DISP_HPQ_PEAKING_19_L  (REG_DISP_HPQ_PEAKING_BASE + 0x32)
#define REG_DISP_HPQ_PEAKING_1A_L  (REG_DISP_HPQ_PEAKING_BASE + 0x34)
#define REG_DISP_HPQ_PEAKING_1B_L  (REG_DISP_HPQ_PEAKING_BASE + 0x36)

unsigned char MDrv_PQ_Init(MS_PQ_Init_Info *pstPQInitInfo, void *pCtx);
unsigned char MDrv_PQ_InitSourceTypeTable(PQ_WIN eWindow);
unsigned char MDrv_PQ_GetMatchSoruceType(PQ_WIN eWindow, MS_PQ_SrcType_Info *pSrcTypeInfo,
                                         short unsigned int *pu16SrcType);
void MDrv_PQ_LoadSettings(PQ_WIN eWindow);
void MDrv_PQ_SetSrcType(PQ_WIN eWindow, short unsigned int u16SrcType);
short unsigned int MDrv_PQ_GetPnlNum(PQ_WIN eWindow);
void MDrv_PQ_SetPnlId(PQ_WIN eWindow, short unsigned int u16PnlId);
short unsigned int MDrv_PQ_GetTableIndex(PQ_WIN eWindow, short unsigned int u16IPIdx);
void MDrv_PQ_LoadTableData(PQ_WIN eWindow, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                           unsigned char *pTable, short unsigned int u16TableSize);

unsigned char _HalDispHpqTransInterface(long unsigned int u32Interface)
{
    unsigned char u8PqInterface;

    u8PqInterface = (u32Interface & HAL_DISP_INTF_HDMI)      ? HAL_DISP_HPQ_INTERFACE_HDMI
                  : u32Interface == HAL_DISP_INTF_VGA     ? HAL_DISP_HPQ_INTERFACE_VGA
                  : u32Interface == HAL_DISP_INTF_CVBS    ? HAL_DISP_HPQ_INTERFACE_CVBS
                  : u32Interface == HAL_DISP_INTF_BT1120  ? HAL_DISP_HPQ_INTERFACE_BT1120
                  : u32Interface == HAL_DISP_INTF_BT656   ? HAL_DISP_HPQ_INTERFACE_BT656
                  : u32Interface == HAL_DISP_INTF_BT601   ? HAL_DISP_HPQ_INTERFACE_BT601
                  : u32Interface == HAL_DISP_INTF_TTL     ? HAL_DISP_HPQ_INTERFACE_TTL
                  : u32Interface == HAL_DISP_INTF_MIPIDSI ? HAL_DISP_HPQ_INTERFACE_MIPIDSI
                  : u32Interface == HAL_DISP_INTF_MCU     ? HAL_DISP_HPQ_INTERFACE_MCU
                  : u32Interface == HAL_DISP_INTF_SRGB    ? HAL_DISP_HPQ_INTERFACE_SRGB
                                                          : HAL_DISP_HPQ_INTERFACE_NONE;
    return u8PqInterface;
}

void HalDispHpqLoadBin(void *pCtx, void *pCfg)
{
    HalDispPqConfig_t *pPqCfg = (HalDispPqConfig_t *)pCfg;
    MS_PQ_Init_Info stPqInfo;

    memset(&stPqInfo, 0, sizeof(stPqInfo));

    stPqInfo.u8PQTextBinCnt                 = 0;
    stPqInfo.u8PQBinCnt                     = 1;
    stPqInfo.stPQBinInfo[0].PQ_Bin_BufSize  = pPqCfg->u32DataSize;
    stPqInfo.stPQBinInfo[0].pPQBin_AddrVirt = (void *)pPqCfg->pData;
    stPqInfo.stPQBinInfo[0].PQBin_PhyAddr   = (long unsigned int)pPqCfg->pData;
    stPqInfo.stPQBinInfo[0].u8PQID          = 0;

    MDrv_PQ_Init(&stPqInfo, pCtx);
    MDrv_PQ_InitSourceTypeTable(PQ_MAIN_WINDOW);
}

unsigned char HalDispHpqGetSourceIdx(void *pCtx, short unsigned int *pu16SrcIdx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    MS_PQ_SrcType_Info stPqSrcTypeInfo;
    unsigned char bRet;

    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    stPqSrcTypeInfo.u8Device    = pstDeviceContain->u32DevId == HAL_DISP_DEVICE_ID_1 ? 1 : 0;
    stPqSrcTypeInfo.u8Interface = _HalDispHpqTransInterface(pstDeviceContain->u32Interface);
    stPqSrcTypeInfo.u16Width    = pstDeviceContain->stDevTimingCfg.u16Hactive;
    stPqSrcTypeInfo.u16Height   = pstDeviceContain->stDevTimingCfg.u16Vactive;

    bRet = MDrv_PQ_GetMatchSoruceType(PQ_MAIN_WINDOW, &stPqSrcTypeInfo, pu16SrcIdx);
    return bRet;
}

void HalDispHqpLoadSetting(void *pCtx)
{
    MDrv_PQ_LoadSettings(PQ_MAIN_WINDOW);
}

void HalDispHpqSetSrcId(void *pCtx, short unsigned int u16SrcId)
{
    MDrv_PQ_SetSrcType(PQ_MAIN_WINDOW, u16SrcId);
}

void HalDispHpqSetPnlId(void *pCtx, short unsigned int u16PnlId)
{
    short unsigned int u16PnlNum;

    u16PnlNum = MDrv_PQ_GetPnlNum(PQ_MAIN_WINDOW);
    if (u16PnlId < u16PnlNum)
    {
        MDrv_PQ_SetPnlId(PQ_MAIN_WINDOW, u16PnlId);
    }
}

void HalDispHpqLoadData(void *pCtx, unsigned char *pu8Data, long unsigned int u32DataSize)
{
    short unsigned int u16TblIdx;

    u16TblIdx = MDrv_PQ_GetTableIndex(PQ_MAIN_WINDOW, HAL_DISP_HPQ_PEAKING_IP_IDX);
    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, TblIdx:%d\n", __FUNCTION__, 144, u16TblIdx);
    MDrv_PQ_LoadTableData(PQ_MAIN_WINDOW, u16TblIdx, HAL_DISP_HPQ_PEAKING_IP_IDX, pu8Data, u32DataSize);
}

void HalDispHpqSetPeakingCoef(void *pCtx, short unsigned int u16Coef1, short unsigned int u16Coef2)
{
    void *pCmdqCtx = NULL;

    if (HalDispGetCmdqByCtx(pCtx, &pCmdqCtx))
    {
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_18_L, u16Coef1, 0x003F, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_18_L, u16Coef2 << 8, 0x3F00, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_19_L, u16Coef1, 0x003F, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_19_L, u16Coef2 << 8, 0x3F00, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_1A_L, u16Coef1, 0x003F, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_1A_L, u16Coef2 << 8, 0x3F00, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_1B_L, u16Coef1, 0x003F, pCmdqCtx);
        HalDispUtilityW2BYTEMSK(REG_DISP_HPQ_PEAKING_1B_L, u16Coef2 << 8, 0x3F00, pCmdqCtx);
    }
    else
    {
        DISP_ERR("%s %d, GetCmdqCtx Fail\n", __FUNCTION__, 166);
    }
}
