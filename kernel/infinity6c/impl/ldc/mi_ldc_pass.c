#include "mi_ldc_common.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "mi_ldc_impl_datatype.h"
#include "inc/mi_ldc_bin_cfg.h"
#include "mi_ldc_blending.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_genbin.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_drv.h"

#define LDC_MAX_VIEW_NUM    16
#define LDC_WAIT_TIMEOUT_MS 500

MI_S32 MI_LDC_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t * pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t * pstViewRes;
    MI_LDC_IMPL_ModParam_t *pstModParam = MI_LDC_COMMON_GetLdcModParam();

    if (MI_LDC_COMMON_GetLdcChnInfo(pstChnPort->u32DevId, pstChnPort->u32ChnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_WARN(38, "dev %d chn %d not created\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
        *u32PassId = 0;
        goto EXIT;
    }

    LDC_CHN_RLOCK(43, pstChnInfo);

    pstViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);
    if ((pstModParam->bByPassMode[1] && pstModParam->bByPassMode[0]) || pstViewRes == NULL || pstViewRes->stRegionInfo.pVirAddr == NULL)
    {
        *u32PassId = 0;
        LDC_CHN_RUNLOCK(53, pstChnInfo);
        goto EXIT;
    }

    *u32PassId = pstModParam->bByPassMode[0] ? 1 : 0;
    LDC_CHN_RUNLOCK(65, pstChnInfo);

EXIT:
    *u8PortId = 0;
    return MI_SUCCESS;
}

