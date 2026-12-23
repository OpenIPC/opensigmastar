#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_VENC_INC_HAL_VENC_OPS_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_VENC_INC_HAL_VENC_OPS_H_

#include "../../../common/inc/hal_vcodec_common.h"
#include "../../../common/inc/mhve_def.h"
#include "hal_venc_ios.h"
#include <linux/types.h>

typedef enum
{
    E_VENC_SCALE_DOWN_1 = 1,
    E_VENC_SCALE_DOWN_2 = 2,
    E_VENC_SCALE_DOWN_4 = 4,
    E_VENC_SCALE_DOWN_8 = 8,
    E_VENC_SCALE_DOWN_INVALID = 255,
} E_VENC_SAD_ScaleDown;

typedef enum
{
    E_VENC_HVSD_BYPASS = 0,
    E_VENC_HVSD_BILINEAR = 1,
    E_VENC_HVSD_BICUBIC = 2,
} E_VENC_HVSD_FilterMode;

typedef enum
{
    E_VENC_HVSD_FILTER_FROM_FIXED_LUT = 0,
    E_VENC_HVSD_FILTER_FROM_SRAM = 1,
} E_VENC_HVSD_FilterSource;

typedef enum
{
    E_VENC_SCDN_AUTO = 0,
    E_VENC_SCDN_FORCE_DDA = 1,
    E_VENC_SCDN_FORCE_HVSD = 2,
    E_VENC_SCDN_SYNC_SCL = 3,
} E_VENC_SCDN_Mode;

typedef enum
{
    E_VENC_IFC_FILE_Y = 0,
    E_VENC_IFC_FILE_UV = 1,
    E_VENC_IFC_FILE_Y_HEADER = 2,
    E_VENC_IFC_FILE_UV_HEADER = 3,
    E_VENC_IFC_FILE_MAX = 4,
} E_VENC_IFC_FILE;

typedef struct
{
    uint8 u8SADEnable;
    uint8 u8CurFrmSADEn;
    uint8 u8FrmCalcSADEn;
    E_VENC_SAD_ScaleDown eHScaleDownRatio;
    E_VENC_SAD_ScaleDown eVScaleDownRatio;
    uint8 u8RightFactor;
    uint8 u8BottomFactor;
    uint8 u8RightBottomFactor;
    ST_VcodecBuffer stSadPicBaseBuf;
    ST_VcodecBuffer stSadResultBuf;
    uint32 u32MaxSadBlockCnt;
} EncSADInfo;

typedef struct
{
    uint8 u8FbcdEnable;
    uint32 u32MaxOffsetY;
    uint32 u32MaxOffsetC;
    ST_VcodecBuffer stHeaderBuf[2];
    ST_VcodecBuffer stPayloadBuf[2];
} EncFcbdInfo;

typedef struct
{
    uint16 u16DdaHsclRatio;
    uint16 u16DdaVsclRatio;
    uint16 u16DdaOutWidth;
    uint16 u16DdaOutHeight;
} EncDdaInfo;

typedef struct
{
    uint8 u8TableId;
    uint16 u16OutSize;
    uint32 u32Ratio;
    uint8 *pu8Table;
    E_VENC_HVSD_FilterMode eFilterMode;
    E_VENC_HVSD_FilterSource eFilterSource;
} EncHvsdSubInfo;

typedef struct
{
    EncHvsdSubInfo stHsdInfo;
    EncHvsdSubInfo stVsdInfo;
} EncHvsdInfo;

typedef struct
{
    E_VENC_SCDN_Mode eScdnMode;
    EncDdaInfo stDdaInfo;
    EncHvsdInfo stHvsdInfo;
    uint8 u8Avg444To420;
    uint8 u8ByPassMode;
    uint8 u8ScdnEnable;
    uint16 u16InputWidth;
    uint16 u16InputHeight;
    uint16 u16OutputWidth;
    uint16 u16OutputHeight;
    uint16 u16OutputBuffStrideY;
    uint16 u16OutputBuffStrideC;
    uint32 u32OutputBuffBaseY;
    uint32 u32OutputBuffBaseC;
} EncScdnInfo;

typedef struct
{
    EncSADInfo stSadInfo;
    EncFcbdInfo stFbcdInfo;
    EncScdnInfo stScdnInfo;
    uint8 u8UdmaRingEn;
} EncOpsPara;

int HalVencOpsCalcSADFactor(uint32 u32SclWidth, uint32 u32SclHeight, uint8 *pu8RightFactor, uint8 *pu8BottomFactor, uint8 *pu8LastFactor);

int HalVencOpsEncRegConfig(EncOpsPara *pstVencPara, VencReg_t *pstVencReg);

int HalVencOpsCmdqConfig(VencReg_t *pstVencReg);

uint32_t HalVencOpsGetIfcSize(uint32_t u32Width, uint32_t u32Height, E_VENC_IFC_FILE eIfcFile);

#endif
