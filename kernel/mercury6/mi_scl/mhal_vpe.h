#ifndef _MHAL_VPE_H_
#define _MHAL_VPE_H_

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_common.h"
#include "mhal_vpe_common.h"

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
    E_MHAL_SCL_INPUT_DEVICE_MAX = 4,
} MHalSclInputDevice_e;

typedef enum
{
    E_MHAL_SCL_IRQ_NONE = 0,
    E_MHAL_SCL_IRQ_VSYNC = 1,
    E_MHAL_SCL_IRQ_FRAMEDONE = 2,
    E_MHAL_SCL_IRQ_FRAMEDROP = 4,
    E_MHAL_SCL_IRQ_VENCFRMST = 8,
    E_MHAL_SCL_IRQ_MATCHLINE_0 = 16,
    E_MHAL_SCL_IRQ_MATCHLINE_1 = 32,
    E_MHAL_SCL_IRQ_MATCHLINE_2 = 64,
    E_MHAL_SCL_IRQ_MATCHLINE_3 = 128,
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
    E_MHAL_VPE_WDMA_TYPE = 7,
} MHalVpeWDMAType_e;

typedef enum
{
    E_MHAL_VPE_SCL_FILTER_AUTO = 0,
    E_MHAL_VPE_SCL_FILTER_BILINEAR = 1,
    E_MHAL_VPE_SCL_FILTER_BICUBIC = 2,
    E_MHAL_VPE_SCL_FILTER_SELFDEFINED = 3,
    E_MHAL_VPE_SCL_FILTER_TYPE = 4,
} MHalVpeSclFilter_e;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo;
    MHalVpeSclMessageType_e enType;
    MS_U16 u16MessageCnt;
    MS_U16 *p16Val;
    MS_U16 *p16Msk;
} MHalVpeSclMessage_t;

typedef struct
{
    void *pCtx;
    MHalVpeIrqEnableMode_e enIrqMode;
    MHalSclInputPortMode_e enInputMode;
    MHalSclInputDevice_e enInputDevNum;
    MHalSclOutputMode_e enOutputPort;
    MHalSclOutputMode_e enMatchlinePort;
    u8 u8En;
} MHalVpeSclIrq_t;

typedef struct
{
    MHalVpeDmaPort_e enOutPort;
    MS_BOOL bMirror;
    MS_BOOL bFlip;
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
    MS_U16 u16MatchLine;
} MHalVpeSclDmaConfig_t;

typedef struct
{
    MHalVideoBufferInfo_t stBufferInfo;
    MS_BOOL bEn;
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
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalVpeSclPortSizeConfig_t;

typedef struct
{
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalVpeSclWinSize_t;

typedef struct
{
    MHalVpeSclWinSize_t stDefaultSize;
    MHalSclInputPortMode_e enInputPortMode;
    MHalSclInputDevice_e enInputDevNum;
    MS_U32 enOutmode;
} MHalVpeSclAttach_t;

unsigned char MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);

unsigned char MHalVpeSclDeInit(void);

unsigned char MHalVpeSclReset(void *pvCtx);

unsigned char MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);

unsigned char MHalVpeCreateSclInstance(void **ppvCtx);

unsigned char MHalVpeDestroySclInstance(void *pvCtx);

MS_BOOL MHalVpeSclInstanceAttach(void *pCtx, const MHalVpeSclAttach_t *pstCreateCfg);

MS_BOOL MHalVpeSclInstanceDetach(void *pCtx);

unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);

unsigned char MHalVpeSclDbgLevel(void *p);

unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);

unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);

unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);

unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);

unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);

unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);

unsigned char MHalVpeSclGetIrqNum(unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg);

unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg);

unsigned char MHalVpeSclClearIrq(unsigned int u32MhalIrqMode);

MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg);

unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);

#endif
