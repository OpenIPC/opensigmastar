#include "cam_os_wrapper.h"
#include "drv_miu.h"
#include "drv_venc50_common.h"
#include "drv_venc_ctx.h"
#include "drv_venc_dev.h"
#include "drv_venc_top_risc_host.h"
#include "hal_vcodec_common.h"
#include "hal_venc_ios.h"
#include "drv_top_risc_dev.h"
#include "drv_top_risc_ctx.h"
#include "hal_venc50_topFirmware.h"
#include "mi_venc_impl.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc_top_risc_host.c"

#define VENC_BANK_RST_PM        0x0001
#define VENC_BANK_RST_NONPM     0x1001
#define VENC_BANK_MBX_HOST      0x1008
#define VENC_BANK_MBX_RISC      0x1009
#define VENC_BANK_TOP_RISC_CTRL 0x1133
#define VENC_BANK_RST_VEN       0x1201
#define VENC_BANK_GPCTRL1       0x162f
#define VENC_BANK_AXI           0x1651
#define VENC_BANK_GARB          0x1669
#define VENC_BANK_RST_SC        0x1678
#define VENC_BANK_VEN0          0x1a64
#define VENC_BANK_TOP_RISC      0x1ac3
#define VENC_BANK_TOP_RISC_DBG  0x1ac4

#define VENC_TOP_RISC_MIU_BASE        0x10000000
#define VENC_TOP_RISC_WAIT_MS         2000
#define VENC_GARB_CLEAN_WAIT_MS       500
#define VENC_TOP_RISC_STATUS_INIT     0
#define VENC_TOP_RISC_STATUS_RUNNING  2
#define VENC_TOP_RISC_STATUS_DEINIT   4
#define VENC_TOP_RISC_STATUS_STOPPED  5
#define VENC_TOP_RISC_STATUS_SUSPEND  6
#define VENC_TOP_RISC_STATUS_SLEEPING 0xf7
#define VENC_MIU_CLIENT_TOP_RISC      0x13
#define VENC_MIU_CLIENT_VEN           0x73

#define VENC_REG_MAP_GROUP_SIZE 0x770
#define VENC_REG_MAP_CHN_SIZE   0x920
#define VENC_REG_MAP_RGN_OFFSET 0x10c0

#define VENC_DUMP_PATH(sub, dir, name) CamOsSnprintf(u8FileName, 128, "%s/%s/%s/%s", pu8Path, sub, dir, name)
#define VENC_DUMP_BIN(dir, name, buf)                                                                                                             \
    do                                                                                                                                            \
    {                                                                                                                                             \
        VENC_DUMP_PATH("bin", dir, name);                                                                                                         \
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, (buf)->u32Size, (buf)->u64PhyAddr, (buf)->pVirtAddr, (buf)->u32Size, pMMACB);                     \
    } while (0)
#define VENC_DUMP_DAT(dir, name, buf)                                                                                                             \
    do                                                                                                                                            \
    {                                                                                                                                             \
        VENC_DUMP_PATH("dat", dir, name);                                                                                                         \
        HAL_VCODEC_COMMON_DumpBufferDat(u8FileName, (buf)->u32Size, (buf)->u64PhyAddr, (buf)->pVirtAddr, (buf)->u32Size, pMMACB);                  \
    } while (0)
#define VENC_DUMP_CFG(dir, txt, name, addr)                      \
    do                                                           \
    {                                                            \
        VENC_DUMP_PATH("dat", dir, txt);                         \
        HAL_VCODEC_COMMON_WriteAddrCfg(u8FileName, name, addr);  \
    } while (0)

typedef struct
{
    DRV_VENC_DEV_S_t *   pstDrvVencDev;
    DRV_VENC_CTX_S_t *   pstCtx;
    ST_DRV_TOP_RISC_DEV *pstTopRiscDev;
    ST_DRV_TOP_RISC_CTX *pstTopRiscCtx;
} TOPRISCV_TopRiscDumpInfo_t;

TOPRISCV_TopRiscDumpInfo_t g_stTopRiscDumpInfo;

