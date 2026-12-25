#include <pthread.h>
#include <string.h>

#include "mve_engine.h"

#define BLOB_RESULT_SIZE sizeof(MI_IVE_CcBlob_t)
#define NCC_RESULT_SIZE  sizeof(MI_IVE_NccDstMem_t)

struct ive_channel
{
    struct mve_handle *mve;
    pthread_mutex_t    call_lock;
    int                users;
};

static struct ive_channel channels[MI_IVE_HANDLE_MAX] = {
    [0 ... MI_IVE_HANDLE_MAX - 1] = {.call_lock = PTHREAD_MUTEX_INITIALIZER},
};
static pthread_mutex_t    channels_lock = PTHREAD_MUTEX_INITIALIZER;
static int                channels_ready;

static MI_S32 ive_error(MI_S32 mve_error)
{
    switch (mve_error)
    {
        case MVE_OK:
            return MI_SUCCESS;
        case MVE_ERR_NULL_HANDLE:
            return MI_IVE_ERR_INVALID_CHNID;
        case MVE_ERR_ILLEGAL_PARAM:
        case MVE_ERR_NULL_PTR:
            return MI_IVE_ERR_ILLEGAL_PARAM;
        case MVE_ERR_NOT_ALLOCATED:
            return MI_IVE_ERR_NULL_PTR;
        case MVE_ERR_NOT_SUPPORTED:
            return MI_IVE_ERR_NOT_SUPPORT;
        case MVE_ERR_TIMEOUT:
            return MI_IVE_ERR_SYS_TIMEOUT;
        case MVE_ERR_BUSY:
            return MI_IVE_ERR_BUSY;
        case MVE_ERR_NO_MEMORY:
            return MI_IVE_ERR_BUF_EMPTY;
        default:
            return MI_IVE_ERR_FAILED;
    }
}

static MI_S32 open_channel(struct ive_channel *channel)
{
    if (channel->users)
        MVE_LOG("%d calls are still running on a new handle", channel->users);
    channel->mve = MI_MVE_Init();
    return channel->mve ? MI_SUCCESS : MI_IVE_ERR_FAILED;
}

MI_IVE_HANDLE MI_IVE_Create_Handle(void)
{
    MI_IVE_HANDLE handle;

    pthread_mutex_lock(&channels_lock);
    channels_ready = 1;
    for (handle = 0; handle < MI_IVE_HANDLE_MAX; handle++)
    {
        if (!channels[handle].mve)
            break;
    }
    if (handle < MI_IVE_HANDLE_MAX && open_channel(&channels[handle]))
        handle = MI_IVE_HANDLE_MAX;
    pthread_mutex_unlock(&channels_lock);
    return handle;
}

MI_S32 MI_IVE_Create(MI_IVE_HANDLE hHandle)
{
    MI_S32 ret = MI_IVE_ERR_EXIST;

    if ((MI_U32)hHandle >= MI_IVE_HANDLE_MAX)
        return MI_IVE_ERR_INVALID_CHNID;

    pthread_mutex_lock(&channels_lock);
    channels_ready = 1;
    if (!channels[hHandle].mve)
        ret = open_channel(&channels[hHandle]);
    pthread_mutex_unlock(&channels_lock);
    return ret;
}

MI_S32 MI_IVE_Destroy(MI_IVE_HANDLE hHandle)
{
    struct ive_channel *channel;
    MI_S32              ret = MI_IVE_ERR_NOT_INIT;

    if ((MI_U32)hHandle >= MI_IVE_HANDLE_MAX)
        return MI_IVE_ERR_INVALID_CHNID;

    channel = &channels[hHandle];
    pthread_mutex_lock(&channels_lock);
    channels_ready = 1;
    if (channel->mve)
    {
        if (channel->users)
        {
            MVE_LOG("%d calls are still running on the handle", channel->users);
            ret = MI_IVE_ERR_BUSY;
        }
        else
        {
            ret = ive_error(MI_MVE_Uninit(channel->mve));
            if (!ret)
                channel->mve = NULL;
        }
    }
    pthread_mutex_unlock(&channels_lock);
    return ret;
}

