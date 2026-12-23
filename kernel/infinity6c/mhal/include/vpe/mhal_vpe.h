#ifndef _MHAL_VPE_H_
#define _MHAL_VPE_H_

#include "../../chip_common/vpe/drv/pub/mhal_vpe_common.h"
#include "../common/mhal_cmdq.h"
#include "../common/mhal_common.h"
#include "mhal_vpe_common.h"
#include "mi_common_datatype.h"
#include <linux/types.h>

typedef enum
{
    E_MHAL_SCL_MESSAGE_VENC_FRAMECNT = 0,
    E_MHAL_SCL_MESSAGE_TYPE = 1,
} MHalVpeSclMessageType_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_PORT0 = 0,
    E_MHAL_SCL_OUTPUT_PORT1 = 1,
    E_MHAL_SCL_OUTPUT_PORT2 = 2,
    E_MHAL_SCL_OUTPUT_PORT3 = 3,
    E_MHAL_SCL_OUTPUT_PORT4 = 4,
    E_MHAL_SCL_OUTPUT_PORT5 = 5,
    E_MHAL_SCL_OUTPUT_PORT6 = 6,
    E_MHAL_SCL_OUTPUT_PORT7 = 7,
    E_MHAL_SCL_OUTPUT_PORT8 = 8,
    E_MHAL_SCL_OUTPUT_PORTROT = 9,
    E_MHAL_SCL_INPUT_PORT = 10,
    E_MHAL_SCL_PORT_MAX = 11,
} MHalVpeDmaPort_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_MODE_INVALID = 0,
    E_MHAL_SCL_OUTPUT_MODE_PORT0 = 1,
    E_MHAL_SCL_OUTPUT_MODE_PORT1 = 2,
    E_MHAL_SCL_OUTPUT_MODE_PORT2 = 4,
    E_MHAL_SCL_OUTPUT_MODE_PORT3 = 8,
    E_MHAL_SCL_OUTPUT_MODE_PORT4 = 16,
    E_MHAL_SCL_OUTPUT_MODE_PORT5 = 32,
    E_MHAL_SCL_OUTPUT_MODE_PORT6 = 64,
    E_MHAL_SCL_OUTPUT_MODE_PORT7 = 128,
    E_MHAL_SCL_OUTPUT_MODE_PORT8 = 256,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE = 65536,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE = 131072,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_3LEVEL_MODE = 262144,
} MHalSclOutputMode_e;

typedef enum
{
    E_MHAL_SCL_INPUT_MODE_ISP = 0,
    E_MHAL_SCL_INPUT_MODE_RDMA = 1,
    E_MHAL_SCL_INPUT_MODE_VIF = 2,
    E_MHAL_SCL_INPUT_MODE_ROT = 3,
    E_MHAL_SCL_INPUT_MODE_MAP = 4,
    E_MHAL_SCL_INPUT_MODE_PAT = 5,
    E_MHAL_SCL_INPUT_MODE_NUM = 6,
} MHalSclInputPortMode_e;

typedef enum
{
    E_MHAL_SCL_INPUT_DEVICE_0 = 0,
    E_MHAL_SCL_INPUT_DEVICE_1 = 1,
    E_MHAL_SCL_INPUT_DEVICE_2 = 2,
    E_MHAL_SCL_INPUT_DEVICE_3 = 3,
    E_MHAL_SCL_INPUT_DEVICE_4 = 4,
    E_MHAL_SCL_INPUT_DEVICE_5 = 5,
    E_MHAL_SCL_INPUT_DEVICE_MAX = 6,
} MHalSclInputDevice_e;

typedef enum
{
    E_MHAL_SCL_ENC_DEVICE_0 = 0,
    E_MHAL_SCL_ENC_DEVICE_1 = 1,
    E_MHAL_SCL_ENC_DEVICE_2 = 2,
    E_MHAL_SCL_ENC_DEVICE_3 = 3,
    E_MHAL_SCL_ENC_DEVICE_MAX = 4,
} MHalSclEncDevice_e;

typedef enum
{
    E_MHAL_SCL_IRQ_NONE = 0,
    E_MHAL_SCL_IRQ_VSYNC = 1,
    E_MHAL_SCL_IRQ_FRAMEDONE = 2,
    E_MHAL_SCL_IRQ_FRAMEDROP = 4,
    E_MHAL_SCL_IRQ_VENCFRMST = 8,
    E_MHAL_SCL_IRQ_CRC_FAIL = 16,
    E_MHAL_SCL_IRQ_MATCHLINE_0 = 32,
    E_MHAL_SCL_IRQ_MATCHLINE_1 = 64,
    E_MHAL_SCL_IRQ_MATCHLINE_2 = 128,
    E_MHAL_SCL_IRQ_MATCHLINE_3 = 256,
    E_MHAL_SCL_IRQ_MATCHLINE_4 = 512,
    E_MHAL_SCL_IRQ_MATCHLINE_5 = 1024,
    E_MHAL_SCL_IRQ_MATCHLINE_6 = 2048,
    E_MHAL_SCL_IRQ_MATCHLINE_7 = 4096,
    E_MHAL_SCL_IRQ_MATCHLINE_8 = 8192,
} MHalVpeIrqStatus_e;

typedef enum
{
    E_MHAL_SCL_IRQ_REALTIME_MODE = 1,
    E_MHAL_SCL_IRQ_FRAME_MODE = 2,
    E_MHAL_SCL_IRQ_ONLYDONEINT_MODE = 16,
    E_MHAL_SCL_IRQ_MULTIINT_MODE = 32,
} MHalVpeIrqEnableMode_e;

