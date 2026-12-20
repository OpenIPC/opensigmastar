#define _HAL_DISP_MOP_IF_C_

#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../../pub/hal_disp_st.h"
#include "../inc/hal_disp_util.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../inc/hal_disp_mop.h"
#include "../inc/hal_disp_mop_if.h"

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define PARSING_MOP_ROT_ANGLE(x) (\
                            x == E_HAL_DISP_ROTATE_NONE    ? "Rotate 0"   :   \
                            x == E_HAL_DISP_ROTATE_90      ? "Rotate 90"  :   \
                            x == E_HAL_DISP_ROTATE_180     ? "Rotate 180" :   \
                            x == E_HAL_DISP_ROTATE_270     ? "Rotate 270" :   \
                            "UNKNOWN")

#define Count_str_align(crop_x) ((crop_x>>4)<<4)

#define Count_end_align(crop_x) (((crop_x)&0xF) ? ((((crop_x)>>4)+1) <<4): (crop_x))

typedef struct
{
    HalDispMopgGwinId_e eMopgId;
    short unsigned int u16GwinHst;
    unsigned char u8RealOrder;
    unsigned char bIsAttred;
    short unsigned int u16GwinVst;
}HalDispMopgLineBufOrder_t;

typedef struct
{
    unsigned char bRotEn;
    HalDispMopgGwinId_e eMopgId;
    HalDispRotateMode_e stRotAng;
}HalDispMopgRotateRecord_t;

unsigned char gbMopgInitNum[E_HAL_DISP_MOP_NUM] = {0};
HalDispMopgLineBufOrder_t gpMopgLbOdTbl[E_HAL_DISP_MOP_NUM][E_HAL_DISP_MOPG_ID_NUM];

HalDispMopgRotateRecord_t _gstMopgRotRec[E_HAL_DISP_MOP_NUM];

void* u32MopRotImiTotalAddr;
long unsigned int u32RotImiIniaddr = 0;
long unsigned int u32Rot0ImiYaddr[E_HAL_DISP_MOP_NUM];
long unsigned int u32Rot0ImiCaddr[E_HAL_DISP_MOP_NUM];
long unsigned int u32Rot1ImiYaddr[E_HAL_DISP_MOP_NUM];
long unsigned int u32Rot1ImiCaddr[E_HAL_DISP_MOP_NUM];
unsigned char bImiInit=0;
unsigned char bImiSetAddrInit=0;

inline HalDispMopId_e _HalDispMopIfMopIdMap(HalDispVideoLayerId_e eVdLyId)
{
    HalDispMopId_e eHalMopId = 0;
    switch(eVdLyId)
    {
        case E_HAL_DISP_LAYER_MOPG_ID:
        case E_HAL_DISP_LAYER_MOPS_ID:
            eHalMopId = E_HAL_DISP_MOPID_00;
            break;
        case E_HAL_DISP_LAYER_MOPG_VIDEO1_ID:
        case E_HAL_DISP_LAYER_MOPS_VIDEO1_ID:
            eHalMopId = E_HAL_DISP_MOPID_01;
            break;
        default:
            DISP_ERR("[HALMOP]%s %d, Video Layer ID %d not support\n", __FUNCTION__, 96,eVdLyId);
            eHalMopId = E_HAL_DISP_MOPID_00;
            break;
    }

    return eHalMopId;
}

void _HalDispMopIfSetAllMopgLineBufVal(void *pCtx, HalDispMopId_e eMopId)
{
    unsigned char bFirstAttred=0;
    int i=0;
    short unsigned int u16TmpHstr=0;
    unsigned char u8TmpOrder=0;

    for(i=0;i<gbMopgInitNum[eMopId];i++)
    {
        gpMopgLbOdTbl[eMopId][i].u8RealOrder=0;
        if(gpMopgLbOdTbl[eMopId][i].bIsAttred)
        {
            if(bFirstAttred==0)
            {
                gpMopgLbOdTbl[eMopId][i].u8RealOrder=0;
                u16TmpHstr = gpMopgLbOdTbl[eMopId][i].u16GwinHst;
                u8TmpOrder = gpMopgLbOdTbl[eMopId][i].u8RealOrder;
                HalDispMopgSetLineBufStr(pCtx, eMopId, gpMopgLbOdTbl[eMopId][i].eMopgId,
                                         gpMopgLbOdTbl[eMopId][i].u16GwinHst,
                                         gpMopgLbOdTbl[eMopId][i].u8RealOrder);
                bFirstAttred=1;
            }
            else
            {
                if(gpMopgLbOdTbl[eMopId][i].u16GwinHst == u16TmpHstr)
                {
                    gpMopgLbOdTbl[eMopId][i].u8RealOrder = u8TmpOrder;
                }
                else
                {
                    gpMopgLbOdTbl[eMopId][i].u8RealOrder = u8TmpOrder+1;
                    u8TmpOrder = gpMopgLbOdTbl[eMopId][i].u8RealOrder;
                    u16TmpHstr = gpMopgLbOdTbl[eMopId][i].u16GwinHst;
                }

                if((gpMopgLbOdTbl[eMopId][i].eMopgId==E_HAL_DISP_MOPG_ID_00)&&(gpMopgLbOdTbl[eMopId][i].u8RealOrder!=0))
                {
                    {
                        HalDispMopgSetLineBufStr(pCtx, eMopId, gpMopgLbOdTbl[eMopId][i].eMopgId,
                                                 gpMopgLbOdTbl[eMopId][i].u16GwinHst,
                                                 gpMopgLbOdTbl[eMopId][i].u8RealOrder);
                    }
                }
                else
                {
                    HalDispMopgSetLineBufStr(pCtx, eMopId, gpMopgLbOdTbl[eMopId][i].eMopgId,
                                             gpMopgLbOdTbl[eMopId][i].u16GwinHst,
                                             gpMopgLbOdTbl[eMopId][i].u8RealOrder);
                }
            }
        }
        DISP_DBG(DISP_DBG_LEVEL_HAL, "[%d] ID=%d, Win_st=%d, order=%d, attred=%d\n",i, gpMopgLbOdTbl[eMopId][i].eMopgId,gpMopgLbOdTbl[eMopId][i].u16GwinHst,gpMopgLbOdTbl[eMopId][i].u8RealOrder,gpMopgLbOdTbl[eMopId][i].bIsAttred);
    }
}

void _HalDispMopIfSetMopgWinIsUsedForLbstart(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId,unsigned char bAttred)
{
    int i=0;
    for(i=0;i<gbMopgInitNum[eMopId];i++)
    {
        if(gpMopgLbOdTbl[eMopId][i].eMopgId == eMopgId)
        {
            gpMopgLbOdTbl[eMopId][i].bIsAttred = bAttred;
        }
    }
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, MOPG num=%d in use, set gop=%d, en=%d\n", __FUNCTION__, 200, gbMopgInitNum[eMopId],eMopgId,bAttred);
    _HalDispMopIfSetAllMopgLineBufVal(pCtx, eMopId);
}