MI_S32 MI_LDC_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t * pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t * pstViewRes;
    MI_LDC_IMPL_ModParam_t *pstModParam = MI_LDC_COMMON_GetLdcModParam();

    if (pstModParam->bByPassMode[1] && pstModParam->bByPassMode[0])
    {
        LDC_IMPL_ERR(85, "invalid bypass mode:1,1\n");
        *u32PassId = 0;
        goto EXIT;
    }

    if (MI_LDC_COMMON_GetLdcChnInfo(pstChnPort->u32DevId, pstChnPort->u32ChnId, &pstChnInfo) != MI_SUCCESS)
    {
        LDC_IMPL_WARN(92, "dev %d chn %d not created\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
        *u32PassId = 0;
        goto EXIT;
    }

    LDC_CHN_RLOCK(97, pstChnInfo);

    pstViewRes = MI_LDC_DRV_GetNewViewRes(pstChnInfo);
    if (pstModParam->bByPassMode[1] || pstViewRes == NULL || pstViewRes->stRegionInfo.pVirAddr == NULL)
    {
        *u32PassId = 0;
    }
    else
    {
        *u32PassId = 1;
    }

    LDC_CHN_RUNLOCK(108, pstChnInfo);

EXIT:
    *u8PortId = 0;
    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_PASS_HalBlkSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask, MHAL_LDC_IMG_FMT_E eBinHalFmt)
{
    MHAL_LDC_BLK_CONFIG_T   stBlkConf  = {0};
    MI_LDC_BIN_Header_t *   pstBinHead = (MI_LDC_BIN_Header_t *)pstTask->pstBinHead;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg  = (MI_LDC_BIN_BlkConfig_t *)pstTask->pstBlkCfg;
    MI_LDC_IMPL_ChnAttr_t * pstChnAttr = &pstChnInfo->stInternalChnAttr;
    MI_U32                  u32Offset;

    pstBinHead->eImgFmt = (MI_LDC_BIN_ImgFmt_e)eBinHalFmt;

    stBlkConf.stInBlock.u16StartX      = pstBlkCfg->stInBlock.u16StartX % pstTask->pstInputFrame->u16Width;
    stBlkConf.stInBlock.u16StartY      = pstBlkCfg->stInBlock.u16StartY % pstTask->pstInputFrame->u16Height;
    stBlkConf.stInBlock.u16Width       = pstBlkCfg->stInBlock.u16Width;
    stBlkConf.stInBlock.u16Height      = pstBlkCfg->stInBlock.u16Height;
    stBlkConf.stOutBlock.u16StartX     = pstBlkCfg->stOutBlock.u16StartX;
    stBlkConf.stOutBlock.u16StartY     = pstBlkCfg->stOutBlock.u16StartY;
    stBlkConf.stOutBlock.u16Width      = pstBlkCfg->stOutBlock.u16Width;
    stBlkConf.stOutBlock.u16Height     = pstBlkCfg->stOutBlock.u16Height;
    stBlkConf.stSclBlock.u16StartX     = pstBlkCfg->stSclBlock.u16StartX;
    stBlkConf.stSclBlock.u16StartY     = pstBlkCfg->stSclBlock.u16StartY;
    stBlkConf.stSclBlock.u16Width      = pstBlkCfg->stSclBlock.u16Width;
    stBlkConf.stSclBlock.u16Height     = pstBlkCfg->stSclBlock.u16Height;
    stBlkConf.stScale.u8XScale         = pstBlkCfg->stScale.u8XScale;
    stBlkConf.stScale.u8YScale         = pstBlkCfg->stScale.u8YScale;
    stBlkConf.stDeltaBase.u8DeltaBaseX = pstBlkCfg->stDeltaBase.u8DeltaBaseX;
    stBlkConf.stDeltaBase.u8DeltaBaseY = pstBlkCfg->stDeltaBase.u8DeltaBaseY;
    stBlkConf.bOutCropEn               = pstBlkCfg->bOutCropEn;

    if (pstChnAttr->eMode != MI_LDC_WORKMODE_DIS_GYRO || !pstChnInfo->stDebug.bUseHardEIS)
    {
        u32Offset                  = sizeof(MI_LDC_BIN_Header_t) + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t);
        stBlkConf.tPhyPosTblAddr   = pstTask->OtTask.phyTBlBaseAddr + (MI_U32)(u32Offset + offsetof(MI_LDC_BIN_BlkConfig_t, stPosXTbl));
        stBlkConf.tPhyDeltaTblAddr = pstTask->OtTask.phyTBlBaseAddr + (MI_U32)(u32Offset + offsetof(MI_LDC_BIN_BlkConfig_t, stDeltaTbl));
        stBlkConf.tPhyMaskTblAddr  = pstTask->OtTask.phyTBlBaseAddr + (MI_U32)(u32Offset + offsetof(MI_LDC_BIN_BlkConfig_t, stMaskTbl));
    }

    return MHAL_LDC_SetBlkAttr(pstChnInfo->hLdcInst, &stBlkConf, pstTask->pCmdqIntf);
}

