#include <arm_neon.h>
#include <assert.h>
#include <linux/fb.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include "mi_osd.h"
#include "mi_sys.h"
#include "mi_vi.h"
#include "omx_videosrc_component.h"
#include "mi_av_priv.h"
#include "mi_omx_util.h"
#include "mi_os.h"
#include "mi_osd_priv.h"
#include "mi_osd_memcpy.h"

/* bits of lock_type */
#define OSD_LOCK_SOFT 1
#define OSD_LOCK_HARD 2

/* channel of a widget that covers the picture of the sensor, for every channel */
#define OSD_CHN_ALL (-1)

#define ISP_MASK_NUM 10

static struct list_head g_hard_wdg_list_2;
static struct list_head g_hard_wdg_list[9];
static struct list_head g_soft_wdg_list[9];
static pthread_mutex_t g_hard_wdg_mutex[9];
static pthread_mutex_t g_soft_wdg_mutex[9];
static pthread_mutex_t g_hard_wdg_mutex_2;
static BOOL g_osd_isp_slab[ISP_MASK_NUM];
static S32 g_osd_gop_use = 1;
static BOOL g_mask_scl = TRUE;
static BOOL g_osd_init;
static BOOL g_osd_dumpYuv;
static BOOL g_osd_rle_use = TRUE;
static U32 g_osd_rle_maxNum = 15;
static U32 g_osd_gop_stretch;
static BOOL g_osd_blend_profiling;
static BOOL g_osd_dilate_profiling;
static BOOL g_osd_dilate_text;
static BOOL g_osd_dilate_yuv;
static BOOL g_osd_dilate_bmp;
static U32 blend_total_time;
static U32 blend_max_time;
static U32 blend_count;
static U32 dilate_total_time;
static U32 dilate_max_time;
static U32 dilate_count;

void Dump_Widget_info(OsdWidget_t *widget);
static int rect_intersect(const Rect_t *r1, const Rect_t *r2, Rect_t *overlap);
static S32 _MI_OSD_Soft_ProcessBuffer(PixelFormat_e format, U8 *yBuffer, U8 *uvBuffer, U32 width, U32 height, void *userData);

BOOL _MI_OSD_CheckGopSupport(S32 viChn)
{
    if (g_osd_gop_use == 0 || g_osd_gop_use == 2 || g_osd_gop_use == 4)
        return FALSE;
    return TRUE;
}

static MI_RET _MI_OSD_AddWidget(OsdWidget_t *pWdg)
{
    S32 viChn = pWdg->viChn;
    S32 lock_type = pWdg->bHard ? OSD_LOCK_HARD : OSD_LOCK_SOFT;

    if (!g_osd_init)
        return MI_RET_INVALID_STATE;
    _MI_OSD_Lock(viChn, lock_type);
    if (viChn == OSD_CHN_ALL)
        list_add_tail(&pWdg->list, &g_hard_wdg_list_2);
    else if (pWdg->bHard)
    {
        /* rectangles are drawn first, below the other widgets */
        if (pWdg->type == OSD_WIDGET_RECT)
            list_add(&pWdg->list, &g_hard_wdg_list[viChn]);
        else
            list_add_tail(&pWdg->list, &g_hard_wdg_list[viChn]);
    }
    else
    {
        if (pWdg->type == OSD_WIDGET_RECT)
            list_add(&pWdg->list, &g_soft_wdg_list[viChn]);
        else
            list_add_tail(&pWdg->list, &g_soft_wdg_list[viChn]);
    }
    _MI_OSD_Unlock(viChn, lock_type);
    return MI_RET_SUCCESS;
}

static inline MI_RET _MI_OSD_DelWidget(OsdWidget_t *pWdg)
{
    S32 lock_type = pWdg->bHard ? OSD_LOCK_HARD : OSD_LOCK_SOFT;

    _MI_OSD_Lock(pWdg->viChn, lock_type);
    list_del(&pWdg->list);
    _MI_OSD_Unlock(pWdg->viChn, lock_type);
    return MI_RET_SUCCESS;
}

static inline S32 _MI_OSD_ISP_GetValidIdx(void)
{
    U32 i;

    for (i = 0; i < ISP_MASK_NUM; i++)
    {
        if (!g_osd_isp_slab[i])
        {
            g_osd_isp_slab[i] = TRUE;
            return i;
        }
    }
    return -1;
}

static MI_RET _MI_OSD_ISP_SetPrivacyMask(struct OsdRectWidget_t *pWdg, BOOL bNew)
{
    MI_RET mi_err = MI_RET_SUCCESS;
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_PRIVACYMASK privacy_mask = {0};
    S32 valid_idx;

    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    _setHeader(&privacy_mask, sizeof(privacy_mask));
    if (bNew)
    {
        valid_idx = _MI_OSD_ISP_GetValidIdx();
        if (valid_idx == -1)
        {
            LOG_ERROR(DBG_MODULE_OSD, "only can create %d od rect!!!!\n", ISP_MASK_NUM);
            return MI_RET_NOT_SUPPORT;
        }
        privacy_mask.nIdx = valid_idx;
    }
    else
        privacy_mask.nIdx = pWdg->idx;
    privacy_mask.bMask = pWdg->visible;
    privacy_mask.nHeight = pWdg->rect.height;
    privacy_mask.nWidth = pWdg->rect.width;
    privacy_mask.nOffsetX = pWdg->rect.x;
    privacy_mask.nOffsetY = pWdg->rect.y;
    LOG_DEBUG(DBG_MODULE_OSD, "%s nIdx:%d bMask:%d nHeight:%d nWidth:%d nOffsetX:%d nOffsetY:%d\n", __func__, privacy_mask.nIdx, privacy_mask.bMask, privacy_mask.nHeight, privacy_mask.nWidth, privacy_mask.nOffsetX, privacy_mask.nOffsetY);
    omx_err = OMX_SetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigPrivacyMask, &privacy_mask);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    if (bNew)
        pWdg->idx = privacy_mask.nIdx;
    return mi_err;
}