void _HalDispMopIfSetMopgLineBufOrder(void *pCtx, HalDispMopId_e eMopId, HalDispMopgGwinId_e eMopgId,short unsigned int Hstr, unsigned char bEn,short unsigned int Vstr)
{
    unsigned char i=0;
    unsigned char bFoundOrder=0;
    unsigned char bFoundId=0;
    HalDispMopgGwinId_e eTmpId=0;
    HalDispMopgGwinId_e eTmpId2=0;
    short unsigned int u16TmpHstr=0;
    short unsigned int u16TmpHstr2=0;
    short unsigned int u16TmpVstr=0;
    short unsigned int u16TmpVstr2=0;

    unsigned char bTmpAttred=0;
    unsigned char bTmpAttred2=0;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, set MOPG_id=%d Hst=%d\n", __FUNCTION__, 219, eMopgId,Hstr);

    for(i=0;i<gbMopgInitNum[eMopId];i++)
    {
        if(i==(gbMopgInitNum[eMopId]-1))
        {
            if(!bFoundOrder)
            {
                bFoundId=1;
                bFoundOrder = 1;
                gpMopgLbOdTbl[eMopId][i].eMopgId = eMopgId;
                gpMopgLbOdTbl[eMopId][i].u16GwinHst = Hstr;
                gpMopgLbOdTbl[eMopId][i].u16GwinVst = Vstr;

                gpMopgLbOdTbl[eMopId][i].bIsAttred = bEn;
                break;
            }
        }
        if(!bFoundId)
        {
            if(!bFoundOrder)
            {
                if(gpMopgLbOdTbl[eMopId][i].eMopgId ==eMopgId)
                {
                    bFoundId=1;
                    gpMopgLbOdTbl[eMopId][i].eMopgId = gpMopgLbOdTbl[eMopId][i+1].eMopgId;
                    gpMopgLbOdTbl[eMopId][i].u16GwinHst = gpMopgLbOdTbl[eMopId][i+1].u16GwinHst;
                    gpMopgLbOdTbl[eMopId][i].u16GwinVst = gpMopgLbOdTbl[eMopId][i+1].u16GwinVst;
                    gpMopgLbOdTbl[eMopId][i].bIsAttred = gpMopgLbOdTbl[eMopId][i+1].bIsAttred;
                    if(gpMopgLbOdTbl[eMopId][i].u16GwinHst < Hstr)
                    {
                        bFoundOrder=0;
                    }
                    else
                    {
                        bFoundOrder = 1;
                        gpMopgLbOdTbl[eMopId][i].eMopgId = eMopgId;
                        gpMopgLbOdTbl[eMopId][i].u16GwinHst = Hstr;
                        gpMopgLbOdTbl[eMopId][i].u16GwinVst = Vstr;

                        gpMopgLbOdTbl[eMopId][i].bIsAttred = bEn;
                    }
                }
                else
                {
                    if(gpMopgLbOdTbl[eMopId][i].u16GwinHst < Hstr)
                    {
                        bFoundOrder=0;
                    }
                    else
                    {
                        bFoundOrder = 1;
                        eTmpId = gpMopgLbOdTbl[eMopId][i].eMopgId;
                        u16TmpHstr = gpMopgLbOdTbl[eMopId][i].u16GwinHst;
                        u16TmpVstr = gpMopgLbOdTbl[eMopId][i].u16GwinVst;
                        bTmpAttred = gpMopgLbOdTbl[eMopId][i].bIsAttred;
                        gpMopgLbOdTbl[eMopId][i].eMopgId = eMopgId;
                        gpMopgLbOdTbl[eMopId][i].u16GwinHst = Hstr;
                        gpMopgLbOdTbl[eMopId][i].u16GwinVst = Vstr;

                        gpMopgLbOdTbl[eMopId][i].bIsAttred = bEn;
                    }
                }
            }
            else
            {
                if(gpMopgLbOdTbl[eMopId][i].eMopgId ==eMopgId)
                {
                    bFoundId=1;
                    gpMopgLbOdTbl[eMopId][i].eMopgId = eTmpId;
                    gpMopgLbOdTbl[eMopId][i].u16GwinHst = u16TmpHstr;
                    gpMopgLbOdTbl[eMopId][i].u16GwinVst = u16TmpVstr;
                    gpMopgLbOdTbl[eMopId][i].bIsAttred = bTmpAttred;
                }
                else
                {
                    bFoundId=0;
                    eTmpId2 = gpMopgLbOdTbl[eMopId][i].eMopgId;
                    u16TmpHstr2 = gpMopgLbOdTbl[eMopId][i].u16GwinHst;
                    u16TmpVstr2 = gpMopgLbOdTbl[eMopId][i].u16GwinVst;
                    bTmpAttred2 = gpMopgLbOdTbl[eMopId][i].bIsAttred;
                    gpMopgLbOdTbl[eMopId][i].eMopgId = eTmpId;
                    gpMopgLbOdTbl[eMopId][i].u16GwinHst = u16TmpHstr;
                    gpMopgLbOdTbl[eMopId][i].u16GwinVst = u16TmpVstr;
                    gpMopgLbOdTbl[eMopId][i].bIsAttred = bTmpAttred;
                    eTmpId = eTmpId2;
                    u16TmpHstr = u16TmpHstr2;
                    u16TmpVstr = u16TmpVstr2;
                    bTmpAttred = bTmpAttred2;
                }
            }
        }
        else
        {
            if(!bFoundOrder)
            {
                gpMopgLbOdTbl[eMopId][i].eMopgId = gpMopgLbOdTbl[eMopId][i+1].eMopgId;
                gpMopgLbOdTbl[eMopId][i].u16GwinHst = gpMopgLbOdTbl[eMopId][i+1].u16GwinHst;
                gpMopgLbOdTbl[eMopId][i].u16GwinVst = gpMopgLbOdTbl[eMopId][i+1].u16GwinVst;
                gpMopgLbOdTbl[eMopId][i].bIsAttred = gpMopgLbOdTbl[eMopId][i+1].bIsAttred;
                if(gpMopgLbOdTbl[eMopId][i].u16GwinHst < Hstr)
                {
                    bFoundOrder=0;
                }
                else
                {
                    bFoundOrder = 1;
                    gpMopgLbOdTbl[eMopId][i].eMopgId = eMopgId;
                    gpMopgLbOdTbl[eMopId][i].u16GwinHst = Hstr;
                    gpMopgLbOdTbl[eMopId][i].u16GwinVst = Vstr;

                    gpMopgLbOdTbl[eMopId][i].bIsAttred = bEn;
                }
            }
            else
            {
                break;
            }
        }
    }

    u16TmpHstr=0;
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, MOPG num=%d in use\n", __FUNCTION__, 341, gbMopgInitNum[eMopId]);

    _HalDispMopIfSetAllMopgLineBufVal(pCtx, eMopId);
}