static inline MI_S32 _MI_LDC_PASS_HalWdmaSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask, MHAL_LDC_WDMA_FMT_E eWdmaFmt)
{
    MI_LDC_IMPL_ChnAttr_t * pstChnAttr   = &pstChnInfo->stInternalChnAttr;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg    = (MI_LDC_BIN_BlkConfig_t *)pstTask->pstBlkCfg;
    MI_LDC_BIN_Header_t *   pstBinHead   = (MI_LDC_BIN_Header_t *)pstTask->pstBinHead;
    MHAL_LDC_WDMA_CONFIG_T  stLdcWdmaCfg = {0};
    MI_BOOL                 bMirror      = FALSE;
    MI_BOOL                 bFlip        = FALSE;
    MI_U32                  u32YAddrOffset;
    MI_U32                  u32UVAddrOffset;
    int                     s32X = pstBlkCfg->stSclBlock.u16StartX;
    int                     s32Y;
    int                     s32Pitch = pstBinHead->stSclOutImage.u16Width;

    if (pstChnAttr->eMode == MI_LDC_WORKMODE_LDC || pstChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        bFlip   = (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_VERICAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL) ? TRUE : FALSE;
        bMirror = (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL) ? TRUE : FALSE;
    }

    if (bMirror)
    {
        s32X = 2 * pstBinHead->stLdcOutputImage.u16StartX + pstBinHead->stLdcOutputImage.u16Width - 1 - s32X;
    }

    if (bFlip)
    {
        s32Y            = 2 * pstBinHead->stLdcOutputImage.u16StartY - pstBlkCfg->stSclBlock.u16StartY + pstBinHead->stLdcOutputImage.u16Height;
        u32YAddrOffset  = s32Pitch * (s32Y - 1) + s32X;
        u32UVAddrOffset = s32Pitch * (s32Y / 2 - 1) + s32X;
    }
    else
    {
        s32Y            = pstBlkCfg->stSclBlock.u16StartY;
        u32YAddrOffset  = s32Pitch * s32Y + s32X;
        u32UVAddrOffset = s32Pitch * s32Y / 2 + s32X;
    }

    stLdcWdmaCfg.eFmt              = eWdmaFmt;
    stLdcWdmaCfg.u8PlaneNum        = 2;
    stLdcWdmaCfg.tPhyAddr[0]       = pstTask->pstOutputFrame->phyAddr[0] + u32YAddrOffset;
    stLdcWdmaCfg.tPhyAddr[1]       = pstTask->pstOutputFrame->phyAddr[1] + u32UVAddrOffset;
    stLdcWdmaCfg.u32Pitch[0]       = s32Pitch;
    stLdcWdmaCfg.u32Pitch[1]       = s32Pitch;
    stLdcWdmaCfg.stMirFlip.bMirror = bMirror;
    stLdcWdmaCfg.stMirFlip.bFlip   = bFlip;
    stLdcWdmaCfg.u32Width          = pstBlkCfg->stSclBlock.u16Width;
    stLdcWdmaCfg.u32Height         = pstBlkCfg->stSclBlock.u16Height;

    return MHAL_LDC_SetWDmaAttr(pstChnInfo->hLdcInst, &stLdcWdmaCfg, pstTask->pCmdqIntf);
}

static inline MI_S32 _MI_LDC_PASS_GetInBufInfoByBinCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SYS_FrameData_t *pstFrameData)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstInputTask->pastInputPortBufInfo[0];

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_LDC_BIN_Header_t *       pstBinHead   = (MI_LDC_BIN_Header_t *)pstTask->pstBinHead;
        MI_LDC_BIN_BlkConfig_t *    pstBlkCfg    = (MI_LDC_BIN_BlkConfig_t *)pstTask->pstBlkCfg;
        MI_U8                       u8FrameIndex = 0;
        MI_SYS_FrameDataSubPlane_t *pstSubPlane;

        pstFrameData->u16Width  = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        pstFrameData->u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;

        if (pstBinHead->stLdcInputImage.u16Width == pstFrameData->u16Width)
        {
            u8FrameIndex = (pstBinHead->stLdcInputImage.u16StartY + pstBlkCfg->stInBlock.u16StartY) / pstFrameData->u16Height;
        }
        if (pstBinHead->stLdcInputImage.u16Height == pstFrameData->u16Height)
        {
            u8FrameIndex = (pstBinHead->stLdcInputImage.u16StartX + pstBlkCfg->stInBlock.u16StartX) / pstFrameData->u16Width;
        }

        pstSubPlane                = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8FrameIndex];
        pstFrameData->ePixelFormat = pstSubPlane->ePixelFormat;
        pstFrameData->u16Width     = pstSubPlane->u16Width;
        pstFrameData->u16Height    = pstSubPlane->u16Height;
        pstFrameData->pVirAddr[0]  = pstSubPlane->pVirAddr[0];
        pstFrameData->pVirAddr[1]  = pstSubPlane->pVirAddr[1];
        pstFrameData->phyAddr[0]   = pstSubPlane->phyAddr[0];
        pstFrameData->phyAddr[1]   = pstSubPlane->phyAddr[1];
        pstFrameData->u32Stride[0] = pstSubPlane->u16Stride[0];
        pstFrameData->u32Stride[1] = pstSubPlane->u16Stride[1];
    }

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        memcpy(pstFrameData, &pstBufInfo->stFrameData, sizeof(MI_SYS_FrameData_t));
    }

    return MI_SUCCESS;
}