typedef enum
{
    E_MHAL_VPE_WAITDONE_ERR = 0,
    E_MHAL_VPE_WAITDONE_DMADONE = 1,
    E_MHAL_VPE_WAITDONE_TYPE = 2,
} MHalVpeWaitDoneType_e;

typedef enum
{
    E_MHAL_VPE_WDMA_TYPE_NORMAL = 0,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL = 1,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING = 2,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI = 3,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI = 4,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI = 5,
    E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY = 6,
    E_MHAL_VPE_WDMA_TYPE_MAP_INPLACE = 7,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING = 8,
    E_MHAL_VPE_WDMA_TYPE = 9,
} MHalVpeWDMAType_e;

typedef enum
{
    E_MHAL_VPE_SCL_FILTER_AUTO = 0,
    E_MHAL_VPE_SCL_FILTER_BILINEAR = 1,
    E_MHAL_VPE_SCL_FILTER_BICUBIC = 2,
    E_MHAL_VPE_SCL_FILTER_SELFDEFINED = 3,
    E_MHAL_VPE_SCL_FILTER_TYPE = 4,
} MHalVpeSclFilter_e;

typedef enum
{
    E_MHAL_VPE_SCL_CRC_NONE = 0,
    E_MHAL_VPE_SCL_CRC_FRM_LAST = 1,
    E_MHAL_VPE_SCL_CRC_AFTER_FRM = 2,
    E_MHAL_VPE_SCL_CRC_READ_ONLY = 3,
} MHalVpeSclCrcMode_e;

typedef enum
{
    E_MHAL_SCL_PATGEN_TYPE_STATIC = 0,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC = 1,
    E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN = 2,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN = 3,
    E_MHAL_SCL_PATGEN_TYPE = 4,
} MHalVpeSclPatgenType_t;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo;
    MHalVpeSclMessageType_e enType;
    MI_U16 u16MessageCnt;
    MI_U16 *pu16Val;
    MI_U16 *pu16Msk;
} MHalVpeSclMessage_t;

typedef struct
{
    void *pCtx;
    MHalVpeIrqEnableMode_e enIrqMode;
    MHalSclInputPortMode_e enInputMode;
    MHalSclInputDevice_e enInputDevNum;
    MHalSclOutputMode_e enOutputPort;
    MHalSclOutputMode_e enMatchlinePort;
    MI_BOOL u8En;
} MHalVpeSclIrq_t;

typedef struct
{
    MHalVpeDmaPort_e enOutPort;
    MI_BOOL bMirror;
    MI_BOOL bFlip;
} MHalVpeSclPortMirrorFlipConfig_t;

typedef struct
{
    MHalVpeDmaPort_e enPort;
    MHalVpeSclCropConfig_t stCropInfo;
} MHalVpeSclPreCropConfig_t;

typedef struct
{
    MHalVpeDmaPort_e enPort;
    MHalPixelFormat_e enFormat;
    MHalPixelCompressMode_e enCompress;
    MHalVpeWDMAType_e enWdmaType;
    MHalSclEncDevice_e enEncDevNum;
    MHalVpeSclCrcMode_e enCrc;
    MI_U16 u16MatchLine;
} MHalVpeSclDmaConfig_t;

typedef struct
{
    MHalVideoBufferInfo_t stBufferInfo;
    MI_BOOL bEn;
} MHalVpeSclOutputPortBufferConfig_t;

typedef struct
{
    MHalVpeSclOutputPortBufferConfig_t stCfg[11];
} MHalVpeSclOutputBufferConfig_t;

typedef struct
{
    MHalVpeSclFilter_e enType;
    void *pvCfg;
} MHalVpeSclFilterConfig_t;

typedef struct
{
    MHalVpeDmaPort_e enPort;
    MHalVpeSclFilterConfig_t stCfg;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_BOOL bByteWriteEn;
    MI_U16 u16HStart;
} MHalVpeSclPortSizeConfig_t;

typedef struct
{
    MI_U16 u16Width;
    MI_U16 u16Height;
} MHalVpeSclWinSize_t;

typedef struct
{
    MHalVpeSclWinSize_t stDefaultSize;
    MHalSclInputPortMode_e enInputPortMode;
    MHalSclInputDevice_e enInputDevNum;
    MI_U32 enOutmode;
} MHalVpeSclAttach_t;

typedef struct
{
    MI_BOOL bEnable;
    MHalVpeSclPatgenType_t eType;
} MHalVpeSclPatgenConfig_t;

MI_BOOL MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

MI_BOOL MHalVpeSclDeInit(void);

MI_BOOL MHalVpeSclReset(void *pvCtx);

MI_BOOL MHalVpeCreateSclInstance(void **ppvCtx);

MI_BOOL MHalVpeDestroySclInstance(void *pvCtx);

MI_BOOL MHalVpeSclInstanceAttach(void *pvCtx, const MHalVpeSclAttach_t *pstCreateCfg);

MI_BOOL MHalVpeSclInstanceDetach(void *pvCtx);

MI_BOOL MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);

MI_BOOL MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);

MI_BOOL MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);

MI_BOOL MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);

MI_BOOL MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);

MI_BOOL MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);

MI_BOOL MHalVpeSclGetIrqNum(u32 *piIrqNum, MHalVpeSclIrq_t *pCfg);

MI_BOOL MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg);

MI_BOOL MHalVpeSclClearIrq(u32 u32MhalIrqMode);

MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg);

MI_BOOL MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

MI_BOOL MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, u32 *pu32QpHistogram);

MI_BOOL MHalVpeSclPatgenConfig(void *pCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg);

#endif