inline void _HalDispMopIfSetMopRotImiAddrManage(HalDispMopId_e eMopId, unsigned char bMopRotId, long unsigned int u32Ysize, long unsigned int u32Csize)
{
    long unsigned int u32TmpAddr=0;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, rot_id=%d, Ysize=0x%lx, Csize=0x%lx\n",
            __FUNCTION__, 352,
            bMopRotId,u32Ysize,u32Csize);

    if(bMopRotId==0)
    {
        u32TmpAddr = u32Rot1ImiYaddr[eMopId];
        u32Rot0ImiCaddr[eMopId] = u32Rot0ImiYaddr[eMopId] + u32Ysize;
        u32Rot1ImiYaddr[eMopId] = u32Rot0ImiCaddr[eMopId] + u32Csize;
        u32Rot1ImiCaddr[eMopId] = u32Rot1ImiCaddr[eMopId] + u32Rot1ImiYaddr[eMopId] - u32TmpAddr;
        if(eMopId == E_HAL_DISP_MOPID_00)
        {
            u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] = u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] + u32Rot1ImiYaddr[eMopId] - u32TmpAddr;
            u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01] = u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01] + u32Rot1ImiYaddr[eMopId] - u32TmpAddr;
            u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01] = u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01] + u32Rot1ImiYaddr[eMopId] - u32TmpAddr;
            u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01] = u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01] + u32Rot1ImiYaddr[eMopId] - u32TmpAddr;
        }
    }
    else
    {
        u32Rot1ImiCaddr[eMopId] = u32Rot1ImiYaddr[eMopId] + u32Ysize;
        if(eMopId == E_HAL_DISP_MOPID_00)
        {
            u32TmpAddr = u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01];
            u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] = u32Rot1ImiCaddr[eMopId] + u32Csize;
            u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01] = u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01] + u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] - u32TmpAddr;
            u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01] = u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01] + u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] - u32TmpAddr;
            u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01] = u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01] + u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01] - u32TmpAddr;
        }
    }
}