static inline MI_U32 _MI_LDC_PASS_Grid2DeltaxMode(MI_U32 grid)
{
    switch (grid)
    {
        case 1:
            return MHAL_LDC_DELTA_TABLE_MODE_PER_PIXEL;
        case 2:
            return MHAL_LDC_DELTA_TABLE_MODE_ONE_HALF;
        case 4:
            return MHAL_LDC_DELTA_TABLE_MODE_ONE_FOURTH;
        case 8:
            return MHAL_LDC_DELTA_TABLE_MODE_ONE_EIGHTH;
        case 16:
            return MHAL_LDC_DELTA_TABLE_MODE_ONE_SIXTEEN;
        case 32:
            return MHAL_LDC_DELTA_TABLE_MODE_GRID;
        default:
            LDC_IMPL_WARN(553, "invaild grid:%d, config default grid=32\n\n", grid);
            return MHAL_LDC_DELTA_TABLE_MODE_GRID;
    }
}

static MI_S32 _MI_LDC_PASS_MapXProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask)
{
    MI_U32                   u32DeltaMapW;
    MI_U32                   u32DeltaMapH;
    MHAL_LDC_IN_FRM_CONFIG_T stFrmConf   = {0};
    MHAL_LDC_BLK_CONFIG_T    stBlkConf   = {0};
    MI_LDC_MapX_header_t *   pstBinHdr   = (MI_LDC_MapX_header_t *)pstTask->pstBinHead;
    MI_LDC_IMPL_ModParam_t * pstModParam = MI_LDC_COMMON_GetLdcModParam();

    u32DeltaMapW = pstBinHdr->u32LdcImage_w / pstBinHdr->u32MapGridBits + 1;
    if (u32DeltaMapW % 32)
    {
        u32DeltaMapW = u32DeltaMapW / 32 * 32 + 32;
    }
    u32DeltaMapH = pstBinHdr->u32LdcImage_h / pstBinHdr->u32MapGridBits + ((pstBinHdr->u32LdcImage_h % pstBinHdr->u32MapGridBits) ? 2 : 1);

    pstDevInfo->u32LdcTotalBlkNum = 0;

    stFrmConf.stPatternGen.u8En         = pstModParam->bPatternGenEn;
    stFrmConf.stPatternGen.u8Y0         = 0x41;
    stFrmConf.stPatternGen.u8U0         = 0x64;
    stFrmConf.stPatternGen.u8V0         = 0xD4;
    stFrmConf.stPatternGen.u8Y1         = 0x23;
    stFrmConf.stPatternGen.u8U1         = 0xD4;
    stFrmConf.stPatternGen.u8V1         = 0x72;
    stFrmConf.stPatternGen.u8Colorbar_w = 0x20;

    stBlkConf.stDeltaTable.eMode       = _MI_LDC_PASS_Grid2DeltaxMode(pstBinHdr->u32MapGridBits);
    stBlkConf.stDeltaTable.eWidth      = u32DeltaMapW;
    stBlkConf.stDeltaTable.u16Height   = u32DeltaMapH;
    stBlkConf.stDeltaBase.u8DeltaBaseX = pstBinHdr->u32MapFixPointBits;
    stBlkConf.stInBlock.u16Width       = pstBinHdr->u32LdcImage_w;
    stBlkConf.stInBlock.u16Height      = pstBinHdr->u32LdcImage_h;
    stBlkConf.stOutBlock.u16Width      = pstBinHdr->u32LdcImage_w;
    stBlkConf.stOutBlock.u16Height     = pstBinHdr->u32LdcImage_h;
    stBlkConf.tPhyDeltaTblAddr         = pstTask->OtTask.phyTBlBaseAddr + sizeof(MI_LDC_MapX_header_t);

    MHAL_LDC_SetFrmAttr(pstChnInfo->hLdcInst, &stFrmConf, pstTask->pCmdqIntf);
    MHAL_LDC_SetBlkAttr(pstChnInfo->hLdcInst, &stBlkConf, pstTask->pCmdqIntf);

    return MHAL_LDC_Trigger(pstChnInfo->hLdcInst, pstTask->pCmdqIntf);
}

