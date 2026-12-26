#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_log.h"
#include "reg_isp0.h"
#include "reg_isp1.h"
#include "reg_isp_vif.h"
#include "reg_isp_xvr.h"
#include "reg_isp_xvr2.h"
#include "reg_padtop.h"
#include "reg_padgpio.h"
#include "reg_block.h"
#include "reg_vif_ai0.h"
#include "reg_vif_ai1.h"
#include "reg_vif_sta.h"
#include "reg_af0_common.h"
#include "reg_af1_common.h"
#include "reg_isp_sta.h"
#include "reg_isp_gain1.h"
#include "reg_isp_mcm.h"
#include "hal_vif.h"
#include "hal_vif_pub.h"
#include "hal_vif_wdma.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

#define REG_RIU_BASE       0x1F000000
#define REG_RIU_SIZE       0x400000
#define REG_BANK_SIZE      0x200
#define REG_BANK_ADDR(b)   (REG_RIU_BASE + (b)*REG_BANK_SIZE)
#define REG_PADTOP_BANK    0x103C
#define REG_PADGPIO_BANK   0x103E
#define REG_ISP_MCM_BANK   0x1139
#define REG_BLOCK_BANK     0x113A
#define REG_ISP0_BANK      0x1302
#define REG_ISP1_BANK      0x1303
#define REG_VIF0_BANK      0x1308
#define REG_VIF1_BANK      0x1309
#define REG_VIF2_BANK      0x130A
#define REG_ISP_XVR_BANK   0x130C
#define REG_ISP_XVR2_BANK  0x130F
#define REG_ISP_GAIN1_BANK 0x1313
#define REG_ISP_AF0_BANK   0x131A
#define REG_ISP_STA_BANK   0x131B
#define REG_ISP_AF1_BANK   0x131C
#define REG_VIF_STA_BANK   0x1379
#define REG_VIF_AI0_BANK   0x137C
#define REG_VIF_AI1_BANK   0x137D
#define REG_VIF_AF0_BANK   0x137E
#define REG_VIF_AF1_BANK   0x137F

#define VIF_REG_SYNC_CNT   15
#define VIF_CFA_NO_CHANGE  0xFF

typedef struct
{
    volatile reg_isp_vif *    vif0_cfg;
    volatile reg_isp_vif *    vif1_cfg;
    volatile reg_isp_vif *    vif2_cfg;
    volatile reg_isp0 *       isp0_cfg;
    volatile reg_isp1 *       isp1_cfg;
    volatile reg_isp_xvr *    xvr_cfg;
    volatile reg_isp_xvr2 *   xvr2_cfg;
    volatile reg_padtop *     padtop_cfg;
    volatile reg_block *      block_cfg;
    volatile reg_isp_vif_ai0 *vif_ai0;
    volatile reg_isp_vif_ai1 *vif_ai1;
    volatile reg_isp_vif_sta *vif_sta;
    volatile reg_af0_common * vif_af0;
    volatile reg_af1_common * vif_af1;
    volatile reg_isp_sta *    isp_sta;
    volatile reg_af0_common * isp_af0;
    volatile reg_af1_common * isp_af1;
    volatile reg_isp_gain1 *  isp_gain1;
    volatile reg_isp_mcm *    isp_mcm;
    volatile reg_padgpio *    gpio;
} VifHandle_t;

VifHandle_t *gp_vifHandle;

u32 *g_au32VifReg[2];

unsigned long g_riuRegBase;

u32 HAL_VIF_GetGrpId(u32 subdev_id, VifDeviceType_e dev_type)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            return subdev_id / 4;
        case E_VIF_DEVICE_TYPE_AFIFO:
            return subdev_id / 2;
        case E_VIF_DEVICE_TYPE_PIPE:
            return subdev_id;
        case E_VIF_DEVICE_TYPE_WDMA:
            subdev_id = DRV_VIF_SwIdMappingPhyId(subdev_id, 1, 4, 0x7);
            return subdev_id / 4;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
        case E_VIF_DEVICE_TYPE_REAL_SCL:
        case E_VIF_DEVICE_TYPE_STA_WDMA:
            return subdev_id;
        default:
            VIF_DRV_ERR("unsupport device type %d", dev_type);
            break;
    }
    return 0;
}

s32 HAL_VIF_SetChnBaseAddr(u32 chnId)
{
    s32 ret   = 0;
    u32 grpId = chnId / 4;

    switch (grpId)
    {
        case 0:
            g_au32VifReg[0] = (u32 *)gp_vifHandle->vif0_cfg;
            break;
        case 1:
            g_au32VifReg[1] = (u32 *)gp_vifHandle->vif1_cfg;
            break;
        default:
            ret = -2;
            break;
    }
    return ret;
}

u32 *HAL_VIF_GetChnBaseAddr(u32 chnId)
{
    return g_au32VifReg[chnId / 4];
}

s32 HAL_VIF_Init(void)
{
    VifHandle_t *handle = CamOsMemAlloc(sizeof(VifHandle_t));
    u32          chnId  = 0;
    u32          bankId = 0;
    s32          ret    = 0;

    if (!handle)
        return -1;

    handle->isp0_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_ISP0_BANK), REG_BANK_SIZE);
    handle->isp1_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_ISP1_BANK), REG_BANK_SIZE);
    handle->vif0_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_VIF0_BANK), REG_BANK_SIZE);
    handle->vif1_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_VIF1_BANK), REG_BANK_SIZE);
    handle->vif2_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_VIF2_BANK), REG_BANK_SIZE);
    handle->xvr_cfg    = CamOsIoremap(REG_BANK_ADDR(REG_ISP_XVR_BANK), REG_BANK_SIZE);
    handle->xvr2_cfg   = CamOsIoremap(REG_BANK_ADDR(REG_ISP_XVR2_BANK), REG_BANK_SIZE);
    handle->padtop_cfg = CamOsIoremap(REG_BANK_ADDR(REG_PADTOP_BANK), REG_BANK_SIZE);
    handle->block_cfg  = CamOsIoremap(REG_BANK_ADDR(REG_BLOCK_BANK), REG_BANK_SIZE);
    handle->vif_ai0    = CamOsIoremap(REG_BANK_ADDR(REG_VIF_AI0_BANK), REG_BANK_SIZE);
    handle->vif_ai1    = CamOsIoremap(REG_BANK_ADDR(REG_VIF_AI1_BANK), REG_BANK_SIZE);
    handle->vif_sta    = CamOsIoremap(REG_BANK_ADDR(REG_VIF_STA_BANK), REG_BANK_SIZE);
    handle->vif_af0    = CamOsIoremap(REG_BANK_ADDR(REG_VIF_AF0_BANK), REG_BANK_SIZE);
    handle->vif_af1    = CamOsIoremap(REG_BANK_ADDR(REG_VIF_AF1_BANK), REG_BANK_SIZE);
    handle->isp_sta    = CamOsIoremap(REG_BANK_ADDR(REG_ISP_STA_BANK), REG_BANK_SIZE);
    handle->isp_af0    = CamOsIoremap(REG_BANK_ADDR(REG_ISP_AF0_BANK), REG_BANK_SIZE);
    handle->isp_af1    = CamOsIoremap(REG_BANK_ADDR(REG_ISP_AF1_BANK), REG_BANK_SIZE);
    handle->isp_gain1  = CamOsIoremap(REG_BANK_ADDR(REG_ISP_GAIN1_BANK), REG_BANK_SIZE);
    handle->isp_mcm    = CamOsIoremap(REG_BANK_ADDR(REG_ISP_MCM_BANK), REG_BANK_SIZE);
    handle->gpio       = CamOsIoremap(REG_BANK_ADDR(REG_PADGPIO_BANK), REG_BANK_SIZE);

    if (!g_riuRegBase)
        g_riuRegBase = (unsigned long)CamOsIoremap(REG_RIU_BASE, REG_RIU_SIZE);
    gp_vifHandle = handle;

    for (bankId = 0; bankId < sizeof(VifHandle_t) / sizeof(void *); bankId++)
    {
        if (!((void **)handle)[bankId])
            ret = -1;
    }
    if (ret || !g_riuRegBase)
    {
        VIF_DRV_ERR("[%s] ioremap failed!\n", __FUNCTION__);
        HAL_VIF_DeInit();
        return -1;
    }

    for (chnId = 0; chnId < VIF_PHY_CHN_MAX; chnId++)
        HAL_VIF_SetChnBaseAddr(chnId);
    return 0;
}