static MI_S32 begin_call(MI_IVE_HANDLE handle, struct mve_handle **mve)
{
    MI_S32 ret = MI_SUCCESS;

    pthread_mutex_lock(&channels_lock);
    if (!channels_ready)
    {
        channels_ready = 1;
        ret            = MI_IVE_ERR_NOT_INIT;
    }
    else if ((MI_U32)handle >= MI_IVE_HANDLE_MAX || !channels[handle].mve)
    {
        ret = MI_IVE_ERR_INVALID_CHNID;
    }
    else
    {
        channels[handle].users++;
        *mve = channels[handle].mve;
    }
    pthread_mutex_unlock(&channels_lock);
    if (!ret)
        pthread_mutex_lock(&channels[handle].call_lock);
    return ret;
}

static MI_S32 end_call(MI_IVE_HANDLE handle, MI_S32 mve_error)
{
    pthread_mutex_unlock(&channels[handle].call_lock);
    pthread_mutex_lock(&channels_lock);
    channels[handle].users--;
    pthread_mutex_unlock(&channels_lock);
    return ive_error(mve_error);
}

static void copy_image(MI_IVE_Image_t *copy, const MI_IVE_Image_t *image)
{
    if (image)
        *copy = *image;
    else
        memset(copy, 0, sizeof(*copy));
}

static void return_owner(MI_IVE_Image_t *image, const MI_IVE_Image_t *copy)
{
#ifdef IVE_RETURN_OWNER
    if (image)
        image->u16Reserved = copy->u16Reserved;
#endif
}