static MI_S32 _MI_LDC_PASS_HalFrmSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask, MHAL_LDC_IMG_FMT_E eBinHalFmt)
{
    MI_LDC_BIN_Header_t *    pstBinHead = (MI_LDC_BIN_Header_t *)pstTask->pstBinHead;
    MHAL_LDC_IN_FRM_CONFIG_T stFrmConf  = {0};
    MI_U32                   u32Offset;
    MI_U16                   u16OffX;
    MI_U16                   u16OffY;

    u16OffX = pstBinHead->stLdcInputImage.u16StartX % pstTask->pstInputFrame->u16Width;
    u16OffY = pstBinHead->stLdcInputImage.u16StartY % pstTask->pstInputFrame->u16Height;

    switch (eBinHalFmt)
    {
        case MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR:
            u32Offset                = pstTask->pstInputFrame->u32Stride[0] * u16OffY + u16OffX;
            stFrmConf.tPhyImgAddr[0] = pstTask->pstInputFrame->phyAddr[0] + u32Offset;
            u32Offset                = pstTask->pstInputFrame->u32Stride[0] * (u16OffY / 2) + u16OffX;
            stFrmConf.tPhyImgAddr[1] = pstTask->pstInputFrame->phyAddr[1] + u32Offset;
            stFrmConf.u32ImgPitch[0] = pstTask->pstInputFrame->u32Stride[0];
            break;
        case MHAL_LDC_IMG_FMT_ARGB8888:
        case MHAL_LDC_IMG_FMT_BGRA8888:
        case MHAL_LDC_IMG_FMT_RGBA8888:
            u32Offset                = pstTask->pstInputFrame->u32Stride[0] * u16OffY + u16OffX * 4;
            stFrmConf.tPhyImgAddr[0] = pstTask->pstInputFrame->phyAddr[0] + u32Offset;
            stFrmConf.u32ImgPitch[0] = pstTask->pstInputFrame->u32Stride[0] / 4;
            break;
        default:
            return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    stFrmConf.eImgFmt     = eBinHalFmt;
    stFrmConf.eOpMode     = (MHAL_LDC_OP_MODE_E)pstBinHead->eOpMode;
    stFrmConf.u8PlaneNum  = (eBinHalFmt == MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR) ? 2 : 3;
    stFrmConf.u32FrmInCnt = pstChnInfo->u64GetInputBufferTodoCnt;
    stFrmConf.u32BlockNum = pstTask->u32NumRuns;
    stFrmConf.bFrmStart   = (pstTask->u32BlockIndex == 0) ? TRUE : FALSE;

    return MHAL_LDC_SetFrmAttr(pstChnInfo->hLdcInst, &stFrmConf, pstTask->pCmdqIntf);
}

static MI_S32 _MI_LDC_PASS_HalLdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_PASS_BlkTask_t *pstTask)
{
    MI_S32              s32Ret = MI_SUCCESS;
    MHAL_LDC_IMG_FMT_E  eBinHalFmt;
    MHAL_LDC_WDMA_FMT_E eWdmaFmt;

    eWdmaFmt = _MI_LDC_COMMON_ConvertSysFmt2WdmaFmt(pstTask->pstOutputFrame->ePixelFormat);
    if (eWdmaFmt >= MHAL_LDC_WDMA_FMT_NUM)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    eBinHalFmt = _MI_LDC_COMMON_ConvertSysFmt2HalFmt(pstTask->pstInputFrame->ePixelFormat);
    if (eBinHalFmt >= MHAL_LDC_IMG_FMT_NUM)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    s32Ret = _MI_LDC_PASS_HalFrmSetting(pstChnInfo, pstTask, eBinHalFmt);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(708, "_MI_LDC_PASS_HalFrmSetting Error:%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = _MI_LDC_PASS_HalBlkSetting(pstChnInfo, pstTask, eBinHalFmt);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(715, "MHAL_LDC_SetBlkAttr Error:%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = _MI_LDC_PASS_HalWdmaSetting(pstChnInfo, pstTask, eWdmaFmt);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(729, "_MI_LDC_PASS_HalWdmaSetting Error:%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = MHAL_LDC_SetBlkFence(pstChnInfo->hLdcInst, pstTask->u32BlockIndex);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(736, "MHAL_LDC_SetBlkFence Error:%d\n", s32Ret);
        return s32Ret;
    }

    s32Ret = MHAL_LDC_Trigger(pstChnInfo->hLdcInst, pstTask->pCmdqIntf);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(743, "MHAL_LDC_Trigger Error\n");
        return s32Ret;
    }

    if (pstTask->pCmdqIntf == NULL)
    {
        s32Ret = CamOsConditionTimedWait(&pstDevInfo->stCompletion, pstDevInfo->bIsrTrigger, LDC_WAIT_TIMEOUT_MS);
        if (s32Ret != CAM_OS_OK)
        {
            LDC_IMPL_ERR(753, "wait completion timeout[%d]\n", pstTask->pCmdqIntf);
            pstDevInfo->u32BlockDoneCnt++;
        }
        pstDevInfo->bIsrTrigger = FALSE;
    }

    return s32Ret;
}