void HAL_VIF_DeInit(void)
{
    DRV_VIF_Unmap((void *)gp_vifHandle->isp0_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp1_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif0_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif1_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif2_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->xvr_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->xvr2_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->padtop_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->block_cfg);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif_ai0);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif_ai1);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif_sta);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif_af0);
    DRV_VIF_Unmap((void *)gp_vifHandle->vif_af1);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp_sta);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp_af0);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp_af1);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp_gain1);
    DRV_VIF_Unmap((void *)gp_vifHandle->isp_mcm);
    DRV_VIF_Unmap((void *)gp_vifHandle->gpio);
    DRV_VIF_Unmap((void *)g_riuRegBase);
    g_riuRegBase = 0;
    CamOsMemRelease(gp_vifHandle);
    gp_vifHandle = NULL;
}

void *HAL_VIF_GetHandle(VifHandleId_e handle_id)
{
    void *handle = NULL;

    switch (handle_id)
    {
        case E_VIF_HANDLE_ISP0:
            handle = (void *)gp_vifHandle->isp0_cfg;
            break;
        case E_VIF_HANDLE_ISP1:
            handle = (void *)gp_vifHandle->isp1_cfg;
            break;
        case E_VIF_HANDLE_ISP_XVR:
            handle = (void *)gp_vifHandle->xvr_cfg;
            break;
        case E_VIF_HANDLE_ISP_XVR2:
            handle = (void *)gp_vifHandle->xvr2_cfg;
            break;
        case E_VIF_HANDLE_PADTOP:
            handle = (void *)gp_vifHandle->padtop_cfg;
            break;
        case E_VIF_HANDLE_ISPCLKGEN:
            handle = (void *)gp_vifHandle->block_cfg;
            break;
        case E_VIF_HANDLE_VIF_AI0:
            handle = (void *)gp_vifHandle->vif_ai0;
            break;
        case E_VIF_HANDLE_VIF_AI1:
            handle = (void *)gp_vifHandle->vif_ai1;
            break;
        case E_VIF_HANDLE_VIF_STA:
            handle = (void *)gp_vifHandle->vif_sta;
            break;
        case E_VIF_HANDLE_VIF_AF0:
            handle = (void *)gp_vifHandle->vif_af0;
            break;
        case E_VIF_HANDLE_VIF_AF1:
            handle = (void *)gp_vifHandle->vif_af1;
            break;
        case E_VIF_HANDLE_ISP_STA:
            handle = (void *)gp_vifHandle->isp_sta;
            break;
        case E_VIF_HANDLE_ISP_AF0:
            handle = (void *)gp_vifHandle->isp_af0;
            break;
        case E_VIF_HANDLE_ISP_AF1:
            handle = (void *)gp_vifHandle->isp_af1;
            break;
        case E_VIF_HANDLE_ISP_GAIN1:
            handle = (void *)gp_vifHandle->isp_gain1;
            break;
        case E_VIF_HANDLE_ISP_MCM:
            handle = (void *)gp_vifHandle->isp_mcm;
            break;
        case E_VIF_HANDLE_PADGPIO:
            handle = (void *)gp_vifHandle->gpio;
            break;
        default:
            CamOsPrintf("[ERROR] null handle_id:%d\n", handle_id);
            break;
    }
    return handle;
}

void HAL_VIF_SetSnrParaPinMSBShift(u32 nSNRPadID, u8 ShiftBit)
{
}

void HAL_VIF_SensorSwReset(u32 grpId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_sensor_sw_rstz = OnOff;
}

void HAL_VIF_IfStatusReset(u32 grpId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_if_state_rst = OnOff;
}

void HAL_VIF_SensorChannelEnable(u32 grpId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_en = OnOff;
}

void HAL_VIF_MaskFrameSync(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   vc           = chnId % 4;

    if (OnOff)
        pstVifHandle->reg_vif_ch0_mask_no_frame_sync &= ~(1 << vc);
    else
        pstVifHandle->reg_vif_ch0_mask_no_frame_sync |= 1 << vc;
}

void HAL_VIF_SensorMask(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    if (OnOff)
        VIF_DRV_MSG("[VIF] Ch%d mask~\n", chnId);
    else
        VIF_DRV_MSG("[VIF] Ch%d unmask~\n", chnId);

    switch (chnId % 4)
    {
        case 0:
            pstVifHandle->reg_vif_ch0_sensor_mask_vc0 = OnOff;
            break;
        case 1:
            pstVifHandle->reg_vif_ch0_sensor_mask_vc1 = OnOff;
            break;
        case 2:
            pstVifHandle->reg_vif_ch0_sensor_mask_vc2 = OnOff;
            break;
        case 3:
            pstVifHandle->reg_vif_ch0_sensor_mask_vc3 = OnOff;
            break;
    }
}

u32 HAL_VIF_GetSensorMask(u32 chnId)
{
    u32                   eCurVal      = 0;
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            eCurVal = pstVifHandle->reg_vif_ch0_sensor_mask_status_vc0;
            break;
        case 1:
            eCurVal = pstVifHandle->reg_vif_ch0_sensor_mask_status_vc1;
            break;
        case 2:
            eCurVal = pstVifHandle->reg_vif_ch0_sensor_mask_status_vc2;
            break;
        case 3:
            eCurVal = pstVifHandle->reg_vif_ch0_sensor_mask_status_vc3;
            break;
    }
    return eCurVal;
}

void HAL_VIF_SensorMaskSel(u32 chnId, u8 u8Mode)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            pstVifHandle->reg_vif_ch0_sensor_mask_sel_vc0 = u8Mode;
            break;
        case 1:
            pstVifHandle->reg_vif_ch0_sensor_mask_sel_vc1 = u8Mode;
            break;
        case 2:
            pstVifHandle->reg_vif_ch0_sensor_mask_sel_vc2 = u8Mode;
            break;
    }
}

void HAL_VIF_SensorBitSwap(u32 chnId, VifOnOff_e OnOff)
{
}

void HAL_VIF_SensorFormatGroup(u32 chnId, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode,
                               VifSensorFormat_e format)
{
    volatile reg_isp_vif *pstVifHandle    = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   i               = 0;
    u32                   u32VifFrameMask = (ePixelBitShift & 3) | ((mode & 3) << 2) | ((format & 3) << 4);
    u16                   nDummy          = pstVifHandle->reg_vif_ch0_dummy1;

    pstVifHandle->reg_vif_ch0_cfg_sel  = 1;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;
    pstVifHandle->reg_vif_ch0_cfg_wd_0 = u32VifFrameMask;
    pstVifHandle->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
}

