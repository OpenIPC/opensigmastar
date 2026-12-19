#include "cam_os_wrapper.h"
#include "../../inc/camalgo/iq_apiset.h"
#include "../../pub/mi_isp_iq_datatype.h"

void hal_AF_InitParameters_HWRoiMode(MI_ISP_AF_HW_ROI_MODE_TYPE_t *ptr);
void hal_AF_InitParameters_HWWin(MI_ISP_AF_HW_WIN_TYPE_t *ptr);
void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *ptr);
void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HW_FILTERSQ_TYPE_t *ptr);
void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HW_YPARAM_TYPE_t *ptr);
void hal_AF_InitParameters_HWSource(MI_ISP_AF_HW_SOURCE_TYPE_e *ptr);
void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HW_PREFILTER_TYPE_t *ptr);
void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HW_YMAP_TYPE_t *ptr);
void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HW_LDG_TYPE_t *ptr);

void hal_AF_InitParameters_HWRoiMode(MI_ISP_AF_HW_ROI_MODE_TYPE_t *ptr)
{
    ptr->eMode = IQ_AF_ROI_MODE_NORMAL;
    ptr->u32VerticalBlockNumber = 0;
}

void hal_AF_InitParameters_HWWin(MI_ISP_AF_HW_WIN_TYPE_t *ptr)
{
    memset(ptr, 0, sizeof(MI_ISP_AF_HW_WIN_TYPE_t));
}

void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *ptr)
{
    memset(ptr, 0, sizeof(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t));
}

void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HW_FILTERSQ_TYPE_t *ptr)
{
    memset(ptr, 0, sizeof(MI_ISP_AF_HW_FILTERSQ_TYPE_t));
}

void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HW_YPARAM_TYPE_t *ptr)
{
    ptr->u8R = 0;
    ptr->u8G = 0;
    ptr->u8B = 0;
}

void hal_AF_InitParameters_HWSource(MI_ISP_AF_HW_SOURCE_TYPE_e *ptr)
{
    *ptr = 0;
}

void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HW_PREFILTER_TYPE_t *ptr)
{
    ptr->u8IIR1En = 0;
    ptr->u8IIR1Cor = 0;
    ptr->u8IIR1Hor = 0;
    ptr->u8IIR1Vert = 0;
    ptr->u8IIR1Cent = 0;
    ptr->u8IIR1Div = 0;
    ptr->u8IIR2En = 0;
    ptr->u8IIR2Cor = 0;
    ptr->u8IIR2Hor = 0;
    ptr->u8IIR2Vert = 0;
    ptr->u8IIR2Cent = 0;
    ptr->u8IIR2Div = 0;
}

void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HW_YMAP_TYPE_t *ptr)
{
    memset(ptr, 0, sizeof(MI_ISP_AF_HW_YMAP_TYPE_t));
}

void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HW_LDG_TYPE_t *ptr)
{
    memset(ptr, 0, sizeof(MI_ISP_AF_HW_LDG_TYPE_t));
}