void _HalDispMopIfSetMopRotImiIniAddrManage(long unsigned int u32ImiStartAddr)
{
    HalDispMopId_e eMopId = 0;
    long unsigned int u32TmpIniAddr = 0;

    u32TmpIniAddr = u32RotImiIniaddr;
    u32RotImiIniaddr = u32ImiStartAddr;

    if(!bImiInit)
    {
        for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
        {
            u32Rot0ImiYaddr[eMopId]=u32RotImiIniaddr;
            u32Rot0ImiCaddr[eMopId]=u32RotImiIniaddr;
            u32Rot1ImiYaddr[eMopId]=u32RotImiIniaddr;
            u32Rot1ImiCaddr[eMopId]=u32RotImiIniaddr;
        }
        bImiInit=1;
    }

    if(!bImiSetAddrInit)
    {
        bImiSetAddrInit=1;
    }

    for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
    {
        u32Rot0ImiYaddr[eMopId]=u32Rot0ImiYaddr[eMopId] + u32RotImiIniaddr - u32TmpIniAddr;
        u32Rot0ImiCaddr[eMopId]=u32Rot0ImiCaddr[eMopId] + u32RotImiIniaddr - u32TmpIniAddr;
        u32Rot1ImiYaddr[eMopId]=u32Rot1ImiYaddr[eMopId] + u32RotImiIniaddr - u32TmpIniAddr;
        u32Rot1ImiCaddr[eMopId]=u32Rot1ImiCaddr[eMopId] + u32RotImiIniaddr - u32TmpIniAddr;
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstInputPortContain->u16FlipFrontPorchCnt = 0;

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 438, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void HalDispMopIfSetInputPortInit(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    static unsigned char sbMopgHwInit = 0;
    static unsigned char sbMopsHwInit = 0;
    static unsigned char sbMopRotHwInit = 0;

    HalDispMopgGwinId_e stTemp = 0;
    unsigned char i = 0;
    unsigned char j = 0;
    unsigned char k = 0;
    unsigned char bPortInit = 0;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    if(!sbMopRotHwInit)
    {
        HalDispMopRotInit(pCtx);
        for(k=0; k<E_HAL_DISP_MOP_NUM; k++)
        {
            _gstMopgRotRec[k].bRotEn = 0;
            _gstMopgRotRec[k].eMopgId = E_HAL_DISP_MOPG_ID_NUM;
            _gstMopgRotRec[k].stRotAng = E_HAL_DISP_ROTATE_NONE;
        }
        sbMopRotHwInit=1;
    }

    if(pstVidLayerContain)
    {
        if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
           (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
        {
            if(sbMopgHwInit==0)
            {
                HalDispMopgInit(pCtx);
                sbMopgHwInit=1;
            }

            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, init Port_id:%ld\n", __FUNCTION__, 495, pstInputPortContain->u32PortId);
            HalDispMopgGwinEn(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, FALSE);
            HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 1, 1);
            HalDispMopgSetGwinParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0, 0, 1, 1);
            for(i=0;i<gbMopgInitNum[eMopId];i++)
            {
                if(gpMopgLbOdTbl[eMopId][i].eMopgId == pstInputPortContain->u32PortId)
                {
                    bPortInit=1;
                    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Port_id:%ld has been initialized, reinit\n", __FUNCTION__, 504, pstInputPortContain->u32PortId);
                    break;
                }
            }
            if(bPortInit)
            {
                stTemp = gpMopgLbOdTbl[eMopId][i].eMopgId;
                for(j=i;j>0;j--)
                {
                    gpMopgLbOdTbl[eMopId][j].eMopgId = gpMopgLbOdTbl[eMopId][j-1].eMopgId;
                    gpMopgLbOdTbl[eMopId][j].u16GwinHst = gpMopgLbOdTbl[eMopId][j-1].u16GwinHst;
                    gpMopgLbOdTbl[eMopId][j].u8RealOrder = gpMopgLbOdTbl[eMopId][j-1].u8RealOrder;
                    gpMopgLbOdTbl[eMopId][j].u16GwinVst = gpMopgLbOdTbl[eMopId][j-1].u16GwinVst;
                    gpMopgLbOdTbl[eMopId][j].bIsAttred = gpMopgLbOdTbl[eMopId][j-1].bIsAttred;
                }
                gpMopgLbOdTbl[eMopId][0].eMopgId = stTemp;
                gpMopgLbOdTbl[eMopId][0].u16GwinHst = 0;
                gpMopgLbOdTbl[eMopId][0].u8RealOrder = 0;
                gpMopgLbOdTbl[eMopId][0].u16GwinVst = 0;
                gpMopgLbOdTbl[eMopId][0].bIsAttred = 0;
            }
            if(!bPortInit && (gbMopgInitNum[eMopId]<E_HAL_DISP_MOPG_ID_NUM))
            {
                for(i=gbMopgInitNum[eMopId];i>0;i--)
                {
                    gpMopgLbOdTbl[eMopId][i].eMopgId = gpMopgLbOdTbl[eMopId][i-1].eMopgId;
                    gpMopgLbOdTbl[eMopId][i].u16GwinHst = gpMopgLbOdTbl[eMopId][i-1].u16GwinHst;
                    gpMopgLbOdTbl[eMopId][i].u8RealOrder = gpMopgLbOdTbl[eMopId][i-1].u8RealOrder;
                    gpMopgLbOdTbl[eMopId][i].u16GwinVst = gpMopgLbOdTbl[eMopId][i-1].u16GwinVst;
                    gpMopgLbOdTbl[eMopId][i].bIsAttred = gpMopgLbOdTbl[eMopId][i-1].bIsAttred;
                }
                gpMopgLbOdTbl[eMopId][0].eMopgId = (HalDispMopgGwinId_e)pstInputPortContain->u32PortId;
                gpMopgLbOdTbl[eMopId][0].u16GwinHst = 0;
                gpMopgLbOdTbl[eMopId][0].u8RealOrder = 0;
                gpMopgLbOdTbl[eMopId][0].u16GwinVst = 0;
                gpMopgLbOdTbl[eMopId][0].bIsAttred = 0;
                gbMopgInitNum[eMopId]++;
            }
        }
        else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
                (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
        {
            if(sbMopsHwInit==0)
            {
                HalDispMopsInit(pCtx);
                sbMopsHwInit=1;

                if(!sbMopgHwInit)
                {
                    HalDispMopgInit(pCtx);
                    sbMopgHwInit=1;
                }
            }

            HalDispMopsGwinEn(pCtx, eMopId, FALSE);
            HalDispMopsSetSourceParam(pCtx, eMopId, 0, 0);
            HalDispMopsSetGwinParam(pCtx, eMopId, 0, 0, 1, 1);
        }
        else
        {
            DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 569, pstInputPortContain->u32PortId);
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld VidoeLayer Not Bind\n", __FUNCTION__, 574, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    unsigned char *pbEnable = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pbEnable = (unsigned char *)pCfg;

    if(pstInputPortContain->bEnable == 0 && *pbEnable == 1)
    {
        pstInputPortContain->u16FlipFrontPorchCnt = 0;
    }

    pstInputPortContain->bEnable = *pbEnable;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, 598,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, En:%d\n", __FUNCTION__, 600, *pbEnable);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 605, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void HalDispMopIfSetInputPortEnable(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    unsigned char *pbEnable = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pbEnable = (unsigned char *)pCfg;

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        _HalDispMopIfSetMopgWinIsUsedForLbstart(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, *pbEnable);

        HalDispMopgGwinEn(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, *pbEnable);
    }
    else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        HalDispMopsGwinEn(pCtx, eMopId, *pbEnable);
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 642, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortAttr_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortAttr_t *)pCfg;

    memcpy(&pstInputPortContain->stAttr, pstHalInputPortCfg, sizeof(HalDispInputPortAttr_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, 661,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Disp(%d %d %d %d) Src(%d %d)\n",
        __FUNCTION__, 663,
        pstHalInputPortCfg->stDispWin.u16X, pstHalInputPortCfg->stDispWin.u16Y,
        pstHalInputPortCfg->stDispWin.u16Width, pstHalInputPortCfg->stDispWin.u16Height,
        pstHalInputPortCfg->u16SrcWidth, pstHalInputPortCfg->u16SrcHeight);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 672, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void HalDispMopIfSetInputPortAttr(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortAttr_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    short unsigned int u16Hratio = 0x1000;
    short unsigned int u16Vratio = 0x1000;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortAttr_t *)pCfg;
    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->u16SrcWidth,
                                                                              pstHalInputPortCfg->u16SrcHeight);
        HalDispMopgSetGwinParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->stDispWin.u16X,
                                                                            pstHalInputPortCfg->stDispWin.u16Y,
                                                                            pstHalInputPortCfg->stDispWin.u16Width,
                                                                            pstHalInputPortCfg->stDispWin.u16Height);
        _HalDispMopIfSetMopgLineBufOrder(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId,pstHalInputPortCfg->stDispWin.u16X
                                                                                         ,pstInputPortContain->bEnable
                                                                                         ,pstHalInputPortCfg->stDispWin.u16Y);
        if(pstHalInputPortCfg->stDispWin.u16Width > pstHalInputPortCfg->u16SrcWidth)
        {
            u16Hratio = ((pstHalInputPortCfg->u16SrcWidth*4096)/pstHalInputPortCfg->stDispWin.u16Width);
            HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
        }
        else
        {
            u16Hratio = 0x1000;
            HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
        }
        if(pstHalInputPortCfg->stDispWin.u16Height > pstHalInputPortCfg->u16SrcHeight)
        {
            u16Vratio = ((pstHalInputPortCfg->u16SrcHeight*4096)/pstHalInputPortCfg->stDispWin.u16Height);
            HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
        }
        else
        {
            u16Vratio = 0x1000;
            HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
        }
    }
    else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        HalDispMopsSetSourceParam(pCtx, eMopId, pstHalInputPortCfg->u16SrcWidth,
                                  pstHalInputPortCfg->u16SrcHeight);
        HalDispMopsSetGwinParam(pCtx, eMopId, pstHalInputPortCfg->stDispWin.u16X,
                                pstHalInputPortCfg->stDispWin.u16Y,
                                pstHalInputPortCfg->stDispWin.u16Width,
                                pstHalInputPortCfg->stDispWin.u16Height);
        if(pstHalInputPortCfg->stDispWin.u16Width > pstHalInputPortCfg->u16SrcWidth)
        {
            u16Hratio = ((pstHalInputPortCfg->u16SrcWidth*4096)/pstHalInputPortCfg->stDispWin.u16Width);
            HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
        }
        else
        {
            u16Hratio = 0x1000;
            HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
        }
        if(pstHalInputPortCfg->stDispWin.u16Height > pstHalInputPortCfg->u16SrcHeight)
        {
            u16Vratio = ((pstHalInputPortCfg->u16SrcHeight*4096)/pstHalInputPortCfg->stDispWin.u16Height);
            HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
        }
        else
        {
            u16Vratio = 0x1000;
            HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 759, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    short unsigned int i;
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVideoFrameData_t *pstFramedata = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];

    pstFramedata = (HalDispVideoFrameData_t *)pCfg;

    if(enRet == E_HAL_DISP_QUERY_RET_OK)
    {
        memcpy(&pstInputPortContain->stFrameData, pstFramedata, sizeof(HalDispVideoFrameData_t));

        for(i=0; i<3; i++)
         {
             if(pstInputPortContain->stFrameData.au64PhyAddr[i]&0xF)
             {
                 enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                 DISP_ERR("%s %d, PHY_ADDR should be 16 align, addr[%d](%08llx)\n", __FUNCTION__, 819,i, pstInputPortContain->stFrameData.au64PhyAddr[i]);
             }

             if(pstInputPortContain->stFrameData.au32Stride[i]&0xF)
             {
                 enRet = E_HAL_DISP_QUERY_RET_CFGERR;
                 DISP_ERR("%s %d, Stride should be 16 align, addr[%d](%ld)\n", __FUNCTION__, 825,i, pstInputPortContain->stFrameData.au32Stride[i]);
             }
         }

        if(pstFramedata->ePixelFormat == E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV ||
           pstFramedata->ePixelFormat == E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        {
            for(i=0; i<3; i++)
            {
                pstInputPortContain->stFrameData.au32Stride[i] /= 2;

               if(i==1)
               {
                   pstInputPortContain->stFrameData.au64PhyAddr[1] =
                    pstInputPortContain->stFrameData.au64PhyAddr[0] + 0x10;
               }
            }
        }

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Fmt:%s, PhyAddr(%08llx, %08llx, %08llx), Stride(%ld %ld %ld)\n",
            __FUNCTION__, 844,
            PARSING_HAL_PIXEL_FMT(pstInputPortContain->stFrameData.ePixelFormat),
            pstInputPortContain->stFrameData.au64PhyAddr[0], pstInputPortContain->stFrameData.au64PhyAddr[1], pstInputPortContain->stFrameData.au64PhyAddr[2],
            pstInputPortContain->stFrameData.au32Stride[0], pstInputPortContain->stFrameData.au32Stride[1], pstInputPortContain->stFrameData.au32Stride[2]);

        if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
        {
            enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 853, pstInputPortContain->u32PortId);
        }
    }

    return enRet;
}