void HAL_VIF_SelectSource(u32 grpId, VifGroupSource_e src)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    if (src == E_VIF_GROUP_SRC_BT656)
    {
        pstVifHandle->reg_vif_ch0_src_sel           = E_VIF_GROUP_SRC_BT656_BT1120_ITU;
        pstVifHandle->reg_vif_ch0_itu_tdm_bt1120_en = 0;
        pstVifHandle->reg_vif_ch0_dummy             = 1;
    }
    else if (src == E_VIF_GROUP_SRC_BT1120)
    {
        pstVifHandle->reg_vif_ch0_src_sel           = E_VIF_GROUP_SRC_BT656_BT1120_ITU;
        pstVifHandle->reg_vif_ch0_itu_tdm_bt1120_en = 1;
        pstVifHandle->reg_vif_ch0_dummy             = 0;
    }
    else if (src == E_VIF_GROUP_SRC_PATTERN_GEN)
    {
        pstVifHandle->reg_vif_ch0_src_sel           = E_VIF_GROUP_SRC_PATTERN_GEN;
        pstVifHandle->reg_vif_ch0_itu_tdm_bt1120_en = 0;
        pstVifHandle->reg_vif_ch0_dummy             = 0;
    }
    else
    {
        pstVifHandle->reg_vif_ch0_src_sel           = src;
        pstVifHandle->reg_vif_ch0_itu_tdm_bt1120_en = 0;
        pstVifHandle->reg_vif_ch0_dummy             = 0;
    }
}

void HAL_VIF_Crop(u32 chnId, u32 x, u32 y, u32 width, u32 height)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   i            = 0;
    u16                   nDummy       = pstVifHandle->reg_vif_ch0_dummy1;

    pstVifHandle->reg_vif_ch0_cfg_sel  = 2;
    pstVifHandle->reg_vif_ch0_cfg_wd_0 = x;
    pstVifHandle->reg_vif_ch0_cfg_wd_1 = x + width - 1;
    pstVifHandle->reg_vif_ch0_cfg_wd_2 = y;
    pstVifHandle->reg_vif_ch0_cfg_wd_3 = y + height - 1;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;
    pstVifHandle->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
}

void HAL_VIF_CropEnable(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    switch (chnId % 4)
    {
        case 0:
            pstVifHandle->reg_vif_ch0_crop_en_vc0 = OnOff;
            break;
        case 1:
            pstVifHandle->reg_vif_ch0_crop_en_vc1 = OnOff;
            break;
        case 2:
            pstVifHandle->reg_vif_ch0_crop_en_vc2 = OnOff;
            break;
        case 3:
            pstVifHandle->reg_vif_ch0_crop_en_vc3 = OnOff;
            break;
    }
}

void HAL_VIF_Vif2IspLineCnt0(u32 chnId, u32 LineCnt)
{
    u32                   u32LineCnt1  = 0;
    u32                   u32PixCntL   = 0;
    u32                   u32PixCntH   = 0;
    u16                   nDummy       = 0;
    u8                    i            = 0;
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    nDummy                             = pstVifHandle->reg_vif_ch0_dummy1;
    pstVifHandle->reg_vif_ch0_cfg_re   = 1;
    pstVifHandle->reg_vif_ch0_cfg_sel  = 3;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;

    u32LineCnt1 = pstVifHandle->reg_vif_ch0_cfg_rd_1;
    u32PixCntL  = pstVifHandle->reg_vif_ch0_cfg_rd_2;
    u32PixCntH  = pstVifHandle->reg_vif_ch0_cfg_rd_3;

    pstVifHandle->reg_vif_ch0_cfg_wd_0 = LineCnt;
    pstVifHandle->reg_vif_ch0_cfg_wd_1 = u32LineCnt1;
    pstVifHandle->reg_vif_ch0_cfg_wd_2 = u32PixCntL;
    pstVifHandle->reg_vif_ch0_cfg_wd_3 = u32PixCntH;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;
    pstVifHandle->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
}

void HAL_VIF_Vif2IspLineCnt1(u32 chnId, u32 LineCnt)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   u32LineCnt0  = 0;
    u32                   u32PixCntL   = 0;
    u32                   u32PixCntH   = 0;
    u8                    i            = 0;
    u16                   nDummy       = pstVifHandle->reg_vif_ch0_dummy1;

    pstVifHandle->reg_vif_ch0_cfg_re   = 1;
    pstVifHandle->reg_vif_ch0_cfg_sel  = 3;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;

    u32LineCnt0 = pstVifHandle->reg_vif_ch0_cfg_rd_0;
    u32PixCntL  = pstVifHandle->reg_vif_ch0_cfg_rd_2;
    u32PixCntH  = pstVifHandle->reg_vif_ch0_cfg_rd_3;

    pstVifHandle->reg_vif_ch0_cfg_wd_0 = u32LineCnt0;
    pstVifHandle->reg_vif_ch0_cfg_wd_1 = LineCnt;
    pstVifHandle->reg_vif_ch0_cfg_wd_2 = u32PixCntL;
    pstVifHandle->reg_vif_ch0_cfg_wd_3 = u32PixCntH;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;
    pstVifHandle->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
}

void HAL_VIF_Vif2IspPixCnt(u32 chnId, u64 PixCnt)
{
    u32                   u32LineCnt0  = 0;
    u32                   u32LineCnt1  = 0;
    u32                   u32PixCntL   = PixCnt & 0xFFFF;
    u32                   u32PixCntH   = (PixCnt >> 16) & 0xFF;
    u8                    i            = 0;
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u16                   nDummy       = pstVifHandle->reg_vif_ch0_dummy1;

    pstVifHandle->reg_vif_ch0_cfg_re   = 1;
    pstVifHandle->reg_vif_ch0_cfg_sel  = 3;
    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;

    u32LineCnt0 = pstVifHandle->reg_vif_ch0_cfg_rd_0;
    u32LineCnt1 = pstVifHandle->reg_vif_ch0_cfg_rd_1;

    pstVifHandle->reg_vif_ch0_cfg_wd_0 = u32LineCnt0;
    pstVifHandle->reg_vif_ch0_cfg_wd_1 = u32LineCnt1;
    pstVifHandle->reg_vif_ch0_cfg_wd_2 = u32PixCntL;
    pstVifHandle->reg_vif_ch0_cfg_wd_3 = u32PixCntH;

    pstVifHandle->reg_vif_ch0_cfg_addr = chnId % 4;
    pstVifHandle->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
}

void HAL_VIF_LiCh(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle;

    if (chnId % 4)
        return;
    pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_li_ch = OnOff;
}

void HAL_VIF_LiModeEn(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle;

    if (chnId % 4)
        return;
    pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_li_mode_en = OnOff;
}

void HAL_VIF_PatTgenEn(u32 grpId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_tgen_en = OnOff;
}

void HAL_VIF_PatDgenEn(u32 grpId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_dgen_en = OnOff;
}

void HAL_VIF_PatSensorArray(u32 grpId, VifBayerMode_e bayer)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_sensor_array = bayer;
}

void HAL_VIF_PatDeRate(u32 grpId, int rate)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_de_rate = rate;
}

void HAL_VIF_PatDgen4PMode(u32 grpId, u32 nEnable)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    if (pstVifHandle)
        pstVifHandle->reg_vif_ch0_pat_dgen_4p_mode = nEnable;
}