MI_RET _MI_OSD_Init_Prop(S32 eSourceType)
{
    g_osd_gop_use = _MI_OS_GetProp_S32("mi.osd.gop.use", 0);
    LOG_INFO(DBG_MODULE_OSD, "%s gop_use:%d\n", __func__, g_osd_gop_use);
    if (eSourceType == 0)
    {
        if (g_osd_gop_use == 1)
            LOG_WARNING(DBG_MODULE_VI, "vsrc gop prop conflict!!\n");
    }
    else if (eSourceType == 2)
    {
        if (g_osd_gop_use == 1)
        {
            LOG_WARNING(DBG_MODULE_VI, "vsrc gop prop conflict!!\n");
            return MI_RET_NOT_SUPPORT;
        }
    }

    if (g_osd_gop_use == 0)
    {
        g_mask_scl = TRUE;
        _MI_property_set("mstar.omx.gop.disable", "1");
    }
    else if (g_osd_gop_use == 1)
    {
        g_mask_scl = TRUE;
        g_osd_gop_stretch = 0;
        MI_OS_WriteDev((S8 *)"/sys/class/mstar/mhvsp1/osd", (S8 *)"4", 2);
        _MI_property_set("mstar.omx.gop.disable", "0");
    }
    else if (g_osd_gop_use == 2)
    {
        g_mask_scl = FALSE;
        g_osd_gop_stretch = _MI_OS_GetProp_S32("mi.osd.stretch", 0);
        MI_OS_WriteDev((S8 *)"/sys/class/mstar/mhvsp1/osd", (S8 *)"5", 2);
        _MI_property_set("mstar.omx.gop.disable", "0");
    }
    else if (g_osd_gop_use == 3)
    {
        g_mask_scl = FALSE;
        g_osd_gop_stretch = 0;
        MI_OS_WriteDev((S8 *)"/sys/class/mstar/mhvsp1/osd", (S8 *)"4", 2);
        _MI_property_set("mstar.omx.gop.disable", "0");
    }
    else
    {
        g_mask_scl = FALSE;
        _MI_property_set("mstar.omx.gop.disable", "1");
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_OSD_Init()
{
    U32 i;

    if (g_osd_init == TRUE)
        return MI_RET_INVALID_STATE;
    for (i = 0; i < _MI_VI_ChnGetNum(); i++)
    {
        INIT_LIST_HEAD(&g_hard_wdg_list[i]);
        INIT_LIST_HEAD(&g_soft_wdg_list[i]);
        INIT_LIST_HEAD(&g_hard_wdg_list_2);
        _MI_VI_RegistBufCB(i, _MI_OSD_Soft_ProcessBuffer, (void *)i);
    }
    g_osd_dumpYuv = _MI_OS_GetProp_S32("mi.osd.yuv.dump", 0);
    g_osd_rle_use = _MI_OS_GetProp_S32("mi.osd.rle.use", 1);
    g_osd_rle_maxNum = _MI_OS_GetProp_S32("mi.osd.rle.maxnum", 15);
    g_osd_dilate_yuv = _MI_OS_GetProp_S32("mi.osd.yuv.dilate", 0);
    g_osd_dilate_bmp = _MI_OS_GetProp_S32("mi.osd.bmp.dilate", 0);
    g_osd_dilate_text = _MI_OS_GetProp_S32("mi.osd.text.dilate", 0);
    g_osd_blend_profiling = _MI_OS_GetProp_S32("mi.osd.blend.profiling", 0);
    g_osd_dilate_profiling = _MI_OS_GetProp_S32("mi.osd.dilate.profiling", 0);
    g_osd_init = TRUE;
    LOG_INFO(DBG_MODULE_OSD, "%s rle_use:%d gop_stretch:%d\n", __func__, g_osd_rle_use, g_osd_gop_stretch);
    return MI_RET_SUCCESS;
}

void _MI_OSD_PrintMemcpyStatus(void)
{
    LOG_INFO(DBG_MODULE_OSD, "blend count:%u | total_time:%u usec | avg_time:%u usec | max_time:%u usec\n", blend_count, blend_total_time, blend_total_time / blend_count, blend_max_time);
    LOG_INFO(DBG_MODULE_OSD, "count times: (osd memcpy)\n");
}

MI_RET _MI_OSD_Deinit()
{
    MI_RET mi_err = MI_RET_SUCCESS;
    U32 i;
    OsdWidget_t *pWidget;

    if (!g_osd_init)
        return MI_RET_INVALID_STATE;
    if (blend_count != 0 && g_osd_blend_profiling)
        _MI_OSD_PrintMemcpyStatus();
    if (dilate_count != 0 && g_osd_dilate_profiling)
        LOG_INFO(DBG_MODULE_OSD, "dilate count:%u | total_time:%u usec | avg_time:%u usec | max_time:%u usec\n", dilate_count, dilate_total_time, dilate_total_time / dilate_count, dilate_max_time);

    for (i = 0; i < _MI_VI_ChnGetNum(); i++)
    {
        list_for_each_entry(pWidget, &g_hard_wdg_list[i], list)
            Dump_Widget_info(pWidget);
        list_for_each_entry(pWidget, &g_soft_wdg_list[i], list)
            Dump_Widget_info(pWidget);
        _MI_VI_UnregistBufCB(i);
    }
    list_for_each_entry(pWidget, &g_hard_wdg_list_2, list)
        Dump_Widget_info(pWidget);
    for (i = 0; i < ISP_MASK_NUM; i++)
    {
        if (g_osd_isp_slab[i] == TRUE)
            LOG_ERROR(DBG_MODULE_OSD, "some privacy mask not destroy!!!\n");
    }
    mi_err = MI_Font_Uninit();
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
        return mi_err;
    }
    g_osd_init = FALSE;
    return mi_err;
}

static void MI_OSD_WidgetFreeYuvData(OsdWidget_t *pWidget)
{
    OsdTextWidget_t *pTextWidget;
    OsdYuvWidget_t *pYuvWidget;
    YuvRunData_t *pYuvRunData;

    if (pWidget->type == OSD_WIDGET_TEXT)
    {
        pTextWidget = list_entry(&pWidget->list, OsdTextWidget_t, list);
        pYuvRunData = &pTextWidget->yuvRunData;
    }
    else if (pWidget->type == OSD_WIDGET_YUV)
    {
        pYuvWidget = list_entry(&pWidget->list, OsdYuvWidget_t, list);
        pYuvRunData = &pYuvWidget->yuvRunData;
    }
    else
        return;
    free(pYuvRunData->yuv_y_run_start);
    pYuvRunData->yuv_y_run_start = NULL;
    free(pYuvRunData->yuv_y_run_len);
    pYuvRunData->yuv_y_run_len = NULL;
    free(pYuvRunData->yuv_y_run_num);
    pYuvRunData->yuv_y_run_num = NULL;
    free(pYuvRunData->yuv_uv_run_start);
    pYuvRunData->yuv_uv_run_start = NULL;
    free(pYuvRunData->yuv_uv_run_len);
    pYuvRunData->yuv_uv_run_len = NULL;
    free(pYuvRunData->yuv_uv_run_num);
    pYuvRunData->yuv_uv_run_num = NULL;
}

MI_RET MI_OSD_DestroyWidget(MI_HANDLE handle)
{
    OsdWidget_t *widget = handle;
    MI_RET mi_err;
    struct OsdRectWidget_t *pRectWidget;
    OsdYuvWidget_t *pYuvWidget;
    OsdBitmapWidget_t *pBmpWidget;
    OsdTextWidget_t *pTextWidget;

    CHECK_HANDLE(widget, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(widget->viChn, -1, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (widget->type == OSD_WIDGET_RECT && widget->viChn == OSD_CHN_ALL && g_mask_scl == TRUE)
    {
        MI_OSD_SetWidgetVisible(widget, FALSE);
        pRectWidget = (struct OsdRectWidget_t *)widget;
        g_osd_isp_slab[pRectWidget->idx] = FALSE;
        LOG_INFO(DBG_MODULE_OSD, "%s set g_osd_isp_slab idx:%d false\n", __func__, pRectWidget->idx);
        free(widget);
        return MI_RET_SUCCESS;
    }

    mi_err = _MI_OSD_DelWidget(widget);
    switch (widget->type)
    {
    case OSD_WIDGET_YUV:
        pYuvWidget = (OsdYuvWidget_t *)widget;
        free(pYuvWidget->imageData.buffer);
        pYuvWidget->imageData.buffer = NULL;
        MI_OSD_WidgetFreeYuvData(widget);
        break;
    case OSD_WIDGET_BITMAP:
        pBmpWidget = (OsdBitmapWidget_t *)widget;
        free(pBmpWidget->imageData.buffer);
        pBmpWidget->imageData.buffer = NULL;
        break;
    case OSD_WIDGET_TEXT:
        pTextWidget = (OsdTextWidget_t *)widget;
        free(pTextWidget->string);
        pTextWidget->string = NULL;
        free(pTextWidget->imageData.buffer);
        pTextWidget->imageData.buffer = NULL;
        MI_OSD_WidgetFreeYuvData(widget);
        break;
    default:
        break;
    }
    free(widget);
    return mi_err;
}

#define MEMCPY_CASE(n)                                                                             \
    case n:                                                                                        \
        memcpy_##n(dest, src);                                                                     \
        break

/* a run of text is mostly shorter than 64 bytes: no call of a general memcpy for it */
EXPORT_INLINE void _MI_OSD_Memcpy(void *dest, void *src, U32 len)
{
    switch (len)
    {
    MEMCPY_CASE(1);
    MEMCPY_CASE(2);
    MEMCPY_CASE(3);
    MEMCPY_CASE(4);
    MEMCPY_CASE(5);
    MEMCPY_CASE(6);
    MEMCPY_CASE(7);
    MEMCPY_CASE(8);
    MEMCPY_CASE(9);
    MEMCPY_CASE(10);
    MEMCPY_CASE(11);
    MEMCPY_CASE(12);
    MEMCPY_CASE(13);
    MEMCPY_CASE(14);
    MEMCPY_CASE(15);
    MEMCPY_CASE(16);
    MEMCPY_CASE(17);
    MEMCPY_CASE(18);
    MEMCPY_CASE(19);
    MEMCPY_CASE(20);
    MEMCPY_CASE(21);
    MEMCPY_CASE(22);
    MEMCPY_CASE(23);
    MEMCPY_CASE(24);
    MEMCPY_CASE(25);
    MEMCPY_CASE(26);
    MEMCPY_CASE(27);
    MEMCPY_CASE(28);
    MEMCPY_CASE(29);
    MEMCPY_CASE(30);
    MEMCPY_CASE(31);
    MEMCPY_CASE(32);
    MEMCPY_CASE(33);
    MEMCPY_CASE(34);
    MEMCPY_CASE(35);
    MEMCPY_CASE(36);
    MEMCPY_CASE(37);
    MEMCPY_CASE(38);
    MEMCPY_CASE(39);
    MEMCPY_CASE(40);
    MEMCPY_CASE(41);
    MEMCPY_CASE(42);
    MEMCPY_CASE(43);
    MEMCPY_CASE(44);
    MEMCPY_CASE(45);
    MEMCPY_CASE(46);
    MEMCPY_CASE(47);
    MEMCPY_CASE(48);
    MEMCPY_CASE(49);
    MEMCPY_CASE(50);
    MEMCPY_CASE(51);
    MEMCPY_CASE(52);
    MEMCPY_CASE(53);
    MEMCPY_CASE(54);
    MEMCPY_CASE(55);
    MEMCPY_CASE(56);
    MEMCPY_CASE(57);
    MEMCPY_CASE(58);
    MEMCPY_CASE(59);
    MEMCPY_CASE(60);
    MEMCPY_CASE(61);
    MEMCPY_CASE(62);
    MEMCPY_CASE(63);
    default:
        MI_SYS_MemcpyFast(dest, src, len);
        break;
    }
}

MI_RET MI_OSD_CreateTextWidgetEx(MI_HANDLE *pHandle, S32 viChn, textWidgetAttr_t *pAttr)
{
    MI_RET mi_err;
    OsdTextWidget_t *pWdg;

    CHECK_HANDLE(pAttr, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->string, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->pPoint, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->pfColor, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->pbColor, MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn) && pAttr->bHard == TRUE)
    {
        LOG_WARNING(DBG_MODULE_OSD, "force soft osd\n");
        pAttr->bHard = FALSE;
    }
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d %s In\n", __func__, viChn, pAttr->string);

    pWdg = malloc(sizeof(OsdTextWidget_t));
    memset(pWdg, 0, sizeof(OsdTextWidget_t));
    pWdg->bHard = pAttr->bHard;
    if (pWdg->bHard)
        pWdg->imageData.pmt = COLOR_Format16bitARGB4444;
    else
        pWdg->imageData.pmt = COLOR_FormatYUV420SemiPlanar;
    MI_Font_DrawText(&pWdg->imageData, (S8 *)pAttr->string, 0, pAttr->size, pAttr->space, pAttr->pfColor, pAttr->pbColor, pAttr->bOutline);
    if (pWdg->imageData.pmt == COLOR_FormatYUV420SemiPlanar && pAttr->bRle)
        _MI_YuvGenRLE(&pWdg->imageData, &pWdg->yuvRunData);
    pWdg->type = OSD_WIDGET_TEXT;
    pWdg->viChn = viChn;
    pWdg->visible = TRUE;
    pWdg->fColor = *pAttr->pfColor;
    pWdg->bColor = *pAttr->pbColor;
    pWdg->point = *pAttr->pPoint;
    pWdg->string = (S8 *)strdup(pAttr->string);
    pWdg->size = pAttr->size;
    pWdg->space = pAttr->space;
    mi_err = _MI_OSD_AddWidget((OsdWidget_t *)pWdg);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
        return mi_err;
    }
    *pHandle = pWdg;
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d %s Out\n", __func__, viChn, pAttr->string);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_UpdateTextWidgetEx(MI_HANDLE handle, textWidgetAttr_t *pAttr)
{
    OsdTextWidget_t *pWdg = handle;
    S32 lock_type = OSD_LOCK_SOFT;
    U32 idxStart;

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->type == OSD_WIDGET_TEXT, MI_RET_BAD_PARAMETER);
    if (pWdg->bHard)
        pWdg->bHard = 2;
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d %s In\n", __func__, pWdg->viChn, pAttr->string);
    _MI_OSD_Lock(pWdg->viChn, lock_type);
    if (pAttr->string != NULL
        && (pAttr->pfColor == NULL || memcmp(pAttr->pfColor, &pWdg->fColor, sizeof(Color_t)) == 0)
        && (pAttr->pbColor == NULL || memcmp(pAttr->pbColor, &pWdg->bColor, sizeof(Color_t)) == 0)
        && pAttr->size == pWdg->size && pAttr->space == pWdg->space && pAttr->bOutline == pWdg->bOutline)
    {
        /* the lengths in characters can be equal with more bytes in the new string */
        if (MI_Font_Strlen((S8 *)pAttr->string) == MI_Font_Strlen(pWdg->string) && strlen(pAttr->string) <= strlen((char *)pWdg->string))
        {
            /* draw only from the first character that is not the same */
            idxStart = MI_Font_Strcmp((S8 *)pAttr->string, pWdg->string);
            strcpy((char *)pWdg->string, pAttr->string);
            MI_Font_DrawText(&pWdg->imageData, (S8 *)pAttr->string, idxStart, pAttr->size, pAttr->space, &pWdg->fColor, &pWdg->bColor, pAttr->bOutline);
        }
        else
        {
            free(pWdg->string);
            pWdg->string = (S8 *)strdup(pAttr->string);
            MI_Font_DrawText(&pWdg->imageData, pWdg->string, 0, pAttr->size, pAttr->space, &pWdg->fColor, &pWdg->bColor, pAttr->bOutline);
        }
    }
    else
    {
        if (pAttr->string != NULL)
        {
            free(pWdg->string);
            pWdg->string = (S8 *)strdup(pAttr->string);
        }
        if (pAttr->pfColor != NULL)
            pWdg->fColor = *pAttr->pfColor;
        if (pAttr->pbColor != NULL)
            pWdg->bColor = *pAttr->pbColor;
        MI_Font_DrawText(&pWdg->imageData, pWdg->string, 0, pAttr->size, pAttr->space, &pWdg->fColor, &pWdg->bColor, pAttr->bOutline);
        pWdg->size = pAttr->size;
        pWdg->space = pAttr->space;
    }
    if (pAttr->bRle)
    {
        if (pWdg->imageData.pmt == COLOR_FormatYUV420SemiPlanar)
            _MI_YuvGenRLE(&pWdg->imageData, &pWdg->yuvRunData);
    }
    else
        MI_OSD_WidgetFreeYuvData((OsdWidget_t *)pWdg);
    if (pAttr->pPoint != NULL)
        pWdg->point = *pAttr->pPoint;
    pWdg->bOutline = pAttr->bOutline;
    _MI_OSD_Unlock(pWdg->viChn, lock_type);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d %s Out\n", __func__, pWdg->viChn, pAttr->string);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_CreateTextWidget(MI_HANDLE *pHandle, S32 viChn, const char *string, Point_t *pPoint, OsdFontSize_e size, Color_t *pfColor, Color_t *pbColor, U32 space, BOOL bHard)
{
    textWidgetAttr_t textAttr;
    YUVColor_t yuvfColor;

    CHECK_HANDLE(pfColor, MI_RET_BAD_PARAMETER);
    Argb2Yuv(pfColor, &yuvfColor);
    textAttr.string = (char *)string;
    textAttr.pPoint = pPoint;
    textAttr.size = size;
    textAttr.pfColor = pfColor;
    textAttr.pbColor = pbColor;
    textAttr.space = space;
    textAttr.bHard = bHard;
    textAttr.bRle = g_osd_rle_use;
    textAttr.bOutline = g_osd_dilate_text;
    return MI_OSD_CreateTextWidgetEx(pHandle, viChn, &textAttr);
}

MI_RET MI_OSD_UpdateTextWidget(MI_HANDLE handle, S8 *string, Point_t *pPoint, OsdFontSize_e size, Color_t *pfColor, Color_t *pbColor, U32 space)
{
    textWidgetAttr_t textAttr;

    textAttr.string = (char *)string;
    textAttr.pPoint = pPoint;
    textAttr.size = size;
    textAttr.pfColor = pfColor;
    textAttr.pbColor = pbColor;
    textAttr.space = space;
    textAttr.bRle = g_osd_rle_use;
    textAttr.bOutline = g_osd_dilate_text;
    return MI_OSD_UpdateTextWidgetEx(handle, &textAttr);
}

MI_RET MI_OSD_CreateRectWidgetEx(MI_HANDLE *pHandle, S32 viChn, Rect_t *pRect, Color_t *pColor, BOOL bFill, BOOL bHard)
{
    MI_RET mi_err;
    struct OsdRectWidget_t *pWdg;

    if (viChn == OSD_CHN_ALL)
    {
        CHECK_HANDLE(g_osd_gop_use != 3, MI_RET_NOT_SUPPORT);
        CHECK_HANDLE(g_osd_gop_use != 4, MI_RET_NOT_SUPPORT);
        LOG_INFO(DBG_MODULE_OSD, "%s %d x:%d y:%d w:%d h:%d\n", __func__, viChn, pRect->x, pRect->y, pRect->width, pRect->height);
        bHard = TRUE;
    }
    if (!_MI_OSD_CheckGopSupport(viChn) && bHard == TRUE)
    {
        LOG_WARNING(DBG_MODULE_OSD, "force soft osd\n");
        bHard = FALSE;
    }
    CHECK_HANDLE(pHandle, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, -1, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pRect, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pColor, MI_RET_BAD_PARAMETER);

    pWdg = malloc(sizeof(struct OsdRectWidget_t));
    memset(pWdg, 0, sizeof(struct OsdRectWidget_t));
    Argb2Yuv(pColor, &pWdg->yuvColor);
    pWdg->viChn = viChn;
    pWdg->type = OSD_WIDGET_RECT;
    pWdg->bHard = bHard;
    pWdg->visible = TRUE;
    pWdg->rect = *pRect;
    pWdg->argbColor = *pColor;
    pWdg->bFill = bFill;
    if (g_mask_scl == TRUE && viChn == OSD_CHN_ALL)
    {
        mi_err = _MI_OSD_ISP_SetPrivacyMask(pWdg, TRUE);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
            free(pWdg);
            return mi_err;
        }
    }
    else
    {
        mi_err = _MI_OSD_AddWidget((OsdWidget_t *)pWdg);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
            return mi_err;
        }
    }
    *pHandle = pWdg;
    LOG_DEBUG(DBG_MODULE_OSD, "%s %p chn:%d x:%d y:%d w:%d h:%d\n", __func__, pWdg, viChn, pWdg->rect.x, pWdg->rect.y, pWdg->rect.width, pWdg->rect.height);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_CreateRectWidget(MI_HANDLE *pHandle, S32 viChn, Rect_t *pRect, Color_t *pColor, BOOL bFill)
{
    return MI_OSD_CreateRectWidgetEx(pHandle, viChn, pRect, pColor, bFill, TRUE);
}

MI_RET MI_OSD_UpdateRectWidget(MI_HANDLE handle, Rect_t *pRect, Color_t *pColor, BOOL bFill)
{
    MI_RET mi_err;
    struct OsdRectWidget_t *pWdg = handle;
    S32 lock_type;

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->type == OSD_WIDGET_RECT, MI_RET_BAD_PARAMETER);
    if (pRect != NULL)
    {
        if (pWdg->viChn == OSD_CHN_ALL)
            LOG_INFO(DBG_MODULE_OSD, "%s %d x:%d y:%d w:%d h:%d\n", __func__, pWdg->viChn, pRect->x, pRect->y, pRect->width, pRect->height);
        else
            LOG_DEBUG(DBG_MODULE_OSD, "%s chn:%d x:%d y:%d w:%d h:%d\n", __func__, pWdg->viChn, pRect->x, pRect->y, pRect->width, pRect->height);
    }
    lock_type = pWdg->bHard ? OSD_LOCK_HARD : OSD_LOCK_SOFT;
    _MI_OSD_Lock(pWdg->viChn, lock_type);
    if (pRect != NULL)
        pWdg->rect = *pRect;
    if (pColor != NULL)
    {
        pWdg->argbColor = *pColor;
        Argb2Yuv(pColor, &pWdg->yuvColor);
    }
    pWdg->bFill = bFill;
    if (g_mask_scl == TRUE && pWdg->viChn == OSD_CHN_ALL)
    {
        mi_err = _MI_OSD_ISP_SetPrivacyMask(pWdg, FALSE);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    }
    _MI_OSD_Unlock(pWdg->viChn, lock_type);
    return MI_RET_SUCCESS;
}