static void _DRV_VENC_TOP_RiscHostDumpBuffer(void *pDevData)
{
    DRV_VENC_DEV_S_t *          pstDrvVencDev = g_stTopRiscDumpInfo.pstDrvVencDev;
    DRV_VENC_CTX_S_t *          pstCtx        = g_stTopRiscDumpInfo.pstCtx;
    ST_DRV_TOP_RISC_DEV *       pstTopRiscDev = g_stTopRiscDumpInfo.pstTopRiscDev;
    ST_DRV_TOP_RISC_CTX *       pstTopRiscCtx = g_stTopRiscDumpInfo.pstTopRiscCtx;
    uint8 *                     pu8Path       = pstCtx->stSeqParam.u8DumpPath;
    ST_HAL_SEQ_PARAM *          pstSeqParam   = &pstTopRiscCtx->stSeqParam;
    ST_HAL_FRAME_PARAM *        pstFrameParam = &pstTopRiscCtx->stFrameParam;
    ST_DRV_TOP_RISC_PRIV_PARAM *pstPrivParam  = &pstTopRiscCtx->stPrivParam;
    ST_VENC_BUF *               pstVencBuf;
    ST_TOP_RISC_INIT_PARAM *    pstInitParam = &pstTopRiscDev->stInitParam;
    HAL_VCODEC_COMMON_MMACB_t * pMMACB       = &pstDrvVencDev->stVencMmaCb;
    char                        u8FileName[192];
    const char *                pDatSubPath3Group = NULL;
    const char *                pDatSubPath3Chn;
    ST_HAL_DPB_BUF_MAP *        pstRefBufMap;
    ST_VENC_ALIGN_BUF *         pstSadRefBuf;

    HAL_VCODEC_COMMON_VenLogOut("%s %d in\n", __FUNCTION__, 73);
    if (pu8Path == NULL)
    {
        return;
    }
    HAL_VCODEC_COMMON_VenLogOut("%s %d do\n", __FUNCTION__, 80);
    if (pstSeqParam->eGroupModeChn == E_HAL_VENC_GROUPMODE_MAIN_A)
    {
        pDatSubPath3Group = "group_level";
        pDatSubPath3Chn   = "chna";
    }
    else if (pstSeqParam->eGroupModeChn == E_HAL_VENC_GROUPMODE_SUB_B)
    {
        pDatSubPath3Chn = "chnb";
    }
    else
    {
        pDatSubPath3Chn = "chnc";
    }
    if (pstCtx->stSeqParam.funcFlushCacheCb != NULL)
    {
        pstCtx->stSeqParam.funcFlushCacheCb(pstTopRiscCtx, sizeof(ST_DRV_TOP_RISC_CTX));
    }
    else
    {
        CamOsMemFlush(pstTopRiscCtx, sizeof(ST_DRV_TOP_RISC_CTX));
    }
    pstVencBuf = &pstSeqParam->stPmvBufInfo;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_fw_load_start_addr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_fw_load_start_addr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "type:hevc", 0);
    HAL_VCODEC_COMMON_WriteAddrCfg(u8FileName, "reg_ven_fw_load_start_addr.dat", pstVencBuf->u64PhyAddr);
    if (pDatSubPath3Group != NULL)
    {
        pstVencBuf = &pstInitParam->stVencCtrlBuf;
        VENC_DUMP_BIN(pDatSubPath3Group, "reg_ven_inst_init_adr.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Group, "reg_ven_inst_init_adr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Group, "group_init_adr.txt", "reg_ven_inst_init_adr.dat", pstVencBuf->u64PhyAddr);
        pstSeqParam->stRegMapBuf.u32Size = VENC_REG_MAP_GROUP_SIZE;
        pstVencBuf = &pstSeqParam->stRegMapBuf;
        VENC_DUMP_BIN(pDatSubPath3Group, "reg_ven_reg_group_init_adr.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Group, "reg_ven_reg_group_init_adr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Group, "group_init_adr.txt", "reg_ven_reg_group_init_adr.dat", pstVencBuf->u64PhyAddr);
        pstVencBuf = &pstInitParam->stRiskItcmBuf;
        VENC_DUMP_BIN(pDatSubPath3Group, "reg_ven_itcm_init_adr.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Group, "reg_ven_itcm_init_adr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Group, "group_init_adr.txt", "reg_ven_itcm_init_adr.dat", pstVencBuf->u64PhyAddr);
        pstVencBuf = &pstInitParam->stRiskDtcmBuf;
        VENC_DUMP_BIN(pDatSubPath3Group, "reg_ven_dtcm0_init_emi_adr.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Group, "reg_ven_dtcm0_init_emi_adr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Group, "group_init_adr.txt", "reg_ven_dtcm0_init_emi_adr.dat", pstVencBuf->u64PhyAddr);
    }
    pstVencBuf          = &pstSeqParam->stRegMapBuf;
    pstVencBuf->u32Size = VENC_REG_MAP_CHN_SIZE;
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_reg_init_adr.bin");
    HAL_VCODEC_COMMON_DumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr + VENC_REG_MAP_GROUP_SIZE, (char *)pstVencBuf->pVirtAddr + VENC_REG_MAP_GROUP_SIZE, pstVencBuf->u32Size, pMMACB);
    VENC_DUMP_PATH("dat", pDatSubPath3Chn, "reg_ven_reg_init_adr.dat");
    HAL_VCODEC_COMMON_DumpBufferDat(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr + VENC_REG_MAP_GROUP_SIZE, (char *)pstVencBuf->pVirtAddr + VENC_REG_MAP_GROUP_SIZE, pstVencBuf->u32Size, pMMACB);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_reg_init_adr.dat", pstVencBuf->u64PhyAddr + VENC_REG_MAP_GROUP_SIZE);
    if (pstFrameParam->u32RgnBufUsedSize)
    {
        VENC_DUMP_PATH("dat", pDatSubPath3Chn, "reg_ven_reg_rgn_init_adr.dat");
        HAL_VCODEC_COMMON_DumpBufferDat(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr + VENC_REG_MAP_RGN_OFFSET, (char *)pstVencBuf->pVirtAddr + VENC_REG_MAP_RGN_OFFSET, pstFrameParam->u32RgnBufUsedSize, pMMACB);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_reg_rgn_init_adr.dat", pstVencBuf->u64PhyAddr + VENC_REG_MAP_RGN_OFFSET);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_reg_rgn_init_adr.dat", 0);
    }
    pstVencBuf = &pstFrameParam->stInputBuf[0];
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_prp_pic_ybase.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_prp_pic_ybase.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_prp_pic_ybase.dat", pstVencBuf->u64PhyAddr);
    pstVencBuf = &pstFrameParam->stInputBuf[1];
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_prp_pic_cbase.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_prp_pic_cbase.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_prp_pic_cbase.dat", pstVencBuf->u64PhyAddr);
    if (pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr)
    {
        pstVencBuf = &pstFrameParam->stInputCompressHeaderBuf[0];
        VENC_DUMP_BIN(pDatSubPath3Chn, "reg_header_ystart.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_header_ystart.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_header_ystart.dat", pstVencBuf->u64PhyAddr);
        pstVencBuf = &pstFrameParam->stInputCompressHeaderBuf[1];
        VENC_DUMP_BIN(pDatSubPath3Chn, "reg_header_cstart.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_header_cstart.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_header_cstart.dat", pstVencBuf->u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_header_ystart.dat", 0);
        HAL_VCODEC_COMMON_WriteAddrCfg(u8FileName, "reg_header_cstart.dat", 0);
    }
    pstRefBufMap = DRV_VENC50_COMMON_Phy2VirMapping(pstDrvVencDev, pstCtx->u8CtxId, (unsigned long)pstPrivParam->pstRefBufMap);
    if (pstRefBufMap != NULL)
    {
        if (pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr)
        {
            pstVencBuf = &pstRefBufMap->stIfcHeaderBuf[0];
            VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_ref_y_header_ring_start.bin", pstVencBuf);
            VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_ref_y_header_ring_start.dat", pstVencBuf);
            VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_y_header_ring_start.dat", pstVencBuf->u64PhyAddr);
            pstVencBuf = &pstRefBufMap->stIfcHeaderBuf[1];
            VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_ref_c_header_ring_start.bin", pstVencBuf);
            VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_ref_c_header_ring_start.dat", pstVencBuf);
            VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_c_header_ring_start.dat", pstVencBuf->u64PhyAddr);
        }
        else
        {
            VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_y_header_ring_start.dat", 0);
            HAL_VCODEC_COMMON_WriteAddrCfg(u8FileName, "reg_ven_ref_c_header_ring_start.dat", 0);
        }
        pstVencBuf = &pstRefBufMap->stDpbBuf[0];
        VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_ref_y_ring_start.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_ref_y_ring_start.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_y_ring_start.dat", pstVencBuf->u64PhyAddr);
        pstVencBuf = &pstRefBufMap->stDpbBuf[1];
        VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_ref_c_ring_start.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_ref_c_ring_start.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_c_ring_start.dat", pstVencBuf->u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_y_header_ring_start.dat", 0);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_c_header_ring_start.dat", 0);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_y_ring_start.dat", 0);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ref_c_ring_start.dat", 0);
    }
    pstVencBuf = DRV_VENC50_COMMON_Phy2VirMapping(pstDrvVencDev, pstCtx->u8CtxId, (unsigned long)pstPrivParam->pstTmvpRefBuf);
    if (pstSeqParam->u8TmvpEnable && pstVencBuf != NULL)
    {
        VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_tmv_r_start_addr.bin", pstVencBuf);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_tmv_r_start_addr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_tmv_r_start_addr.dat", pstVencBuf->u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_tmv_r_start_addr.dat", 0);
    }
    pstVencBuf = &pstSeqParam->stHeaderBuf;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_header_init_adr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_header_init_adr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_header_init_adr.dat", pstVencBuf->u64PhyAddr);
    pstVencBuf = &pstSeqParam->stAlgLutBuf;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_lambda_init_adr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_lambda_init_adr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_lambda_init_adr.dat", pstVencBuf->u64PhyAddr);
    pstVencBuf = &pstSeqParam->stAlgLutBuf;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_dtcm2_init_emi_adr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_dtcm2_init_emi_adr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_dtcm2_init_emi_adr.dat", pstVencBuf->u64PhyAddr);
    pstVencBuf = &pstSeqParam->stRiscvFrameBuf;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_dtcm1_init_emi_adr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_dtcm1_init_emi_adr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_dtcm1_init_emi_adr.dat", pstVencBuf->u64PhyAddr);
    pstVencBuf = &pstSeqParam->stScalingListBuf;
    VENC_DUMP_BIN(pDatSubPath3Chn, "reg_ven_scaling_list_init_adr.bin", pstVencBuf);
    VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_scaling_list_init_adr.dat", pstVencBuf);
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_scaling_list_init_adr.dat", pstVencBuf->u64PhyAddr);
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_roi_qp_init_adr.bin");
    if (pstFrameParam->u8QpmapEn || pstFrameParam->u8ModeMapEn || pstFrameParam->u8SmatrtVcEn)
    {
        ST_VENC_BUF stTempVencBuf;

        CamOsMemset(&stTempVencBuf, 0, sizeof(stTempVencBuf));
        stTempVencBuf.u32Size    = pstFrameParam->u32QpMapBlockCnt;
        stTempVencBuf.u64PhyAddr = pstFrameParam->u64CustomerMapPhyAddr[0];
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, stTempVencBuf.u32Size, stTempVencBuf.u64PhyAddr, stTempVencBuf.pVirtAddr, stTempVencBuf.u32Size, pMMACB);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_roi_qp_init_adr.dat", &stTempVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_roi_qp_init_adr.dat", stTempVencBuf.u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_roi_qp_init_adr.dat", 0);
    }
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_roilambda_load_start_addr.bin");
    VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_roilambda_load_start_addr.dat", 0);
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_sse_load_start_addr.bin");
    pstVencBuf = DRV_VENC50_COMMON_Phy2VirMapping(pstDrvVencDev, pstCtx->u8CtxId, (unsigned long)pstPrivParam->pstSseRefBuf);
    if (pstVencBuf != NULL)
    {
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_sse_load_start_addr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_sse_load_start_addr.dat", pstVencBuf->u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_sse_load_start_addr.dat", 0);
    }
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_ds_cur_load_ring_start.bin");
    pstSadRefBuf = DRV_VENC50_COMMON_Phy2VirMapping(pstDrvVencDev, pstCtx->u8CtxId, (unsigned long)pstPrivParam->pstSadRefBuf);
    if (pstSadRefBuf != NULL)
    {
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, pstSadRefBuf->u32Size, pstSadRefBuf->u64AccessPhyAddr, pstSadRefBuf->pAccessVirtAddr, pstSadRefBuf->u32Size, pMMACB);
        VENC_DUMP_PATH("dat", pDatSubPath3Chn, "reg_ven_ds_cur_load_ring_start.dat");
        HAL_VCODEC_COMMON_DumpBufferDat(u8FileName, pstSadRefBuf->u32Size, pstSadRefBuf->u64AccessPhyAddr, pstSadRefBuf->pAccessVirtAddr, pstSadRefBuf->u32Size, pMMACB);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ds_cur_load_ring_start.dat", pstSadRefBuf->u64AccessPhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_ds_cur_load_ring_start.dat", 0);
    }
    VENC_DUMP_PATH("bin", pDatSubPath3Chn, "reg_ven_gop_load_start_addr.bin");
    pstVencBuf = DRV_VENC50_COMMON_Phy2VirMapping(pstDrvVencDev, pstCtx->u8CtxId, (unsigned long)pstPrivParam->pstGopFaceFlagRefBuf);
    if (pstVencBuf != NULL)
    {
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB);
        VENC_DUMP_DAT(pDatSubPath3Chn, "reg_ven_gop_load_start_addr.dat", pstVencBuf);
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_gop_load_start_addr.dat", pstVencBuf->u64PhyAddr);
    }
    else
    {
        VENC_DUMP_CFG(pDatSubPath3Chn, "reg_init_adr.txt", "reg_ven_gop_load_start_addr.dat", 0);
    }
    {
        ST_TOP_RISC_CMD_TO_ARM stTopRiscCmdToArm;

        stTopRiscCmdToArm.u32Val       = VENC_REG_READ(VENC_BANK_VEN0, 0x04);
        stTopRiscCmdToArm.u8StatusSync = 0;
        VENC_REG_WRITE(VENC_BANK_VEN0, 0x04, stTopRiscCmdToArm.u32Val);
    }
    HAL_VCODEC_COMMON_VenLogOut("%s %d done\n", __FUNCTION__, 483);
}

