#ifndef __MI_VI_TYPE_H__
#define __MI_VI_TYPE_H__

#include "mi_video_type.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _ScaSrcType_e
{
    SCA_SRC_VGA,
    SCA_SRC_YPBPR,
    SCA_SRC_CVBS,
    SCA_SRC_CVBS2,
    SCA_SRC_CVBS3,
    SCA_SRC_SVIDEO,
    SCA_SRC_DTV,
    SCA_SRC_SC0_VOP,
    SCA_SRC_SC1_VOP,
    SCA_SRC_SC2_VOP,
    SCA_SRC_BT656,
    SCA_SRC_BT656_1,
    SCA_SRC_CAMERA,
    SCA_SRC_HVSP,
    SCA_SRC_NUM,
} ScaSrcType_e;

typedef struct _ViCrop_t
{
    BOOL enable;
    U32 x;
    U32 y;
    U32 w;
    U32 h;
} ViCrop_t;

typedef struct _ViDevAtrr_t
{
    ScaSrcType_e scaSrcType;
    F32 sensorFrameRate;
    ViCrop_t crop;
    S32 reserve[1];
} ViDevAtrr_t;

typedef struct _ViChnAttr_t
{
    Size_t destSize;

    PixelFormat_e pixFormat;

    ChannelMode_e mode;
    VOID *privateData;
    S32 reserve[1];
} ViChnAttr_t;

typedef S32(*bufferAvailableCallBack)(PixelFormat_e format, U8 *yBuffer, U8 *uvBuffer, U32 width, U32 height, void *userData);

#ifdef __cplusplus
}
#endif

#endif