/* gives the picture of a widget an outline in the inverse color */
static inline void _MI_OSD_OutlineYuv(ImageData_t *pImageData)
{
    U8 *yBuffer = pImageData->buffer;
    U16 *uvBuffer = (U16 *)(pImageData->buffer + pImageData->width * pImageData->height);
    YUVColor_t Color;

    _MI_YuvGetColor(pImageData, &Color);
    _MI_YuvDilate(yBuffer, uvBuffer, pImageData->width, pImageData->width, pImageData->height, &Color);
}

MI_RET MI_OSD_CreateYuvWidgetEx(MI_HANDLE *pHandle, S32 viChn, yuvWidgetAttr_t *pAttr)
{
    MI_RET mi_err;
    OsdYuvWidget_t *pWdg;
    FILE *pYuvFile;
    char yuvFilename[32];

    CHECK_HANDLE(pAttr, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->buf, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pAttr->pPoint, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d In x:%d y:%d w:%d h:%d\n", __func__, viChn, pAttr->pPoint->x, pAttr->pPoint->y, pAttr->width, pAttr->height);
    if (g_osd_dumpYuv)
    {
        snprintf(yuvFilename, sizeof(yuvFilename), "/vendor/%d_%ux%u_%u.yuv", viChn, pAttr->width, pAttr->height, MI_OS_GetTime());
        pYuvFile = fopen(yuvFilename, "wb");
        if (pYuvFile != NULL)
        {
            fwrite(pAttr->buf, pAttr->bufSize, 1, pYuvFile);
            fclose(pYuvFile);
        }
    }

    pWdg = malloc(sizeof(OsdYuvWidget_t));
    memset(pWdg, 0, sizeof(OsdYuvWidget_t));
    pWdg->imageData.pmt = COLOR_FormatYUV420SemiPlanar;
    pWdg->imageData.width = pAttr->width;
    pWdg->imageData.height = pAttr->height;
    pWdg->imageData.buffer = malloc(pAttr->bufSize);
    memcpy(pWdg->imageData.buffer, pAttr->buf, pAttr->bufSize);
    if (pAttr->bOutline)
        _MI_OSD_OutlineYuv(&pWdg->imageData);
    if (pAttr->bRle)
        _MI_YuvGenRLE(&pWdg->imageData, &pWdg->yuvRunData);
    pWdg->type = OSD_WIDGET_YUV;
    pWdg->viChn = viChn;
    pWdg->bHard = FALSE;
    pWdg->visible = TRUE;
    pWdg->point = *pAttr->pPoint;
    mi_err = _MI_OSD_AddWidget((OsdWidget_t *)pWdg);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
        return mi_err;
    }
    *pHandle = pWdg;
    return mi_err;
}

MI_RET MI_OSD_UpdateYuvWidgetEx(MI_HANDLE handle, yuvWidgetAttr_t *pAttr)
{
    OsdYuvWidget_t *pWdg = handle;
    FILE *pYuvFile;
    char yuvFilename[32];

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->imageData.pmt == COLOR_FormatYUV420SemiPlanar, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pWdg->imageData.buffer, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->type == OSD_WIDGET_YUV, MI_RET_BAD_PARAMETER);
    _MI_OSD_Lock(pWdg->viChn, OSD_LOCK_SOFT);
    if (pAttr->buf != NULL)
    {
        if (g_osd_dumpYuv)
        {
            snprintf(yuvFilename, sizeof(yuvFilename), "/vendor/%d_%ux%u_%u.yuv", pWdg->viChn, pAttr->width, pAttr->height, MI_OS_GetTime());
            pYuvFile = fopen(yuvFilename, "wb");
            if (pYuvFile != NULL)
            {
                fchmod(fileno(pYuvFile), 0647);
                fwrite(pAttr->buf, pAttr->bufSize, 1, pYuvFile);
                fflush(pYuvFile);
                fclose(pYuvFile);
            }
        }
        if (pAttr->width * pAttr->height != pWdg->imageData.width * pWdg->imageData.height)
        {
            LOG_INFO(DBG_MODULE_OSD, "%s change yuv width:(%d -> %d) height:(%d -> %d)\n", __func__, pWdg->imageData.width, pAttr->width, pWdg->imageData.height, pAttr->height);
            pWdg->imageData.buffer = realloc(pWdg->imageData.buffer, pAttr->bufSize);
        }
        memcpy(pWdg->imageData.buffer, pAttr->buf, pAttr->bufSize);
        pWdg->imageData.width = pAttr->width;
        pWdg->imageData.height = pAttr->height;
        if (pAttr->bOutline)
            _MI_OSD_OutlineYuv(&pWdg->imageData);
        if (pAttr->bRle)
            _MI_YuvGenRLE(&pWdg->imageData, &pWdg->yuvRunData);
    }
    if (pAttr->pPoint != NULL)
        pWdg->point = *pAttr->pPoint;
    _MI_OSD_Unlock(pWdg->viChn, OSD_LOCK_SOFT);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d Out x:%d y:%d w:%d h:%d\n", __func__, pWdg->viChn, pWdg->point.x, pWdg->point.y, pWdg->imageData.width, pWdg->imageData.height);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_CreateYuvWidget(MI_HANDLE *pHandle, S32 viChn, void *buf, U32 bufSize, Point_t *pPoint, U32 width, U32 height)
{
    yuvWidgetAttr_t yuvAttr;

    yuvAttr.buf = buf;
    yuvAttr.bufSize = bufSize;
    yuvAttr.pPoint = pPoint;
    yuvAttr.width = width;
    yuvAttr.height = height;
    yuvAttr.bRle = g_osd_rle_use;
    yuvAttr.bOutline = g_osd_dilate_yuv;
    return MI_OSD_CreateYuvWidgetEx(pHandle, viChn, &yuvAttr);
}

MI_RET MI_OSD_UpdateYuvWidget(MI_HANDLE handle, void *buf, U32 bufSize, Point_t *pPoint, U32 width, U32 height)
{
    yuvWidgetAttr_t yuvAttr;

    yuvAttr.buf = buf;
    yuvAttr.bufSize = bufSize;
    yuvAttr.pPoint = pPoint;
    yuvAttr.width = width;
    yuvAttr.height = height;
    yuvAttr.bRle = g_osd_rle_use;
    yuvAttr.bOutline = g_osd_dilate_yuv;
    return MI_OSD_UpdateYuvWidgetEx(handle, &yuvAttr);
}

/* an outline only for pictures that start with a clear pixel */
static inline void _MI_OSD_OutlineBmp(ImageData_t *pImageData)
{
    U16 *pbuffer = (U16 *)pImageData->buffer;

    if (g_osd_dilate_bmp && (pbuffer[0] & 0xf) == 0)
        _MI_BmpDilate(pbuffer, pImageData->width, pImageData->height, pImageData->width, _MI_BmpGetColor(pImageData));
}

