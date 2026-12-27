#ifndef _DRV_ISP_3A_H_
#define _DRV_ISP_3A_H_

struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "isp_sys_common.h"
#include "mi_isp_hw_dep_datatype.h"

#define ISP_IS_IQ_CTRL_ID(id) (((id) >= 0x1000 && (id) < 0x2000) || ((id) >= 0x2400 && (id) < 0x2e00))
#define ISP_IS_CUS3A_CTRL_ID(id) ((id) >= 0x2e00 && (id) < 0x3000)

typedef enum
{
    E_ISP_STA_TYPE_AE = 0,
    E_ISP_STA_TYPE_AWB = 1,
    E_ISP_STA_TYPE_AF = 2,
    E_ISP_STA_TYPE_HISTO0 = 3,
    E_ISP_STA_TYPE_HISTO1 = 4,
    E_ISP_STA_TYPE_AWB_SHORT = 5,
    E_ISP_STA_TYPE_HISTO0_SHORT = 6,
    E_ISP_STA_TYPE_RGBIR = 7,
    E_ISP_STA_TYPE_MAX = 8,
} ISP_StaType_e;

typedef union
{
    Cus3AEnable_t cus3aEnable;
    CusAEResult_t aeResult __attribute__((aligned(1)));
    CusAWBResult_t awbResult;
    MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e aeBlkNumType;
    CusAEHistWin_t aeHistWin;
    CusAWBSample_t awbSample;
    CusAEAWBCropSize_t aeCropSize;
    CusAEAWBCropSize_t awbCropSize;
    CusAFWin_t afWin;
    CusAFFilter_t afFilter;
    CusAFFilterSq_t afFilterSq;
    CusAFBNR_t afBnr;
    CusAFYParam_t afYParam;
    CusAFPreFilter_t afPreFilter;
    CusAFFirFilter_t afFirFilter;
    CusAFYMap_t afYMap;
    CusAFLdg_t afLdg;
    CusAFPeakMode_t afPeakMode;
    CusAFGMode_t afGMode;
    CusAESource_e aeSrc;
    CusHISTOSource_e aeHistoSrc;
    CusAWBSourceExposure_t awbSrc;
    CusAFSource_e afSrc;
    MI_ISP_AE_HW_STATISTICS_t aeSta;
    MI_ISP_AWB_HW_STATISTICS_t awbSta;
    MI_ISP_HISTO_HW_STATISTICS_t histoSta;
    CusAFStats_t afSta;
    CusAEInitParam_t aeInitParam;
    CusAEInfo_t aeStatus;
    CusAWBInfo_t awbStatus __attribute__((aligned(1)));
    CusAFWinPxCnt_t afWinPixelCnt;
    CusAFInfo_t afStatus __attribute__((aligned(1)));
    CusEarlyAwbDoneEnable_t awbEarlyDone;
    MI_ISP_ROOT_PATH_T iqfileRoot;
    CusImageResolution_t resolution;
    CusSensorI2cParam_t snrI2cParam;
    CusISPOutImage_t captureLinear;
    CusHdrRawImage_t captureRawParam;
    CusUserSnrRegInfo_t userSnrRegsInfo;
    u32 doAeCount;
} __attribute__((aligned(8))) ISP_ApiData_u;

typedef struct
{
    u16 blkNumX;
    u16 blkNumY;
    u16 validX;
    u16 validY;
    u16 validLowLuX;
    u16 validLowLuY;
    u8 accEnhanceRatio;
} ISP_Cus3aAwbWin_t;

typedef struct
{
    u16 r;
    u16 gr;
    u16 gb;
    u16 b;
} ISP_Cus3aAwbGain_t;

typedef struct
{
    u32 size;
    u32 change;
    u32 snrShutter[3];
    u32 snrGain[3];
    u32 ispGain[3];
    u32 i4BVx16384;
    u32 curYx10[2];
    u32 avgYx10[2];
    u32 targetx10;
    u32 fnx10;
    u32 debandfps;
    u16 gammaBlendRatio;
    u32 hdrRatio[2];
} ISP_Cus3aAeOutput_t;

typedef struct
{
    u32 shutterMin[3];
    u32 shutterMax[3];
    u32 gainMin[3];
    u32 gainMax[3];
} ISP_Cus3aShutterGainMinMax_t;

typedef struct
{
    u32 size;
    u32 change;
    ISP_Cus3aAwbGain_t gain;
    u16 colorTemperature;
    bool multiLsCCMUpdate;
    u16 multiLsCCM[9];
} ISP_Cus3aAwbOutput_t;

typedef struct
{
    u16 blkSizeX;
    u16 blkSizeY;
    u16 blkNumX;
    u16 blkNumY;
    u16 offsetH;
    u16 offsetV;
} ISP_Cus3aAeWin_t;

typedef struct
{
    u16 offsetX;
    u16 sizeX;
    u16 offsetY;
    u16 sizeY;
} ISP_Cus3aHistoWin_t;

typedef struct
{
    u8 accSft;
    u16 blkSizeX;
    u16 blkSizeY;
    u16 blkNumX;
    u16 blkNumY;
    u16 offsetH;
    u16 offsetV;
} ISP_Cus3aHistoAttr_t;

typedef struct
{
    u32 startX;
    u32 startY;
    u32 endX;
    u32 endY;
} ISP_Cus3aAfSubWin_t;

typedef struct
{
    u16 roiMode;
    u16 verticalBlockNum;
    ISP_Cus3aAfSubWin_t subWin[16];
} ISP_Cus3aAfWin_t;

typedef struct
{
    u32 applyIqResult;
    u32 applyFeIqResult;
    u32 applyDgainResult;
} ISP_MiscInfo_t;

typedef struct
{
    bool enable;
    u8 ratio;
} ISP_Early3aDoneInfo_t;

typedef struct
{
    struct CamOsListHead_t groupList;
    bool enable;
    int num;
    u32 type;
    u32 id;
    bool cus3aTriggerReady;
} ISP_Sync3aGroup_t;

typedef struct
{
    bool doAwbDone;
} ISP_AwbDone_t;

typedef struct
{
    u8 *pAe;
    u8 *pAwb;
    u16 *pHisto0;
    u8 *pAwbShort;
    u16 *pHisto0Short;
} ISP_Sync3AStaInfo_t;

#endif