void HAL_VIF_PatGenInit(u32 grpId, VifPatInfoParam_t *tVifPatInfo)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_img_width_m1 = tVifPatInfo->PAT_ImgWidthM1;
    pstVifHandle->reg_vif_ch0_pat_img_height_m1 = tVifPatInfo->PAT_ImgHeightM1;
    pstVifHandle->reg_vif_ch0_pat_vs_line = tVifPatInfo->PAT_VsLine;
    pstVifHandle->reg_vif_ch0_pat_hs_pxl = tVifPatInfo->PAT_HsPxl;
    pstVifHandle->reg_vif_ch0_pat_hblank = tVifPatInfo->PAT_Hblank;
    pstVifHandle->reg_vif_ch0_pat_vblank = tVifPatInfo->PAT_Vblank;
    pstVifHandle->reg_vif_ch0_pat_blk_width_m1 = tVifPatInfo->PAT_BlkWidthM1;
    pstVifHandle->reg_vif_ch0_pat_blk_height_m1 = tVifPatInfo->PAT_BlkHeightM1;
    pstVifHandle->reg_vif_ch0_pat_color_init_idx = tVifPatInfo->PAT_ColorInitIdx;
    pstVifHandle->reg_vif_ch0_pat_color_percent = tVifPatInfo->PAT_ColorPercent;
    pstVifHandle->reg_vif_ch0_pat_frm_chg_rate = tVifPatInfo->PAT_FrmChgRate;
    pstVifHandle->reg_vif_ch0_pat_frm_chg_x = tVifPatInfo->PAT_FrmChgX;
    pstVifHandle->reg_vif_ch0_pat_frm_chg_y = tVifPatInfo->PAT_FrmChgY;
    pstVifHandle->reg_vif_ch0_test_yc_swap = tVifPatInfo->PAT_TestYcSwap;
    pstVifHandle->reg_vif_ch0_pat_dgen_4p_mode = tVifPatInfo->PAT_Dgen4PMode;
    pstVifHandle->reg_vif_ch0_pat_fd_en = tVifPatInfo->PAT_PatFdEn;
}

void HAL_VIF_PatternGenPclkSrc(u32 grpId)
{
    volatile reg_block *pPclk = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);

    switch (grpId)
    {
        case 0:
            pPclk->reg_ckg_snr0 = E_VIF_PCLK_12MHZ << 2;
            break;
        case 1:
            pPclk->reg_ckg_snr1 = E_VIF_PCLK_12MHZ << 2;
            break;
        case 2:
            pPclk->reg_ckg_snr2 = E_VIF_PCLK_12MHZ << 2;
            break;
        default:
            VIF_DRV_ERR("[%s] %d VIF group num(%d) not support!\n", __FUNCTION__, 691, grpId);
            break;
    }
}

void HAL_VIF_PatFdEn(u32 chnId, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle;

    if (chnId % 4)
        return;
    pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_pat_fd_en = OnOff;
}

void HAL_VIF_HdrModeEn(u32 grp_id, u8 nHdrMode)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    pstVifHandle->reg_vif_ch0_pat_hdr_mode = 1;
    if (nHdrMode == 1)
        pstVifHandle->reg_vif_ch0_pat_hdr_2f3f_mode = 0;
    else if (nHdrMode == 2)
        pstVifHandle->reg_vif_ch0_pat_hdr_2f3f_mode = 1;
}

void HAL_VIF_HdrVsyncModeSet(u32 grpId, u8 nVsyncMode)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_hdr_vs_mode = 0;
}

void HAL_VIF_HdrColorIndex(u32 grpId, u8 nF2ColorIndex)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_color_init_idx_f2 = nF2ColorIndex;
    pstVifHandle->reg_vif_ch0_pat_border_f2         = 1;
}

void HAL_VIF_HdrOffsetSet(u32 grpId, u8 nOffsetLines)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    pstVifHandle->reg_vif_ch0_pat_frm_offset = nOffsetLines;
}

void HAL_VIF_Bt656InputSelect(u32 chnId, u32 bt656_input_sel)
{
}

void HAL_VIF_Bt656ChannelDetectEnable(u32 chnId, VifOnOff_e bt656ch_det_en)
{
}

void HAL_VIF_Bt656VsDelay(u32 chnId, VifBt656VsyncDelay_e bt656_vs_delay)
{
}

void HAL_VIF_Bt656HorizontalCropSize(u32 chnId, u32 bt656_horizontal_crop_size)
{
}

void HAL_VIF_SetPclkSource(u32 group, VifPclk_e eClk, u8 inverse, u8 gating)
{
    volatile reg_block *pPclk = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);
    u32                 clk   = (eClk << 2) | ((inverse & 0x1) << 1) | (gating & 0x1);

    switch (group)
    {
        case 0:
            pPclk->reg_ckg_snr0 = clk;
            break;
        case 1:
            pPclk->reg_ckg_snr1 = clk;
            break;
        case 2:
            pPclk->reg_ckg_snr2 = clk;
            break;
        default:
            break;
    }
}

void HAL_VIF_GetPipeRawFetchMode(void)
{
    volatile reg_isp0 *isp0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);

    if (isp0->reg_p0h_rawstore_mode && !isp0->reg_p0h_rawfetch_mode)
        VIF_DRV_ERR("[WARN] pipe0 turn on realtime mode!\n", __func__, 823);
    if (isp0->reg_p1h_rawstore_mode && !isp0->reg_p1h_rawfetch_mode)
        VIF_DRV_ERR("[WARN] pipe1 turn on realtime mode!\n", __func__, 828);
}

void HAL_VIF_GetPclkSource(u32 grp_id, VifGroupSource_e intf, VifPclk_e *eClk)
{
    switch (intf)
    {
        case E_VIF_GROUP_SRC_MIPI_0:
            switch (grp_id)
            {
                case 0:
                    *eClk = E_VIF_PCLK_MIPI_00;
                    break;
                case 1:
                    *eClk = E_VIF_PCLK_MIPI_01;
                    break;
                case 2:
                    *eClk = E_VIF_PCLK_MIPI_10;
                    break;
                default:
                    VIF_DRV_ERR("[ERROR] %s %d Un-supported bus %u group_id %u\n", __func__, 849, intf, grp_id);
                    break;
            }
            break;
        case E_VIF_GROUP_SRC_PARALLEL_SENSOR_0:
            if (grp_id == 0 || grp_id == 1)
                *eClk = E_VIF_PCLK_BT656_P0_0;
            else
                VIF_DRV_ERR("[ERROR] %s %d Un-supported bus %u group_id %u\n", __func__, 861, intf, grp_id);
            break;
        case E_VIF_GROUP_SRC_BT656:
            switch (grp_id)
            {
                case 0:
                    *eClk = E_VIF_PCLK_ITU0;
                    break;
                case 1:
                    *eClk = E_VIF_PCLK_ITU1;
                    break;
                case 2:
                    *eClk = E_VIF_PCLK_ITU2;
                    break;
                default:
                    VIF_DRV_ERR("[ERROR] %s %d Un-supported bus %u group_id %u\n", __func__, 878, intf, grp_id);
                    break;
            }
            break;
        case E_VIF_GROUP_SRC_BT1120:
            if (grp_id == 0)
                *eClk = E_VIF_PCLK_ITU0;
            else
                VIF_DRV_ERR("[ERROR] %s %d Un-supported bus %u group_id %u\n", __func__, 889, intf, grp_id);
            break;
        case E_VIF_GROUP_SRC_PATTERN_GEN:
            if (grp_id == 0 || grp_id == 1 || grp_id == 2)
                *eClk = E_VIF_PCLK_12MHZ;
            else
                VIF_DRV_ERR("[ERROR] %s %d Un-supported bus %u group_id %u\n", __func__, 902, intf, grp_id);
            break;
        default:
            VIF_DRV_ERR("[ERROR] %s %d un-supported interface type %u\n", __func__, 907, intf);
            break;
    }
}