static inline MI_RET _MI_OSD_ReadBmpFile(ImageData_t *pImageData, const char *path, const char *func)
{
    FILE *pfile;
    int fileSize;
    U8 *buf;

    pfile = fopen(path, "rb");
    if (pfile == NULL)
    {
        LOG_ERROR(DBG_MODULE_OSD, "%s open file %s failed \n", func, path);
        return MI_RET_FAIL;
    }
    fseek(pfile, 0, SEEK_END);
    fileSize = ftell(pfile);
    fseek(pfile, 0, SEEK_SET);
    buf = malloc(fileSize);
    if (buf == NULL)
    {
        LOG_ERROR(DBG_MODULE_OSD, "%s malloc failed fileSize=%d\n", func, fileSize);
        fclose(pfile);
        return MI_RET_FAIL;
    }
    fread(buf, 1, fileSize, pfile);
    fclose(pfile);
    MI_BmpReadFromMem(buf, pImageData);
    free(buf);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_CreateBitmapWidgetFromFile(MI_HANDLE *pHandle, S32 viChn, const char *path, Point_t *pPoint, Rect_t *pRoi)
{
    MI_RET mi_err;
    OsdBitmapWidget_t *pWdg;

    CHECK_HANDLE(pHandle, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "unspport bitmap widget!\n");
        return MI_RET_NOT_SUPPORT;
    }
    CHECK_HANDLE(path, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pPoint, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_OSD, "[%s] viChn=%d %s\n", __func__, viChn, path);

    pWdg = malloc(sizeof(OsdBitmapWidget_t));
    memset(pWdg, 0, sizeof(OsdBitmapWidget_t));
    if (_MI_OSD_ReadBmpFile(&pWdg->imageData, path, __func__) != MI_RET_SUCCESS)
        return MI_RET_FAIL;
    if (pWdg->imageData.buffer != NULL)
        _MI_OSD_OutlineBmp(&pWdg->imageData);
    pWdg->roi.width = pWdg->imageData.width;
    pWdg->roi.height = pWdg->imageData.height;
    if (pRoi != NULL)
    {
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pRect.x=%d pRect.y=%d pRect.width=%d pRect.height=%d\n", __func__, pRoi->x, pRoi->y, pRoi->width, pRoi->height);
        if (!rect_intersect(&pWdg->roi, pRoi, pRoi))
        {
            LOG_ERROR(DBG_MODULE_OSD, "%s rect_intersect err!\n", __func__);
            return MI_RET_BAD_PARAMETER;
        }
        pWdg->roi = *pRoi;
    }
    pWdg->type = OSD_WIDGET_BITMAP;
    pWdg->viChn = viChn;
    pWdg->bHard = TRUE;
    pWdg->visible = TRUE;
    pWdg->point = *pPoint;
    LOG_DEBUG(DBG_MODULE_OSD, "[%s] pPoint.x=%d pPoint.y=%d\n", __func__, pPoint->x, pPoint->y);
    mi_err = _MI_OSD_AddWidget((OsdWidget_t *)pWdg);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
        return mi_err;
    }
    *pHandle = pWdg;
    return mi_err;
}

MI_RET MI_OSD_UpdateBitmapWidgetFromFile(MI_HANDLE handle, const char *path, Point_t *pPoint, Rect_t *pRoi)
{
    OsdBitmapWidget_t *pWdg = handle;

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->type == OSD_WIDGET_BITMAP, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pWdg->imageData.buffer, MI_RET_BAD_PARAMETER);
    _MI_OSD_Lock(pWdg->viChn, OSD_LOCK_HARD);
    if (path != NULL)
    {
        if (_MI_OSD_ReadBmpFile(&pWdg->imageData, path, __func__) != MI_RET_SUCCESS)
            return MI_RET_FAIL;
        _MI_OSD_OutlineBmp(&pWdg->imageData);
    }
    if (pRoi != NULL)
    {
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pRect.x=%d pRect.y=%d pRect.width=%d pRect.height=%d\n", __func__, pRoi->x, pRoi->y, pRoi->width, pRoi->height);
        if (!rect_intersect(&pWdg->roi, pRoi, pRoi))
        {
            LOG_ERROR(DBG_MODULE_OSD, "%s rect_intersect err!\n", __func__);
            return MI_RET_BAD_PARAMETER;
        }
        pWdg->roi = *pRoi;
    }
    if (pPoint != NULL)
    {
        pWdg->point = *pPoint;
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pPoint.x=%d pPoint.y=%d\n", __func__, pPoint->x, pPoint->y);
    }
    _MI_OSD_Unlock(pWdg->viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_CreateBitmapWidget(MI_HANDLE *pHandle, S32 viChn, ImageData_t *pImageData, Point_t *pPoint, Rect_t *pRoi)
{
    MI_RET mi_err;
    OsdBitmapWidget_t *pWdg;
    U32 nImageSize;

    CHECK_HANDLE(pHandle, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "unspport bitmap widget!\n");
        return MI_RET_NOT_SUPPORT;
    }
    CHECK_HANDLE(pImageData, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pImageData->buffer, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pPoint, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_OSD, "[%s] viChn=%d imageData=%p\n", __func__, viChn, pImageData);

    pWdg = malloc(sizeof(OsdBitmapWidget_t));
    memset(pWdg, 0, sizeof(OsdBitmapWidget_t));
    pWdg->imageData.width = pImageData->width;
    pWdg->imageData.height = pImageData->height;
    nImageSize = pImageData->width * pImageData->height * 2;
    pWdg->imageData.buffer = malloc(nImageSize);
    pWdg->imageData.pmt = COLOR_Format16bitARGB4444;
    if (pImageData->pmt == COLOR_Format16bitARGB4444)
        memcpy(pWdg->imageData.buffer, pImageData->buffer, nImageSize);
    else
    {
        mi_err = MI_Bmp2RGB4444((RGBA4444 *)pWdg->imageData.buffer, pImageData->buffer, pImageData->width, pImageData->height, pImageData->pmt);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
            return mi_err;
        }
    }
    _MI_OSD_OutlineBmp(&pWdg->imageData);
    pWdg->roi.width = pWdg->imageData.width;
    pWdg->roi.height = pWdg->imageData.height;
    if (pRoi != NULL)
    {
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pRect.x=%d pRect.y=%d pRect.width=%d pRect.height=%d\n", __func__, pRoi->x, pRoi->y, pRoi->width, pRoi->height);
        if (!rect_intersect(&pWdg->roi, pRoi, pRoi))
        {
            LOG_ERROR(DBG_MODULE_OSD, "%s rect_intersect err!\n", __func__);
            return MI_RET_BAD_PARAMETER;
        }
        pWdg->roi = *pRoi;
    }
    pWdg->type = OSD_WIDGET_BITMAP;
    pWdg->viChn = viChn;
    pWdg->bHard = TRUE;
    pWdg->visible = TRUE;
    pWdg->point = *pPoint;
    LOG_DEBUG(DBG_MODULE_OSD, "[%s] pPoint.x=%d pPoint.y=%d\n", __func__, pPoint->x, pPoint->y);
    mi_err = _MI_OSD_AddWidget((OsdWidget_t *)pWdg);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
        return mi_err;
    }
    *pHandle = pWdg;
    return mi_err;
}