void HalDispMopIfSetInputPortFlip(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    long long unsigned int u64Yaddr=0;
    long long unsigned int u64Caddr=0;
    unsigned char u8AddrOffset=0;
    short unsigned int u16tempRotInW = 0;
    short unsigned int u16RotDummyPix = 0;
    short unsigned int u16tempRotInH = 0;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0] +
               pstInputPortContain->stCrop.u16Y * pstInputPortContain->stFrameData.au32Stride[0]+
               pstInputPortContain->stCrop.u16X;

    u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1] +
               (pstInputPortContain->stCrop.u16Y/2) * pstInputPortContain->stFrameData.au32Stride[0]+
               pstInputPortContain->stCrop.u16X;

    u8AddrOffset = (unsigned char)(pstInputPortContain->stCrop.u16X & 0xF);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
        {
            u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0];
            u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1];

            HalDispMopRot0BlkNum(pCtx, eMopId, pstInputPortContain->stFrameData.au32Stride[0]);

            u16tempRotInW = pstInputPortContain->stCrop.u16X + pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }

            HalDispMopRot0SourceWidth(pCtx, eMopId, u16tempRotInW);

            u16tempRotInH = Count_end_align(pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight) -
                            Count_str_align(pstInputPortContain->stCrop.u16Y);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispMopIfSetMopRotImiAddrManage(eMopId, 0, (u16tempRotInH*16), (u16tempRotInH*8));

            if(!bImiSetAddrInit)
            {
                DISP_ERR("%s %d, Imi address is not set!\n", __FUNCTION__, 929);
            }

            HalDispMopRot0SetReadYAddr(pCtx, eMopId, u64Yaddr);
            HalDispMopRot0SetReadCAddr(pCtx, eMopId, u64Caddr);

            HalDispMopRot0SetWriteYAddr(pCtx, eMopId, u32Rot0ImiYaddr[eMopId]);
            HalDispMopRot0SetWriteCAddr(pCtx, eMopId, u32Rot0ImiCaddr[eMopId]);

            HalDispMopgSetYAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr[eMopId]);
            HalDispMopgSetCAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr[eMopId]);

            HalDispMopRot0SetPixDummy(pCtx, eMopId, u8AddrOffset);

            HalDispMopRot1SetWriteYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopRot1SetWriteCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            HalDispMopsSetYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopsSetCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);
            if(eMopId == E_HAL_DISP_MOPID_00)
            {
                HalDispMopRot0SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot0SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopgSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopgSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopRot1SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot1SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopsSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopsSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);
            }
        }
        else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
        {
            u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0];
            u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1];

            HalDispMopRot0BlkNum(pCtx, eMopId, pstInputPortContain->stFrameData.au32Stride[0]);

            u16tempRotInW = pstInputPortContain->stCrop.u16X + pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }

            HalDispMopRot0SourceWidth(pCtx, eMopId, u16tempRotInW);

            u16tempRotInH = Count_end_align(pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight) -
                            Count_str_align(pstInputPortContain->stCrop.u16Y);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispMopIfSetMopRotImiAddrManage(eMopId, 0, (u16tempRotInH*16), (u16tempRotInH*8));

            if(!bImiSetAddrInit)
            {
                DISP_ERR("%s %d, Imi address is not set!\n", __FUNCTION__, 1006);
            }

            HalDispMopRot0SetReadYAddr(pCtx, eMopId, u64Yaddr);
            HalDispMopRot0SetReadCAddr(pCtx, eMopId, u64Caddr);

            HalDispMopRot0SetWriteYAddr(pCtx, eMopId, (long unsigned int)u32Rot0ImiYaddr[eMopId]);
            HalDispMopRot0SetWriteCAddr(pCtx, eMopId, (long unsigned int)u32Rot0ImiCaddr[eMopId]);

            HalDispMopgSetYAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, (long unsigned int)u32Rot0ImiYaddr[eMopId]);
            HalDispMopgSetCAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, (long unsigned int)u32Rot0ImiCaddr[eMopId]);

            u8AddrOffset = u16tempRotInW-u8AddrOffset-pstInputPortContain->stAttr.u16SrcWidth - Count_str_align(pstInputPortContain->stCrop.u16X);
            HalDispMopRot0SetPixDummy(pCtx, eMopId, u8AddrOffset);

            HalDispMopRot1SetWriteYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopRot1SetWriteCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            HalDispMopsSetYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopsSetCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);
            if(eMopId == E_HAL_DISP_MOPID_00)
            {
                HalDispMopRot0SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot0SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopgSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopgSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopRot1SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot1SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopsSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopsSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);
            }
        }
        else
        {
            HalDispMopgSetYAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u64Yaddr);
            HalDispMopgSetCAddr(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u64Caddr);
            HalDispMopgSetPitch(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstInputPortContain->stFrameData.au32Stride[0]);
            HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u8AddrOffset);
            if(u8AddrOffset)
            {
                HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, (pstInputPortContain->stAttr.u16SrcWidth+u8AddrOffset),
                                                                                  pstInputPortContain->stAttr.u16SrcHeight);
            }
        }
    }
    else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
        {
            u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0];
            u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1];

            HalDispMopRot1BlkNum(pCtx, eMopId, pstInputPortContain->stFrameData.au32Stride[0]);

            u16tempRotInW = pstInputPortContain->stCrop.u16X + pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }

            HalDispMopRot1SourceWidth(pCtx, eMopId, u16tempRotInW);

            u16tempRotInH = Count_end_align(pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight) -
                            Count_str_align(pstInputPortContain->stCrop.u16Y);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispMopIfSetMopRotImiAddrManage(eMopId, 1, (u16tempRotInH*16), (u16tempRotInH*8));

            if(!bImiSetAddrInit)
            {
                DISP_ERR("%s %d, Imi address is not set!\n", __FUNCTION__, 1099);
            }

            HalDispMopRot1SetReadYAddr(pCtx, eMopId, u64Yaddr);
            HalDispMopRot1SetReadCAddr(pCtx, eMopId, u64Caddr);

            HalDispMopRot1SetWriteYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopRot1SetWriteCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            HalDispMopsSetYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopsSetCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            HalDispMopRot1SetPixDummy(pCtx, eMopId, u8AddrOffset);

            if(eMopId == E_HAL_DISP_MOPID_00)
            {
                HalDispMopRot0SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot0SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopgSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopgSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopRot1SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot1SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopsSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopsSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);
            }
        }
        else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
        {
            u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0];
            u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1];

            HalDispMopRot1BlkNum(pCtx, eMopId, pstInputPortContain->stFrameData.au32Stride[0]);

            u16tempRotInW = pstInputPortContain->stCrop.u16X + pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }

            HalDispMopRot1SourceWidth(pCtx, eMopId, u16tempRotInW);

            u16tempRotInH = Count_end_align(pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight) -
                            Count_str_align(pstInputPortContain->stCrop.u16Y);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispMopIfSetMopRotImiAddrManage(eMopId, 1, (u16tempRotInH*16), (u16tempRotInH*8));

            if(!bImiSetAddrInit)
            {
                DISP_ERR("%s %d, Imi address is not set!\n", __FUNCTION__, 1165);
            }

            HalDispMopRot1SetReadYAddr(pCtx, eMopId, u64Yaddr);
            HalDispMopRot1SetReadCAddr(pCtx, eMopId, u64Caddr);

            HalDispMopRot1SetWriteYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopRot1SetWriteCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            HalDispMopsSetYAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiYaddr[eMopId]);
            HalDispMopsSetCAddr(pCtx, eMopId, (long unsigned int)u32Rot1ImiCaddr[eMopId]);

            u8AddrOffset = u16tempRotInW-u8AddrOffset-pstInputPortContain->stAttr.u16SrcWidth - Count_str_align(pstInputPortContain->stCrop.u16X);
            HalDispMopRot1SetPixDummy(pCtx, eMopId, u8AddrOffset);

            if(eMopId == E_HAL_DISP_MOPID_00)
            {
                HalDispMopRot0SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot0SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopgSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopgSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopRot1SetWriteYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopRot1SetWriteCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);

                HalDispMopsSetYAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiYaddr[E_HAL_DISP_MOPID_01]);
                HalDispMopsSetCAddr(pCtx, E_HAL_DISP_MOPID_01, (long unsigned int)u32Rot1ImiCaddr[E_HAL_DISP_MOPID_01]);
            }
        }
        else
        {
            HalDispMopsSetYAddr(pCtx, eMopId, u64Yaddr);
            HalDispMopsSetCAddr(pCtx, eMopId, u64Caddr);
            HalDispMopsSetPitch(pCtx, eMopId, pstInputPortContain->stFrameData.au32Stride[0]);
            HalDispMopsSetAddr16Offset(pCtx, eMopId, u8AddrOffset);
            if(u8AddrOffset)
            {
                HalDispMopsSetSourceParam(pCtx, eMopId, (pstInputPortContain->stAttr.u16SrcWidth+u8AddrOffset),pstInputPortContain->stAttr.u16SrcHeight);
            }
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 1213, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortRotate(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortRotate_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortRotate_t *)pCfg;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, 1232,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    if(!bImiInit)
    {
        for(eMopId = E_HAL_DISP_MOPID_00; eMopId < E_HAL_DISP_MOP_NUM; eMopId++)
        {
            u32Rot0ImiYaddr[eMopId]=u32RotImiIniaddr;
            u32Rot0ImiCaddr[eMopId]=u32RotImiIniaddr;
            u32Rot1ImiYaddr[eMopId]=u32RotImiIniaddr;
            u32Rot1ImiCaddr[eMopId]=u32RotImiIniaddr;
        }
        bImiInit=1;
    }

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        if((_gstMopgRotRec[eMopId].bRotEn)&&(pstInputPortContain->u32PortId!=_gstMopgRotRec[eMopId].eMopgId))
        {
            DISP_ERR("%s error, MOPG rotate only support one window\n", __FUNCTION__);
            DISP_ERR("%s %d, MOPG rotate is used by mopg_id=%d\n", __FUNCTION__, 1264, _gstMopgRotRec[eMopId].eMopgId);
            return E_HAL_DISP_QUERY_RET_CFGERR;
        }
        else
        {
            if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
            {
                _gstMopgRotRec[eMopId].bRotEn = 0;
                HalDispMopgSetDmaYFifoThrd(pCtx, eMopId, 0x30, 0);
                HalDispMopgSetDmaCFifoThrd(pCtx, eMopId, 0x30, 0);
                HalDispMopgSetFf0DmaFifoThrd(pCtx, eMopId, 0x4040, 0);
            }
            else if((pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)||
                    (pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270))
            {
                _gstMopgRotRec[eMopId].bRotEn = 1;
                HalDispMopgSetDmaYFifoThrd(pCtx, eMopId, 0xF8, 0);
                HalDispMopgSetDmaCFifoThrd(pCtx, eMopId, 0xD0, 0);
                HalDispMopgSetFf0DmaFifoThrd(pCtx, eMopId, 0x2020, 0);
            }
            else
            {
                _gstMopgRotRec[eMopId].bRotEn = 0;
                DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, 1287, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
                return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            }
            _gstMopgRotRec[eMopId].eMopgId = (HalDispMopgGwinId_e)pstInputPortContain->u32PortId;
            _gstMopgRotRec[eMopId].stRotAng = pstHalInputPortCfg->enRotate;
        }
    }
    else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        if((pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_NONE)&&
           (pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_90)&&
           (pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_270))
        {
            DISP_ERR("%s %d, MOPS %s is not supported\n", __FUNCTION__, 1301, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
            return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        }

        if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
        {
            HalDispMopsSetDmaYFifoThrd(pCtx, eMopId, 0x30, 0);
            HalDispMopsSetDmaCFifoThrd(pCtx, eMopId, 0x30, 0);
            HalDispMopsSetFf0DmaFifoThrd(pCtx, eMopId, 0x4040, 0);
        }
        else
        {
            HalDispMopsSetDmaYFifoThrd(pCtx, eMopId, 0xF8, 0);
            HalDispMopsSetDmaCFifoThrd(pCtx, eMopId, 0xD0, 0);
            HalDispMopsSetFf0DmaFifoThrd(pCtx, eMopId, 0x2020, 0);
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 1322, pstInputPortContain->u32PortId);
    }

    memcpy(&pstInputPortContain->stRot, pstHalInputPortCfg, sizeof(HalDispInputPortRotate_t));

    return enRet;
}