void DRV_VENC_TOP_RiscHostSendMbx(void)
{
    VENC_REG_WRITE(VENC_BANK_MBX_HOST, 0x01, 0);
    VENC_REG_WRITE(VENC_BANK_MBX_HOST, 0x01, 0x2);
}

void DRV_VENC_TOP_RiscHostReciveMbx(u32 irq, void *data)
{
    DRV_VENC_DEV_S_t *     pstDrvVencDev = data;
    DRV_VENC_CTX_S_t *     pstCtx;
    u8                     u8CtxId;
    MI_VENC_IMPL_Status_t  stStatus;
    E_TOP_RISC_CMD         eCmd;
    ST_TOP_RISC_CMD_TO_ARM stTopRiscCmdToArm;

    stTopRiscCmdToArm.u32Val = VENC_REG_READ(VENC_BANK_VEN0, 0x04);
    eCmd                     = stTopRiscCmdToArm.eTopRiscCmd;
    if (eCmd == E_TOP_RISC_CMD_ENCODE_DONE)
    {
        stStatus.eIrqSts = E_MI_VENC_IMPL_FRM_DONE;
        stStatus.phDev   = pstDrvVencDev;
        pstDrvVencDev->pIsrCB(irq, &stStatus);
        goto EXIT;
    }
    u8CtxId = stTopRiscCmdToArm.u8CtxId;
    pstCtx  = u8CtxId < VENC_CTX_MAX ? pstDrvVencDev->pContext[u8CtxId] : NULL;
    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("cmd 0x%x of unknown ctx%u\n", eCmd, u8CtxId);
    }
    else if (eCmd == E_TOP_RISC_CMD_SLICE_DONE)
    {
        DRV_VENC_CTX_Task_t *       pstTask = DRV_VENC_CTX_GetCurrEncTask(pstCtx);
        ST_HAL_CUR_FRAME_DONE_INFO *pstFrmDoneInfo;

        if (pstTask == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("slice done but task is NULL! \n");
        }
        else if (pstTask->u8GetSliceCnt >= sizeof(pstFrmDoneInfo->u32SliceSize) / sizeof(pstFrmDoneInfo->u32SliceSize[0]))
        {
            HAL_VCODEC_COMMON_VenLogE("ctx%u too many slices\n", u8CtxId);
        }
        else
        {
            pstFrmDoneInfo             = (ST_HAL_CUR_FRAME_DONE_INFO *)pstCtx->stSeqParam.stTopRiscDumpRegBuf.pVirtAddr + pstTask->u32TaskIdx;
            stStatus.eIrqSts           = E_MI_VENC_IMPL_SLICE_DONE;
            stStatus.phDev             = pstDrvVencDev;
            stStatus.phyCurrOutBuf     = pstFrmDoneInfo->u64SliceDoneStartAddr[pstTask->u8GetSliceCnt];
            stStatus.u32CurrOutBufSize = pstFrmDoneInfo->u32SliceSize[pstTask->u8GetSliceCnt];
            pstTask->u8GetSliceCnt++;
            stStatus.pstTaskInfo = pstTask->pstTaskInfo;
            pstDrvVencDev->pIsrCB(irq, &stStatus);
        }
    }
    else if (eCmd == E_TOP_RISC_CMD_DUMP_BUFFER)
    {
        ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstDrvVencDev->stInitParam;

        HAL_VCODEC_COMMON_VenLogOut("%s %d mbx dump buffer\n", __FUNCTION__, 546);
        g_stTopRiscDumpInfo.pstDrvVencDev = pstDrvVencDev;
        g_stTopRiscDumpInfo.pstCtx        = pstCtx;
        g_stTopRiscDumpInfo.pstTopRiscDev = pstInitParam->stTopRiscWorkBuf.pVirtAddr;
        g_stTopRiscDumpInfo.pstTopRiscCtx = pstCtx->stSeqParam.stTopRiscCtxWorkBuf.pVirtAddr;
        CamOsWorkQueueAdd(pstDrvVencDev->stWorkQueue, _DRV_VENC_TOP_RiscHostDumpBuffer, &g_stTopRiscDumpInfo, 0);
        goto EXIT;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d ctx%u unknow_cmd 0x%x\n", __FUNCTION__, 556, u8CtxId, eCmd);
    }
    if (eCmd < E_TOP_RISC_CMD_WAIT_SYNC_MAX)
    {
        stTopRiscCmdToArm.u8StatusSync = 0;
        VENC_REG_WRITE(VENC_BANK_VEN0, 0x04, stTopRiscCmdToArm.u32Val);
    }