MI_S32 MI_IVE_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_FilterCtrl_t *pstFltCtrl, MI_BOOL bInstant)
{
    struct mve_handle  *mve;
    MI_IVE_Image_t      src;
    MI_IVE_Image_t      dst;
    MI_IVE_FilterCtrl_t ctrl;
    MI_S32              ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstFltCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstFltCtrl;
    ret  = MI_MVE_Filter(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

static int is_csc_mode(MI_IVE_CscMode_e mode)
{
    return mode < E_MI_IVE_CSC_MODE_MAX;
}

MI_S32 MI_IVE_Csc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                  MI_IVE_CscCtrl_t *pstCscCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     dst;
    MI_IVE_CscCtrl_t   ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstCscCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);
    if (!is_csc_mode(pstCscCtrl->eMode))
        return end_call(hHandle, MVE_ERR_NOT_SUPPORTED);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstCscCtrl;
    ret  = MI_MVE_CSC(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_FilterAndCsc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl, MI_BOOL bInstant)
{
    struct mve_handle        *mve;
    MI_IVE_Image_t            src;
    MI_IVE_Image_t            dst;
    MI_IVE_FilterAndCscCtrl_t ctrl;
    MI_S32                    ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstFltCscCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);
    if (!is_csc_mode(pstFltCscCtrl->eMode))
        return end_call(hHandle, MVE_ERR_NOT_SUPPORTED);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstFltCscCtrl;
    ret  = MI_MVE_FilterAndCSC(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                    MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     dst_h;
    MI_IVE_Image_t     dst_v;
    MI_IVE_SobelCtrl_t ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstSobelCtrl
        || (!pstDstH && pstSobelCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER)
        || (!pstDstV && pstSobelCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src = *pstSrc;
    copy_image(&dst_h, pstDstH);
    copy_image(&dst_v, pstDstV);
    ctrl = *pstSobelCtrl;
    ret  = MI_MVE_Sobel(mve, &src, &dst_h, &dst_v, &ctrl, bInstant != 0);
    return_owner(pstDstH, &dst_h);
    return_owner(pstDstV, &dst_v);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                        MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant)
{
    struct mve_handle     *mve;
    MI_IVE_Image_t         src;
    MI_IVE_Image_t         dst_mag;
    MI_IVE_Image_t         dst_ang;
    MI_IVE_MagAndAngCtrl_t ctrl;
    int                    with_angle;
    MI_S32                 ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDstMag || !pstMagAndAngCtrl
        || (!pstDstAng && pstMagAndAngCtrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src     = *pstSrc;
    dst_mag = *pstDstMag;
    copy_image(&dst_ang, pstDstAng);
    ctrl       = *pstMagAndAngCtrl;
    with_angle = ctrl.eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG;
    ret        = MI_MVE_MagAndAng(mve, &src, &dst_mag, with_angle ? &dst_ang : NULL, &ctrl, bInstant != 0);
    return_owner(pstDstMag, &dst_mag);
    return_owner(pstDstAng, &dst_ang);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant)
{
    struct mve_handle  *mve;
    MI_IVE_Image_t      src;
    MI_IVE_Image_t      dst;
    MI_IVE_DilateCtrl_t ctrl;
    MI_S32              ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstDilateCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstDilateCtrl;
    ret  = MI_MVE_Dilate(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     dst;
    MI_IVE_ErodeCtrl_t ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstErodeCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstErodeCtrl;
    ret  = MI_MVE_Erode(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_ThreshCtrl_t *pstThrCtrl, MI_BOOL bInstant)
{
    struct mve_handle  *mve;
    MI_IVE_Image_t      src;
    MI_IVE_Image_t      dst;
    MI_IVE_ThreshCtrl_t ctrl;
    MI_S32              ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstThrCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstThrCtrl;
    ret  = MI_MVE_Thresh(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ret  = MI_MVE_And(mve, &src1, &src2, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_IVE_SubCtrl_t   ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst || !pstSubCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ctrl = *pstSubCtrl;
    ret  = MI_MVE_Sub(mve, &src1, &src2, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                 MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ret  = MI_MVE_Or(mve, &src1, &src2, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_IntegCtrl_t *pstIntegCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     dst;
    MI_IVE_IntegCtrl_t ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstIntegCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstIntegCtrl;
    ret  = MI_MVE_Integ(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle  *mve;
    MI_IVE_Image_t      src;
    MI_IVE_DstMemInfo_t dst;
    MI_S32              ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);
    if (pstDst->u32Size && pstDst->u32Size < 256 * sizeof(MI_U32))
        return end_call(hHandle, MVE_ERR_ILLEGAL_PARAM);

    src = *pstSrc;
    dst = *pstDst;
    ret = MI_MVE_Hist(mve, &src, &dst, bInstant != 0);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl, MI_BOOL bInstant)
{
    struct mve_handle     *mve;
    MI_IVE_Image_t         src;
    MI_IVE_Image_t         dst;
    MI_IVE_ThreshS16Ctrl_t ctrl;
    MI_S32                 ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstThrS16Ctrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstThrS16Ctrl;
    ret  = MI_MVE_Thresh_S16(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl, MI_BOOL bInstant)
{
    struct mve_handle     *mve;
    MI_IVE_Image_t         src;
    MI_IVE_Image_t         dst;
    MI_IVE_ThreshU16Ctrl_t ctrl;
    MI_S32                 ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstThrU16Ctrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstThrU16Ctrl;
    ret  = MI_MVE_Thresh_U16(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_16BitTo8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl, MI_BOOL bInstant)
{
    struct mve_handle       *mve;
    MI_IVE_Image_t           src;
    MI_IVE_Image_t           dst;
    MI_IVE_16bitTo8BitCtrl_t ctrl;
    MI_S32                   ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pst16BitTo8BitCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pst16BitTo8BitCtrl;
    ret  = MI_MVE_16BitTo8Bit(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant)
{
    struct mve_handle     *mve;
    MI_IVE_Image_t         src;
    MI_IVE_Image_t         dst;
    MI_IVE_OrdStatFilter_t ctrl;
    MI_S32                 ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstOrdStatFltCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstOrdStatFltCtrl;
    ret  = MI_MVE_OrdStatFilter(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     dst;
    MI_U8              table[MVE_MAP_SIZE];
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstMap || !pstMap->pu8VirAddr || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src = *pstSrc;
    dst = *pstDst;
    memcpy(table, pstMap->pu8VirAddr, sizeof(table));
    ret = MI_MVE_Map(mve, &src, table, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_EqualizeHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    struct mve_handle        *mve;
    MI_IVE_Image_t            src;
    MI_IVE_Image_t            dst;
    MI_IVE_EqualizeHistCtrl_t ctrl;
    MI_S32                    ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstEqualizeHistCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstEqualizeHistCtrl;
    ret  = MI_MVE_EqualizeHist(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_IVE_AddCtrl_t   ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst || !pstAddCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ctrl = *pstAddCtrl;
    ret  = MI_MVE_Add(mve, &src1, &src2, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ret  = MI_MVE_Xor(mve, &src1, &src2, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_NccDstMem_t sums = {0};
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst || !pstDst->pu8VirAddr || pstDst->u32Size != NCC_RESULT_SIZE)
        return end_call(hHandle, MVE_ERR_ILLEGAL_PARAM);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    ret  = MI_MVE_NCC(mve, &src1, &src2, &sums, bInstant != 0);
    if (!ret)
        memcpy(pstDst->pu8VirAddr, &sums, sizeof(sums));
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_DstMemInfo_t *pstBlob,
                  MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     image;
    MI_IVE_CclCtrl_t   ctrl;
    MI_IVE_CcBlob_t    blob;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcDst || !pstBlob || !pstBlob->pu8VirAddr || !pstCclCtrl || pstBlob->u32Size < BLOB_RESULT_SIZE)
        return end_call(hHandle, MVE_ERR_ILLEGAL_PARAM);

    memset(&blob, 0, sizeof(blob));
    image = *pstSrcDst;
    ctrl  = *pstCclCtrl;
    ret   = MI_MVE_CCL(mve, &image, &blob, &ctrl, bInstant != 0);
    return_owner(pstSrcDst, &image);
    if (!ret)
        memcpy(pstBlob->pu8VirAddr, &blob, sizeof(blob));
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                  MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                  MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src;
    MI_IVE_Image_t     fg;
    MI_IVE_Image_t     bg;
    MI_IVE_MemInfo_t   model;
    MI_IVE_GmmCtrl_t   ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstFg || !pstBg || !pstModel || !pstGmmCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src   = *pstSrc;
    fg    = *pstFg;
    bg    = *pstBg;
    model = *pstModel;
    ctrl  = *pstGmmCtrl;
    ret   = MI_MVE_GMM(mve, &src, &fg, &bg, &model, &ctrl, bInstant != 0);
    return_owner(pstFg, &fg);
    return_owner(pstBg, &bg);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_CannyHysEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                           MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                           MI_BOOL bInstant)
{
    struct mve_handle        *mve;
    MI_IVE_Image_t            src;
    MI_IVE_Image_t            edge;
    MI_IVE_DstMemInfo_t       stack;
    MI_IVE_CannyHysEdgeCtrl_t ctrl;
    MI_S32                    ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstEdge || !pstStack || !pstCannyHysEdgeCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src   = *pstSrc;
    edge  = *pstEdge;
    stack = *pstStack;
    ctrl  = *pstCannyHysEdgeCtrl;
    ret   = MI_MVE_CannyHysEdge(mve, &src, &edge, &stack, &ctrl, bInstant != 0);
    return_owner(pstEdge, &edge);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_CannyEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack,
                        MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     edge;
    MI_IVE_MemInfo_t   stack;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstEdge || !pstStack)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    edge  = *pstEdge;
    stack = *pstStack;
    ret   = MI_MVE_CannyEdge(mve, &edge, &stack, bInstant != 0);
    return_owner(pstEdge, &edge);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_IVE_LbpCtrrl_t  ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstDst || !pstLbpCtrl
        || (!pstSrc2 && pstLbpCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    copy_image(&src2, pstSrc2);
    dst  = *pstDst;
    ctrl = *pstLbpCtrl;
    ret  = MI_MVE_LBP(mve, &src1, &src2, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

static int norm_grad_outputs_ok(MI_IVE_NormGradOutCtrl_e mode, const MI_IVE_Image_t *hor, const MI_IVE_Image_t *ver,
                                const MI_IVE_Image_t *combined)
{
    switch (mode)
    {
        case E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR:
            return hor != NULL;
        case E_MI_IVE_NORM_GRAD_OUT_CTRL_VER:
            return ver != NULL;
        case E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE:
            return combined != NULL;
        default:
            return hor && ver;
    }
}

MI_S32 MI_IVE_NormGrad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                       MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV,
                       MI_IVE_NormGradCtrl_t *pstNormGradCtrl, MI_BOOL bInstant)
{
    struct mve_handle    *mve;
    MI_IVE_Image_t        src;
    MI_IVE_Image_t        dst_h;
    MI_IVE_Image_t        dst_v;
    MI_IVE_Image_t        dst_hv;
    MI_IVE_NormGradCtrl_t ctrl;
    MI_S32                ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstNormGradCtrl
        || !norm_grad_outputs_ok(pstNormGradCtrl->eOutCtrl, pstDstH, pstDstV, pstDstHV))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src = *pstSrc;
    copy_image(&dst_h, pstDstH);
    copy_image(&dst_v, pstDstV);
    copy_image(&dst_hv, pstDstHV);
    ctrl = *pstNormGradCtrl;
    ret  = MI_MVE_NormGrad(mve, &src, &dst_h, &dst_v, &dst_hv, &ctrl, bInstant != 0);
    return_owner(pstDstH, &dst_h);
    return_owner(pstDstV, &dst_v);
    return_owner(pstDstHV, &dst_hv);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_LkOpticalFlow(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                            MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                            MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant)
{
    struct mve_handle         *mve;
    MI_IVE_Image_t             src_pre;
    MI_IVE_Image_t             src_cur;
    MI_IVE_SrcMemInfo_t        point;
    MI_IVE_MemInfo_t           mv;
    MI_IVE_LkOpticalFlowCtrl_t ctrl;
    MI_S32                     ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcPre || !pstSrcCur || !pstPoint || !pstMv || !pstLkOptiFlowCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src_pre = *pstSrcPre;
    src_cur = *pstSrcCur;
    point   = *pstPoint;
    mv      = *pstMv;
    ctrl    = *pstLkOptiFlowCtrl;
    ret     = MI_MVE_LKOpticalFlow(mve, &src_pre, &src_cur, &point, &mv, &ctrl, bInstant != 0);
    return end_call(hHandle, ret);
}

static int sad_outputs_ok(MI_IVE_SadOutCtrl_e mode, const MI_IVE_Image_t *sad, const MI_IVE_Image_t *thresh)
{
    switch (mode)
    {
        case E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD:
        case E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD:
            return sad != NULL;
        case E_MI_IVE_SAD_OUT_CTRL_THRESH:
            return thresh != NULL;
        default:
            return sad && thresh;
    }
}

MI_S32 MI_IVE_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl,
                  MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     sad;
    MI_IVE_Image_t     thr;
    MI_IVE_SadCtrl_t   ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstSadCtrl
        || !sad_outputs_ok(pstSadCtrl->eOutCtrl, pstSad, pstThr))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    copy_image(&sad, pstSad);
    copy_image(&thr, pstThr);
    ctrl = *pstSadCtrl;
    ret  = MI_MVE_SAD(mve, &src1, &src2, &sad, &thr, &ctrl, bInstant != 0);
    return_owner(pstSad, &sad);
    return_owner(pstThr, &thr);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant)
{
    struct mve_handle   *mve;
    MI_IVE_Image_t       src;
    MI_IVE_Image_t       dst;
    MVE_IVE_ResizeCtrl_t ctrl;
    MI_S32               ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstResizeCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstResizeCtrl;
    ret  = MI_MVE_Resize(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                      MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant)
{
    struct mve_handle    *mve;
    MI_IVE_Image_t        src;
    MI_IVE_Image_t        dst;
    MVE_IVE_BernsenCtrl_t ctrl;
    MI_S32                ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDst || !pstBernsenCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src  = *pstSrc;
    dst  = *pstDst;
    ctrl = *pstBernsenCtrl;
    ret  = MI_MVE_Bernsen(mve, &src, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg,
                        MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl, MI_BOOL bInstant)
{
    struct mve_handle      *mve;
    MI_IVE_Image_t          src;
    MI_IVE_Image_t          integ;
    MI_IVE_Image_t          dst;
    MVE_IVE_AdpThreshCtrl_t ctrl;
    MI_S32                  ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstInteg || !pstDst || !pstAdpThrCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src   = *pstSrc;
    integ = *pstInteg;
    dst   = *pstDst;
    ctrl  = *pstAdpThrCtrl;
    ret   = MI_MVE_AdpThresh(mve, &src, &integ, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_LineFilterHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant)
{
    struct mve_handle          *mve;
    MI_IVE_Image_t              src_dst;
    MVE_IVE_LineFilterHorCtrl_t ctrl;
    MI_S32                      ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcDst || !pstLineFilterHorCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src_dst = *pstSrcDst;
    ctrl    = *pstLineFilterHorCtrl;
    ret     = MI_MVE_LineFilterHor(mve, &src_dst, &ctrl, bInstant != 0);
    return_owner(pstSrcDst, &src_dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_LineFilterVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant)
{
    struct mve_handle          *mve;
    MI_IVE_Image_t              src_dst;
    MVE_IVE_LineFilterVerCtrl_t ctrl;
    MI_S32                      ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcDst || !pstLineFilterVerCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src_dst = *pstSrcDst;
    ctrl    = *pstLineFilterVerCtrl;
    ret     = MI_MVE_LineFilterVer(mve, &src_dst, &ctrl, bInstant != 0);
    return_owner(pstSrcDst, &src_dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_NoiseRemoveHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant)
{
    struct mve_handle           *mve;
    MI_IVE_Image_t               src_dst;
    MVE_IVE_NoiseRemoveHorCtrl_t ctrl;
    MI_S32                       ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcDst || !pstNoiseRemoveHorCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src_dst = *pstSrcDst;
    ctrl    = *pstNoiseRemoveHorCtrl;
    ret     = MI_MVE_NoiseRemoveHor(mve, &src_dst, &ctrl, bInstant != 0);
    return_owner(pstSrcDst, &src_dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_NoiseRemoveVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant)
{
    struct mve_handle           *mve;
    MI_IVE_Image_t               src_dst;
    MVE_IVE_NoiseRemoveVerCtrl_t ctrl;
    MI_S32                       ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrcDst || !pstNoiseRemoveVerCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src_dst = *pstSrcDst;
    ctrl    = *pstNoiseRemoveVerCtrl;
    ret     = MI_MVE_NoiseRemoveVer(mve, &src_dst, &ctrl, bInstant != 0);
    return_owner(pstSrcDst, &src_dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Acc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                  MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src0;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     dst;
    MVE_IVE_AccCtrl_t  ctrl;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc0 || !pstSrc1 || !pstDst || !pstAccCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src0 = *pstSrc0;
    src1 = *pstSrc1;
    dst  = *pstDst;
    ctrl = *pstAccCtrl;
    ret  = MI_MVE_Acc(mve, &src0, &src1, &dst, &ctrl, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_BAT(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH,
                  MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_BOOL bInstant)
{
    struct mve_handle  *mve;
    MI_IVE_Image_t      src;
    MI_IVE_DstMemInfo_t dst_h;
    MI_IVE_DstMemInfo_t dst_v;
    MVE_IVE_BatCtrl_t   ctrl;
    MI_S32              ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc || !pstDstH || !pstDstV || !pstCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src   = *pstSrc;
    dst_h = *pstDstH;
    dst_v = *pstDstV;
    ctrl  = *pstCtrl;
    ret   = MI_MVE_BAT(mve, &src, &dst_h, &dst_v, &ctrl, bInstant != 0);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Matrix_Transform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                               MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2,
                               MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl,
                               MI_BOOL bInstant)
{
    struct mve_handle     *mve;
    MI_IVE_Image_t         src1;
    MI_IVE_Image_t         src2;
    MI_IVE_Image_t         src3;
    MI_IVE_Image_t         dst1;
    MI_IVE_Image_t         dst2;
    MI_IVE_Image_t         dst3;
    MI_IVE_MatrTranfCtrl_t ctrl;
    MI_S32                 ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstDst1 || !pstMatrTranfCtrl
        || ((!pstSrc2 || !pstDst2) && pstMatrTranfCtrl->enMode != E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1)
        || ((!pstSrc3 || !pstDst3) && pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3))
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    copy_image(&src2, pstSrc2);
    copy_image(&src3, pstSrc3);
    dst1 = *pstDst1;
    copy_image(&dst2, pstDst2);
    copy_image(&dst3, pstDst3);
    ctrl = *pstMatrTranfCtrl;
    ret  = MI_MVE_Matrix_Transform(mve, &src1, &src2, &src3, &dst1, &dst2, &dst3, &ctrl, bInstant != 0);
    return_owner(pstDst1, &dst1);
    return_owner(pstDst2, &dst2);
    return_owner(pstDst3, &dst3);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Image_Dot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                        MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     dst;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1 = *pstSrc1;
    src2 = *pstSrc2;
    dst  = *pstDst;
    ret  = MI_MVE_Image_Dot(mve, &src1, &src2, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                            MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    struct mve_handle *mve;
    MI_IVE_Image_t     src1;
    MI_IVE_Image_t     src2;
    MI_IVE_Image_t     alpha;
    MI_IVE_Image_t     dst;
    MI_S32             ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstAlpha || !pstDst)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1  = *pstSrc1;
    src2  = *pstSrc2;
    alpha = *pstAlpha;
    dst   = *pstDst;
    ret   = MI_MVE_AlphaBlending(mve, &src1, &src2, &alpha, &dst, bInstant != 0);
    return_owner(pstDst, &dst);
    return end_call(hHandle, ret);
}

MI_S32 MI_IVE_Shift_Detector(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                             MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant)
{
    struct mve_handle         *mve;
    MI_IVE_Image_t             src1;
    MI_IVE_Image_t             src2;
    MI_IVE_Image_t             dst_x;
    MI_IVE_Image_t             dst_y;
    MI_IVE_SHIFT_DETECT_CTRL_t ctrl;
    MI_S32                     ret;

    ret = begin_call(hHandle, &mve);
    if (ret)
        return ret;
    if (!pstSrc1 || !pstSrc2 || !pstDstX || !pstDstY || !pstCtrl)
        return end_call(hHandle, MVE_ERR_NULL_PTR);

    src1  = *pstSrc1;
    src2  = *pstSrc2;
    dst_x = *pstDstX;
    dst_y = *pstDstY;
    ctrl  = *pstCtrl;
    ret   = MI_MVE_Shift_Detector(mve, &src1, &src2, &dst_x, &dst_y, &ctrl, bInstant != 0);
    return_owner(pstDstX, &dst_x);
    return_owner(pstDstY, &dst_y);
    return end_call(hHandle, ret);
}
