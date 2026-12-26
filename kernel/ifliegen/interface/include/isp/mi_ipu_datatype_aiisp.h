#ifndef _MI_IPU_DATATYPE_AIISP_H_
#define _MI_IPU_DATATYPE_AIISP_H_

typedef struct MI_IPU_Aiisp_Callback_s MI_IPU_Aiisp_Callback_t;
typedef struct MI_IPU_TensorAddr_s MI_IPU_TensorAddr_t;

#include "mi_common_datatype.h"

struct MI_IPU_TensorAddr_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_PHY au64PhyAddr[60];
};

typedef struct MI_IPU_TensorAddr_s MI_IPU_TensorAddr_t;

typedef enum
{
    E_IPU_RXCHN_0 = 0,
    E_IPU_RXCHN_1 = 1,
    E_IPU_RXCHN_MAX = 2,
} MI_IPU_RXCHN_e;

typedef struct
{
    MI_U32 u32FrameIndex;
    MI_U32 u32RingBufferSize;
    MI_U32 u32RingBufferStartIdx;
    MI_U32 u32RingBufferStartIdxWithDiff;
    MI_U32 u32MaxLineSize;
    MI_U32 u32LineSize;
    MI_U32 u32LineNumber;
    MI_U32 u32BackPressureThreshold;
} MI_IPU_AiIspRingChnParam_t;

typedef enum
{
    E_IPU_FRAME_TYPE_NORMAL = 0,
    E_IPU_FRAME_TYPE_FIRST = 1,
    E_IPU_FRAME_TYPE_SECOND = 2,
    E_IPU_FRAME_TYPE_MAX = 3,
} MI_IPU_FRAME_TYPE_e;

typedef enum
{
    E_IPU_RINGCHN_RX0 = 0,
    E_IPU_RINGCHN_RX1 = 1,
    E_IPU_RINGCHN_TX0 = 2,
    E_IPU_RINGCHN_PRE = 3,
    E_IPU_RINGCHN_MOTION_MAP = 4,
    E_IPU_RINGCHN_FUSE_OUT = 5,
    E_IPU_RINGCHN_MOTION_MAP_OUT = 6,
    E_IPU_RINGCHN_IN_ADDR_RING0 = 3,
    E_IPU_RINGCHN_IN_ADDR_RING1 = 4,
    E_IPU_RINGCHN_OUT_ADDR_RING0 = 5,
    E_IPU_RINGCHN_OUT_ADDR_RING1 = 6,
    E_IPU_RINGCHN_NUM = 7,
} MI_IPU_RINGCHN_e;

typedef struct
{
    MI_BOOL abValid[7];
    MI_IPU_AiIspRingChnParam_t astRingChnParam[7];
} MI_IPU_AiIspRingParam_t;

typedef struct
{
    MI_BOOL bSkipped;
    MI_U32 u32RxFrameIndex;
    MI_U32 u32IpuFrameIndex;
} MI_IPU_AiIspRingSkipFrameInfo_t;

typedef struct
{
    MI_U32 u32HBlockSizeTypeNum;
    MI_U32 u32HBlockSize[5];
    MI_U32 u32HBlockNum[5];
} MI_IPU_AiIspRingDumpInfo_t;

typedef struct
{
    MI_BOOL abValid[7];
    MI_U32 u32RingBufSize[7];
    MI_U32 u32HBlock[7];
    MI_IPU_AiIspRingDumpInfo_t astDumpInfo[7];
    MI_U32 au32TensorIndex[7];
} MI_IPU_AiIspRingDesc_t;

typedef struct
{
    MI_IPU_RXCHN_e eRxChnId;
    MI_U32 u32RxPipeId;
    MI_U32 u32IpuPipeId;
    MI_U32 u32RxFrameIndex;
    MI_U32 u32IpuFrameIndex;
} MI_IPU_AiIspRingOverFlowInfo_t;

typedef struct
{
    MI_U32 u32ExtBindType;
    MI_U32 u32FeedbackType;
    MI_S32 s32SelfFeedBackIdx;
} MI_IPU_AiIspGeneralTensorInfo_t;

typedef void (*IpuOverFlowHandleFunc)(MI_IPU_AiIspRingOverFlowInfo_t *);

typedef int (*invoke_cmdq_func)(MI_U32, MI_IPU_TensorAddr_t *, MI_U32, MI_IPU_FRAME_TYPE_e, MI_BOOL, MI_IPU_AiIspRingParam_t *, void *);

typedef int (*wait_done_cmdq_func)(void *);

typedef int (*get_status_func)(void);

typedef int (*reset_func)(void);

typedef int (*get_ring_desc_func)(MI_U32, MI_IPU_AiIspRingDesc_t *);

typedef int (*ring_rx_config_func)(MI_U32, MI_U32, MI_IPU_RXCHN_e, MI_IPU_AiIspRingChnParam_t *, void *);

typedef int (*get_skip_frame_info_func)(MI_U32, MI_U32, MI_IPU_AiIspRingSkipFrameInfo_t *);

typedef int (*clear_skip_frame_info_func)(MI_U32, MI_U32);

typedef int (*force_first_frame_func)(MI_U32, MI_U32, MI_U32);

typedef int (*set_bp_bypass_func)(MI_IPU_RINGCHN_e, MI_BOOL, void *, MI_BOOL);

typedef int (*register_ov_func)(IpuOverFlowHandleFunc);

typedef int (*get_aiisp_tensor_info_func)(MI_U32, MI_IPU_AiIspGeneralTensorInfo_t *, MI_BOOL, MI_U32);

struct MI_IPU_Aiisp_Callback_s
{
    invoke_cmdq_func invoke_cmdq;
    wait_done_cmdq_func wait_done;
    get_status_func get_status;
    reset_func reset;
    get_ring_desc_func get_ring_desc;
    ring_rx_config_func rx_config;
    get_skip_frame_info_func get_skip_info;
    clear_skip_frame_info_func clear_skip_info;
    force_first_frame_func force_first_frame;
    set_bp_bypass_func bp_bypass;
    register_ov_func reg_ov_func;
    get_aiisp_tensor_info_func get_aiisp_tensor_info;
};

typedef struct MI_IPU_Aiisp_Callback_s MI_IPU_Aiisp_Callback_t;

#endif