EXIT:
    VENC_REG_WRITE(VENC_BANK_MBX_RISC, 0x40, 0);
}

static void _DRV_VENC_TOP_RiscHostResetMiu(void)
{
    int ret;

    VENC_REG_WRITE(VENC_BANK_GPCTRL1, 0x00, 0x3ff);
    ret = drv_miu_module_reset_byid(VENC_MIU_CLIENT_TOP_RISC, 1);
    if (ret == -1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. reset risc miu fail\n", VENC_FILE_NAME, 580);
    }
    ret = drv_miu_module_reset_byid(VENC_MIU_CLIENT_TOP_RISC, 0);
    if (ret == -1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. reset risc miu fail\n", VENC_FILE_NAME, 585);
    }
    ret = drv_miu_module_reset_byid(VENC_MIU_CLIENT_VEN, 1);
    if (ret == -1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. reset ven miu fail\n", VENC_FILE_NAME, 590);
    }
    ret = drv_miu_module_reset_byid(VENC_MIU_CLIENT_VEN, 0);
    if (ret == -1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. reset ven miu fail\n", VENC_FILE_NAME, 595);
    }
    VENC_REG_WRITE(VENC_BANK_GPCTRL1, 0x00, 0);
}

static MI_S64 _DRV_VENC_TOP_RiscHostElapsedMs(CamOsTimespec_t *pstStart)
{
    CamOsTimespec_t stNow;

    CamOsGetMonotonicTime(&stNow);
    return CamOsTimeDiff(pstStart, &stNow, CAM_OS_TIME_DIFF_MS);
}