void HAL_VIF_ParallelPclkSrc(u32 grpId)
{
}

void HAL_VIF_GetVifInfo(u32 chnId, VifInfo_t *info)
{
    volatile reg_isp_vif *vif = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    info->uReceiveWidth  = vif->reg_vif_ch0_total_pix_cnt0;
    info->uReceiveHeight = vif->reg_vif_ch0_total_line_cnt0;
}

const char *g_strVifSrc[] = {
    "MIPI0", "NULL", "NULL", "PARALLEL0", "BT656_ITU", "BT656", "NULL", "BT1120",
};
const char  g_pixFmt[]   = {8, 10, 16, 12};
const char *g_inputFmt[] = {"YUV422", "RGB"};

int HAL_VIF_ShowInfo(u32 chnId, void *m)
{
    volatile reg_isp_vif *reg    = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   i      = 0;
    u16                   nDummy = reg->reg_vif_ch0_dummy1;

    CamProcSeqPrintf(m, "CH_EN: %d\n", reg->reg_vif_ch0_en);
    CamProcSeqPrintf(m, "SRC: %s\n", g_strVifSrc[reg->reg_vif_ch0_src_sel]);
    CamProcSeqPrintf(m, "INPUT_FMT: %s\n", g_inputFmt[reg->reg_vif_ch0_sensor_rgb_in]);
    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = chnId % 4;
    reg->reg_vif_ch0_cfg_re   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    CamProcSeqPrintf(m, "PIX_FMT: %d bits\n", g_pixFmt[(reg->reg_vif_ch0_cfg_rd_0 >> 4) & 0x3]);
    CamProcSeqPrintf(m, "CROP_EN: %d\n", reg->reg_vif_ch0_crop_en_vc0);
    reg->reg_vif_ch0_cfg_sel  = 2;
    reg->reg_vif_ch0_cfg_addr = chnId % 4;
    reg->reg_vif_ch0_cfg_re   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    CamProcSeqPrintf(m, "CROP_START_X: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd_0, reg->reg_vif_ch0_cfg_rd_1);
    CamProcSeqPrintf(m, "CROP_START_Y: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd_2, reg->reg_vif_ch0_cfg_rd_3);
    reg->reg_vif_ch0_crop_cnt0_select  = chnId % 4;
    reg->reg_vif_ch0_total_cnt0_select = chnId % 4;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    CamProcSeqPrintf(m, "PIXEL_CNT: %d\n", reg->reg_vif_ch0_crop_pix_cnt0);
    CamProcSeqPrintf(m, "LINE_CNT: %d\n", reg->reg_vif_ch0_crop_line_cnt0);
    CamProcSeqPrintf(m, "TOTAL_PIXEL_CNT: %d\n", reg->reg_vif_ch0_total_pix_cnt0);
    CamProcSeqPrintf(m, "TOTAL_LINE_CNT: %d\n", reg->reg_vif_ch0_total_line_cnt0);
    return 0;
}

int HAL_VIF_GetInfo(u32 chnId, VifHalInfo_t *pInfo)
{
    volatile reg_isp_vif *reg     = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   i       = 0, u32VChn = chnId % 4;
    u16                   nDummy  = reg->reg_vif_ch0_dummy1;

    pInfo->bEn       = reg->reg_vif_ch0_en;
    pInfo->nSrc      = reg->reg_vif_ch0_src_sel;
    pInfo->nInputFmt = reg->reg_vif_ch0_sensor_rgb_in;

    reg->reg_vif_ch0_cfg_addr = u32VChn;
    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_re   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    pInfo->nPixelFmt = (reg->reg_vif_ch0_cfg_rd_0 >> 4) & 3;
    pInfo->nVC       = reg->reg_vif_ch0_src_sel;

    reg->reg_vif_ch0_cfg_addr          = u32VChn;
    reg->reg_vif_ch0_cfg_sel           = 2;
    reg->reg_vif_ch0_cfg_re            = 1;
    reg->reg_vif_ch0_crop_cnt0_select  = u32VChn;
    reg->reg_vif_ch0_total_cnt0_select = u32VChn;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    pInfo->nCropW      = reg->reg_vif_ch0_cfg_rd_1 - reg->reg_vif_ch0_cfg_rd_0 + 1;
    pInfo->nCropH      = reg->reg_vif_ch0_cfg_rd_3 - reg->reg_vif_ch0_cfg_rd_2 + 1;
    pInfo->nRecvW      = reg->reg_vif_ch0_crop_pix_cnt0;
    pInfo->nRecvH      = reg->reg_vif_ch0_crop_line_cnt0;
    pInfo->nRecvTotalW = reg->reg_vif_ch0_total_pix_cnt0;
    pInfo->nRecvTotalH = reg->reg_vif_ch0_total_line_cnt0;
    pInfo->nCropX      = reg->reg_vif_ch0_cfg_rd_0;
    pInfo->nCropY      = reg->reg_vif_ch0_cfg_rd_2;
    return 0;
}

void HAL_VIF_SensorHsyncPolarity(u32 chnId, VifSensorPolarity_e polarity)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    if (chnId % 2)
        return;

    pstVifHandle->reg_vif_ch0_sensor_hsync_polarity = 0;
    if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
    {
        pstVifHandle->reg_vif_ch0_sensor_hs_dly = 1;
        pstVifHandle->reg_vif_ch0_hsync_invert  = 0;
    }
    else
    {
        pstVifHandle->reg_vif_ch0_sensor_hs_dly = 0;
        pstVifHandle->reg_vif_ch0_hsync_invert  = 1;
    }
}

void HAL_VIF_SensorVsyncPolarity(u32 chnId, VifSensorPolarity_e polarity)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    if (chnId % 2)
        return;

    pstVifHandle->reg_vif_ch0_sensor_vsync_polarity = 0;
    if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
    {
        pstVifHandle->reg_vif_ch0_sensor_vs_dly = 3;
        pstVifHandle->reg_vif_ch0_vsync_invert  = 0;
    }
    else
    {
        pstVifHandle->reg_vif_ch0_sensor_vs_dly = 0;
        pstVifHandle->reg_vif_ch0_vsync_invert  = 1;
    }
}

void HAL_VIF_SensorHsyncPolarityBt656(u32 chnId, VifSensorPolarity_e polarity)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    if (chnId % 4)
        return;

    pstVifHandle->reg_vif_ch0_sensor_hsync_polarity = polarity;
    pstVifHandle->reg_vif_ch0_sensor_hs_dly         = 1;
    pstVifHandle->reg_vif_ch0_hsync_invert          = 0;
}

void HAL_VIF_SensorVsyncPolarityBt656(u32 chnId, VifSensorPolarity_e polarity)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    if (chnId % 4)
        return;

    pstVifHandle->reg_vif_ch0_sensor_vsync_polarity = polarity;
    pstVifHandle->reg_vif_ch0_sensor_vs_dly         = 3;
    pstVifHandle->reg_vif_ch0_vsync_invert          = 0;
}

void HAL_VIF_ItuTdmEnable(u32 group, VifOnOff_e OnOff)
{
    volatile reg_isp_vif *pstVifHandle;

    switch (group)
    {
        case 0:
        case 1:
        case 2:
            pstVifHandle                         = (void *)HAL_VIF_GetChnBaseAddr(group * 4);
            pstVifHandle->reg_vif_ch0_itu_tdm_en = OnOff;
            break;
        default:
            break;
    }
}