void HalDispMopIfSetInputPortRotate(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortRotate_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    short unsigned int u16Hratio = 0x1000;
    short unsigned int u16Vratio = 0x1000;
    short unsigned int u16tempRotInH = 0;
    short unsigned int u16RotDummyPix = 0;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortRotate_t *)pCfg;
    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, debug, MOPID=%d, rot_ang=%s, source_height=%d\n", __FUNCTION__, 1348,eMopId, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate),pstInputPortContain->stAttr.u16SrcHeight);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
   (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
        {
            HalDispMopRot0En(pCtx, eMopId, FALSE);
            HalDispMopRot0SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)
        {
            HalDispMopRot0En(pCtx, eMopId, TRUE);
            HalDispMopRot0SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);

            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(pCtx, eMopId, u16tempRotInH);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopgSetPitch(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempRotInH);

            HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16RotDummyPix);

            HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                                       pstInputPortContain->stAttr.u16SrcHeight,
                                       pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270)
        {
            HalDispMopRot0En(pCtx, eMopId, TRUE);
            HalDispMopRot0SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(pCtx, eMopId, u16tempRotInH);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopgSetPitch(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempRotInH);

            HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                                       pstInputPortContain->stAttr.u16SrcHeight,
                                       pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }

            HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0);
        }
        else
        {
            HalDispMopRot0En(pCtx, eMopId, FALSE);
            HalDispMopRot0SetRotateMode(pCtx, eMopId, E_HAL_DISP_ROTATE_NONE);
            DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, 1454, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
        }
    }
    else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
        {
            HalDispMopRot1En(pCtx, eMopId, FALSE);
            HalDispMopRot1SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)
        {
            HalDispMopRot1En(pCtx, eMopId, TRUE);
            HalDispMopRot1SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);

            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(pCtx, eMopId, u16tempRotInH);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(pCtx, eMopId, u16tempRotInH);

            HalDispMopsSetAddr16Offset(pCtx, eMopId, u16RotDummyPix);

            HalDispMopsSetSourceParam(pCtx, eMopId, pstInputPortContain->stAttr.u16SrcHeight,
                                      pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270)
        {
            HalDispMopRot1En(pCtx, eMopId, TRUE);
            HalDispMopRot1SetRotateMode(pCtx, eMopId, pstHalInputPortCfg->enRotate);

            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(pCtx, eMopId, u16tempRotInH);

            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(pCtx, eMopId, u16tempRotInH);

            HalDispMopsSetSourceParam(pCtx, eMopId, pstInputPortContain->stAttr.u16SrcHeight,
                                      pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }

            HalDispMopsSetAddr16Offset(pCtx, eMopId, 0);
        }
        else
        {
            HalDispMopRot1En(pCtx, eMopId, FALSE);
            HalDispMopRot1SetRotateMode(pCtx, eMopId, E_HAL_DISP_ROTATE_NONE);
            DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, 1561, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 1566, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortCrop(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVidWinRect_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstHalInputPortCfg = (HalDispVidWinRect_t *)pCfg;

    if((pstHalInputPortCfg->u16X&0x1)||
       (pstHalInputPortCfg->u16Y&0x1)||
       (pstHalInputPortCfg->u16Width&0x1)||
       (pstHalInputPortCfg->u16Height&0x1))
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, crop parameters should be 2 align\n", __FUNCTION__, 1588);
        DISP_ERR("%s %d, Crop(%d %d %d %d) not support\n",
        __FUNCTION__, 1589,
        pstHalInputPortCfg->u16X, pstHalInputPortCfg->u16Y,
        pstHalInputPortCfg->u16Width, pstHalInputPortCfg->u16Height);
    }

    memcpy(&pstInputPortContain->stCrop, pstHalInputPortCfg, sizeof(HalDispVidWinRect_t));

    pstInputPortContain->stAttr.u16SrcWidth = pstHalInputPortCfg->u16Width;
    pstInputPortContain->stAttr.u16SrcHeight = pstHalInputPortCfg->u16Height;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Crop(%d %d %d %d)\n",
        __FUNCTION__, 1600,
        pstHalInputPortCfg->u16X, pstHalInputPortCfg->u16Y,
        pstHalInputPortCfg->u16Width, pstHalInputPortCfg->u16Height);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 1608, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void HalDispMopIfSetInputPortCrop(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVidWinRect_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    short unsigned int u16Hratio = 0x1000;
    short unsigned int u16Vratio = 0x1000;
    short unsigned int u16tempRotInH = 0;
    short unsigned int u16RotDummyPix = 0;
    HalDispMopId_e eMopId = 0;

    short unsigned int u16tmpHstForCR = 0;
    short unsigned int u16tmpHendForCR = 0;
    short unsigned int u16tmpVstForCR = 0;
    short unsigned int u16tmpVendForCR = 0;
    short unsigned int u16tmpWidthForCR = 0;
    short unsigned int u16tmpHeightForCR = 0;
    short unsigned int u16tempPitch = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispVidWinRect_t *)pCfg;
    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_VIDEO1_ID))&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))
    {
        if((pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)||
           (pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270))
        {
            u16tmpHstForCR = Count_str_align(pstInputPortContain->stCrop.u16X);
            u16tmpVstForCR = Count_str_align(pstInputPortContain->stCrop.u16Y);
            u16tmpHendForCR = Count_end_align(pstInputPortContain->stCrop.u16X+pstInputPortContain->stAttr.u16SrcWidth);
            u16tmpVendForCR = Count_end_align(pstInputPortContain->stCrop.u16Y+pstInputPortContain->stAttr.u16SrcHeight);
            u16tmpWidthForCR = u16tmpHendForCR - u16tmpHstForCR;
            u16tmpHeightForCR = u16tmpVendForCR - u16tmpVstForCR;

            HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                                      u16tmpHeightForCR, u16tmpWidthForCR);

            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Height)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Width)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }

            u16tempRotInH = pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(pCtx, eMopId, u16tempRotInH);

            u16tempPitch = u16tempRotInH - Count_str_align(pstInputPortContain->stCrop.u16Y);
            if((u16tempPitch & 0xFF))
            {
                u16tempPitch = ((u16tempPitch>>8) + 1)<<8;
            }
            HalDispMopgSetPitch(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempPitch);

            HalDispMopRot0SetRotateCropXEn(pCtx, eMopId, 1);
            HalDispMopRot0SetRotateCropYEn(pCtx, eMopId, 1);
            HalDispMopRot0SetRotateCropXClipNum(pCtx, eMopId, u16tmpHstForCR, u16tmpWidthForCR);
            HalDispMopRot0SetRotateCropYClipNum(pCtx, eMopId, u16tmpVstForCR, u16tmpHeightForCR);

            if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
            {
                u16RotDummyPix = u16tempRotInH - (pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight);
                HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16RotDummyPix);
            }
            else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
            {
                u16RotDummyPix = pstInputPortContain->stCrop.u16Y - Count_str_align(pstInputPortContain->stCrop.u16Y);
                HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16RotDummyPix);
            }
            else
            {
                HalDispMopgSetAddr16Offset(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0);
            }
        }
        else
        {
            HalDispMopgSetSourceParam(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->u16Width,
                                                                                  pstHalInputPortCfg->u16Height);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Width)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Height)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac(pCtx, eMopId, (HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
        }
    }
       else if(((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)||(pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_VIDEO1_ID))&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))
    {
        if((pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)||
           (pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270))
        {
            u16tmpHstForCR = Count_str_align(pstInputPortContain->stCrop.u16X);
            u16tmpVstForCR = Count_str_align(pstInputPortContain->stCrop.u16Y);
            u16tmpHendForCR = Count_end_align(pstInputPortContain->stCrop.u16X+pstInputPortContain->stAttr.u16SrcWidth);
            u16tmpVendForCR = Count_end_align(pstInputPortContain->stCrop.u16Y+pstInputPortContain->stAttr.u16SrcHeight);
            u16tmpWidthForCR = u16tmpHendForCR - u16tmpHstForCR;
            u16tmpHeightForCR = u16tmpVendForCR - u16tmpVstForCR;

            HalDispMopsSetSourceParam(pCtx, eMopId, u16tmpHeightForCR,
                                      u16tmpWidthForCR);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Height)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Width)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }

            u16tempRotInH = pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(pCtx, eMopId, u16tempRotInH);

            u16tempPitch = u16tempRotInH - Count_str_align(pstInputPortContain->stCrop.u16Y);
            if((u16tempPitch & 0xFF))
            {
                u16tempPitch = ((u16tempPitch>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(pCtx, eMopId, u16tempPitch);

            HalDispMopRot1SetRotateCropXEn(pCtx, eMopId, 1);
            HalDispMopRot1SetRotateCropYEn(pCtx, eMopId, 1);
            HalDispMopRot1SetRotateCropXClipNum(pCtx, eMopId, u16tmpHstForCR, u16tmpWidthForCR);
            HalDispMopRot1SetRotateCropYClipNum(pCtx, eMopId, u16tmpVstForCR, u16tmpHeightForCR);

            if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
            {
                u16RotDummyPix = u16tempRotInH - (pstInputPortContain->stCrop.u16Y + pstInputPortContain->stAttr.u16SrcHeight);
                HalDispMopsSetAddr16Offset(pCtx, eMopId, u16RotDummyPix);
            }
            else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
            {
                u16RotDummyPix = pstInputPortContain->stCrop.u16Y - Count_str_align(pstInputPortContain->stCrop.u16Y);
                HalDispMopsSetAddr16Offset(pCtx, eMopId, u16RotDummyPix);
            }
            else
            {
                HalDispMopsSetAddr16Offset(pCtx, eMopId, 0);
            }
        }
        else
        {
            HalDispMopsSetSourceParam(pCtx, eMopId, pstHalInputPortCfg->u16Width,
                                      pstHalInputPortCfg->u16Height);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Width)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(pCtx, eMopId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Height)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(pCtx, eMopId, u16Vratio);
            }
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, 1853, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e HalDispMopIfGetInfoInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    HalDispRingBuffAttr_t *pstHalRingBuffAttr = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstHalRingBuffAttr = (HalDispRingBuffAttr_t *)pCfg;

    if(pstHalRingBuffAttr->bEn && pstHalRingBuffAttr->u16BuffHeight == 0)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Ring is On, BuffHeight is 0 \n", __FUNCTION__, 1871);
    }
    else
    {
        memcpy(&pstInputPortContain->stRingBuffAttr, pstHalRingBuffAttr, sizeof(HalDispRingBuffAttr_t));
        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, En:%d, BuffHeight:%d, StartLine:%d, Access:%s\n",
            __FUNCTION__, 1876,
            pstInputPortContain->stRingBuffAttr.bEn,
            pstInputPortContain->stRingBuffAttr.u16BuffHeight,
            pstInputPortContain->stRingBuffAttr.u16BuffStartLine,
            PARSING_HAL_DMA_ACCESS_TYPE(pstInputPortContain->stRingBuffAttr.eAccessType));
    }

    return enRet;
}