static inline MI_S32 _MI_LDC_PASS_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_GENBIN_Param_t *pstAlgoParam, MI_LDC_PASS_ChnParam_t *pstChnParam, MI_U64 u64Pts)
{
    MI_S32                s32Ret      = MI_SUCCESS;
    MI_S32                s32SliceNum = 0;
    MI_LDC_GENBIN_Bin_t * pstConfig   = NULL;
    MI_LDC_IMPL_MapMode_e eMapMode    = pstChnParam->eMapMode;

    if (eMapMode == E_MI_LDC_MAP_TYPE_MAPXY)
    {
        if (pstChnInfo->stInternalChnAttr.eMode != MI_LDC_WORKMODE_DIS_GYRO)
        {
            return MI_SUCCESS;
        }
        pstAlgoParam->u16UserSliceNum = pstChnInfo->stInternalChnAttr.u16UserSliceNum;
    }
    else
    {
        LDC_IMPL_BUGON(798, eMapMode != E_MI_LDC_MAP_TYPE_MAPX);

        pstAlgoParam->eRotType   = pstChnParam->eRotType;
        pstAlgoParam->stCropRect = pstChnParam->stInputRect;
        pstAlgoParam->u16InImg_W = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
        pstAlgoParam->u16InImg_H = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    }

    s32Ret = MI_LDC_GENBIN_GetBins(pstChnInfo, pstAlgoParam, &pstConfig, &s32SliceNum);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(810, "failed to genbin\n");
        return s32Ret;
    }

    if (s32SliceNum)
    {
        s32Ret = MI_LDC_DRV_UpdateViewRes(pstChnInfo, pstConfig, s32SliceNum, TRUE);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_WARN(823, "all view res in use, do not update view res\n\n");
        }
        else
        {
            pstChnInfo->stInternalChnAttr.bCfgUpdated = FALSE;
        }
    }

    MI_LDC_GENBIN_PutBins(pstChnInfo, &pstConfig, s32SliceNum);
    return s32Ret;
}

