#ifndef _IMPL_VENC_MI_VENC_INTERNAL_H_
#define _IMPL_VENC_MI_VENC_INTERNAL_H_


typedef enum
{
    E_MI_VENC_DEV_ID_H26X = 0,
    E_MI_VENC_DEV_ID_H26X_1 = 1,
    E_MI_VENC_DEV_ID_H26X_MAX = 1,
    E_MI_VENC_DEV_ID_JPEG = 8,
    E_MI_VENC_DEV_ID_JPEG_1 = 9,
    E_MI_VENC_DEV_ID_JPEG_MAX = 9,
    E_MI_VENC_DEV_ID_MAX = 10,
} mi_venc_DevId_e;

typedef enum
{
    E_MI_VENC_DEV_H264 = 0,
    E_MI_VENC_DEV_H265 = 1,
    E_MI_VENC_DEV_JPEG = 2,
    E_MI_VENC_DEV_MAX = 3,
} mi_venc_Dev_e;

#endif