void HAL_VIF_SensorRgbIn(u32 chnId, VifSensorInputFormat_e format)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_sensor_rgb_in = format;
}

void HAL_VIF_SensorYc16Bit(u32 chnId, VifSensorYcInputFormat_e format)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(chnId);

    pstVifHandle->reg_vif_ch0_sensor_yc16bit = format;
}

void HAL_VIF_AffMerge(u32 u32AFifoId, u32 u32MergeEn)
{
    volatile reg_isp1 *pstIsp1HandleC0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);

    switch (u32AFifoId)
    {
        case 0:
            pstIsp1HandleC0->reg_sfifo0_2in1_en = u32MergeEn ? 0 : 1;
            break;
        case 1:
            pstIsp1HandleC0->reg_sfifo0_2in1_en = 1;
            break;
        case 2:
            pstIsp1HandleC0->reg_sfifo2_2in1_en = 0;
            break;
        default:
            break;
    }
}

u32 HAL_VIF_SysRegV2R(void *virt)
{
    return (unsigned long)virt - g_riuRegBase;
}

void HAL_VIF_RegWM(u8 IspDevId, void *pCmdqHnd, void *pVirtBase, u16 offset, u16 val, u16 mask)
{
    u32           valTmp     = 0;
    volatile u32 *addrTmp    = NULL;
    VifCmdqIf_t * pCmdqIfHnd = pCmdqHnd;

    val = val << DRV_VIF_VifRegBitShift(mask);
    if (pCmdqIfHnd && pCmdqIfHnd->RegWM && pVirtBase)
    {
        pCmdqIfHnd->RegWM(IspDevId, pCmdqIfHnd, (HAL_VIF_SysRegV2R(pVirtBase) >> 1) + offset, val, mask);
    }
    else
    {
        addrTmp  = (volatile u32 *)pVirtBase + (offset >> 1);
        valTmp   = *addrTmp;
        valTmp   = ((u16)valTmp & (u16)~mask) | (val & mask);
        *addrTmp = valTmp;
    }
}

void HAL_VIF_RegWm(VifCmdqIf_t *handle, u32 ispDevId, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    nVal = nVal << DRV_VIF_VifRegBitShift(nMask);
    if (handle && pVirtBase && handle->RegWM)
        handle->RegWM(ispDevId, handle, (HAL_VIF_SysRegV2R(pVirtBase) >> 1) + nOffset, nVal, nMask);
}

void HAL_VIF_FifoMuxSelectWM(VifCmdqIf_t *handle, u32 afifo_id, u32 chn_id, u32 u32AllVCEn)
{
    volatile reg_isp1 *pstIsp1HandleC0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    u32                grpId           = chn_id / 4;
    u16                val             = grpId & 0x3;

    switch (afifo_id)
    {
        case 0:
            HAL_VIF_RegWm(handle, 0, (void *)pstIsp1HandleC0, 0x10, val, 0xF);
            break;
        case 1:
            HAL_VIF_RegWm(handle, 0, (void *)pstIsp1HandleC0, 0x12, val, 0xF);
            break;
        default:
            break;
    }
}

