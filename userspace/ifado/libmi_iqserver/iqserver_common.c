/*
 * Ifado differs from infinity6c: HDR pictures can have three exposures, so the
 * picture information has an exposure mask, and a VIF device without stitching
 * has an empty stitch mask.
 */
#include "iqserver_common.h"

#pragma GCC visibility push(hidden)

void MI_IQSERVER_GetCommonPictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo);
void MI_IQSERVER_SetCommonPictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo);

#pragma GCC visibility pop

#define MI_IQSERVER_GetCapturePictureInfo MI_IQSERVER_GetCommonPictureInfo
#define MI_IQSERVER_SetCapturePictureInfo MI_IQSERVER_SetCommonPictureInfo
#include "../../infinity6c/libmi_iqserver/iqserver_common.c"
#undef MI_IQSERVER_GetCapturePictureInfo
#undef MI_IQSERVER_SetCapturePictureInfo

static MI_U32 g_u32HDRExposureMask;

void MI_IQSERVER_GetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    MI_IQSERVER_GetCommonPictureInfo(pImageInfo);
    if (pImageInfo)
        pImageInfo->u32HDRExposureMask = g_u32HDRExposureMask;
}

void MI_IQSERVER_SetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo)
{
    MI_IQSERVER_SetCommonPictureInfo(pImageInfo);
    if (pImageInfo)
        g_u32HDRExposureMask = pImageInfo->u32HDRExposureMask;
}

/* Drivers that leave the mask empty make HDR pictures of two exposures. */
MI_U32 MI_IQSERVER_GetHdrImageCount(MI_U32 u32HDRExposureMask)
{
    MI_U32 u32Count = __builtin_popcount(u32HDRExposureMask & 0x1F);

    return u32Count ? u32Count : 2;
}

/* Mask of the selected sensor, 0 if its VIF device is off. */
MI_U32 MI_IQSERVER_GetHdrExposureMask(void)
{
    MI_U32 u32GroupId = 0;
    MI_VIF_GroupAttr_t stGroupAttr;

    memset(&stGroupAttr, 0, sizeof(stGroupAttr));
    if (MI_IQSERVER_GetVifBySensorPadID(MI_IQSERVER_GetSensorPad(), NULL, &u32GroupId) != 0
        || MI_VIF_GetDevGroupAttr(u32GroupId, &stGroupAttr) != 0)
        return 0;

    return stGroupAttr.u8HDRExposureMask;
}

/*
 * List the devices that can deliver pictures of the sensor: its own ones, and
 * those that stitch several sensors. Returns how many there are.
 */
MI_U8 MI_IQSERVER_MultiPlaneGetVif(MI_U32 nSensorPad, MI_IQSERVER_VifDevStatus_t *vifStatus)
{
    MI_U32 i;
    MI_VIF_DevStatus_t stVifDev;
    MI_VIF_GroupAttr_t stGroupAttr;
    const MI_U32 u32Max = sizeof(vifStatus->stVifInfo) / sizeof(vifStatus->stVifInfo[0]);

    for (i = 0; i < VIF_DEV_MAX_NUM && vifStatus->u32Num < u32Max; i++)
    {
        memset(&stVifDev, 0, sizeof(stVifDev));
        MI_VIF_GetDevStatus(i, &stVifDev);
        if (stVifDev.bDevEn != TRUE)
            continue;

        if (stVifDev.eSensorPadID != nSensorPad)
        {
            memset(&stGroupAttr, 0, sizeof(stGroupAttr));
            MI_VIF_GetDevGroupAttr(stVifDev.GroupId, &stGroupAttr);
            if (__builtin_popcount(stGroupAttr.u32GroupStitchMask & 0xFF) < 2)
                continue;
        }

        IQSERVER_INFO("vif dev is %d, sensorpad is %d, groupid is %d\n", i, stVifDev.eSensorPadID, stVifDev.GroupId);
        vifStatus->stVifInfo[vifStatus->u32Num].u32SnrPad = nSensorPad;
        vifStatus->stVifInfo[vifStatus->u32Num].u32VifDev = i;
        vifStatus->stVifInfo[vifStatus->u32Num].u32VifGroupId = stVifDev.GroupId;
        vifStatus->u32Num++;
    }

    return vifStatus->u32Num;
}
