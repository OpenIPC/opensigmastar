#ifndef _CHIP_COMMON_DIVP_DRV_INC_V02_DRV_DIVP_H_
#define _CHIP_COMMON_DIVP_DRV_INC_V02_DRV_DIVP_H_

#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_divp_datatype.h"

typedef enum
{
    E_DRV_DIVP_Dev0 = 0,
    E_DRV_DIVP_Dev1 = 1,
    E_DRV_DIVP_Dev2 = 2,
} DRV_DIVP_DevId_e;

typedef enum
{
    E_DRV_DIVP_ROTATE_NONE = 0,
    E_DRV_DIVP_ROTATE_90 = 1,
    E_DRV_DIVP_ROTATE_180 = 2,
    E_DRV_DIVP_ROTATE_270 = 3,
    E_DRV_DIVP_ROTATE_NUM = 4,
} DRV_DIVP_Rotate_e;

typedef enum
{
    E_DRV_DIVP_TNR_LEVEL_OFF = 0,
    E_DRV_DIVP_TNR_LEVEL_LOW = 1,
    E_DRV_DIVP_TNR_LEVEL_MIDDLE = 2,
    E_DRV_DIVP_TNR_LEVEL_HIGH = 3,
    E_DRV_DIVP_TNR_LEVEL_NUM = 4,
} DRV_DIVP_TnrLevel_e;

typedef enum
{
    E_DRV_DIVP_DI_TYPE_OFF = 0,
    E_DRV_DIVP_DI_TYPE_2D = 1,
    E_DRV_DIVP_DI_TYPE_3D = 2,
    E_DRV_DIVP_DI_TYPE_MED = 3,
    E_DRV_DIVP_DI_TYPE_3DDI = 4,
    E_DRV_DIVP_DI_TYPE_NUM = 5,
} DRV_DIVP_DiType_e;

typedef enum
{
    E_DRV_DIVP_INPUT_SRC_DRAM = 0,
    E_DRV_DIVP_INPUT_SRC_SCL = 1,
    E_DRV_DIVP_INPUT_SRC_SCL_RDMA = 2,
    E_DRV_DIVP_INPUT_SRC_SCL_VIF = 3,
    E_DRV_DIVP_INPUT_SRC_TYPE = 4,
} DRV_DIVP_InputSrc_e;

typedef enum
{
    E_DRV_DIVP_FMT_YUV422_YUYV = 0,
    E_DRV_DIVP_FMT_YUV422_YVYU = 1,
    E_DRV_DIVP_FMT_YUV422_UYVY = 2,
    E_DRV_DIVP_FMT_YUV422_VYUY = 3,
    E_DRV_DIVP_FMT_RGB565 = 4,
    E_DRV_DIVP_FMT_ARGB8888 = 5,
    E_DRV_DIVP_FMT_ABGR8888 = 6,
    E_DRV_DIVP_FMT_YUV420_SP = 7,
    E_DRV_DIVP_FMT_YUV420_SP_VU = 8,
    E_DRV_DIVP_FMT_YUV420_TILE = 9,
    E_DRV_DIVP_FMT_MAX = 10,
} DRV_DIVP_Format_e;

typedef struct
{
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16Width;
    MS_U16 u16Height;
} DRV_DIVP_Window_t;

typedef struct
{
    MS_BOOL bHMirror;
    MS_BOOL bVMirror;
} DRV_DIVP_Mirror_t;

typedef struct
{
    DRV_DIVP_Rotate_e eRotateType;
    DRV_DIVP_Window_t stCropWin;
    DRV_DIVP_Mirror_t stMirror;
    DRV_DIVP_TnrLevel_e eTnrLevel;
    DRV_DIVP_DiType_e eDiType;
    DRV_DIVP_InputSrc_e eInputSrc;
} DRV_DIVP_AttrParams_t;

typedef struct
{
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_U16 u16Pitch;
    MS_U32 u32YAddr;
    MS_U32 u32UAddr;
    MS_U32 u32VAddr;
    DRV_DIVP_Format_e eFmt;
} DRV_DIVP_PROPERTY_t;

typedef struct
{
    DRV_DIVP_DevId_e eDevId;
    MS_U8 u8ChannelId;
    MS_U16 u16MaxWidth;
    MS_U16 u16MaxHeight;
    PfnAlloc pfAlloc;
    PfnFree pfFree;
    char pCtxString[32];
    MS_BOOL bRot;
    DRV_DIVP_AttrParams_t stAttr;
    DRV_DIVP_PROPERTY_t stDiprInfo;
    DRV_DIVP_PROPERTY_t stDipwInfo;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
} DRV_DIVP_InstInfo_t;

typedef struct
{
    MS_U8 u8NumOpening;
    MS_U8 u8FinalChnId;
    MS_BOOL bInit;
    MS_BOOL bUpdateHvsp;
    MS_U16 u16ClearIsrCnt;
    DRV_DIVP_InstInfo_t *ctx[34];
} DRV_DIVP_DevInfo_t;

MS_BOOL DRV_DIVP_CheckDevId(DRV_DIVP_DevId_e eDevId);

MS_BOOL DRV_DIVP_Init(void);

MS_BOOL DRV_DIVP_DeInit(void);

MS_BOOL DRV_DIVP_CreateInstance(MS_U8 u8Id);

MS_BOOL DRV_DIVP_DestroyInstance(MS_U8 u8Id);

MS_BOOL DRV_DIVP_Process(DRV_DIVP_InstInfo_t *pDivpInst);

MS_BOOL DRV_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);

MS_BOOL DRV_DIVP_CleanFrameDoneIsr(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

#endif