MI_RET MI_OSD_UpdateBitmapWidget(MI_HANDLE handle, ImageData_t *pImageData, Point_t *pPoint, Rect_t *pRoi)
{
    OsdBitmapWidget_t *pWdg = handle;
    MI_RET mi_err;
    U32 nImageSize;

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(pWdg->type == OSD_WIDGET_BITMAP, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pWdg->imageData.buffer, MI_RET_BAD_PARAMETER);
    _MI_OSD_Lock(pWdg->viChn, OSD_LOCK_HARD);
    if (pImageData != NULL)
    {
        nImageSize = pImageData->width * pImageData->height * 2;
        if (pImageData->width * pImageData->height != pWdg->imageData.width * pWdg->imageData.height)
            pWdg->imageData.buffer = realloc(pWdg->imageData.buffer, nImageSize);
        if (pWdg->imageData.pmt == pImageData->pmt)
            memcpy(pWdg->imageData.buffer, pImageData->buffer, nImageSize);
        else
        {
            mi_err = MI_Bmp2RGB4444((RGBA4444 *)pWdg->imageData.buffer, pImageData->buffer, pImageData->width, pImageData->height, pImageData->pmt);
            if (mi_err != MI_RET_SUCCESS)
            {
                LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
                return mi_err;
            }
        }
        pWdg->imageData.width = pImageData->width;
        pWdg->imageData.height = pImageData->height;
        _MI_OSD_OutlineBmp(&pWdg->imageData);
    }
    if (pRoi != NULL)
    {
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pRect.x=%d pRect.y=%d pRect.width=%d pRect.height=%d\n", __func__, pRoi->x, pRoi->y, pRoi->width, pRoi->height);
        if (!rect_intersect(&pWdg->roi, pRoi, pRoi))
        {
            LOG_ERROR(DBG_MODULE_OSD, "%s rect_intersect err!\n", __func__);
            return MI_RET_BAD_PARAMETER;
        }
        pWdg->roi = *pRoi;
    }
    else
    {
        pWdg->roi.x = 0;
        pWdg->roi.y = 0;
        pWdg->roi.width = pWdg->imageData.width;
        pWdg->roi.height = pWdg->imageData.height;
    }
    if (pPoint != NULL)
    {
        pWdg->point = *pPoint;
        LOG_DEBUG(DBG_MODULE_OSD, "[%s] pPoint.x=%d pPoint.y=%d\n", __func__, pPoint->x, pPoint->y);
    }
    _MI_OSD_Unlock(pWdg->viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_SetWidgetVisible(MI_HANDLE handle, BOOL visible)
{
    OsdWidget_t *pWdg = handle;

    CHECK_HANDLE(pWdg, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_OSD, "[%s] handle=0x%x visible=%d\n", __func__, (U32)handle, visible);
    if (pWdg->viChn == OSD_CHN_ALL)
        LOG_DEBUG(DBG_MODULE_OSD, "%s %d handle=0x%x visible:%d\n", __func__, pWdg->viChn, (U32)handle, visible);
    if (pWdg->visible != visible)
    {
        pWdg->visible = visible;
        if (pWdg->viChn == OSD_CHN_ALL)
            LOG_DEBUG(DBG_MODULE_OSD, "%s %d visible:%d\n", __func__, pWdg->viChn, visible);
        if (pWdg->type == OSD_WIDGET_RECT && pWdg->viChn == OSD_CHN_ALL && g_mask_scl == TRUE)
            _MI_OSD_ISP_SetPrivacyMask((struct OsdRectWidget_t *)pWdg, FALSE);
    }
    return MI_RET_SUCCESS;
}

/*
 * Finds the port of a channel, takes the lock of its hardware widgets and makes sure that the GOP is
 * ready. The lock stays taken after an error of the GOP.
 */
static inline MI_RET _MI_OSD_LockGop(S32 viChn, OmxComponentBase_t **ppComponent, S32 *pPortIndex, S32 unlock_type, const char *func)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(viChn, ppComponent, pPortIndex);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_ERROR(DBG_MODULE_OSD, "[%s:%d] err=%d\n", func, __LINE__, mi_err);
        return mi_err;
    }
    _MI_OSD_Lock(viChn, OSD_LOCK_HARD);
    omx_err = OmxPortGOPInitCheck(*ppComponent, *pPortIndex, g_osd_gop_stretch);
    if (omx_err == OMX_ErrorUnsupportedSetting)
    {
        _MI_OSD_Unlock(viChn, unlock_type);
        return MI_RET_NOT_SUPPORT;
    }
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_OSD, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortGOPInitCheck", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_SetAlphaConfig(S32 viChn, FbAlphaConfig_t *alphaConfig)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_HANDLE(alphaConfig, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_SOFT | OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortSetGOPAlphaConfig(pComponent, nPortIndex, alphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPAlphaConfig", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_GetAlphaConfig(S32 viChn, FbAlphaConfig_t *alphaConfig)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_HANDLE(alphaConfig, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortGetGOPAlphaConfig(pComponent, nPortIndex, alphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPAlphaConfig", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_SetPalette(S32 viChn, OsdPalette_t *palette)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_HANDLE(palette, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortSetGOPPalette(pComponent, nPortIndex, palette);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPPalette", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_GetPalette(S32 viChn, OsdPalette_t *palette)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;
    OsdPalette_t *pPaletteConfig;

    CHECK_HANDLE(palette, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortGetGOPPalette(pComponent, nPortIndex, &pPaletteConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPPalette", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    memcpy(palette, pPaletteConfig, sizeof(OsdPalette_t));
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_SetColorKeyConfig(S32 viChn, U8 index)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortSetGOPColorKeyConfig(pComponent, nPortIndex, index);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPColorKeyConfig", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_GetColorKeyConfig(S32 viChn, U8 *index)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_HANDLE(index, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortGetGOPColorKeyConfig(pComponent, nPortIndex, index);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPColorKeyConfig", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_GetInvertColor(S32 viChn, OsdInvertColor_t *invertColor)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    CHECK_HANDLE(invertColor, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        LOG_ERROR(DBG_MODULE_OSD, "channel %d  %s not support\n", viChn, __func__);
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortGetGOPInvertColor(pComponent, nPortIndex, (OMX_U32 *)&invertColor->nLumThresh, (OMX_BOOL *)&invertColor->bInvColEn);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPInvertColor", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

MI_RET MI_OSD_SetInvertColor(S32 viChn, OsdInvertColor_t *invertColor)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex = -1;

    LOG_INFO(DBG_MODULE_OSD, "[%s %d] viChn:%d\n", __func__, __LINE__, viChn);
    CHECK_HANDLE(invertColor, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        LOG_ERROR(DBG_MODULE_OSD, "channel %d  %s not support\n", viChn, __func__);
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_OSD_LockGop(viChn, &pComponent, &nPortIndex, OSD_LOCK_HARD, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    omx_err = OmxPortSetGOPInvertColor(pComponent, nPortIndex, invertColor->nLumThresh, invertColor->bInvColEn);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPInvertColor", omx_err);
        return MI_RET_FAIL;
    }
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    return MI_RET_SUCCESS;
}

/* zero luma is a clear pixel */
static inline void BlendYUV420ToYUV422(ImageData_t *pImageData, Point_t *pPos, U8 *dstBuf, U32 dstWidth, U32 dstHeight)
{
    U32 srcWidth = pImageData->width & ~1;
    U32 srcHeight = pImageData->height & ~1;
    U32 x = pPos->x & ~1;
    U32 y = pPos->y & ~1;
    U32 drawRectHeight;
    U32 drawRectWidth;
    U32 j;
    U32 i;
    U8 *dstYBuf;
    U8 *srcYBuf;
    U8 *srcUVBuf;

    if (y >= dstHeight || x >= dstWidth)
        return;
    drawRectWidth = (x + srcWidth > dstWidth) ? dstWidth - x : srcWidth;
    drawRectHeight = (y + srcHeight > dstHeight) ? dstHeight - y : srcHeight;
    srcYBuf = pImageData->buffer;
    srcUVBuf = srcYBuf + srcHeight * srcWidth;
    dstYBuf = dstBuf + (y * dstWidth + x) * 2;
    for (j = 0; j < drawRectHeight; j++)
    {
        for (i = 0; i < drawRectWidth; i++)
        {
            if (srcYBuf[i] != 0)
            {
                dstYBuf[i * 2] = srcYBuf[i];
                if ((i & 1) == 0)
                {
                    dstYBuf[i * 2 + 1] = srcUVBuf[i];
                    dstYBuf[i * 2 + 3] = srcUVBuf[i + 1];
                }
            }
        }
        srcYBuf += srcWidth;
        if (j & 1)
            srcUVBuf += srcWidth;
        dstYBuf += dstWidth * 2;
    }
}

static inline void BlendYUV420ToYUV420(ImageData_t *pImageData, YuvRunData_t *pYuvRunData, Point_t *pPos, U8 *dstYBuf, U8 *dstUVBuf, U32 dstWidth, U32 dstHeight)
{
    U32 srcWidth = pImageData->width & ~1;
    U32 srcHeight = pImageData->height & ~1;
    U32 x = pPos->x & ~1;
    U32 y = pPos->y & ~1;
    U32 drawRectHeight;
    U32 drawRectWidth;
    U32 j;
    U32 i;
    U8 *srcYBuf;
    U8 *srcUVBuf;
    U32 *yuv_run_start;
    U32 *yuv_run_len;
    U32 run_start;
    U32 run_len;

    if (y > dstHeight || x > dstWidth)
        return;
    drawRectWidth = (x + srcWidth > dstWidth) ? dstWidth - x : srcWidth;
    drawRectHeight = (y + srcHeight > dstHeight) ? dstHeight - y : srcHeight;
    srcYBuf = pImageData->buffer;
    srcUVBuf = srcYBuf + srcHeight * srcWidth;
    dstYBuf += y * dstWidth + x;
    dstUVBuf += (y * dstWidth >> 1) + x;
    LOG_DEBUG(DBG_MODULE_OSD, "src_y=%p src_uv=%p src_w=%d src_h=%d\n", srcYBuf, srcUVBuf, srcWidth, srcHeight);
    LOG_DEBUG(DBG_MODULE_OSD, "dst_y=%p dst_uv=%p dst_w=%d dst_h=%d\n", dstYBuf, dstUVBuf, dstWidth, dstHeight);
    LOG_DEBUG(DBG_MODULE_OSD, "x=%d y=%d w=%d h=%d\n", x, y, drawRectWidth, drawRectHeight);

    if (pYuvRunData->yuv_y_run_num == NULL || pYuvRunData->yuv_uv_run_num == NULL)
    {
        for (j = 0; j < drawRectHeight; j++)
        {
            for (i = 0; i < drawRectWidth; i++)
            {
                if (srcYBuf[i] != 0)
                {
                    dstYBuf[i] = srcYBuf[i];
                    if (((i | j) & 1) == 0)
                        *(U16 *)&dstUVBuf[i] = *(U16 *)&srcUVBuf[i];
                }
            }
            if (j & 1)
            {
                dstUVBuf += dstWidth;
                srcUVBuf += srcWidth;
            }
            dstYBuf += dstWidth;
            srcYBuf += srcWidth;
        }
        return;
    }

    drawRectWidth = dstWidth - x;
    yuv_run_start = pYuvRunData->yuv_y_run_start;
    yuv_run_len = pYuvRunData->yuv_y_run_len;
    for (j = 0; j < drawRectHeight; j++)
    {
        for (i = 0; i < pYuvRunData->yuv_y_run_num[j]; i++)
        {
            run_start = *yuv_run_start++;
            run_len = *yuv_run_len++;
            /* no part of a run beyond the right edge of the picture */
            if (run_start >= drawRectWidth)
                continue;
            if (run_len > drawRectWidth - run_start)
                run_len = drawRectWidth - run_start;
            _MI_OSD_Memcpy(dstYBuf + run_start, srcYBuf + run_start, run_len);
        }
        dstYBuf += dstWidth;
        srcYBuf += srcWidth;
    }
    yuv_run_start = pYuvRunData->yuv_uv_run_start;
    yuv_run_len = pYuvRunData->yuv_uv_run_len;
    drawRectWidth = (dstWidth - x) / 2;
    for (j = 0; j < drawRectHeight / 2; j++)
    {
        for (i = 0; i < pYuvRunData->yuv_uv_run_num[j]; i++)
        {
            run_start = *yuv_run_start++;
            run_len = *yuv_run_len++;
            if (run_start >= drawRectWidth)
                continue;
            if (run_len > drawRectWidth - run_start)
                run_len = drawRectWidth - run_start;
            _MI_OSD_Memcpy(dstUVBuf + run_start * 2, srcUVBuf + run_start * 2, run_len * 2);
        }
        dstUVBuf += dstWidth;
        srcUVBuf += srcWidth;
    }
}

static void DrawLineToYUV420(U8 *destY, U8 *destUV, U8 y, U8 u, U8 v, int n, BOOL bDrawUv)
{
    U32 *pu32destUV;
    U16 u16Uv;
    U32 u32Uv;

    memset(destY, y, n);
    if (!bDrawUv)
        return;
    if (u == v)
    {
        memset(destUV, u, n);
        return;
    }
    u16Uv = u | (v << 8);
    if ((U32)destUV & 2)
    {
        *(U16 *)destUV = u16Uv;
        destUV += 2;
        n -= 2;
    }
    u32Uv = u16Uv | (u16Uv << 16);
    pu32destUV = (U32 *)destUV;
    while (n > 3)
    {
        *pu32destUV++ = u32Uv;
        n -= 4;
    }
    if (n == 2)
        *(U16 *)pu32destUV = u16Uv;
}

static inline void DrawRectToYUV420(Rect_t *pRect, YUVColor_t *pYuvColor, BOOL bFill, U32 dstWidth, U32 dstHeight, U8 *dstYBuf, U8 *dstUVBuf)
{
    U32 x = pRect->x & ~1;
    U32 y = pRect->y & ~1;
    U32 srcWidth = pRect->width & ~1;
    U32 srcHeight = pRect->height & ~1;
    U32 drawRectHeight;
    U32 drawRectWidth;
    U32 uvEnd;
    U32 j;

    if (y > dstHeight || x > dstWidth)
        return;
    drawRectWidth = (x + srcWidth > dstWidth) ? dstWidth - x : srcWidth;
    drawRectHeight = (y + srcHeight > dstHeight) ? dstHeight - y : srcHeight;
    dstYBuf += y * dstWidth + x;
    dstUVBuf += (y * dstWidth >> 1) + x;
    LOG_DEBUG(DBG_MODULE_OSD, "src_w=%d src_h=%d\n", srcWidth, srcHeight);
    LOG_DEBUG(DBG_MODULE_OSD, "dst_y=%p dst_uv=%p dst_w=%d dst_h=%d\n", dstYBuf, dstUVBuf, dstWidth, dstHeight);
    LOG_DEBUG(DBG_MODULE_OSD, "x=%d y=%d w=%d h=%d\n", x, y, drawRectWidth, drawRectHeight);
    if (drawRectWidth == 0 || drawRectHeight == 0)
        return;

    if (bFill == TRUE)
    {
        for (j = 0; j < drawRectHeight; j++)
        {
            DrawLineToYUV420(dstYBuf, dstUVBuf, pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth, (j & 1) == 0);
            dstYBuf += dstWidth;
            if (j & 1)
                dstUVBuf += dstWidth;
        }
        return;
    }

    DrawLineToYUV420(dstYBuf, dstUVBuf, pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth, TRUE);
    DrawLineToYUV420(dstYBuf + (drawRectHeight - 1) * dstWidth, dstUVBuf + ((drawRectHeight - 1) >> 1) * dstWidth, pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth, TRUE);
    uvEnd = drawRectWidth - ((drawRectWidth - 1) & 1);
    for (j = 0; j < drawRectHeight; j++)
    {
        dstYBuf[0] = pYuvColor->y;
        dstYBuf[drawRectWidth - 1] = pYuvColor->y;
        dstYBuf += dstWidth;
        if (j & 1)
            dstUVBuf += dstWidth;
        else
        {
            dstUVBuf[0] = pYuvColor->u;
            dstUVBuf[1] = pYuvColor->v;
            dstUVBuf[uvEnd - 1] = pYuvColor->u;
            dstUVBuf[uvEnd] = pYuvColor->v;
        }
    }
}

/* n pixels of YUYV, 16 at a time; the rest is left out */
static void NeonDrawLineToYUV422(U8 *destY, U8 y, U8 u, U8 v, int n)
{
    int i;
    uint8x8x4_t vec;

    vec.val[0] = vdup_n_u8(y);
    vec.val[1] = vdup_n_u8(u);
    vec.val[2] = vdup_n_u8(y);
    vec.val[3] = vdup_n_u8(v);
    for (i = 0; i < n / 16; i++)
    {
        vst4_u8(destY, vec);
        destY += 32;
    }
}

static inline void NeonDrawRectToYUV422(Rect_t *pRect, YUVColor_t *pYuvColor, BOOL bFill, U32 width, U32 height, U8 *yBuff)
{
    U32 x;
    U32 y;
    U8 *yBuf;
    S32 drawRectHeight;
    S32 drawRectWidth;

    pRect->x -= pRect->x % 2;
    pRect->y -= pRect->y % 2;
    pRect->width &= ~1;
    pRect->height &= ~1;
    drawRectHeight = (pRect->y + pRect->height > height) ? height - pRect->y : pRect->height;
    drawRectWidth = (pRect->x + pRect->width > width) ? width - pRect->x : pRect->width;
    LOG_DEBUG(DBG_MODULE_OSD, "%s rect x:%d  y:%d  w:%d  h:%d\n", __func__, pRect->x, pRect->y, pRect->width, pRect->height);
    LOG_DEBUG(DBG_MODULE_OSD, "%s width:%d  height:%d  buffer:%p\n", __func__, height, width, yBuff);
    if ((U32)pRect->y >= height || (U32)pRect->x >= width || drawRectWidth == 0 || drawRectHeight == 0)
        return;

    yBuf = yBuff + width * 2 * pRect->y + pRect->x * 2;
    if (bFill == TRUE)
    {
        for (y = 0; y < (U32)drawRectHeight; y++)
        {
            if (drawRectWidth > 32)
                NeonDrawLineToYUV422(yBuf, pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth);
            else
            {
                for (x = drawRectWidth - drawRectWidth % 32; x < (U32)drawRectWidth; x++)
                {
                    yBuf[x * 2] = pYuvColor->y;
                    yBuf[x * 2 + 1] = (x & 1) ? pYuvColor->v : pYuvColor->u;
                }
            }
            yBuf += width * 2;
        }
        return;
    }

    x = 0;
    if (drawRectWidth > 32)
    {
        NeonDrawLineToYUV422(yBuf, pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth);
        NeonDrawLineToYUV422(yBuf + width * 2 * (drawRectHeight - 1), pYuvColor->y, pYuvColor->u, pYuvColor->v, drawRectWidth);
        x = drawRectWidth & ~31;
    }
    for (; x < (U32)drawRectWidth; x++)
    {
        U8 *top = yBuf + x * 2;
        U8 *bottom = top + width * 2 * (drawRectHeight - 1);

        top[0] = pYuvColor->y;
        top[1] = (x & 1) ? pYuvColor->v : pYuvColor->u;
        bottom[0] = pYuvColor->y;
        bottom[1] = (x & 1) ? pYuvColor->v : pYuvColor->u;
    }
    /* the right line is one pair of pixels after the rectangle: not for the last line of the picture */
    for (y = 0; y < (U32)drawRectHeight; y++)
    {
        U8 *right = yBuf + drawRectWidth * 2;

        yBuf[0] = pYuvColor->y;
        yBuf[1] = pYuvColor->u;
        yBuf[3] = pYuvColor->v;
        if (right < yBuff + width * 2 * height)
        {
            right[0] = pYuvColor->y;
            right[1] = pYuvColor->u;
            right[3] = pYuvColor->v;
        }
        yBuf += width * 2;
    }
}

static S32 _MI_OSD_Soft_ProcessBuffer(PixelFormat_e format, U8 *yBuffer, U8 *uvBuffer, U32 width, U32 height, void *userData)
{
    int viChn = (int)userData;
    OsdWidget_t *widget;
    struct timeval start;
    struct timeval end;

    if (list_empty(&g_soft_wdg_list[viChn]))
        return 0;
    if (viChn == 0 && g_osd_blend_profiling)
        gettimeofday(&start, NULL);
    pthread_mutex_lock(&g_soft_wdg_mutex[viChn]);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d In\n", __func__, viChn);
    if (!_MI_VI_ChnIsEnable(viChn))
    {
        fprintf(stderr, "Enter %s line: %d\n", __func__, __LINE__);
        pthread_mutex_unlock(&g_soft_wdg_mutex[viChn]);
        return 0;
    }

    list_for_each_entry(widget, &g_soft_wdg_list[viChn], list)
    {
        if (!widget->visible)
            continue;
        if (widget->type == OSD_WIDGET_RECT)
        {
            struct OsdRectWidget_t *pRectWidget = (struct OsdRectWidget_t *)widget;

            if (format == COLOR_FormatYUV420SemiPlanar)
                DrawRectToYUV420(&pRectWidget->rect, &pRectWidget->yuvColor, pRectWidget->bFill, width, height, yBuffer, uvBuffer);
            else if (format == COLOR_FormatYCbYCr)
                NeonDrawRectToYUV422(&pRectWidget->rect, &pRectWidget->yuvColor, pRectWidget->bFill, width, height, yBuffer);
        }
        else if (widget->type == OSD_WIDGET_TEXT)
        {
            OsdTextWidget_t *pTextWidget = (OsdTextWidget_t *)widget;

            if (format == COLOR_FormatYUV420SemiPlanar)
                BlendYUV420ToYUV420(&pTextWidget->imageData, &pTextWidget->yuvRunData, &pTextWidget->point, yBuffer, uvBuffer, width, height);
            else if (format == COLOR_FormatYCbYCr)
                BlendYUV420ToYUV422(&pTextWidget->imageData, &pTextWidget->point, yBuffer, width, height);
        }
        else if (widget->type == OSD_WIDGET_YUV)
        {
            OsdYuvWidget_t *pYuvWidget = (OsdYuvWidget_t *)widget;

            if (format == COLOR_FormatYUV420SemiPlanar)
                BlendYUV420ToYUV420(&pYuvWidget->imageData, &pYuvWidget->yuvRunData, &pYuvWidget->point, yBuffer, uvBuffer, width, height);
            else if (format == COLOR_FormatYCbYCr)
                BlendYUV420ToYUV422(&pYuvWidget->imageData, &pYuvWidget->point, yBuffer, width, height);
        }
    }
    pthread_mutex_unlock(&g_soft_wdg_mutex[viChn]);

    if (viChn == 0 && g_osd_blend_profiling)
    {
        gettimeofday(&end, NULL);
        end.tv_sec -= start.tv_sec;
        end.tv_usec -= start.tv_usec;
        if (end.tv_usec < 0)
        {
            end.tv_sec--;
            end.tv_usec += 1000000;
        }
        blend_total_time += end.tv_usec;
        blend_count++;
        if (blend_count % 500 == 0)
            _MI_OSD_PrintMemcpyStatus();
        if (blend_max_time < (U32)end.tv_usec)
        {
            blend_max_time = end.tv_usec;
            LOG_INFO(DBG_MODULE_OSD, "blend_max_time:%u usec\n", blend_max_time);
        }
    }
    return 0;
}

static MI_RET _MI_OSD_Hard_DrawBitmap(MI_GOP_INFO_t *pGopInfo, ImageData_t *bitmap, Rect_t *pRect, Point_t *pPoint)
{
    U8 *dstBuf;
    U16 *srcBuf;
    U32 i;
    U32 j;
    U16 Color;

    if (bitmap->pmt != COLOR_Format16bitARGB4444)
    {
        LOG_ERROR(DBG_MODULE_OSD, "Not Draw this bmp.\n");
        return MI_RET_NOT_SUPPORT;
    }
    if ((U32)pPoint->x >= pGopInfo->width || (U32)pPoint->y >= pGopInfo->height)
        return MI_RET_SUCCESS;
    if (pPoint->x + pRect->width > pGopInfo->width)
        pRect->width = pGopInfo->width - pPoint->x;
    if (pPoint->y + pRect->height > pGopInfo->height)
        pRect->height = pGopInfo->height - pPoint->y;
    LOG_DEBUG(DBG_MODULE_OSD, "src_x:%d src_y:%d src_w:%d src_h:%d\n", pRect->x, pRect->y, pRect->width, pRect->height);
    LOG_DEBUG(DBG_MODULE_OSD, "x:%d y:%d dst_addr:%p dst_w:%d dst_h:%d dst_stride:%d\n", pPoint->x, pPoint->y, pGopInfo->addr, pGopInfo->width, pGopInfo->height, pGopInfo->stride);

    dstBuf = pGopInfo->addr + pPoint->y * pGopInfo->stride + pPoint->x;
    srcBuf = (U16 *)bitmap->buffer + pRect->y * bitmap->width + pRect->x;
    for (j = 0; j < pRect->height; j++)
    {
        for (i = 0; i < pRect->width; i++)
        {
            Color = srcBuf[i];
            if (Color & 0xf)
            {
                /* the table has an entry for each RGB444 color */
                if (pGopInfo->bInvertColor)
                    dstBuf[i] = pGopInfo->clut_ptr[0];
                else
                    dstBuf[i] = pGopInfo->clut_ptr[Color >> 4];
            }
        }
        dstBuf += pGopInfo->stride;
        srcBuf += bitmap->width;
    }
    return MI_RET_SUCCESS;
}

static void _MI_OSD_Hard_DrawRect(MI_GOP_INFO_t *pGopInfo, Color_t color, Rect_t *pRect)
{
    U32 j;
    U8 dst_color;
    U16 r;
    U16 g;
    U16 b;
    U8 *dstBuf;

    LOG_DEBUG(DBG_MODULE_OSD, "rect_x:%d rect_y:%d rect_w:%d rect_h:%d\n", pRect->x, pRect->y, pRect->width, pRect->height);
    LOG_DEBUG(DBG_MODULE_OSD, "gop_w:%d gop_h:%d\n", pGopInfo->width, pGopInfo->height);
    if (color.a == 0)
        dst_color = pGopInfo->colorkey_index;
    else if (pGopInfo->bInvertColor)
        dst_color = pGopInfo->clut_ptr[0];
    else
    {
        r = color.r >> 4;
        g = color.g >> 4;
        b = color.b >> 4;
        dst_color = pGopInfo->clut_ptr[r | (g << 4) | (b << 8)];
    }
    dstBuf = pGopInfo->addr + pRect->y * pGopInfo->stride + pRect->x;
    for (j = 0; j < pRect->height; j++)
    {
        memset(dstBuf, dst_color, pRect->width);
        dstBuf += pGopInfo->stride;
    }
}

void _MI_OSD_Lock(S32 viChn, S32 lock_type)
{
    if (viChn == OSD_CHN_ALL)
    {
        pthread_mutex_lock(&g_hard_wdg_mutex_2);
        return;
    }
    if (lock_type & OSD_LOCK_SOFT)
        pthread_mutex_lock(&g_soft_wdg_mutex[viChn]);
    if (lock_type & OSD_LOCK_HARD)
        pthread_mutex_lock(&g_hard_wdg_mutex[viChn]);
}

void _MI_OSD_Unlock(S32 viChn, S32 lock_type)
{
    if (viChn == OSD_CHN_ALL)
    {
        pthread_mutex_unlock(&g_hard_wdg_mutex_2);
        return;
    }
    if (lock_type & OSD_LOCK_HARD)
        pthread_mutex_unlock(&g_hard_wdg_mutex[viChn]);
    if (lock_type & OSD_LOCK_SOFT)
        pthread_mutex_unlock(&g_soft_wdg_mutex[viChn]);
}

MI_RET MI_OSD_SetCanvasSize(S32 viChn, U32 nWidth, U32 Height)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex;

    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!_MI_OSD_CheckGopSupport(viChn))
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "not support!\n");
        return MI_RET_NOT_SUPPORT;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(viChn, &pComponent, &nPortIndex);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    _MI_OSD_Lock(viChn, OSD_LOCK_SOFT | OSD_LOCK_HARD);
    omx_err = OmxPortGOPInitCheck(pComponent, nPortIndex, g_osd_gop_stretch);
    if (omx_err == OMX_ErrorUnsupportedSetting)
    {
        _MI_OSD_Unlock(viChn, OSD_LOCK_SOFT | OSD_LOCK_HARD);
        return MI_RET_NOT_SUPPORT;
    }
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGOPInitCheck", omx_err);
        return MI_RET_FAIL;
    }
    mi_err = OmxPortSetGOPSize(pComponent, nPortIndex, nWidth, Height, g_osd_gop_stretch);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    _MI_OSD_Unlock(viChn, OSD_LOCK_SOFT | OSD_LOCK_HARD);
    return mi_err;
}

/*
 * A larger canvas needs a new GOP: it is closed here, *pResetSize is set to TRUE and the lock stays
 * taken until _MI_OSD_AfterChangeCanvasSize().
 */
MI_RET _MI_OSD_BeforeChangeCanvasSize(S32 viChn, U32 nWidth, U32 nHeight, BOOL *pResetSize)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent;
    OMX_ERRORTYPE omx_err;
    S32 nPortIndex;
    S32 lockChn = 0;
    OMX_CONFIG_GOP omxGopConfig;
    struct fb_var_screeninfo screenInfo;

    *pResetSize = FALSE;
    if (!_MI_OS_GetProp_S32("mi.osd.change.gop", 1))
        return MI_RET_SUCCESS;
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (g_osd_gop_use == 0 || g_osd_gop_use == 4)
        return MI_RET_SUCCESS;
    if (g_osd_gop_use == 2)
    {
        if (viChn != 0)
            return MI_RET_SUCCESS;
        lockChn = OSD_CHN_ALL;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(viChn, &pComponent, &nPortIndex);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);

    _MI_OSD_Lock(lockChn, OSD_LOCK_HARD);
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopInit, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    if (!omxGopConfig.bInitGOP)
    {
        _MI_OSD_Unlock(lockChn, OSD_LOCK_HARD);
        return MI_RET_SUCCESS;
    }
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hVScreenInfo = &screenInfo;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopVScreenInfo, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    if (nWidth <= screenInfo.xres && nHeight <= screenInfo.yres)
    {
        _MI_OSD_Unlock(lockChn, OSD_LOCK_HARD);
        return MI_RET_SUCCESS;
    }
    omx_err = OmxPortDeinitGOP(pComponent, nPortIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortDeinitGOP", omx_err);
        return MI_RET_FAIL;
    }
    *pResetSize = TRUE;
    return mi_err;
}

MI_RET _MI_OSD_AfterChangeCanvasSize(S32 viChn, U32 nWidth, U32 nHeight, BOOL bResetSize)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex;
    S32 lockChn = 0;
    OMX_U32 nLumThresh;
    OMX_BOOL bInvertEnable;
    FbAlphaConfig_t AlphaConfig;
    U8 colorKeyIndex;

    if (!_MI_OS_GetProp_S32("mi.osd.change.gop", 1))
        return MI_RET_SUCCESS;
    CHECK_PARAM(viChn, 0, (S32)_MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (!bResetSize || g_osd_gop_use == 0 || g_osd_gop_use == 4)
        return MI_RET_SUCCESS;
    if (g_osd_gop_use == 2)
    {
        if (viChn != 0)
            return MI_RET_SUCCESS;
        lockChn = OSD_CHN_ALL;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(viChn, &pComponent, &nPortIndex);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    LOG_INFO(DBG_MODULE_OSD, "%s %d, w = %u, h = %u\n", __func__, __LINE__, nWidth, nHeight);

    omx_err = OmxPortGetGOPAlphaConfig(pComponent, nPortIndex, &AlphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPAlphaConfig", omx_err);
        goto exit;
    }
    omx_err = OmxPortGetGOPColorKeyConfig(pComponent, nPortIndex, &colorKeyIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPColorKeyConfig", omx_err);
        goto exit;
    }
    omx_err = OmxPortGetGOPInvertColor(pComponent, nPortIndex, &nLumThresh, &bInvertEnable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPInvertColor", omx_err);
        goto exit;
    }
    omx_err = OmxPortInitGOP(pComponent, nPortIndex, nWidth, nHeight, g_osd_gop_stretch);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortInitGOP", omx_err);
        goto exit;
    }
    omx_err = OmxPortSetGOPAlphaConfig(pComponent, nPortIndex, &AlphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPAlphaConfig", omx_err);
        goto exit;
    }
    omx_err = OmxPortSetGOPColorKeyConfig(pComponent, nPortIndex, colorKeyIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPColorKeyConfig", omx_err);
        goto exit;
    }
    omx_err = OmxPortSetGOPInvertColor(pComponent, nPortIndex, nLumThresh, bInvertEnable);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortSetGOPInvertColor", omx_err);

exit:
    _MI_OSD_Unlock(lockChn, OSD_LOCK_HARD);
    return mi_err;
}

static inline void rect_union(Rect_t *r1, const Rect_t *r2)
{
    r1->x = (r1->x < r2->x) ? r1->x : r2->x;
    r1->y = (r1->y < r2->y) ? r1->y : r2->y;
    r1->height = ((r1->y + r1->height > r2->y + r2->height) ? r1->y + r1->height : r2->y + r2->height) - r1->y;
    r1->width = ((r1->x + r1->width > r2->x + r2->width) ? r1->x + r1->width : r2->x + r2->width) - r1->x;
}

MI_RET MI_OSD_UpdateCanvas(S32 viChn)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    S32 nPortIndex;
    OsdWidget_t *widget;
    struct list_head *plist;
    MI_GOP_INFO_t gopInfo;
    Rect_t max_rect = {0};
    Rect_t new_rect = {0};

    if (viChn == OSD_CHN_ALL)
    {
        if (g_osd_gop_use == 3 || g_osd_gop_use == 4)
            return MI_RET_NOT_SUPPORT;
        if (g_mask_scl == TRUE)
            return MI_RET_SUCCESS;
        plist = &g_hard_wdg_list_2;
    }
    else
    {
        if ((U32)viChn >= _MI_VI_ChnGetNum() || !_MI_VI_ChnIsEnable(viChn))
            return MI_RET_BAD_PARAMETER;
        if (!_MI_OSD_CheckGopSupport(viChn))
            return MI_RET_SUCCESS;
        plist = &g_hard_wdg_list[viChn];
    }
    LOG_DEBUG(DBG_MODULE_OSD, "%s In %d\n", __func__, viChn);
    _MI_OSD_Lock(viChn, OSD_LOCK_HARD);
    if (viChn == OSD_CHN_ALL)
    {
        mi_err = _MI_VI_GetLastComponentAndPortByChannel(0, &pComponent, &nPortIndex);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    }
    else
    {
        mi_err = _MI_VI_GetLastComponentAndPortByChannel(viChn, &pComponent, &nPortIndex);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_OSD, mi_err);
    }
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d %s %d In\n", __func__, viChn, OmxComponentGetName(pComponent), nPortIndex);
    omx_err = OmxPortGOPInitCheck(pComponent, nPortIndex, g_osd_gop_stretch);
    if (omx_err == OMX_ErrorUnsupportedSetting)
    {
        _MI_OSD_Unlock(viChn, OSD_LOCK_SOFT | OSD_LOCK_HARD);
        return MI_RET_NOT_SUPPORT;
    }
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGOPInitCheck", omx_err);
    omx_err = OmxPortGetGOPFrameInfo(pComponent, nPortIndex, &gopInfo);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPFrameInfo", omx_err);
        _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
        return MI_RET_FAIL;
    }
    memset(gopInfo.addr, gopInfo.colorkey_index, gopInfo.stride * gopInfo.height);

    list_for_each_entry(widget, plist, list)
    {
        if (!widget->visible)
            continue;
        if (widget->type == OSD_WIDGET_RECT)
        {
            struct OsdRectWidget_t *pRectWidget = (struct OsdRectWidget_t *)widget;
            Rect_t drawRect;

            new_rect = pRectWidget->rect;
            LOG_DEBUG(DBG_MODULE_OSD, "new_rect x:%d y:%d w:%d h:%d\n", new_rect.x, new_rect.y, new_rect.width, new_rect.height);
            if ((U32)new_rect.x >= gopInfo.width || (U32)new_rect.y >= gopInfo.height)
                continue;
            if (new_rect.x + new_rect.width > gopInfo.width)
                new_rect.width = gopInfo.width - new_rect.x;
            if (new_rect.y + new_rect.height > gopInfo.height)
                new_rect.height = gopInfo.height - new_rect.y;
            if (pRectWidget->bFill == TRUE)
                _MI_OSD_Hard_DrawRect(&gopInfo, pRectWidget->argbColor, &new_rect);
            else
            {
                /* top, bottom, left, right */
                drawRect = new_rect;
                drawRect.height = 1;
                _MI_OSD_Hard_DrawRect(&gopInfo, pRectWidget->argbColor, &drawRect);
                drawRect = new_rect;
                drawRect.y = new_rect.y + new_rect.height;
                drawRect.height = 1;
                if ((U32)drawRect.y < gopInfo.height)
                    _MI_OSD_Hard_DrawRect(&gopInfo, pRectWidget->argbColor, &drawRect);
                drawRect = new_rect;
                drawRect.width = 1;
                _MI_OSD_Hard_DrawRect(&gopInfo, pRectWidget->argbColor, &drawRect);
                drawRect = new_rect;
                drawRect.x = new_rect.x + new_rect.width;
                drawRect.width = 1;
                if ((U32)drawRect.x < gopInfo.width)
                    _MI_OSD_Hard_DrawRect(&gopInfo, pRectWidget->argbColor, &drawRect);
            }
        }
        else if (widget->type == OSD_WIDGET_BITMAP)
        {
            OsdBitmapWidget_t *pBitmapWidget = (OsdBitmapWidget_t *)widget;

            new_rect = pBitmapWidget->roi;
            _MI_OSD_Hard_DrawBitmap(&gopInfo, &pBitmapWidget->imageData, &new_rect, &pBitmapWidget->point);
            new_rect.x = pBitmapWidget->point.x;
            new_rect.y = pBitmapWidget->point.y;
        }
        else if (widget->type == OSD_WIDGET_TEXT)
        {
            OsdTextWidget_t *pTextWidget = (OsdTextWidget_t *)widget;

            new_rect.x = 0;
            new_rect.y = 0;
            new_rect.width = pTextWidget->imageData.width;
            new_rect.height = pTextWidget->imageData.height;
            _MI_OSD_Hard_DrawBitmap(&gopInfo, &pTextWidget->imageData, &new_rect, &pTextWidget->point);
            new_rect.x = pTextWidget->point.x;
            new_rect.y = pTextWidget->point.y;
        }
        rect_union(&max_rect, &new_rect);
    }
    LOG_DEBUG(DBG_MODULE_OSD, "max_rect x:%d y:%d w:%d h:%d\n", max_rect.x, max_rect.y, max_rect.width, max_rect.height);
    omx_err = OmxPortUpdateGOP(pComponent, nPortIndex, &gopInfo);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortUpdateGOP", omx_err);
    _MI_OSD_Unlock(viChn, OSD_LOCK_HARD);
    LOG_DEBUG(DBG_MODULE_OSD, "%s %d Out\n", __func__, viChn);
    return MI_RET_SUCCESS;
}

