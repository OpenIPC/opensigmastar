#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_divp_datatype.h"
#include "../../inc/v02/drv_divp.h"
#include "cam_os_wrapper.h"
#include "../../inc/v02/linux/divp_dbg.h"
#include "../../../hal/common/v02/hal_divp_common.h"
#include <linux/string.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DIVP_MAX_CHN_NUM 34

static inline HAL_DIVP_Format_e _DRV_DIVP_TransFormat(DRV_DIVP_Format_e inFmt);
static inline void _DRV_DIVP_GetRotateInfo(DRV_DIVP_InstInfo_t *pDivpInst);
static inline void _DRV_DIVP_GetCropInfo(DRV_DIVP_InstInfo_t *pDivpInst);
static inline void _DRV_DIVP_GetHvspInfo(DRV_DIVP_InstInfo_t *pDivpInst);
static inline void _DRV_DIVP_TransInst(DRV_DIVP_InstInfo_t *pDivpInst);
MS_BOOL DRV_DIVP_CheckDevId(DRV_DIVP_DevId_e eDevId);
MS_BOOL DRV_DIVP_Init(void);
MS_BOOL DRV_DIVP_DeInit(void);
MS_BOOL DRV_DIVP_CreateInstance(MS_U8 u8Id);
MS_BOOL DRV_DIVP_DestroyInstance(MS_U8 u8Id);
MS_BOOL DRV_DIVP_Process(DRV_DIVP_InstInfo_t *pDivpInst);
MS_BOOL DRV_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);
MS_BOOL DRV_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

HAL_DIVP_InstInfo_t gstHalDivpInst[DIVP_MAX_CHN_NUM];

static MS_BOOL _gbIsrEn;

static inline HAL_DIVP_Format_e _DRV_DIVP_TransFormat(DRV_DIVP_Format_e inFmt)
{
    HAL_DIVP_Format_e outFmt;

    switch (inFmt)
    {
        case E_DRV_DIVP_FMT_YUV422_YUYV:
            outFmt = E_HAL_DIVP_FMT_YUV422_YUYV;
            break;
        case E_DRV_DIVP_FMT_YUV422_YVYU:
            outFmt = E_HAL_DIVP_FMT_YUV422_YVYU;
            break;
        case E_DRV_DIVP_FMT_YUV422_UYVY:
            outFmt = E_HAL_DIVP_FMT_YUV422_UYVY;
            break;
        case E_DRV_DIVP_FMT_YUV422_VYUY:
            outFmt = E_HAL_DIVP_FMT_YUV422_VYUY;
            break;
        case E_DRV_DIVP_FMT_RGB565:
            outFmt = E_HAL_DIVP_FMT_RGB565;
            break;
        case E_DRV_DIVP_FMT_ARGB8888:
            outFmt = E_HAL_DIVP_FMT_ARGB8888;
            break;
        case E_DRV_DIVP_FMT_ABGR8888:
            outFmt = E_HAL_DIVP_FMT_ABGR8888;
            break;
        case E_DRV_DIVP_FMT_YUV420_SP:
            outFmt = E_HAL_DIVP_FMT_YUV420_SP;
            break;
        case E_DRV_DIVP_FMT_YUV420_SP_VU:
            outFmt = E_HAL_DIVP_FMT_YUV420_SP_VU;
            break;
        case E_DRV_DIVP_FMT_YUV420_TILE:
            outFmt = E_HAL_DIVP_FMT_YUV420_TILE;
            break;
        default:
            outFmt = E_HAL_DIVP_FMT_MAX;
            break;
    }

    return outFmt;
}

static inline void _DRV_DIVP_GetRotateInfo(DRV_DIVP_InstInfo_t *pDivpInst)
{
    MS_U8 u8Id = pDivpInst->u8ChannelId;

    gstHalDivpInst[u8Id].stRot.bEn = pDivpInst->bRot;
    gstHalDivpInst[u8Id].stRot.eType = (HAL_DIVP_Rotate_e)pDivpInst->stAttr.eRotateType;
}