void HAL_VIF_FifoMuxSelect(u32 afifo_id, u32 chnId, u32 u32AllVCEn)
{
    volatile reg_isp1 *pstIsp1HandleC0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    u32                grpId           = chnId / 4;

    switch (afifo_id)
    {
        case 0:
            pstIsp1HandleC0->reg_aff0_vif_sel = grpId & 0x3;
            pstIsp1HandleC0->reg_aff0_vc_sel  = ((chnId & 0x3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 1:
            pstIsp1HandleC0->reg_aff1_vif_sel = grpId & 0x3;
            pstIsp1HandleC0->reg_aff1_vc_sel  = ((chnId & 0x3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 2:
            pstIsp1HandleC0->reg_aff2_vif_sel = grpId & 0x3;
            pstIsp1HandleC0->reg_aff2_vc_sel  = ((chnId & 0x3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 3:
            pstIsp1HandleC0->reg_aff3_vif_sel = grpId & 0x3;
            pstIsp1HandleC0->reg_aff3_vc_sel  = ((chnId & 0x3) | (u32AllVCEn << 4)) & 0x13;
            break;
        default:
            break;
    }
}

void HAL_VIF_GpioSelectWM(VifCmdqIf_t *handle, u32 offset, u32 mask, u32 value)
{
    volatile reg_padgpio *pstGpio  = HAL_VIF_GetHandle(E_VIF_HANDLE_PADGPIO);
    volatile u16 *        pstGpioX = (volatile u16 *)pstGpio + offset;
    u16                   val      = value & 0x1;

    if (handle)
    {
        HAL_VIF_RegWm(handle, 0, (void *)pstGpio, offset, val, mask);
    }
    else
    {
        if (value)
            val = *pstGpioX | (val << 1);
        else
            val = *pstGpioX;
        *pstGpioX = val;
    }
}

void HAL_VIF_GpioRead(u32 offset, u32 mask, u32 *value)
{
    volatile reg_padgpio *pstGpio  = HAL_VIF_GetHandle(E_VIF_HANDLE_PADGPIO);
    volatile u16 *        pstGpioX = (volatile u16 *)pstGpio + offset;

    *value = (*pstGpioX & 0x3) >> 1;
}

void HAL_VIF_VcMux2PipeSelectMask(u32 pipe_id, u8 OnOff, u32 afifo_id, u32 chnId, VifAFifoType_e afifo_type)
{
    volatile reg_isp1 *pstIsp1HandleC0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    u32                nVcCh           = chnId % 4;

    switch (pipe_id)
    {
        case 0:
            pstIsp1HandleC0->reg_srcp0_aff_sel = (~OnOff << 2) | afifo_id;
            pstIsp1HandleC0->reg_srcp0_src_sel = afifo_type;
            pstIsp1HandleC0->reg_srcp0_vc_sel  = nVcCh;
            break;
        case 1:
            pstIsp1HandleC0->reg_srcp1_aff_sel = (~OnOff << 2) | afifo_id;
            pstIsp1HandleC0->reg_srcp1_src_sel = afifo_type;
            pstIsp1HandleC0->reg_srcp1_vc_sel  = nVcCh;
            break;
        case 2:
            pstIsp1HandleC0->reg_srcp2_aff_sel = (~OnOff << 2) | afifo_id;
            pstIsp1HandleC0->reg_srcp2_src_sel = afifo_type;
            pstIsp1HandleC0->reg_srcp2_vc_sel  = nVcCh;
            break;
        default:
            break;
    }
}

s32 HAL_VIF_PipeReset(u32 pipe_id)
{
    volatile reg_isp_xvr *xvrHandle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (pipe_id)
    {
        case 0:
            xvrHandle->reg_isp_xvr_p0_rstz = 0;
            xvrHandle->reg_isp_xvr_p0_rstz = 1;
            break;
        case 1:
            xvrHandle->reg_isp_xvr_p1_rstz = 0;
            xvrHandle->reg_isp_xvr_p1_rstz = 1;
            break;
        case 2:
            xvrHandle->reg_isp_xvr_p2_rstz = 0;
            xvrHandle->reg_isp_xvr_p2_rstz = 1;
            break;
        default:
            break;
    }
    return 0;
}

void HAL_VIF_AffReset(u32 afifo_id)
{
    volatile reg_isp_xvr *xvrHandle    = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);
    volatile reg_isp0 *   isp0Handle   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);
    volatile reg_isp1 *   isp1Handle   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(0);
    u16                   nDummy       = pstVifHandle->reg_vif_ch0_dummy1;
    u32                   i            = 0;
    u8                    mergeEn      = 0;

    VIF_DRV_ERR("rst affo%d~\n", afifo_id);

    switch (afifo_id)
    {
        case 0:
            mergeEn                         = isp1Handle->reg_sfifo0_2in1_en;
            xvrHandle->reg_isp_sw_aff0_rstz = 0;
            for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
            xvrHandle->reg_isp_sw_aff0_rstz     = 1;
            isp0Handle->reg_clr_afifo0_maxvalid = 1;
            isp1Handle->reg_sfifo0_2in1_en      = mergeEn;
            break;
        case 1:
            xvrHandle->reg_isp_sw_aff1_rstz = 0;
            for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
            xvrHandle->reg_isp_sw_aff1_rstz     = 1;
            isp0Handle->reg_clr_afifo1_maxvalid = 1;
            break;
        case 2:
            mergeEn                         = isp1Handle->reg_sfifo2_2in1_en;
            xvrHandle->reg_isp_sw_aff2_rstz = 0;
            for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
            xvrHandle->reg_isp_sw_aff2_rstz     = 1;
            isp0Handle->reg_clr_afifo2_maxvalid = 1;
            isp1Handle->reg_sfifo2_2in1_en      = mergeEn;
            break;
        case 3:
            xvrHandle->reg_isp_sw_aff3_rstz = 0;
            for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
            xvrHandle->reg_isp_sw_aff3_rstz     = 1;
            isp0Handle->reg_clr_afifo3_maxvalid = 1;
            break;
        default:
            break;
    }
}

void HAL_VIF_AffClkEnable(u32 afifo_id, u8 nEnable)
{
    volatile reg_isp_xvr *xvrHandle    = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(0);
    volatile reg_isp0 *   isp0Handle   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);
    u32                   i            = 0;
    u16                   nDummy       = pstVifHandle->reg_vif_ch0_dummy1;

    switch (afifo_id)
    {
        case 0:
            if (nEnable)
            {
                xvrHandle->reg_isp_afifo0_clk_en = 1;
                xvrHandle->reg_isp_sw_aff0_rstz  = 0;
                for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                    pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
                xvrHandle->reg_isp_sw_aff0_rstz     = 1;
                isp0Handle->reg_clr_afifo0_maxvalid = 1;
            }
            else
            {
                xvrHandle->reg_isp_afifo0_clk_en = 0;
            }
            break;
        case 1:
            if (nEnable)
            {
                xvrHandle->reg_isp_afifo1_clk_en = 1;
                xvrHandle->reg_isp_sw_aff1_rstz  = 0;
                for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                    pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
                xvrHandle->reg_isp_sw_aff1_rstz     = 1;
                isp0Handle->reg_clr_afifo1_maxvalid = 1;
            }
            else
            {
                xvrHandle->reg_isp_afifo1_clk_en = 0;
            }
            break;
        case 2:
            if (nEnable)
            {
                xvrHandle->reg_isp_afifo2_clk_en = 1;
                xvrHandle->reg_isp_sw_aff2_rstz  = 0;
                for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                    pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
                xvrHandle->reg_isp_sw_aff2_rstz     = 1;
                isp0Handle->reg_clr_afifo2_maxvalid = 1;
            }
            else
            {
                xvrHandle->reg_isp_afifo2_clk_en = 0;
            }
            break;
        case 3:
            if (nEnable)
            {
                xvrHandle->reg_isp_afifo3_clk_en = 1;
                xvrHandle->reg_isp_sw_aff3_rstz  = 0;
                for (i = 0; i < VIF_REG_SYNC_CNT; i++)
                    pstVifHandle->reg_vif_ch0_dummy1 = nDummy;
                xvrHandle->reg_isp_sw_aff3_rstz     = 1;
                isp0Handle->reg_clr_afifo3_maxvalid = 1;
            }
            else
            {
                xvrHandle->reg_isp_afifo3_clk_en = 0;
            }
            break;
        default:
            VIF_DRV_ERR("[ERR] Un-supported fifo id %u\n", afifo_id);
            break;
    }
}

void HAL_VIF_MaskFifoVsync2T(u32 u32Pipe, VifOnOff_e OnOff)
{
}

void HAL_VIF_FrameMask(u32 chnId, VifFrameRate_e u32Chnfps)
{
    volatile reg_isp_vif *reg          = (void *)HAL_VIF_GetChnBaseAddr(chnId);
    u32                   i            = 0;
    u32                   u32VifCfgSel = 0;
    u16                   nDummy       = reg->reg_vif_ch0_dummy1;
    u16                   nVC          = 0;

    reg->reg_vif_ch0_cfg_sel  = 1;
    nVC                       = chnId % 4;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_re   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    u32VifCfgSel = reg->reg_vif_ch0_cfg_rd_0 & 0xFF;

    reg->reg_vif_ch0_frame_mask_clr_all_vc |= 1 << nVC;
    switch (u32Chnfps)
    {
        case E_VIF_FRAMERATE_FULL:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel;
            break;
        case E_VIF_FRAMERATE_HALF:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel | (4 << 9);
            break;
        case E_VIF_FRAMERATE_QUARTER:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel | (2 << 9);
            break;
        case E_VIF_FRAMERATE_OCTANT:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel | (1 << 9);
            break;
        case E_VIF_FRAMERATE_THREE_QUARTERS:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel | (6 << 9);
            break;
        default:
            reg->reg_vif_ch0_cfg_wd_0 = u32VifCfgSel;
            VIF_DRV_ERR("[%s] unsupport frame rate\n", __func__);
            break;
    }
    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < VIF_REG_SYNC_CNT; i++)
        reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_frame_mask_clr_all_vc &= ~(1 << nVC);
}

void HAL_VIF_ClearSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile reg_isp_vif *pstVifHandle = (void *)g_au32VifReg[0];

    pstVifHandle->reg_vif_ch0_sw_used0 &= ~(1 << u32Pipe);
}

u32 HAL_VIF_GetSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile reg_isp_vif *pstVifHandle = (void *)g_au32VifReg[0];

    return pstVifHandle->reg_vif_ch0_sw_used0 & (1 << u32Pipe);
}

int HAL_VIF_IrqClkEn(u32 grpId, u32 bEn)
{
    volatile reg_isp_vif *pstVifHandle = (void *)HAL_VIF_GetChnBaseAddr(grpId * 4);

    if (pstVifHandle->reg_vif_ch0_irq_clk_en != bEn)
        pstVifHandle->reg_vif_ch0_irq_clk_en = bEn;
    return 0;
}

void HAL_VIF_PipeCropEnable(u32 pipe, u32 enable)
{
    volatile reg_isp_xvr2 *xvrHandle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    if (enable)
        xvrHandle->reg_pxl_crop_en |= 1 << pipe;
    else
        xvrHandle->reg_pxl_crop_en &= ~(1 << pipe);
}

