#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "ldc_eptz_intf.h"
#include "world2cam.h"

#define EPTZ_RATIO_FOCAL    10000
#define EPTZ_RATIO_DOORBELL 1000
#define EPTZ_PMF_FRAC_BITS  25

static double POW2(MI_S32 s32Num)
{
    return s32Num >= 0 ? (double)(1 << s32Num) : 1.0 / (double)(1ULL << -s32Num);
}

static void _LDC_EPTZ_INTF_FreeAlgoChnAttr(mi_eptz_chnattr_t *pstChnAttr)
{
    if (pstChnAttr != NULL)
    {
        CamOsMemRelease(pstChnAttr);
    }
}

static void _LDC_EPTZ_INTF_ParaFree(mi_eptz_para *pstPara)
{
    _LDC_EPTZ_INTF_FreeAlgoChnAttr(pstPara->tconfig_para.ptchnattr);
    pstPara->tconfig_para.ptchnattr = NULL;
}

static MI_S32 _LDC_EPTZ_INTF_SetDefaultPara(LDC_EPTZ_LdcPara_t *pstLdcPara, mi_eptz_para *pstPara)
{
    mi_eptz_config_param *pstCfgPara = &pstPara->tconfig_para;
    MI_LDC_RegionAttr_t *pstRegionAttr = pstLdcPara->pstRegionAttr;

    pstCfgPara->out_x = pstRegionAttr->stOutRect.u16X;
    pstCfgPara->out_y = pstRegionAttr->stOutRect.u16Y;
    if (pstRegionAttr->stOutRect.u16Width == 0 || pstRegionAttr->stOutRect.u16Height == 0)
    {
        DBG_ERR("invalid OutRect index:%d w:%d, h:%d\n", pstLdcPara->u32RegionIndex,
                pstLdcPara->pstRegionAttr->stOutRect.u16Width, pstLdcPara->pstRegionAttr->stOutRect.u16Height);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstCfgPara->ptchnattr = NULL;
    pstCfgPara->out_width = pstRegionAttr->stOutRect.u16Width;
    pstCfgPara->out_height = pstRegionAttr->stOutRect.u16Height;
    pstCfgPara->grid_size = 16;
    pstCfgPara->grid_size_h = 16;
    pstCfgPara->hw_mode = 3;
    pstCfgPara->table_width = 256;
    pstCfgPara->table_mode = TABLE_MODE_PER_16_PIXELS;
    pstCfgPara->xBaseBits = 4;
    pstCfgPara->yBaseBits = 4;

    if (pstRegionAttr->eRegionMode != MI_LDC_REGION_MAP2BIN && pstRegionAttr->eRegionMode != MI_LDC_REGION_DOORBELL
        && pstRegionAttr->eRegionMode != MI_LDC_REGION_BUTT)
    {
        if (pstRegionAttr->stRegionPara.eCropMode >= MI_LDC_REGION_CROP_BUTT)
        {
            DBG_ERR("invalid CropMode:%d\n", pstLdcPara->pstRegionAttr->stRegionPara.eCropMode);
            return MI_ERR_LDC_ILLEGAL_PARAM;
        }
        pstCfgPara->crop_en = pstRegionAttr->stRegionPara.eCropMode;
        pstCfgPara->x_resize_ratio = 100;
        pstCfgPara->y_resize_ratio = 100;
        pstCfgPara->pan_min = -90;
        pstCfgPara->pan_max = 90;
        pstCfgPara->tilt_min = -90;
        pstCfgPara->tilt_max = 90;
        pstCfgPara->zoom_min = 0;
        pstCfgPara->zoom_max = 500;
        pstCfgPara->rotate_min = 0;
        pstCfgPara->rotate_max = 360;
        pstCfgPara->radius_min = 0;
        pstCfgPara->radius_max = 1000;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_PolyParaTransToPara(MI_LDC_SensorCalibInfo_t *pstCalibInfo, mi_eptz_para *pstPara)
{
    if (pstCalibInfo == NULL)
    {
        DBG_ERR("invalid CalibInfo:%p %p %d\n", pstCalibInfo, pstCalibInfo ? pstCalibInfo->pCalibPolyBinAddr : NULL,
                pstCalibInfo ? pstCalibInfo->u32CalibPolyBinSize : 0);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    if (pstCalibInfo->s32FisheyeRadius == 0)
    {
        DBG_ERR("invalid CalibInfo s32FisheyeRadius\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstPara->tconfig_para.in_xc = -1;
    pstPara->tconfig_para.in_yc = -1;
    pstPara->tconfig_para.in_xc_offset = pstCalibInfo->s32CenterXOffset;
    pstPara->tconfig_para.in_yc_offset = pstCalibInfo->s32CenterYOffset;
    pstPara->tconfig_para.in_fisheye_radius = pstCalibInfo->s32FisheyeRadius;
    pstPara->tconfig_para.calib_type = 1;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_PolyParaTransToAttr(MI_LDC_SensorCalibInfo_t *pstCalibInfo, mi_eptz_para *pstPara)
{
    if (pstCalibInfo == NULL)
    {
        DBG_ERR("invalid CalibInfo\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstCalibInfo->s32CenterXOffset = pstPara->tconfig_para.in_xc_offset;
    pstCalibInfo->s32CenterYOffset = pstPara->tconfig_para.in_yc_offset;
    pstCalibInfo->s32FisheyeRadius = pstPara->tconfig_para.in_fisheye_radius;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_BypassParaTransToPara(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                   mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToPara(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstPara->tconfig_para.ldc_mode = LDC_MODE_1O;
    pstPara->out_rot = pstRegionAttr->stRegionPara.s32OutRotate;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_BypassParaTransToAttr(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                   mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToAttr(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstRegionAttr->stRegionPara.s32OutRotate = pstPara->out_rot;
    return MI_SUCCESS;
}

#define EPTZ_SET_FLOAT(dst, value)       \
    do                                   \
    {                                    \
        float f = (value);               \
        CamOsMemcpy(&(dst), &f, sizeof(f)); \
    } while (0)

static MI_S32 _LDC_EPTZ_INTF_DoorbellParaTransToPara(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                     mi_eptz_para *pstPara)
{
    MI_LDC_RegionDoorbell_t *pstDoorbell = &pstRegionAttr->stRegionDoorbellPara;
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToPara(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstPara->tconfig_para.ldc_mode = LDC_MODE_DOORBELL;
    if (pstDoorbell->s16Fx < 0 || pstDoorbell->s16Fx > 2000 || pstDoorbell->s16Fy < 0 || pstDoorbell->s16Fy > 2000
        || pstDoorbell->s16A < 1000 || pstDoorbell->s16A > 4000 || pstDoorbell->s16B < 1000 || pstDoorbell->s16B > 4000
        || pstDoorbell->s16Scale < 200 || pstDoorbell->s16Scale > 20000)
    {
        DBG_ERR("invalid param fx:%hd fy:%hd a:%hd b:%hd scale:%hd \n", pstDoorbell->s16Fx, pstDoorbell->s16Fy,
                pstDoorbell->s16A, pstDoorbell->s16B, pstDoorbell->s16Scale);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    EPTZ_SET_FLOAT(pstPara->doorbell_param.fx, (float)pstDoorbell->s16Fx / EPTZ_RATIO_DOORBELL);
    EPTZ_SET_FLOAT(pstPara->doorbell_param.fy, (float)pstDoorbell->s16Fy / EPTZ_RATIO_DOORBELL);
    EPTZ_SET_FLOAT(pstPara->doorbell_param.a, (float)pstDoorbell->s16A / EPTZ_RATIO_DOORBELL);
    EPTZ_SET_FLOAT(pstPara->doorbell_param.b, (float)pstDoorbell->s16B / EPTZ_RATIO_DOORBELL);
    EPTZ_SET_FLOAT(pstPara->doorbell_param.scale, (float)pstDoorbell->s16Scale / EPTZ_RATIO_DOORBELL);
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_DoorbellParaTransToAttr(MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    pstRegionAttr->stRegionDoorbellPara.s16Fx = (MI_S32)(pstPara->doorbell_param.fx * EPTZ_RATIO_DOORBELL);
    pstRegionAttr->stRegionDoorbellPara.s16Fy = (MI_S32)(pstPara->doorbell_param.fy * EPTZ_RATIO_DOORBELL);
    pstRegionAttr->stRegionDoorbellPara.s16A = (MI_S32)(pstPara->doorbell_param.a * EPTZ_RATIO_DOORBELL);
    pstRegionAttr->stRegionDoorbellPara.s16B = (MI_S32)(pstPara->doorbell_param.b * EPTZ_RATIO_DOORBELL);
    pstRegionAttr->stRegionDoorbellPara.s16Scale = (MI_S32)(pstPara->doorbell_param.scale * EPTZ_RATIO_DOORBELL);
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_NormalParaTransToPara(MI_LDC_MountMode_e eMountMode, MI_LDC_SensorCalibInfo_t *pstCalibInfo,
                                                   MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToPara(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstPara->pan = pstRegionAttr->stRegionPara.s32Pan;
    pstPara->tilt = pstRegionAttr->stRegionPara.s32Tilt;
    if (pstRegionAttr->stRegionPara.s32ZoomH == 0)
    {
        DBG_ERR("invalid ZoomH:%d\n", pstRegionAttr->stRegionPara.s32ZoomH);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    EPTZ_SET_FLOAT(pstPara->zoom, (float)pstRegionAttr->stRegionPara.s32ZoomH);
    pstPara->distort_intensity = pstRegionAttr->stRegionPara.s32DistortionRatio;
    pstPara->out_rot = pstRegionAttr->stRegionPara.s32OutRotate;
    pstPara->rotate = pstRegionAttr->stRegionPara.s32Rotate;
    switch (eMountMode)
    {
    case MI_LDC_DESKTOP_MOUNT:
    case MI_LDC_CEILING_MOUNT:
        pstPara->tconfig_para.ldc_mode = LDC_MODE_1R;
        break;
    case MI_LDC_WALL_MOUNT:
        pstPara->tconfig_para.ldc_mode = LDC_MODE_1R_WM;
        break;
    default:
        DBG_ERR("invalid MountMode:%d\n", eMountMode);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_NormalParaTransToAttr(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                   mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToAttr(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstRegionAttr->stRegionPara.s32Pan = pstPara->pan;
    pstRegionAttr->stRegionPara.s32Tilt = pstPara->tilt;
    pstRegionAttr->stRegionPara.s32ZoomH = (MI_S32)pstPara->zoom;
    pstRegionAttr->stRegionPara.s32DistortionRatio = pstPara->distort_intensity;
    pstRegionAttr->stRegionPara.s32OutRotate = pstPara->out_rot;
    pstRegionAttr->stRegionPara.s32Rotate = pstPara->rotate;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_180ParaTransToPara(MI_LDC_MountMode_e eMountMode, MI_LDC_SensorCalibInfo_t *pstCalibInfo,
                                                MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToPara(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (eMountMode != MI_LDC_WALL_MOUNT)
    {
        DBG_ERR("invalid MountMode:%d\n", eMountMode);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstPara->tconfig_para.ldc_mode = LDC_MODE_1P_WM;
    pstPara->pan = pstRegionAttr->stRegionPara.s32Pan;
    pstPara->tilt = pstRegionAttr->stRegionPara.s32Tilt;
    EPTZ_SET_FLOAT(pstPara->zoom_v, (float)pstRegionAttr->stRegionPara.s32ZoomV);
    EPTZ_SET_FLOAT(pstPara->zoom_h, (float)pstRegionAttr->stRegionPara.s32ZoomH);
    EPTZ_SET_FLOAT(pstPara->fc, (float)pstRegionAttr->stRegionPara.s32FocalRatio / EPTZ_RATIO_FOCAL);
    pstPara->distort_intensity = pstRegionAttr->stRegionPara.s32DistortionRatio;
    pstPara->out_rot = pstRegionAttr->stRegionPara.s32OutRotate;
    pstPara->tconfig_para.hw_mode = 3;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_180ParaTransToAttr(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToAttr(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstRegionAttr->stRegionPara.s32Pan = pstPara->pan;
    pstRegionAttr->stRegionPara.s32Tilt = pstPara->tilt;
    pstRegionAttr->stRegionPara.s32ZoomH = (MI_S32)pstPara->zoom_h;
    pstRegionAttr->stRegionPara.s32ZoomV = (MI_S32)pstPara->zoom_v;
    pstRegionAttr->stRegionPara.s32FocalRatio = (MI_S32)(pstPara->fc * EPTZ_RATIO_FOCAL);
    pstRegionAttr->stRegionPara.s32DistortionRatio = pstPara->distort_intensity;
    pstRegionAttr->stRegionPara.s32OutRotate = pstPara->out_rot;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_360ParaTransToPara(MI_LDC_MountMode_e eMountMode, MI_LDC_SensorCalibInfo_t *pstCalibInfo,
                                                MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToPara(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (eMountMode == MI_LDC_DESKTOP_MOUNT)
    {
        pstPara->tconfig_para.ldc_mode = LDC_MODE_1P_DM;
    }
    else if (eMountMode == MI_LDC_CEILING_MOUNT)
    {
        pstPara->tconfig_para.ldc_mode = LDC_MODE_1P_CM;
    }
    else
    {
        DBG_ERR("invalid MountMode:%d\n", eMountMode);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstPara->theta_start = pstRegionAttr->stRegionPara.s32Pan;
    pstPara->theta_end = pstRegionAttr->stRegionPara.s32ZoomH;
    pstPara->r_inside = pstRegionAttr->stRegionPara.s32Tilt;
    pstPara->r_outside = pstRegionAttr->stRegionPara.s32ZoomV;
    EPTZ_SET_FLOAT(pstPara->fc, (float)pstRegionAttr->stRegionPara.s32FocalRatio / EPTZ_RATIO_FOCAL);
    pstPara->out_rot = pstRegionAttr->stRegionPara.s32OutRotate;
    pstPara->tconfig_para.radius_min = pstRegionAttr->stRegionPara.s32InRadius;
    pstPara->tconfig_para.radius_max = pstRegionAttr->stRegionPara.s32OutRadius;
    pstPara->tconfig_para.hw_mode = 3;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_360ParaTransToAttr(MI_LDC_SensorCalibInfo_t *pstCalibInfo, MI_LDC_RegionAttr_t *pstRegionAttr,
                                                mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = _LDC_EPTZ_INTF_PolyParaTransToAttr(pstCalibInfo, pstPara);

    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    pstRegionAttr->stRegionPara.s32Pan = pstPara->theta_start;
    pstRegionAttr->stRegionPara.s32Tilt = pstPara->r_inside;
    pstRegionAttr->stRegionPara.s32ZoomH = pstPara->theta_end;
    pstRegionAttr->stRegionPara.s32ZoomV = pstPara->r_outside;
    pstRegionAttr->stRegionPara.s32FocalRatio = (MI_S32)(pstPara->fc * EPTZ_RATIO_FOCAL);
    pstRegionAttr->stRegionPara.s32OutRotate = pstPara->out_rot;
    pstRegionAttr->stRegionPara.s32InRadius = pstPara->tconfig_para.radius_min;
    pstRegionAttr->stRegionPara.s32OutRadius = pstPara->tconfig_para.radius_max;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_Map2BinParaTransToPara(MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    mi_eptz_config_param *pstCfgPara = &pstPara->tconfig_para;

    pstCfgPara->ldc_mode = LDC_MODE_MAP2BIN;
    pstCfgPara->grid_size = pstRegionAttr->stRegionMapInfo.u32Grid;
    pstCfgPara->grid_size_h = pstRegionAttr->stRegionMapInfo.u32Grid;
    switch (pstCfgPara->grid_size)
    {
    case 1:
        pstCfgPara->table_mode = TABLE_MODE_PER_PIXELS;
        break;
    case 2:
        pstCfgPara->table_mode = TABLE_MODE_PER_2_PIXELS;
        break;
    case 4:
        pstCfgPara->table_mode = TABLE_MODE_PER_4_PIXELS;
        break;
    case 8:
        pstCfgPara->table_mode = TABLE_MODE_PER_8_PIXELS;
        break;
    case 16:
        pstCfgPara->table_mode = TABLE_MODE_PER_16_PIXELS;
        break;
    case 32:
        pstCfgPara->table_mode = TABLE_MODE_PER_32_PIXELS;
        break;
    default:
        DBG_ERR("invalid GridSize:%d ", pstCfgPara->grid_size);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_Map2BinParaTransToAttr(MI_LDC_RegionAttr_t *pstRegionAttr, mi_eptz_para *pstPara)
{
    pstRegionAttr->stRegionMapInfo.u32Grid = pstPara->tconfig_para.grid_size;
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_LdcParaConfig(LDC_EPTZ_LdcPara_t *pstInPara, mi_eptz_para *pstPara)
{
    MI_S32 s32Ret;
    MI_LDC_RegionAttr_t *pstRegionAttr;

    if (pstInPara == NULL || pstPara == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    pstRegionAttr = pstInPara->pstRegionAttr;
    if (pstRegionAttr == NULL)
    {
        DBG_ERR("invalid RegionPara\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstPara->tconfig_para.ptchnattr = NULL; /* not set yet when the defaults are refused */
    s32Ret = _LDC_EPTZ_INTF_SetDefaultPara(pstInPara, pstPara);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    switch (pstRegionAttr->eRegionMode)
    {
    case MI_LDC_REGION_360_PANORAMA:
        s32Ret = _LDC_EPTZ_INTF_360ParaTransToPara(pstInPara->eMountMode, pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_180_PANORAMA:
        s32Ret = _LDC_EPTZ_INTF_180ParaTransToPara(pstInPara->eMountMode, pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_NORMAL:
        s32Ret = _LDC_EPTZ_INTF_NormalParaTransToPara(pstInPara->eMountMode, pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_MAP2BIN:
        s32Ret = _LDC_EPTZ_INTF_Map2BinParaTransToPara(pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_NO_TRANSFORMATION:
        s32Ret = _LDC_EPTZ_INTF_BypassParaTransToPara(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_DOORBELL:
        s32Ret = _LDC_EPTZ_INTF_DoorbellParaTransToPara(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_BUTT:
        pstPara->tconfig_para.ldc_mode = LDC_MODE_INVALID;
        break;
    default:
        DBG_ERR("invalid RegionMode:%d\n", pstRegionAttr->eRegionMode);
        goto EXIT;
    }
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    return MI_SUCCESS;

EXIT:
    _LDC_EPTZ_INTF_ParaFree(pstPara);
    return s32Ret;
}

void LDC_EPTZ_LdcParaDeconf(mi_eptz_para *pstPara)
{
    _LDC_EPTZ_INTF_ParaFree(pstPara);
}

static MI_LDC_RegionMode_e _LDC_EPTZ_INTF_GetRegionMode(mi_LDC_MODE eLdcMode)
{
    switch (eLdcMode)
    {
    case LDC_MODE_1P_CM:
    case LDC_MODE_1P_DM:
        return MI_LDC_REGION_360_PANORAMA;
    case LDC_MODE_1P_WM:
        return MI_LDC_REGION_180_PANORAMA;
    case LDC_MODE_1R:
    case LDC_MODE_1R_WM:
        return MI_LDC_REGION_NORMAL;
    case LDC_MODE_MAP2BIN:
        return MI_LDC_REGION_MAP2BIN;
    case LDC_MODE_1O:
        return MI_LDC_REGION_NO_TRANSFORMATION;
    case LDC_MODE_DOORBELL:
        return MI_LDC_REGION_DOORBELL;
    default:
        return MI_LDC_REGION_BUTT;
    }
}

MI_S32 LDC_EPTZ_LdcTransParaToAttr(LDC_EPTZ_LdcPara_t *pstInPara, mi_eptz_para *pstPara)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_RegionAttr_t *pstRegionAttr = pstInPara->pstRegionAttr;

    if (pstRegionAttr == NULL || pstPara == NULL)
    {
        DBG_ERR("invalid RegionPara\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstRegionAttr->stRegionPara.eCropMode = pstPara->tconfig_para.crop_en;
    pstRegionAttr->eRegionMode = _LDC_EPTZ_INTF_GetRegionMode(pstPara->tconfig_para.ldc_mode);
    switch (pstRegionAttr->eRegionMode)
    {
    case MI_LDC_REGION_360_PANORAMA:
        s32Ret = _LDC_EPTZ_INTF_360ParaTransToAttr(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_180_PANORAMA:
        s32Ret = _LDC_EPTZ_INTF_180ParaTransToAttr(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_NORMAL:
        s32Ret = _LDC_EPTZ_INTF_NormalParaTransToAttr(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_MAP2BIN:
        s32Ret = _LDC_EPTZ_INTF_Map2BinParaTransToAttr(pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_NO_TRANSFORMATION:
        s32Ret = _LDC_EPTZ_INTF_BypassParaTransToAttr(pstInPara->pstCalibInfo, pstRegionAttr, pstPara);
        break;
    case MI_LDC_REGION_DOORBELL:
        s32Ret = _LDC_EPTZ_INTF_DoorbellParaTransToAttr(pstRegionAttr, pstPara);
        break;
    default:
        DBG_ERR("invalid RegionMode:%d\n", pstRegionAttr->eRegionMode);
        break;
    }
    return s32Ret;
}

MI_S32 LDC_EPTZ_PmfParaConfig(LDC_EPTZ_PmfPara_t *pstInPara, mi_eptz_para *pstPara)
{
    MI_U8 u8Index;
    MI_U8 u8Matrix[LDC_PMFCOEF_NUM] = {14, 14, 3, 14, 14, 3, 25, 25, 3};

    if (pstInPara == NULL || pstPara == NULL || pstInPara->pas64PMFCoef == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    pstPara->tconfig_para.ldc_mode = LDC_MODE_PERSPECTIVE;
    pstPara->tconfig_para.grid_size = 32;
    pstPara->tconfig_para.grid_size_h = 32;
    pstPara->tconfig_para.hw_mode = 3;
    pstPara->tconfig_para.table_mode = TABLE_MODE_PER_32_PIXELS;
    pstPara->tconfig_para.ldc_eis_split = 0;
    pstPara->tconfig_para.table_width = 256;
    pstPara->tconfig_para.xBaseBits = 4;
    pstPara->tconfig_para.yBaseBits = 4;
    pstInPara->pas64PMFCoef[LDC_PMFCOEF_NUM - 1] = 1 << EPTZ_PMF_FRAC_BITS;

    for (u8Index = 0; u8Index < LDC_PMFCOEF_NUM; u8Index++)
    {
        double max = (POW2(15 - u8Matrix[u8Index]) - POW2(-u8Matrix[u8Index])) * POW2(EPTZ_PMF_FRAC_BITS);
        double min = -POW2(15 - u8Matrix[u8Index]) * POW2(EPTZ_PMF_FRAC_BITS);
        double step = POW2(-u8Matrix[u8Index]) * POW2(EPTZ_PMF_FRAC_BITS);
        MI_S32 s32Integer;

        if (pstInPara->pas64PMFCoef[u8Index] > (MI_S64)max || pstInPara->pas64PMFCoef[u8Index] < (MI_S64)min)
        {
            DBG_ERR("invalid m33[%d]:%lld, range from %lld to %lld\n", u8Index, pstInPara->pas64PMFCoef[u8Index],
                    (MI_S64)min, (MI_U64)max);
            return MI_ERR_LDC_ILLEGAL_PARAM;
        }
        s32Integer = pstInPara->pas64PMFCoef[u8Index] >> (EPTZ_PMF_FRAC_BITS - u8Matrix[u8Index]);
        CamOsMemcpy(&pstPara->m33[u8Index], &s32Integer, sizeof(s32Integer));
        DBG_INFO("index:%4d max:%-20e min:%-20e step:%-20e current:%d\n", u8Index, max, min, step, s32Integer);
    }
    return MI_SUCCESS;
}

void LDC_EPTZ_PmfParaDeconf(mi_eptz_para *pstPara)
{
    _LDC_EPTZ_INTF_ParaFree(pstPara);
}

MI_S32 LDC_EPTZ_PmfTransParaToAttr(LDC_EPTZ_PmfPara_t *pstInPara, mi_eptz_para *pstPara)
{
    MI_U8 u8Index;
    MI_U8 u8Matrix[LDC_PMFCOEF_NUM - 1] = {14, 14, 3, 14, 14, 3, 25, 25};

    for (u8Index = 0; u8Index < LDC_PMFCOEF_NUM - 1; u8Index++)
    {
        MI_S32 s32Integer = 0;

        CamOsMemcpy(&s32Integer, &pstPara->m33[u8Index], sizeof(s32Integer));
        pstInPara->pas64PMFCoef[u8Index] = s32Integer << (EPTZ_PMF_FRAC_BITS - u8Matrix[u8Index]);
    }
    pstInPara->pas64PMFCoef[LDC_PMFCOEF_NUM - 1] = 1 << EPTZ_PMF_FRAC_BITS;
    return MI_SUCCESS;
}

static MI_S32 _LDC_EPTZ_INTF_PolyParaTransToParaForEIS(MI_LDC_SensorCalibInfo_t *pstCalibInfo, mi_eptz_para *pstPara)
{
    mi_eptz_chnattr_t *pstChnAttr;

    pstPara->tconfig_para.in_xc = -1;
    pstPara->tconfig_para.in_yc = -1;
    pstPara->tconfig_para.in_xc_offset = pstCalibInfo->s32CenterXOffset;
    pstPara->tconfig_para.in_yc_offset = pstCalibInfo->s32CenterYOffset;
    pstPara->tconfig_para.in_fisheye_radius = pstCalibInfo->s32FisheyeRadius;
    pstPara->tconfig_para.x_resize_ratio = 100;
    pstPara->tconfig_para.y_resize_ratio = 100;
    pstPara->tconfig_para.calib_type = 1;
    pstPara->tconfig_para.map_ratio = 4;

    pstChnAttr = CamOsMemCalloc(1, sizeof(mi_eptz_chnattr_t));
    if (pstChnAttr == NULL)
    {
        DBG_ERR("failed to alloc mem\n");
        return MI_ERR_LDC_NOMEM;
    }
    pstChnAttr->pCalibPolyBinAddr = pstCalibInfo->pCalibPolyBinAddr;
    if (pstChnAttr->pCalibPolyBinAddr == NULL)
    {
        DBG_ERR("Calib Poly Buf is invalid\n");
        CamOsMemRelease(pstChnAttr);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstChnAttr->u32CalibPolyBinSize = pstCalibInfo->u32CalibPolyBinSize;
    /* the same choice between one lens and a list of them as calib_type_set() */
    if (pstChnAttr->u32CalibPolyBinSize < 4
        || world2cam_calib_check(pstChnAttr, *(MI_S32 *)pstChnAttr->pCalibPolyBinAddr <= 99 && pstChnAttr->u32CalibPolyBinSize > 16140)
               != MI_EPTZ_ERR_NONE)
    {
        DBG_ERR("damaged calibration data\n");
        CamOsMemRelease(pstChnAttr);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstPara->tconfig_para.ptchnattr = pstChnAttr;
    return MI_SUCCESS;
}

static void _LDC_EPTZ_INTF_RscParaConfigForDIS(mi_eptz_para *pstPara)
{
    pstPara->tconfig_para.ldc_mode = LDC_MODE_RSC;
    pstPara->tconfig_para.grid_size = 16;
    pstPara->tconfig_para.grid_size_h = 16;
    pstPara->tconfig_para.hw_mode = 1;
    pstPara->deb_state = 0;
    pstPara->tconfig_para.table_mode = TABLE_MODE_PER_16_PIXELS;
    pstPara->tconfig_para.ldc_eis_split = 1;
    pstPara->tconfig_para.table_width = 256;
    pstPara->tconfig_para.xBaseBits = 4;
    pstPara->tconfig_para.yBaseBits = 4;
}

static MI_U32 _LDC_EPTZ_INTF_Hypotenuse(MI_U64 x, MI_U64 y)
{
    return (x + y) >> 1;
}

static MI_S32 _LDC_EPTZ_INTF_RscParaConfigForEIS(LDC_EPTZ_RscPara_t *pstInPara, mi_eptz_para *pstPara)
{
    pstPara->tconfig_para.ldc_mode = LDC_MODE_RSC;
    pstPara->tconfig_para.grid_size = 32;
    pstPara->tconfig_para.grid_size_h = 32;
    pstPara->tconfig_para.hw_mode = 2;
    pstPara->deb_state = 0;
    pstPara->tconfig_para.table_mode = TABLE_MODE_PER_32_PIXELS;
    pstPara->tconfig_para.ldc_eis_split = 0;
    pstPara->tconfig_para.table_width = 256;
    pstPara->tconfig_para.xBaseBits = 0;
    pstPara->tconfig_para.yBaseBits = 0;
    pstPara->tconfig_para.ex_eis_para[0] =
        _LDC_EPTZ_INTF_Hypotenuse(pstInPara->stFocalInfo.u32FocalLengthX / 100, pstInPara->stFocalInfo.u32FocalLengthY / 100);
    if (pstInPara->stCalibInfo.pCalibPolyBinAddr != NULL && pstInPara->stCalibInfo.u32CalibPolyBinSize != 0)
    {
        return _LDC_EPTZ_INTF_PolyParaTransToParaForEIS(&pstInPara->stCalibInfo, pstPara);
    }
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_RscParaConfig(LDC_EPTZ_RscPara_t *pstInPara, mi_eptz_para *pstPara)
{
    MI_S32 ps32M33[LDC_MAXTRIX_NUM] = {1 << 14, 0, 0, 0, 1 << 14, 0, 0, 0, 1 << 3};
    MI_S32 s32Ret;

    if (pstInPara == NULL || pstPara == NULL)
    {
        return MI_ERR_LDC_NULL_PTR;
    }
    switch (pstInPara->eDisMode)
    {
    case MI_LDC_DIS_NONE:
    case MI_LDC_DIS_GME_6DOF:
    case MI_LDC_DIS_GME_8DOF:
        _LDC_EPTZ_INTF_RscParaConfigForDIS(pstPara);
        break;
    case MI_LDC_DIS_GYRO:
        s32Ret = _LDC_EPTZ_INTF_RscParaConfigForEIS(pstInPara, pstPara);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        break;
    default:
        return MI_ERR_LDC_NOT_SUPPORT;
    }
    CamOsMemcpy(pstPara->m33, ps32M33, sizeof(ps32M33));
    return MI_SUCCESS;
}

MI_S32 LDC_EPTZ_RscTransParaToAttr(LDC_EPTZ_RscPara_t *pstInPara, mi_eptz_para *pstPara)
{
    return MI_SUCCESS;
}

void LDC_EPTZ_RscParaDeconf(mi_eptz_para *pstPara)
{
    _LDC_EPTZ_INTF_ParaFree(pstPara);
}