void Dump_Widget_info(OsdWidget_t *widget)
{
    struct OsdRectWidget_t *pRectWidget;
    OsdTextWidget_t *pTextWidget;
    OsdBitmapWidget_t *pbmpWidget;
    OsdYuvWidget_t *pYuvWidget;

    switch (widget->type)
    {
    case OSD_WIDGET_YUV:
        pYuvWidget = (OsdYuvWidget_t *)widget;
        LOG_ERROR(DBG_MODULE_OSD, "yuv widget %p vi:%d w:%d h:%d is not destroy!!!!\n", pYuvWidget, pYuvWidget->viChn, pYuvWidget->imageData.width, pYuvWidget->imageData.height);
        break;
    case OSD_WIDGET_BITMAP:
        pbmpWidget = (OsdBitmapWidget_t *)widget;
        LOG_ERROR(DBG_MODULE_OSD, "bmp widget %p vi:%d w:%d h:%d is not destroy!!!!\n", pbmpWidget, pbmpWidget->viChn, pbmpWidget->imageData.width, pbmpWidget->imageData.height);
        break;
    case OSD_WIDGET_RECT:
        pRectWidget = (struct OsdRectWidget_t *)widget;
        LOG_ERROR(DBG_MODULE_OSD, "rect widget %p vi:%d x:%d y:%d w:%d h:%d is not destroy!!!!\n", pRectWidget, pRectWidget->viChn, pRectWidget->rect.x, pRectWidget->rect.y, pRectWidget->rect.width, pRectWidget->rect.height);
        break;
    case OSD_WIDGET_TEXT:
        pTextWidget = (OsdTextWidget_t *)widget;
        LOG_ERROR(DBG_MODULE_OSD, "text widget %p vi:%d %s not destroy!!!!\n", pTextWidget, pTextWidget->viChn, (char *)pTextWidget->string);
        break;
    }
}