void HalDispMopIfSetInputPortRingBuffAttr(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispRingBuffAttr_t *pstHalRingBuffAttr = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    HalDispMopId_e eMopId = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalRingBuffAttr = (HalDispRingBuffAttr_t *)pCfg;

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    HalDispMopsSetRingEn(pCtx, eMopId, pstHalRingBuffAttr->bEn);
    HalDispMopsSetRingSrc(pCtx, eMopId, pstHalRingBuffAttr->eAccessType == E_HAL_DISP_DMA_ACCESS_TYPE_IMI ? 1 : 0);
    HalDispMopsSetRingBuffHeight(pCtx, eMopId, pstHalRingBuffAttr->u16BuffHeight);
    HalDispMopsSetBuffStartLine(pCtx, eMopId, pstHalRingBuffAttr->u16BuffStartLine);
}

HalDispQueryRet_e HalDispMopIfGetInfoStretchWinSize(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    HalDispVideoLayerAttr_t *stVdInf = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstVidLayerContain = pstDispCtxCfg->pstCtxContain->pstVidLayerContain[pstDispCtxCfg->u32Idx];
    stVdInf = (HalDispVideoLayerAttr_t *)pCfg;

    memcpy(&pstVidLayerContain->stAttr, stVdInf, sizeof(HalDispVideoLayerAttr_t));

    return enRet;
}