MI_S32 MI_LDC_PASS_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_PASS_ChnParam_t *pstChnParam)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_S32                 index;
    MI_U8                  u8ViewId;
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 u32PortId;
    MI_LDC_PASS_BlkTask_t  stLdcTask = {0};
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes;
    MI_LDC_BIN_Header_t *  pstBinHead;
    MI_LDC_MapX_header_t * pstBinXHead;
    MI_LDC_GENBIN_Param_t *pstAlgoParam;
    MI_LDC_IMPL_MapMode_e  eMapMode;

    LDC_IMPL_BUGON(851, pstChnParam == NULL);

    eMapMode                    = pstChnParam->eMapMode;
    pstDevInfo->u32BlockDoneCnt = 0;

    if (MI_LDC_COMMON_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId, &pstChnInfo) != MI_SUCCESS)
    {
        return -1;
    }

    pstAlgoParam = CamOsMemCalloc(1, sizeof(MI_LDC_GENBIN_Param_t));
    if (pstAlgoParam == NULL)
    {
        LDC_IMPL_ERR(865, "faild to CamOsMemAlloc pstParam\n");
        return -1;
    }

    s32Ret = _MI_LDC_PASS_UpdateViewRes(pstChnInfo, pstInputTask, pstOutputTask, pstAlgoParam, pstChnParam, 0);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    pstLdcViewRes = MI_LDC_DRV_GetAndSetViewResByConfig(pstChnInfo, pstInputTask);
    if (pstLdcViewRes == NULL)
    {
        s32Ret = MI_ERR_LDC_BUSY;
        goto EXIT;
    }
    if (pstLdcViewRes->eType != eMapMode)
    {
        LDC_IMPL_ERR(881, "map type:%d not match map mode:%d\n", pstLdcViewRes->eType, eMapMode);
        s32Ret = MI_ERR_LDC_BUSY;
        goto EXIT_PUT_VIEW;
    }

    if (eMapMode == E_MI_LDC_MAP_TYPE_MAPXY)
    {
        pstBinHead = (MI_LDC_BIN_Header_t *)pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        if (pstChnInfo->stOutPortInfo[0].stPortMode.u16Width != pstBinHead->stSclOutImage.u16Width || pstChnInfo->stOutPortInfo[0].stPortMode.u16Height != pstBinHead->stSclOutImage.u16Height)
        {
            s32Ret = MI_ERR_LDC_BUSY;
            goto EXIT_PUT_VIEW;
        }
    }
    else if (eMapMode == E_MI_LDC_MAP_TYPE_MAPX)
    {
        MI_SYS_BufInfo_t *pstInBuf  = pstInputTask->pastInputPortBufInfo[0];
        MI_SYS_BufInfo_t *pstOutBuf = NULL;

        u32PortId = pstChnInfo->stAttachedChnPort.u32PortId;
        LDC_IMPL_BUGON(909, pstInBuf == NULL);

        pstOutBuf = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        if (pstOutBuf == NULL)
        {
            s32Ret = MI_ERR_LDC_BUSY;
            goto EXIT_PUT_VIEW;
        }

        pstBinXHead = (MI_LDC_MapX_header_t *)pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        if (pstBinXHead->u32LdcImage_w != pstOutBuf->stFrameData.u16Width || pstBinXHead->u32LdcImage_h != pstOutBuf->stFrameData.u16Height)
        {
            LDC_IMPL_ERR(920, "param check failed, Frame(InW:%d InH:%d OutW:%d OutH:%d) View(InW:%d InH:%d OutW:%d OutH:%d)\n", pstInBuf->stFrameData.u16Width, pstInBuf->stFrameData.u16Height, pstOutBuf->stFrameData.u16Width, pstOutBuf->stFrameData.u16Height, pstBinXHead->u32CropImage_w, pstBinXHead->u32CropImage_h, pstBinXHead->u32LdcImage_w, pstBinXHead->u32LdcImage_h);
            s32Ret = MI_ERR_LDC_BUSY;
            goto EXIT_PUT_VIEW;
        }
    }
    else
    {
        LDC_IMPL_ERR(940, "Unknown Map Mode:%d\n", eMapMode);
        s32Ret = MI_ERR_LDC_BUSY;
        goto EXIT_PUT_VIEW;
    }

    MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stLdcDoneTime, FALSE);

    for (u8ViewId = 0; u8ViewId < LDC_MAX_VIEW_NUM; u8ViewId++)
    {
        MI_LDC_IMPL_ViewInfo_t *pstViewInfo   = &pstLdcViewRes->stLdcViewInfo[u8ViewId];
        MI_LDC_BIN_Config_t *   pstLdcViewBin = (MI_LDC_BIN_Config_t *)pstViewInfo->stLdcViewBinInfo.pVirAddr;

        if (pstLdcViewBin == NULL)
        {
            continue;
        }

        MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stViewTime[u8ViewId], FALSE);

        if (eMapMode == E_MI_LDC_MAP_TYPE_MAPXY)
        {
            pstBinHead = &pstLdcViewBin->stMapXy.stHeader;

            for (index = 0; index < pstBinHead->u32NumRuns; index++)
            {
                MI_LDC_PASS_BlkTask_t stLdcTask     = {0};
                MI_SYS_FrameData_t    stInFrameData = {0};

                stLdcTask.u32NumRuns = pstBinHead->u32NumRuns;
                if (MI_LDC_DEBUG_BlkIsBypass(pstChnInfo, pstBinHead, u8ViewId, index, &stLdcTask.u32NumRuns))
                {
                    pstDevInfo->u32IsrCnt++;
                    pstDevInfo->u32BlockDoneCnt++;
                    continue;
                }

                stLdcTask.pstBin        = pstLdcViewBin;
                stLdcTask.pstBinHead    = pstBinHead;
                stLdcTask.pstBlkCfg     = &pstLdcViewBin->stMapXy.stBlkConf[index];
                stLdcTask.u32BlockIndex = index;
                stLdcTask.pCmdqIntf     = pstDevInfo->pstLdcCmdQInf;
                if (pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO && pstChnInfo->stDebug.bUseHardEIS)
                {
                    stLdcTask.EisTask.ps32Matrix = &pstAlgoParam->as32Projection3x3Matrix[u8ViewId * 9];
                }
                else
                {
                    stLdcTask.OtTask.phyTBlBaseAddr = pstViewInfo->stLdcViewBinInfo.phyAddr;
                }

                stLdcTask.pstOutputFrame = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;
                _MI_LDC_PASS_GetInBufInfoByBinCfg(pstChnInfo, &stLdcTask, pstInputTask, &stInFrameData);
                stLdcTask.pstInputFrame = &stInFrameData;

                if (index < ARRAY_SIZE(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId]))
                {
                    MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId] + index, FALSE);
                }
                s32Ret = _MI_LDC_PASS_HalLdcProcess(pstDevInfo, pstChnInfo, &stLdcTask);
                if (index < ARRAY_SIZE(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId]))
                {
                    MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId] + index, TRUE);
                }
                if (s32Ret != MI_SUCCESS)
                {
                    break;
                }
            }
        }
        else if (eMapMode == E_MI_LDC_MAP_TYPE_MAPX)
        {
            memset(&stLdcTask, 0, sizeof(MI_LDC_PASS_BlkTask_t));
            stLdcTask.pstBin                = pstLdcViewBin;
            stLdcTask.pstBinHead            = &pstLdcViewBin->stMapX.stHeader;
            stLdcTask.pCmdqIntf             = pstDevInfo->pstLdcCmdQInf;
            stLdcTask.pstInputFrame         = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
            stLdcTask.pstOutputFrame        = &pstOutputTask->pastOutputPortBufInfo[pstChnInfo->stAttachedChnPort.u32PortId]->stFrameData;
            stLdcTask.OtTask.phyTBlBaseAddr = pstViewInfo->stLdcViewBinInfo.phyAddr;

            s32Ret = _MI_LDC_PASS_MapXProcess(pstDevInfo, pstChnInfo, &stLdcTask);
        }

        MI_LDC_COMMON_TraceTime(&pstChnInfo->stDebug.stViewTime[u8ViewId], TRUE);
    }
    goto EXIT;

EXIT_PUT_VIEW:
    pstLdcViewRes->u32Ref--;
EXIT:
    CamOsMemRelease(pstAlgoParam);
    return s32Ret;
}