static inline void _DRV_DIVP_GetCropInfo(DRV_DIVP_InstInfo_t *pDivpInst)
{
    MS_U8 u8Id = pDivpInst->u8ChannelId;
    MS_U16 u16InW = pDivpInst->stDiprInfo.u16Width;
    MS_U16 u16InH = pDivpInst->stDiprInfo.u16Height;
    MS_U16 u16CropW = pDivpInst->stAttr.stCropWin.u16Width;
    MS_U16 u16CropH = pDivpInst->stAttr.stCropWin.u16Height;

    gstHalDivpInst[u8Id].stCrop.u16X = pDivpInst->stAttr.stCropWin.u16X;
    gstHalDivpInst[u8Id].stCrop.u16Y = pDivpInst->stAttr.stCropWin.u16Y;
    gstHalDivpInst[u8Id].stCrop.u16Width = u16CropW;
    gstHalDivpInst[u8Id].stCrop.u16Height = u16CropH;

    if ((u16InW != u16CropW && u16CropW != 0) || (u16InH != u16CropH && u16CropH != 0)
        || pDivpInst->stAttr.stCropWin.u16X != 0 || pDivpInst->stAttr.stCropWin.u16Y != 0)
    {
        gstHalDivpInst[u8Id].stCrop.bEn = TRUE;
    }
    else
    {
        gstHalDivpInst[u8Id].stCrop.bEn = FALSE;
    }
}

static inline void _DRV_DIVP_GetHvspInfo(DRV_DIVP_InstInfo_t *pDivpInst)
{
    MS_U8 u8Id = pDivpInst->u8ChannelId;
    MS_U16 u16InW = pDivpInst->stDiprInfo.u16Width;
    MS_U16 u16InH = pDivpInst->stDiprInfo.u16Height;
    MS_U16 u16OutW = pDivpInst->stDipwInfo.u16Width;
    MS_U16 u16OutH = pDivpInst->stDipwInfo.u16Height;

    if (gstHalDivpInst[u8Id].stRot.bEn)
    {
        u16OutW = pDivpInst->stDipwInfo.u16Height;
        u16OutH = pDivpInst->stDipwInfo.u16Width;
    }

    if (gstHalDivpInst[u8Id].stCrop.bEn)
    {
        u16InW = pDivpInst->stAttr.stCropWin.u16Width;
        u16InH = pDivpInst->stAttr.stCropWin.u16Height;
    }

    gstHalDivpInst[u8Id].stHvsp.u16InWidth = u16InW;
    gstHalDivpInst[u8Id].stHvsp.u16InHeight = u16InH;
    gstHalDivpInst[u8Id].stHvsp.u16OutWidth = u16OutW;
    gstHalDivpInst[u8Id].stHvsp.u16OutHeight = u16OutH;
    gstHalDivpInst[u8Id].stHvsp.bH = (u16InW != u16OutW) ? TRUE : FALSE;
    gstHalDivpInst[u8Id].stHvsp.bV = (u16InH != u16OutH) ? TRUE : FALSE;
}