static u32 _DRV_VENC_TOP_RiscHostWaitStatus(u32 u32WantedStatus)
{
    CamOsTimespec_t stStart;
    MI_S64          s64ElapsedMs;
    u32             u32TopRiscStatus;

    CamOsGetMonotonicTime(&stStart);
    do
    {
        s64ElapsedMs     = _DRV_VENC_TOP_RiscHostElapsedMs(&stStart);
        u32TopRiscStatus = VENC_REG_READ(VENC_BANK_VEN0, 0x05);
        if (u32TopRiscStatus == u32WantedStatus)
        {
            break;
        }
        CamOsUsSleep(10);
    } while (s64ElapsedMs < VENC_TOP_RISC_WAIT_MS);
    return u32TopRiscStatus;
}

static E_CODEC_RET _DRV_VENC_TOP_RiscHostFwReset(void)
{
    CamOsTimespec_t stStart;
    uint32          u32RegVal, u32RegVal1;

    u32RegVal = VENC_REG_READ(VENC_BANK_RST_NONPM, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_NONPM, 0x02, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_PM, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_PM, 0x02, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_SC, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_SC, 0x02, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_VEN, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_VEN, 0x02, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6c);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6c, u32RegVal & ~0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6d);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6d, u32RegVal & ~0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6e);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6e, u32RegVal & ~0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x43);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x43, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x13);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x13, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_GARB, 0x13);
    VENC_REG_WRITE(VENC_BANK_GARB, 0x13, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_GARB, 0x23);
    VENC_REG_WRITE(VENC_BANK_GARB, 0x23, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_TOP_RISC_CTRL, 0x55);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x55, u32RegVal & ~0x2);
    u32RegVal = VENC_REG_READ(VENC_BANK_TOP_RISC_CTRL, 0x55);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x55, u32RegVal & ~0x1);
    CamOsGetMonotonicTime(&stStart);
    while (1)
    {
        u32RegVal  = VENC_REG_READ(VENC_BANK_GARB, 0x30);
        u32RegVal1 = VENC_REG_READ(VENC_BANK_GARB, 0x31);
        if (!((u32RegVal | u32RegVal1) & 0x8))
        {
            break;
        }
        if (_DRV_VENC_TOP_RiscHostElapsedMs(&stStart) > VENC_GARB_CLEAN_WAIT_MS)
        {
            HAL_VCODEC_COMMON_VenLogW("%s %d. wait garb axi cmd clean timeout\n", VENC_FILE_NAME, 675);
            break;
        }
        CamOsUsSleep(10);
    }
    u32RegVal = VENC_REG_READ(VENC_BANK_GARB, 0x13);
    VENC_REG_WRITE(VENC_BANK_GARB, 0x13, u32RegVal & ~0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_GARB, 0x23);
    VENC_REG_WRITE(VENC_BANK_GARB, 0x23, u32RegVal & ~0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_TOP_RISC_CTRL, 0x55);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x55, u32RegVal | 0x2);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6c);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6c, u32RegVal | 0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6d);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6d, u32RegVal | 0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x6e);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x6e, u32RegVal | 0x8);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x43);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x43, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_AXI, 0x13);
    VENC_REG_WRITE(VENC_BANK_AXI, 0x13, u32RegVal | 0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_NONPM, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_NONPM, 0x02, u32RegVal & ~0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_PM, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_PM, 0x02, u32RegVal & ~0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_SC, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_SC, 0x02, u32RegVal & ~0x1);
    u32RegVal = VENC_REG_READ(VENC_BANK_RST_VEN, 0x02);
    VENC_REG_WRITE(VENC_BANK_RST_VEN, 0x02, u32RegVal & ~0x1);
    _DRV_VENC_TOP_RiscHostResetMiu();
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_TOP_RiscHostFwInit(void *pDevPtr, uint8 u8Resume)
{
    E_CODEC_RET       eRet          = E_CODEC_RET_SUCCESS;
    DRV_VENC_DEV_S_t *pstDrvVencDev = pDevPtr;
    uint32            u32RegVal;
    u32               u32EmiStartAddr;
    u32               u32MiuOffset = VENC_TOP_RISC_MIU_BASE;
    u32               u32RemapSize = pstDrvVencDev->stInitParam.stTopRiscBuf.u32Size;
    u32               u32BootAddr;

    if (!u8Resume)
    {
        CamOsMemcpy(pstDrvVencDev->stInitParam.stTopRiscBuf.pVirtAddr, g_topRiskBitCode, sizeof(g_topRiskBitCode));
        VENC_MEM_FLUSH(pstDrvVencDev, pstDrvVencDev->stInitParam.stTopRiscBuf.pVirtAddr, pstDrvVencDev->stInitParam.stTopRiscBuf.u32Size);
    }
    else
    {
        _DRV_VENC_TOP_RiscHostFwReset();
    }
    u32EmiStartAddr = pstDrvVencDev->stInitParam.stTopRiscBuf.u64PhyAddr;
    VENC_REG_WRITE(VENC_BANK_VEN0, 0x05, VENC_TOP_RISC_STATUS_INIT);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x52, u32MiuOffset);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x53, u32MiuOffset + u32RemapSize - 1);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x54, u32EmiStartAddr >> 4);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x51, 1);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x56, u32MiuOffset + pstDrvVencDev->stInitParam.stTopRiscBuf.u32Size);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x57, ~VENC_TOP_RISC_MIU_BASE);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x58, 0);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC, 0x55, 1);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x60, 0x2);
    u32BootAddr = u8Resume ? 0x200 : 0;
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x58, u32BootAddr);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x59, 0x1000);
    u32RegVal = VENC_REG_READ(VENC_BANK_TOP_RISC_CTRL, 0x55);
    VENC_REG_WRITE(VENC_BANK_TOP_RISC_CTRL, 0x55, u32RegVal | 0x1);
    if (_DRV_VENC_TOP_RiscHostWaitStatus(VENC_TOP_RISC_STATUS_RUNNING) != VENC_TOP_RISC_STATUS_RUNNING)
    {
        int times = 11;

        do
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d top riscv start timeout, pc 0x%x\n", __FUNCTION__, 814, VENC_REG_READ(VENC_BANK_TOP_RISC_DBG, 0x7c));
            CamOsMsSleep(20);
        } while (--times);
        eRet = E_CODEC_RET_FAIL;
    }
    return eRet;
}

