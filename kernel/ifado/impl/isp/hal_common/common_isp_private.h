#ifndef _IMPL_ISP_HAL_COMMON_COMMON_ISP_PRIVATE_H_
#define _IMPL_ISP_HAL_COMMON_COMMON_ISP_PRIVATE_H_

#include "cam_os_wrapper.h"
#include "drv_isp.h"
#include "ifado/hal_isp.h"
#include "isp_utility.h"

typedef struct
{
    SEN_BAYER eBayerId;
    SEN_RGBIR eRgbIrId;
} IspSensorBayer_t;

typedef struct
{
    u32 uProcFrmChn;
    u64 uProcFrmFrameId;
    u64 uProcMetaInfo;
    BufHandle hProcFrmStatsBufWorkingHnd;
    BufHandle hWdr0Buf;
    BufHandle hWdr1Buf;
    IspAllStats_t _pstProcFrmAllStatsRefBuf;
    int nProcFrmMloadBufId;
    u8 bUpdateCusIQ;
    ISP_AWB_SOURCE_SELECT_e eProcFrmAwbSrcSel;
    ISP_HISTO_SOURCE_SELECT_e eProcFrmHistoSrcSel;
} CommonIspProcFrameInfo_t;

typedef struct
{
    MS_U32 u32Shutter;
    MS_U32 u32SensorGain;
    MS_U32 u32ColorTmp;
} IspFrameMetaData_t;

typedef struct
{
    MS_U64 u64FramePts;
    MS_U32 u32FenceID;
} IspFramePtsData_t;

#endif