static inline void _DRV_DIVP_TransInst(DRV_DIVP_InstInfo_t *pDivpInst)
{
    MS_U8 u8Id = pDivpInst->u8ChannelId;

    _DRV_DIVP_GetRotateInfo(pDivpInst);
    _DRV_DIVP_GetCropInfo(pDivpInst);
    _DRV_DIVP_GetHvspInfo(pDivpInst);

    gstHalDivpInst[u8Id].stMir.bH = pDivpInst->stAttr.stMirror.bHMirror;
    gstHalDivpInst[u8Id].stMir.bV = pDivpInst->stAttr.stMirror.bVMirror;
    gstHalDivpInst[u8Id].eTnrLevel = (HAL_DIVP_TnrLevel_e)pDivpInst->stAttr.eTnrLevel;
    gstHalDivpInst[u8Id].eDiType = (HAL_DIVP_DiType_e)pDivpInst->stAttr.eDiType;
    gstHalDivpInst[u8Id].eInputSrc = (HAL_DIVP_InputSrc_e)pDivpInst->stAttr.eInputSrc;

    gstHalDivpInst[u8Id].stDiprInfo.u16Width = pDivpInst->stDiprInfo.u16Width;
    gstHalDivpInst[u8Id].stDiprInfo.u16Height = pDivpInst->stDiprInfo.u16Height;
    gstHalDivpInst[u8Id].stDiprInfo.u16Pitch = pDivpInst->stDiprInfo.u16Pitch;
    gstHalDivpInst[u8Id].stDiprInfo.u32YAddr = pDivpInst->stDiprInfo.u32YAddr;
    gstHalDivpInst[u8Id].stDiprInfo.u32UAddr = pDivpInst->stDiprInfo.u32UAddr;
    gstHalDivpInst[u8Id].stDiprInfo.u32VAddr = pDivpInst->stDiprInfo.u32VAddr;
    gstHalDivpInst[u8Id].stDiprInfo.eFmt = _DRV_DIVP_TransFormat(pDivpInst->stDiprInfo.eFmt);

    gstHalDivpInst[u8Id].stDipwInfo.u16Width = pDivpInst->stDipwInfo.u16Width;
    gstHalDivpInst[u8Id].stDipwInfo.u16Height = pDivpInst->stDipwInfo.u16Height;
    gstHalDivpInst[u8Id].stDipwInfo.u16Pitch = pDivpInst->stDipwInfo.u16Pitch;
    gstHalDivpInst[u8Id].stDipwInfo.u32YAddr = pDivpInst->stDipwInfo.u32YAddr;
    gstHalDivpInst[u8Id].stDipwInfo.u32UAddr = pDivpInst->stDipwInfo.u32UAddr;
    gstHalDivpInst[u8Id].stDipwInfo.u32VAddr = pDivpInst->stDipwInfo.u32VAddr;
    gstHalDivpInst[u8Id].stDipwInfo.eFmt = _DRV_DIVP_TransFormat(pDivpInst->stDipwInfo.eFmt);

    gstHalDivpInst[u8Id].pstCmdq = pDivpInst->pstCmdq;
    gstHalDivpInst[u8Id].bIrqEn = _gbIsrEn;
}

MS_BOOL DRV_DIVP_CheckDevId(DRV_DIVP_DevId_e eDevId)
{
    return HAL_DIVP_CheckDevId((HAL_DIVP_DevId_e)eDevId);
}

MS_BOOL DRV_DIVP_Init(void)
{
    if (HAL_DIVP_Init() == FALSE)
        return FALSE;
    if (HAL_DIVP_HvspInit() == FALSE)
        return FALSE;
    return TRUE;
}

MS_BOOL DRV_DIVP_DeInit(void)
{
    if (HAL_DIVP_DeInit() == FALSE)
        return FALSE;
    return TRUE;
}

MS_BOOL DRV_DIVP_CreateInstance(MS_U8 u8Id)
{
    gstHalDivpInst[u8Id].bActive = TRUE;
    gstHalDivpInst[u8Id].u16FrameCnt = 0;
    return TRUE;
}

MS_BOOL DRV_DIVP_DestroyInstance(MS_U8 u8Id)
{
    gstHalDivpInst[u8Id].bActive = FALSE;
    memset(&gstHalDivpInst[u8Id], 0, sizeof(HAL_DIVP_InstInfo_t));
    return TRUE;
}

MS_BOOL DRV_DIVP_Process(DRV_DIVP_InstInfo_t *pDivpInst)
{
    MS_U8 u8Id = pDivpInst->u8ChannelId;

    gstHalDivpInst[u8Id].u16FrameCnt++;
    _DRV_DIVP_TransInst(pDivpInst);
    if (HAL_DIVP_CheckLimitation(&gstHalDivpInst[u8Id]) == FALSE)
        return FALSE;
    return HAL_DIVP_Process(&gstHalDivpInst[u8Id]);
}

MS_BOOL DRV_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable)
{
    _gbIsrEn = bEnable;
    return TRUE;
}

MS_BOOL DRV_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    return HAL_DIVP_CleanFrameDoneIsr(pstCmdQInfo);
}