/* the color of the first pixel that is not clear */
void _MI_YuvGetColor(ImageData_t *pImageData, YUVColor_t *pYuvColor)
{
    U32 i;
    U32 j;
    U8 *pYbuffer = pImageData->buffer;
    U16 *pUvBuffer = (U16 *)(pImageData->buffer + pImageData->width * pImageData->height);

    for (j = 0; j < pImageData->height; j++)
    {
        for (i = 0; i < pImageData->width; i++)
        {
            if (pYbuffer[i] != 0)
            {
                pYuvColor->y = pYbuffer[i];
                pYuvColor->u = pUvBuffer[i >> 1] & 0xff;
                pYuvColor->v = pUvBuffer[i >> 1] >> 8;
                return;
            }
        }
        pYbuffer += pImageData->width;
        if (j & 1)
            pUvBuffer += pImageData->width >> 1;
    }
}

/* the search starts in the middle of the first line: only the last lines of the picture are left out */
U16 _MI_BmpGetColor(ImageData_t *pImageData)
{
    U32 i;
    U32 j;
    U16 *pbuffer = (U16 *)(pImageData->buffer + pImageData->width);

    for (j = 1; j < (U32)pImageData->height - 1; j++)
    {
        for (i = 1; i < (U32)pImageData->width - 1; i++)
        {
            if (pbuffer[i] & 0xf)
                return pbuffer[i];
        }
        pbuffer += pImageData->width;
    }
    return 0;
}