void HAL_VIF_PipeCrop(u32 pipe, u32 pxl_st, u32 width, u32 line_st, u32 height)
{
    volatile reg_isp_xvr2 *xvrHandle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    switch (pipe)
    {
        case 0:
            xvrHandle->reg_pxl_st0   = pxl_st;
            xvrHandle->reg_pxl_end0  = pxl_st + width - 1;
            xvrHandle->reg_line_st0  = line_st;
            xvrHandle->reg_line_end0 = line_st + height - 1;
            break;
        case 1:
            xvrHandle->reg_pxl_st1   = pxl_st;
            xvrHandle->reg_pxl_end1  = pxl_st + width - 1;
            xvrHandle->reg_line_st1  = line_st;
            xvrHandle->reg_line_end1 = line_st + height - 1;
            break;
        case 2:
            xvrHandle->reg_pxl_st2   = pxl_st;
            xvrHandle->reg_pxl_end2  = pxl_st + width - 1;
            xvrHandle->reg_line_st2  = line_st;
            xvrHandle->reg_line_end2 = line_st + height - 1;
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
}

void HAL_VIF_PipePixelRecoveryRangeEnable(u32 pipe, u32 enable)
{
    volatile reg_isp_xvr2 *xvrHandle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    if (enable)
        xvrHandle->reg_pxl_fix_en |= 1 << pipe;
    else
        xvrHandle->reg_pxl_fix_en &= ~(1 << pipe);
}

void HAL_VIF_PipePixelRecoveryRange(u32 pipe, u32 range)
{
    volatile reg_isp_xvr2 *xvrHandle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    switch (pipe)
    {
        case 0:
            xvrHandle->reg_pxl_fix_range0 = range;
            break;
        case 1:
            xvrHandle->reg_pxl_fix_range1 = range;
            break;
        case 4:
            xvrHandle->reg_pxl_fix_range4 = range;
            break;
        case 5:
            xvrHandle->reg_pxl_fix_range5 = range;
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
}

int HAL_VIF_PipeRawStoreMode(u32 pipe_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode)
{
    volatile reg_isp0 *isp0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);

    if (isp_dma_pos == E_ISP_DMA_POSITION_HEAD)
    {
        switch (pipe_id)
        {
            case 0:
                isp0->reg_p0h_rawstore_mode = ulmode;
                break;
            case 1:
                isp0->reg_p1h_rawstore_mode = ulmode;
                break;
            case 2:
                isp0->reg_p2h_rawstore_mode = ulmode;
                break;
            default:
                break;
        }
    }
    else
    {
        VIF_DRV_ERR("[%s] %d Unsupported DMA position type!\n", __FUNCTION__, 1832);
        return -1;
    }
    return 0;
}

u32 HAL_VIF_GetVifToIspRealtimePipe(u32 isp_pipe_id)
{
    if (isp_pipe_id == 1)
        return 1;
    return 0;
}

u32 HAL_VIF_GetVifToSclRealtimePipe(u32 isp_pipe_id)
{
    return 2;
}

void HAL_VIF_RealtimeToSclCfg(WINDOW_SIZE size, u32 nEn)
{
    volatile reg_isp0 *isp0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);
    volatile reg_isp1 *isp1 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);

    isp1->reg_isp1_afifo_x_size_m1 = size.u16Width - 1;
    isp1->reg_isp1_afifo_y_size_m1 = size.u16Height - 1;
    isp0->reg_isp12sc_en           = nEn;
    isp0->reg_isp_if_p2_clk_en     = nEn;
    isp0->reg_isp1_icp_ack_tie1    = !nEn;
}

u32 HAL_VIF_RealtimeToIspCfg(u32 pipe_id, u32 nEn)
{
    volatile reg_isp0 *isp0 = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);

    if (pipe_id == 0)
    {
        isp0->reg_p0h_rawfetch_mode = nEn == 1 ? 0 : 1;
        isp0->reg_p1h_rawstore_mode = nEn == 1 ? 0 : 1;
    }
    else if (pipe_id == 1)
    {
        isp0->reg_p1h_rawfetch_mode = 1;
        isp0->reg_p1h_rawstore_mode = 1;
    }
    return 0;
}

void HAL_VIF_CfaTransEnable(u8 IspDevId, void *pCmdqIfHnd, u32 pipe, u32 enable)
{
    volatile reg_isp_xvr2 *xvr2Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    if (pipe > 2)
    {
        VIF_DRV_ERR("[%s] Unsupported pipe num-%u!\n", __FUNCTION__, pipe);
        return;
    }
    HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0x6, enable, 1 << pipe);
}

void HAL_VIF_CfaTransFormatSet(u8 IspDevId, void *pCmdqIfHnd, u32 pipe, u8 src_format, u8 dst_format)
{
    volatile reg_isp_xvr2 *xvr2Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);
    const u8               sysBayerIdToReg[E_MI_SYS_PIXEL_BAYERID_MAX] = {0, 1, 3, 2};

    src_format = sysBayerIdToReg[src_format];
    dst_format = sysBayerIdToReg[dst_format];
    switch (pipe)
    {
        case 0:
            if (src_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, src_format, 0x3);
            if (dst_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, dst_format, 0xC);
            break;
        case 1:
            if (src_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, src_format, 0x30);
            if (dst_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, dst_format, 0xC0);
            break;
        case 2:
            if (src_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, src_format, 0x300);
            if (dst_format != VIF_CFA_NO_CHANGE)
                HAL_VIF_RegWM(IspDevId, pCmdqIfHnd, (void *)xvr2Handle, 0xA0, dst_format, 0xC00);
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num-%u!\n", __FUNCTION__, pipe);
            break;
    }
}

int HAL_VIF_GetStaBaseAddr(u32 pipeId, volatile reg_af0_common **ppAf0Addr, volatile reg_af1_common **ppAf1Addr)
{
    int ret = 0;

    if (pipeId == 3)
    {
        *ppAf0Addr = gp_vifHandle->isp_af0;
        *ppAf1Addr = gp_vifHandle->isp_af1;
    }
    else if (pipeId == 7)
    {
        *ppAf0Addr = gp_vifHandle->vif_af0;
        *ppAf1Addr = gp_vifHandle->vif_af1;
    }
    else
    {
        ret = -1;
    }
    return ret;
}

int HAL_VIF_GetCfaDstFmt(u8 pipe, u8 *dst_fmt)
{
    volatile reg_isp_xvr2 *xvr2Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    switch (pipe)
    {
        case 0:
            *dst_fmt = xvr2Handle->reg_cfa_type_dst0;
            break;
        case 1:
            *dst_fmt = xvr2Handle->reg_cfa_type_dst1;
            break;
        case 2:
            *dst_fmt = xvr2Handle->reg_cfa_type_dst2;
            break;
        default:
            VIF_DRV_ERR("[%s] Unsupported pipe num-%u!\n", __FUNCTION__, pipe);
            *dst_fmt = 0;
            return -2;
    }
    return 0;
}

int HAL_VIF_GetCfaEnStatus(u8 pipe, u8 *en)
{
    volatile reg_isp_xvr2 *xvr2Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    *en = (xvr2Handle->reg_cfa_type_trans_en >> pipe) & 0x1;
    return 0;
}

void HAL_VIF_RegDump(DRV_VIF_DrvVifRegDumpOpt_t *p_opt)
{
    u32 uRegBankList[] = {REG_VIF0_BANK};
    u16 n              = 0;
    void *pBank        = NULL;

    for (n = 0; n < sizeof(uRegBankList) / sizeof(uRegBankList[0]); n++)
    {
        pBank = CamOsIoremap(REG_BANK_ADDR(uRegBankList[n]), REG_BANK_SIZE);
        if (!pBank)
        {
            continue;
        }
        p_opt->fpPrintBank(p_opt, uRegBankList[n], pBank, "  ");
        DRV_VIF_Unmap(pBank);
    }
}
