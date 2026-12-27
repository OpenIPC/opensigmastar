#ifndef _DRV_ISP_AI_H_
#define _DRV_ISP_AI_H_


#include "cam_os_wrapper.h"
#include "isp_sys_common.h"

typedef enum
{
    E_ISP_MARK_FRAME_NONE = 0,
    E_ISP_MARK_FRAME_FIRST = 1,
    E_ISP_MARK_FRAME_SECOND = 2,
    E_ISP_MARK_FRAME_MAX = 3,
} ISP_MarkFrame_e;

typedef struct
{
    s32 uint8AkFixed;
    s32 uint8AkShift;
    s32 uint8BkFixed;
    s32 uint8BkShift;
    s32 uint8AsFixed;
    s32 uint8AsShift;
    s32 uint8BsFixed;
    s32 uint8BsShift;
    s32 int16AkFixed;
    s32 int16AkShift;
    s32 int16BkFixed;
    s32 int16BkShift;
    s32 int16AsFixed;
    s32 int16AsShift;
    s32 int16BsFixed;
    s32 int16BsShift;
    s16 ratioS;
    s16 ratioK;
    u8 minNoiseRatio;
    u8 maxNoiseRatio;
    u16 uint16AiBnrObcR;
    u16 uint16AiBnrObcGr;
    u16 uint16AiBnrObcGb;
    u16 uint16AiBnrObcB;
} ISP_AiBnrCtrlParamInfo_t;

typedef struct
{
    u8 u8ParamNum;
    s16 s16AiBnrParam[64];
} ISP_CustomAiBnrInfo_t;

typedef enum
{
    E_ISP_AI_BNR_BUF_TYPE_NONE = 0,
    E_ISP_AI_BNR_BUF_TYPE_MULTI_FRAME = 1,
    E_ISP_AI_BNR_BUF_TYPE_REAL_RING = 2,
    E_ISP_AI_BNR_BUF_TYPE_SELF_RING = 3,
    E_ISP_AI_BNR_BUF_TYPE_FACK_RING = 4,
} ISP_AiBnrBufRingType_e;

typedef struct
{
    ISP_AiBnrBufRingType_e type;
    char *name;
    u32 size;
    void *virtAddr;
    ss_miu_addr_t miuAddr;
    u32 bufHeight;
    u32 lineSize;
    u32 frameSize;
    u32 backblockThreshold;
    int inTensor;
    int outTensor;
    int inRingChn;
    int outRingChn;
    bool share;
    u32 offsetHeight;
    u32 offsetAddr;
    u32 lastOffsetAddr;
} ISP_AiBnrBufInfo_t;

typedef struct
{
    u16 frameIndex;
    u16 chnIndex;
} ISP_AiBnrRingSegInfo_t;

typedef struct
{
    int feFrameId;
    int ipuFrameId;
    int beFrameId;
    bool skipIsrIgnore;
    bool waitIsrIgnore;
} ISP_AiBnrRingDebugInfo_t;

#endif