static inline void _MI_OSD_DilateProfile(struct timeval *start)
{
    struct timeval end;

    gettimeofday(&end, NULL);
    end.tv_sec -= start->tv_sec;
    end.tv_usec -= start->tv_usec;
    if (end.tv_usec < 0)
    {
        end.tv_sec--;
        end.tv_usec += 1000000;
    }
    dilate_total_time += end.tv_usec;
    dilate_count++;
    if (dilate_max_time < (U32)end.tv_usec)
    {
        dilate_max_time = end.tv_usec;
        LOG_INFO(DBG_MODULE_OSD, "dilate_max_time:%u usec\n", dilate_max_time);
    }
}

/* first marks the clear neighbours of each pixel with 1, then gives them the inverse color */
void _MI_BmpDilate(U16 *pbuffer, U32 width, U32 height, U32 stride, U16 rgbColor)
{
    U32 i;
    U32 j;
    struct timeval start;
    U16 *pRGBbuffer;
    U16 strokeColor = ~rgbColor | 0xf;
    BOOL profiling = g_osd_dilate_profiling;

    if (profiling)
        gettimeofday(&start, NULL);
    pRGBbuffer = pbuffer + stride;
    for (j = 1; j < height - 1; j++)
    {
        for (i = 1; i < width - 1; i++)
        {
            if ((pRGBbuffer[i] & 0xf) > 1)
            {
                if ((pRGBbuffer[i - stride] & 0xf) == 0)
                    pRGBbuffer[i - stride] = 1;
                if ((pRGBbuffer[i - 1] & 0xf) == 0)
                    pRGBbuffer[i - 1] = 1;
                if ((pRGBbuffer[i + stride] & 0xf) == 0)
                    pRGBbuffer[i + stride] = 1;
                if ((pRGBbuffer[i + 1] & 0xf) == 0)
                    pRGBbuffer[i + 1] = 1;
            }
        }
        pRGBbuffer += stride;
    }
    pRGBbuffer = pbuffer + stride;
    for (j = 1; j < height - 1; j++)
    {
        for (i = 1; i < width - 1; i++)
        {
            if (pRGBbuffer[i] == 1)
                pRGBbuffer[i] = strokeColor;
        }
        pRGBbuffer += stride;
    }
    if (profiling)
        _MI_OSD_DilateProfile(&start);
}

/* the same for blocks of 2 * 2 pixels: a pair of luma values is one U16 */
void _MI_YuvDilate(U8 *pYbuffer, U16 *pUvbuffer, U32 stride, U32 width, U32 height, YUVColor_t *pYuvColor)
{
    U32 i;
    U32 j;
    struct timeval start;
    U16 *pYbufferU16;
    U16 Ystroke = (255 - pYuvColor->y) | ((255 - pYuvColor->y) << 8);
    U16 UVstroke = (255 - pYuvColor->v) | ((255 - pYuvColor->u) << 8);
    BOOL profiling = g_osd_dilate_profiling;

    if (profiling)
        gettimeofday(&start, NULL);
    pYbufferU16 = (U16 *)pYbuffer + stride;
    for (j = 1; j < (height - 2) >> 1; j++)
    {
        for (i = 1; i < (width - 2) >> 1; i++)
        {
            if (pYbufferU16[i] > 1)
            {
                if (pYbufferU16[i - stride] == 0)
                    pYbufferU16[i - stride] = 1;
                if (pYbufferU16[i - 1] == 0)
                    pYbufferU16[i - 1] = 1;
                if (pYbufferU16[i + stride] == 0)
                    pYbufferU16[i + stride] = 1;
                if (pYbufferU16[i + 1] == 0)
                    pYbufferU16[i + 1] = 1;
            }
        }
        pYbufferU16 += stride;
    }
    pYbufferU16 = (U16 *)pYbuffer;
    for (j = 0; j < height >> 1; j++)
    {
        for (i = 0; i < width >> 1; i++)
        {
            if (pYbufferU16[i] == 1)
            {
                pYbufferU16[i] = Ystroke;
                pYbufferU16[i + (stride >> 1)] = Ystroke;
                pUvbuffer[i] = UVstroke;
            }
        }
        pYbufferU16 += stride;
        pUvbuffer += stride >> 1;
    }
    if (profiling)
        _MI_OSD_DilateProfile(&start);
}

/* lists the runs of pixels that are not clear: start and length of each, and the count in a line */
void _MI_YuvGenRLE(ImageData_t *pImageData, YuvRunData_t *pYuvRunData)
{
    U32 i;
    U32 j;
    U8 *srcYBuf = pImageData->buffer;
    U16 *srcUvBuf = (U16 *)(pImageData->buffer + pImageData->width * pImageData->height);
    U32 total_len;
    U32 run_size;
    U32 *run_start;
    U32 *run_len;
    U32 *run_num;
    S32 start_pos;

    if (pYuvRunData->yuv_size != pImageData->width * pImageData->height)
    {
        pYuvRunData->yuv_y_run_start = realloc(pYuvRunData->yuv_y_run_start, pImageData->width * pImageData->height * sizeof(U32));
        assert(pYuvRunData->yuv_y_run_start);
        pYuvRunData->yuv_y_run_len = realloc(pYuvRunData->yuv_y_run_len, pImageData->width * pImageData->height * sizeof(U32));
        assert(pYuvRunData->yuv_y_run_len);
        pYuvRunData->yuv_y_run_num = realloc(pYuvRunData->yuv_y_run_num, pImageData->height * sizeof(U32));
        assert(pYuvRunData->yuv_y_run_num);
    }
    run_start = pYuvRunData->yuv_y_run_start;
    run_len = pYuvRunData->yuv_y_run_len;
    run_num = pYuvRunData->yuv_y_run_num;
    total_len = 0;
    for (j = 0; j < pImageData->height; j++)
    {
        run_size = 0;
        start_pos = -1;
        for (i = 0; i < pImageData->width; i++)
        {
            if (srcYBuf[i] != 0)
            {
                if (start_pos == -1)
                    start_pos = i;
            }
            else if (start_pos != -1)
            {
                *run_start++ = start_pos;
                *run_len++ = i - start_pos;
                run_size++;
                start_pos = -1;
            }
        }
        if (start_pos != -1)
        {
            *run_start++ = start_pos;
            *run_len++ = pImageData->width - start_pos;
            run_size++;
        }
        run_num[j] = run_size;
        total_len += run_size;
        srcYBuf += pImageData->width;
    }
    LOG_DEBUG(DBG_MODULE_OSD, "run_y_size = %d width = %d height = %d\n", total_len, pImageData->width, pImageData->height);

    if (pYuvRunData->yuv_size != pImageData->width * pImageData->height)
    {
        pYuvRunData->yuv_uv_run_start = realloc(pYuvRunData->yuv_uv_run_start, pImageData->width * pImageData->height * sizeof(U32) / 2);
        assert(pYuvRunData->yuv_uv_run_start);
        pYuvRunData->yuv_uv_run_len = realloc(pYuvRunData->yuv_uv_run_len, pImageData->width * pImageData->height * sizeof(U32) / 2);
        assert(pYuvRunData->yuv_uv_run_len);
        pYuvRunData->yuv_uv_run_num = realloc(pYuvRunData->yuv_uv_run_num, pImageData->height * sizeof(U32) / 2);
        assert(pYuvRunData->yuv_uv_run_num);
    }
    run_start = pYuvRunData->yuv_uv_run_start;
    run_len = pYuvRunData->yuv_uv_run_len;
    run_num = pYuvRunData->yuv_uv_run_num;
    total_len = 0;
    for (j = 0; j < pImageData->height >> 1; j++)
    {
        run_size = 0;
        start_pos = -1;
        for (i = 0; i < pImageData->width >> 1; i++)
        {
            if (srcUvBuf[i] != 0)
            {
                if (start_pos == -1)
                    start_pos = i;
            }
            else if (start_pos != -1)
            {
                *run_start++ = start_pos;
                *run_len++ = i - start_pos;
                run_size++;
                start_pos = -1;
            }
        }
        if (start_pos != -1)
        {
            *run_start++ = start_pos;
            *run_len++ = (pImageData->width >> 1) - start_pos;
            run_size++;
        }
        run_num[j] = run_size;
        total_len += run_size;
        srcUvBuf += pImageData->width >> 1;
    }
    LOG_DEBUG(DBG_MODULE_OSD, "run_uv_size = %d\n", total_len);
    pYuvRunData->yuv_size = pImageData->width * pImageData->height;
}

static int rect_intersect(const Rect_t *r1, const Rect_t *r2, Rect_t *overlap)
{
    int r1_x2 = r1->x + r1->width - 1;
    int r1_y2 = r1->y + r1->height - 1;
    int r2_x2 = r2->x + r2->width - 1;
    int r2_y2 = r2->y + r2->height - 1;
    int x;
    int y;

    if (r2->y > r1_y2 || r1->y > r2_y2 || r2->x > r1_x2 || r1->x > r2_x2)
        return 0;
    if (overlap != NULL)
    {
        /* overlap can be r1 or r2 */
        x = (r1->x > r2->x) ? r1->x : r2->x;
        y = (r1->y > r2->y) ? r1->y : r2->y;
        overlap->x = x;
        overlap->y = y;
        overlap->width = ((r1_x2 < r2_x2) ? r1_x2 : r2_x2) - x + 1;
        overlap->height = ((r1_y2 < r2_y2) ? r1_y2 : r2_y2) - y + 1;
    }
    return -1;
}