void HalDispMopIfSetInfoStretchWinSize(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    HalDispMopId_e eMopId = 0;
    HalDispVideoLayerAttr_t *stVdInf = NULL;
    short unsigned int u16Width = 0;
    short unsigned int u16Height = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstVidLayerContain = pstDispCtxCfg->pstCtxContain->pstVidLayerContain[pstDispCtxCfg->u32Idx];
    stVdInf = (HalDispVideoLayerAttr_t *)pCfg;

    u16Width = stVdInf->stVidLayerDispWin.u16Width;
    u16Height = stVdInf->stVidLayerDispWin.u16Height;

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    HalDispMopgSetStretchWinSize(pCtx, eMopId, u16Width, u16Height);
    HalDispMopsSetStretchWinSize(pCtx, eMopId, u16Width, u16Height);
}

HalDispQueryRet_e HalDispMopIfGetInfoImiStartAddr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void HalDispMopIfSetImiStartAddr(void *pCtx, void *pCfg)
{
    long unsigned int *pu32ImiAddr = NULL;

    pu32ImiAddr = (long unsigned int *)pCfg;
    _HalDispMopIfSetMopRotImiIniAddrManage(*pu32ImiAddr);
}

void HalDispMopIfSetInfoHextSize(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    DrvDispCtxDeviceContain_t *pstDevContain;
    HalDispMopId_e eMopId = 0;
    short unsigned int u16Hext = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstVidLayerContain = pstDispCtxCfg->pstCtxContain->pstVidLayerContain[pstDispCtxCfg->u32Idx];
    pstDevContain = (DrvDispCtxDeviceContain_t *)pstVidLayerContain->pstDevCtx;

    u16Hext = pstDevContain->stDevTimingCfg.u16Htotal - pstDevContain->stDevTimingCfg.u16Hactive - 9;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, debug, Htotal=%d, Hactive=%d, Hext=%d\n", __FUNCTION__, 1976, pstDevContain->stDevTimingCfg.u16Htotal
                                                                  , pstDevContain->stDevTimingCfg.u16Hactive, u16Hext);

    eMopId = _HalDispMopIfMopIdMap((HalDispVideoLayerId_e)pstVidLayerContain->u32VidLayerId);

    HalDispMopgSetHextSize(pCtx, eMopId, u16Hext);
    HalDispMopsSetHextSize(pCtx, eMopId, u16Hext);
}

void HalDispMopIfInputPortDeinit(void)
{
    int i=0;

    for(i=0;i<E_HAL_DISP_MOP_NUM;i++)
    {
        _gstMopgRotRec[i].bRotEn = 0;
        _gstMopgRotRec[i].eMopgId = E_HAL_DISP_MOPG_ID_NUM;
        _gstMopgRotRec[i].stRotAng = E_HAL_DISP_ROTATE_NONE;
    }

    if(bImiInit)
    {
        bImiInit=0;
    }
    if(bImiSetAddrInit)
    {
        bImiSetAddrInit=0;
    }
}

void HalDispMopIfSetInfoStretchWinMop0Auto(void *pCtx, unsigned char bEnAuto)
{
    HalDispMopgSetAutoStretchWinSizeEn(pCtx, E_HAL_DISP_MOPID_00, bEnAuto);
    HalDispMopsSetAutoStretchWinSizeEn(pCtx, E_HAL_DISP_MOPID_00, bEnAuto);
}

void HalDispMopIfSetDdbfWr(void *pCtx)
{
    HalDispMopRotDbBfWr(pCtx, E_HAL_DISP_MOPID_00,E_HAL_DISP_MOPROT_ROT0_ID);
    HalDispMopRotDbBfWr(pCtx, E_HAL_DISP_MOPID_00,E_HAL_DISP_MOPROT_ROT1_ID);
    HalDispMopRotDbBfWr(pCtx, E_HAL_DISP_MOPID_01,E_HAL_DISP_MOPROT_ROT0_ID);
    HalDispMopRotDbBfWr(pCtx, E_HAL_DISP_MOPID_01,E_HAL_DISP_MOPROT_ROT1_ID);

    HalDispMopDbBfWr(pCtx, E_HAL_DISP_MOPID_00);
    HalDispMopDbBfWr(pCtx, E_HAL_DISP_MOPID_01);
}

void HalDispMopIfSetForceWr(void *pCtx, unsigned char bEn)
{
    HalDispMopSetForceWrite(pCtx, E_HAL_DISP_MOPID_00, bEn);
    HalDispMopSetForceWrite(pCtx, E_HAL_DISP_MOPID_01, bEn);
}