E_CODEC_RET DRV_VENC_TOP_RiscHostFwDeInit(void)
{
    VENC_REG_WRITE(VENC_BANK_VEN0, 0x05, VENC_TOP_RISC_STATUS_DEINIT);
    DRV_VENC_TOP_RiscHostSendMbx();
    if (_DRV_VENC_TOP_RiscHostWaitStatus(VENC_TOP_RISC_STATUS_STOPPED) != VENC_TOP_RISC_STATUS_STOPPED)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d wait top riscv deinit timeout\n", __FUNCTION__, 847);
    }
    _DRV_VENC_TOP_RiscHostFwReset();
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_TOP_RiscHostFwSuspend(void)
{
    u32 u32TopRiscStatus;

    VENC_REG_WRITE(VENC_BANK_VEN0, 0x05, VENC_TOP_RISC_STATUS_SUSPEND);
    DRV_VENC_TOP_RiscHostSendMbx();
    u32TopRiscStatus = _DRV_VENC_TOP_RiscHostWaitStatus(VENC_TOP_RISC_STATUS_SLEEPING);
    if (u32TopRiscStatus != VENC_TOP_RISC_STATUS_SLEEPING)
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d wait top riscv suspend timeout, u32TopRiscStatus 0x%x\n", __FUNCTION__, 876, u32TopRiscStatus);
        return E_CODEC_RET_FAIL;
    }
    _DRV_VENC_TOP_RiscHostFwReset();
    return E_CODEC_RET_SUCCESS;
}
