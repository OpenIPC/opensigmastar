/* Copyright (c) 2018-2019 Sigmastar Technology Corp.
 All rights reserved.

 Unless otherwise stipulated in writing, any and all information contained
herein regardless in any format shall remain the sole proprietary of
Sigmastar Technology Corp. and be kept in strict confidence
(Sigmastar Confidential Information) by the recipient.
Any unauthorized act including without limitation unauthorized disclosure,
copying, use, reproduction, sale, distribution, modification, disassembling,
reverse engineering and compiling of the contents of Sigmastar Confidential
Information is unlawful and strictly prohibited. Sigmastar hereby reserves the
rights to any and all damages, losses, costs and expenses resulting therefrom.
*/

#define _HAL_DISP_IF_C_

//-------------------------------------------------------------------------------------------------
//  Include Files
//-------------------------------------------------------------------------------------------------
#include "drv_disp_os.h"
#include "hal_disp_common.h"
#include "disp_debug.h"
#include "hal_disp_chip.h"
#include "hal_disp_st.h"
#include "hal_disp_scaler_e.h"
#include "hal_disp_color.h"
#include "hal_disp_mop.h"
#include "drv_disp_ctx.h"
#include "drv_disp_os.h"
#include "hal_disp_vga_timing_tbl.h"
#include "hal_disp_pq.h"
#include "hal_disp_irq.h"

//-------------------------------------------------------------------------------------------------
//  Defines & Macro
//-------------------------------------------------------------------------------------------------
#define PARSING_MOP_ROT_ANGLE(x) (\
                            x == E_HAL_DISP_ROTATE_NONE    ? "Rotate 0"   :   \
                            x == E_HAL_DISP_ROTATE_90      ? "Rotate 90"  :   \
                            x == E_HAL_DISP_ROTATE_180     ? "Rotate 180" :   \
                            x == E_HAL_DISP_ROTATE_270     ? "Rotate 270" :   \
                            "UNKNOWN")

#define HAL_DISP_COLOR_CSC_ID   (gstInterCfg.u8ColorId)
#define HAL_DISP_VIDLAYER_CNT   2
#define HAL_DISP_MOPG_PORT_CNT  16
#define HAL_DISP_MOPS_PORT_CNT  1

#define HAL_DISP_SPRINTF_STRCAT(str, _fmt, _args...) \
    do {                                   \
        char tmpstr[1024];                 \
        sprintf(tmpstr, _fmt, ## _args);   \
        strcat(str, tmpstr);               \
    }while(0)
//-------------------------------------------------------------------------------------------------
//  structure
//-------------------------------------------------------------------------------------------------
typedef struct
{
    HalDispQueryRet_e (*pGetInfoFunc) (void *, void *);
    void (*pSetFunc) (void * , void *);
    u16  u16CfgSize;
}HalDispQueryCallBackFunc_t;

typedef struct
{
    HalDispMopgGwinId_e eMopgId;
    u16 u16GwinHst;
    u16 u16GwinVst;
    u8 u8RealOrder;
    bool bIsAttred;
}HalDispMopgLineBufOrder_t;

//mopg support only one window do rotate at the same time, so record it
typedef struct
{
    bool bRotEn;
    HalDispMopgGwinId_e eMopgId;
    HalDispRotateMode_e stRotAng;
}HalDispMopgRotateRecord_t;


//-------------------------------------------------------------------------------------------------
//  Variable
//-------------------------------------------------------------------------------------------------
bool gbDispHwIfInit = 0;
HalDispQueryCallBackFunc_t gpDispCbTbl[E_HAL_DISP_QUERY_MAX];
u8 gbMopgInitNum = 0;//for InputPort
HalDispMopgLineBufOrder_t gpMopgLbOdTbl[E_HAL_DISP_MOPG_ID_NUM];//for InputPort counting mopg line buffer start
//rotate record for MOPG
HalDispMopgRotateRecord_t _gstMopgRotRec = {0,E_HAL_DISP_MOPG_ID_NUM,E_HAL_DISP_ROTATE_NONE};
//rotate use imi address
void* u32MopRotImiTotalAddr;
u32 u32Rot0ImiYaddr;
u32 u32Rot0ImiCaddr;
u32 u32Rot1ImiYaddr;
u32 u32Rot1ImiCaddr;
bool bImiInit=0;
HalDispInterConfig_t gstInterCfg = {0, 0, 1};
bool gbDacTrimRead = 0;
u16 gu16DacTrimChip[3] = {0, 0, 0};  // R, G, B as found before the first change
s16 gs16DacTrimOffset = 0;           // of the turndrv file

s16 tVideoColorCorrectionMatrix[]=
{
   0x0425,-0x0021,-0x0003,-0x0025, 0x0466,-0x0040,-0x0038, 0x0014,
   0x0423,-0x034B, 0x0196,-0x068B, 0x03C9,-0x0439, 0x0032,-0x0004,
  -0x07EE, 0x04E7, 0x07CB,-0x04C3, 0x0404, 0x023B,-0x023E, 0x01D5,
  -0x0831, 0x0100,-0x0102, 0x0101,-0x0101, 0x0000, 0x0000, 0x0000,
};

HalDispPictureNonLinearCurveConfig_t stPictureNonLinearSetting =
{
    { // Hdmi
        {0,  80, 128, 160, 200},  // Contrast
        {0,  64, 128, 192, 255},  // Brightness R
        {0,  64, 128, 192, 255},  // Brightness G
        {0,  64, 128, 192, 255},  // Brightness B
        {0,  96, 128, 160, 192},  // Color
        {0,  8,   24, 44,  63},   // Sharpness
        {30, 40, 50,  60,  70},   // Tint
        {0,  0,  0,   0,   0},    // Gain
        {0,  8,   24,  44,  63},   // Sharpness of band 2
    },


    { // Vga
        {0,  80,  128, 160, 200},  // Contrast
        {0,  64,  128, 192, 255},  // Brightness R
        {0,  64,  128, 192, 255},  // Brightness G
        {0,  64,  128, 192, 255},  // Brightness B
        {0,  96,  128, 160, 192},  // Color
        {0,  8,   24,  44,  63},   // Sharpness
        {30, 40,  50,  60,  70},   // Tint
        {0,  32,  64,  96, 127},   //GAIN
        {0,  8,   24,  44,  63},   // Sharpness of band 2
    },

    { // Lcd
        {0,  80,  128, 160, 200},  // Contrast
        {0,  64,  128, 192, 255},  // Brightness R
        {0,  64,  128, 192, 255},  // Brightness G
        {0,  64,  128, 192, 255},  // Brightness B
        {0,  96,  128, 160, 192},  // Color
        {0,  8,   24,  44,  63},   // Sharpness
        {30, 40,  50,  60,  70},   // Tint
        {20, 30,  40,  60, 100},   //GAIN
        {0,  8,   24,  44,  63},   // Sharpness of band 2
    },
};


//-------------------------------------------------------------------------------------------------
//  Local Functions
//-------------------------------------------------------------------------------------------------
HalDispPictureNonLinearCurveType_t * __HalDispIfGetNonLinearCurve(u32 u32Interface, HalDispPictureType_e enPictureType)
{
    HalDispPictureNonLinearCurveType_t *pNonLinearCruve = NULL;

    if( (u32Interface & HAL_DISP_INTF_HDMI) == HAL_DISP_INTF_HDMI)
    {
        pNonLinearCruve = &stPictureNonLinearSetting.stHdmiPictureCurve[enPictureType];
    }
    else if( (u32Interface & HAL_DISP_INTF_VGA) == HAL_DISP_INTF_VGA)
    {
        pNonLinearCruve = &stPictureNonLinearSetting.stVgaPictureCurve[enPictureType];
    }
    else if( (u32Interface & HAL_DISP_INTF_LCD) == HAL_DISP_INTF_LCD)
    {
        pNonLinearCruve = &stPictureNonLinearSetting.stLcdPictureCurve[enPictureType];
    }
    else
    {
        pNonLinearCruve = NULL;
    }
    return pNonLinearCruve;
}

u16 __HalDispIfCalculateNonLinear(HalDispPictureNonLinearCurveType_t *pNonLinearCurve, u8 u8AdjustValue)
{
    u16 u16Value,u16Y0,u16Y1,u16X0,u16X1,u16Intercept;
    u16 u16DistanceOfY, u16DistanceOfX;

    if(pNonLinearCurve == NULL)
    {
        return 0;
    }

    if (u8AdjustValue < 25)
    {
          u16Y0 = pNonLinearCurve->u16OSD_0;
          u16Y1 = pNonLinearCurve->u16OSD_25;
          u16X0 = 0;
          u16X1 = 25;
    }
    else if (u8AdjustValue < 50)
    {
          u16Y0 = pNonLinearCurve->u16OSD_25;
          u16Y1 = pNonLinearCurve->u16OSD_50;
          u16X0 = 25;
          u16X1 = 50;
    }
    else if (u8AdjustValue < 75)
    {
          u16Y0 = pNonLinearCurve->u16OSD_50;
          u16Y1 = pNonLinearCurve->u16OSD_75;
          u16X0 = 50;
          u16X1 = 75;
    }
    else
    {
          u16Y0 = pNonLinearCurve->u16OSD_75;
          u16Y1 = pNonLinearCurve->u16OSD_100;
          u16X0 = 75;
          u16X1 = 100;
    }

    if (u16Y1 > u16Y0)
    {
        u16DistanceOfY = u16Y1 - u16Y0;
        u16DistanceOfX = u16X1 - u16X0;
        u16Intercept  = u16Y0;
        u8AdjustValue  = u8AdjustValue - u16X0;
    }
    else
    {
        u16DistanceOfY = u16Y0 - u16Y1;
        u16DistanceOfX = u16X1 - u16X0;
        u16Intercept  = u16Y1;
        u8AdjustValue  = u16X1 - u8AdjustValue;
    }

 // printf("u16DistanceOfY %u\n", u16DistanceOfY);
 // printf("u16DistanceOfX %u\n", u16DistanceOfX);
 // printf("u8Intercept %bu\n", u8Intercept);
 // printf("u8AdjustValue %bu\n", u8AdjustValue);

    u16Value = ((u16)u16DistanceOfY*u8AdjustValue/(u16DistanceOfX)) + u16Intercept;
    return u16Value;
}

bool __HalDispIfPictureTransNonLinear(u32 u32Interface, HalDispCsc_t *pstCsc, u32 *pu32Sharpness, HalDispPictureConfig_t *pstPictureCfg)
{
    HalDispPictureNonLinearCurveType_t *pstNonLinearCurve = NULL;
    bool bRet = 1;

    if(pstCsc)
    {
        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_CONTRAST);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Contrast = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Contrast);
        }
        else
        {
            DISP_ERR("%s %d:: %s, Contrast NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_HUE);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Hue = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Hue);
        }
        else
        {
            DISP_ERR("%s %d:: %s Hue NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_SATURATION);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Saturation = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Saturation);
        }
        else
        {
            DISP_ERR("%s %d:: %s Saturation NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_R_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessR = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: %s Saturation NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_G_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessG = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: %s Saturation NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_B_BRIGHTNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16BrightnessB = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)pstCsc->u32Luma);
        }
        else
        {
            DISP_ERR("%s %d:: %s Saturation NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Con:%d, Bri:(%d %d %d) Hue:%d Sat:%d\n",
            __FUNCTION__, __LINE__, pstPictureCfg->u16Contrast,
            pstPictureCfg->u16BrightnessR, pstPictureCfg->u16BrightnessG, pstPictureCfg->u16BrightnessB,
            pstPictureCfg->u16Hue, pstPictureCfg->u16Saturation);
    }

    if(pu32Sharpness)
    {
        pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_SHARPNESS);
        if(pstNonLinearCurve)
        {
            pstPictureCfg->u16Sharpness = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)*pu32Sharpness);

            pstNonLinearCurve = __HalDispIfGetNonLinearCurve(u32Interface, E_HAL_DISP_PICTURE_SHARPNESS_BAND2);
            pstPictureCfg->u16SharpnessBand2 = __HalDispIfCalculateNonLinear(pstNonLinearCurve, (u8)*pu32Sharpness);
        }
        else
        {
            DISP_ERR("%s %d:: %s Sharpness NonLinearCurve NULL\n", __FUNCTION__, __LINE__, PARSING_HAL_INTERFACE(u32Interface));
            bRet = 0;
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, Sharpness:%d\n", __FUNCTION__, __LINE__, pstPictureCfg->u16Sharpness);
    }
    return bRet;
}


void __HalDispIfSetTimingTable(HalDispDeviceTiming_e eTimeType, bool bCommon)
{
#if defined(HDMITX_VGA_SUPPORTED)
    HAL_DISP_VGA_INFO *pstInfo = NULL;
    u16 i, u16TimingId;
    bool bWrite;

    switch(eTimeType)
    {
        case E_HAL_DISP_OUTPUT_1080P24:
            u16TimingId = HAL_DISP_VGA_ID_1080_24P;
            break;

        case E_HAL_DISP_OUTPUT_1080P25:
            u16TimingId = HAL_DISP_VGA_ID_1080_25P;
            break;

        case E_HAL_DISP_OUTPUT_1080P30:
            u16TimingId = HAL_DISP_VGA_ID_1080_30P;
            break;

        case E_HAL_DISP_OUTPUT_720P50:
            u16TimingId = HAL_DISP_VGA_ID_720_50P;
            break;

        case E_HAL_DISP_OUTPUT_720P60:
            u16TimingId = HAL_DISP_VGA_ID_720_60P;
            break;

        case E_HAL_DISP_OUTPUT_1080I50:
        case E_HAL_DISP_OUTPUT_1080I60:
            u16TimingId = HAL_DISP_VGA_ID_NUM;
            break;

        case E_HAL_DISP_OUTPUT_1080P50:
            u16TimingId = HAL_DISP_VGA_ID_1080_50P;
            break;

        case E_HAL_DISP_OUTPUT_1080P60:
            u16TimingId = HAL_DISP_VGA_ID_1080_60P;
            break;

        case E_HAL_DISP_OUTPUT_576P50:
            u16TimingId = HAL_DISP_VGA_ID_576_50P;
            break;

        case E_HAL_DISP_OUTPUT_480P60:
            u16TimingId = HAL_DISP_VGA_ID_480_60P;
            break;

        case E_HAL_DISP_OUTPUT_640x480_60:
        case E_HAL_DISP_OUTPUT_800x600_60:
            u16TimingId = HAL_DISP_VGA_ID_NUM;
            break;

        case E_HAL_DISP_OUTPUT_1024x768_60:
            u16TimingId = HAL_DISP_VGA_ID_1024x768_60P;
            break;

        case E_HAL_DISP_OUTPUT_1280x1024_60:
            u16TimingId = HAL_DISP_VGA_ID_1280x1024_60P;
            break;

        case E_HAL_DISP_OUTPUT_1366x768_60:
            u16TimingId = HAL_DISP_VGA_ID_1366x768_60P;
            break;

        case E_HAL_DISP_OUTPUT_1440x900_60:
            u16TimingId = HAL_DISP_VGA_ID_1440x900_60P;
            break;

        case E_HAL_DISP_OUTPUT_1280x800_60:
            u16TimingId = HAL_DISP_VGA_ID_1280x800_60P;
            break;

        case E_HAL_DISP_OUTPUT_1680x1050_60:
            u16TimingId = HAL_DISP_VGA_ID_1680x1050_60P;
            break;

        case E_HAL_DISP_OUTPUT_1920x2160_30:
            u16TimingId = HAL_DISP_VGA_ID_NUM;
            break;

        case E_HAL_DISP_OUTPUT_1600x1200_60:
            u16TimingId = HAL_DISP_VGA_ID_1600x1200_60P;
            break;

        case E_HAL_DISP_OUTPUT_3840x2160_30:
            u16TimingId = HAL_DISP_VGA_ID_3840x2160_30P;
            break;

        case E_HAL_DISP_OUTPUT_2560x1440_30:
            u16TimingId = HAL_DISP_VGA_ID_2560x1440_30P;
            break;

        case E_HAL_DISP_OUTPUT_1920x1200_60:
        case E_HAL_DISP_OUTPUT_2560x1600_60:
        case E_HAL_DISP_OUTPUT_3840x2160_60:
            u16TimingId = HAL_DISP_VGA_ID_NUM;
            break;

        default:
            u16TimingId = HAL_DISP_VGA_ID_NUM;
            break;
    }

    if(u16TimingId == HAL_DISP_VGA_ID_NUM)
    {
        DISP_ERR("%s %d, Not Support Timing, %s \n", __FUNCTION__, __LINE__, PARSING_HAL_TMING_ID(eTimeType));
    }
    else
    {
        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Time:%s, TimingTblId:%d, Common=%d\n",
            __FUNCTION__, __LINE__, PARSING_HAL_TMING_ID(eTimeType), u16TimingId, bCommon);

        for(i=0; i<HAL_DISP_VGA_TAB_NUM; i++)
        {
            pstInfo = &stHAL_DISP_VGA_TIMING_TBL[i];

            if(bCommon)
            {
                bWrite = pstInfo->enIPType == HAL_DISP_VGA_IP_COMMON ? TRUE : FALSE;
            }
            else
            {
                bWrite = TRUE;
            }

            if(bWrite)
            {
                if(pstInfo->enIPType == HAL_DISP_VGA_IP_COMMON)
                {
                    HalDispDumpRegTab(pstInfo->pData, pstInfo->u16RegNum, REG_DATA_SIZE, 0);
                }
                else
                {
                    HalDispDumpRegTab(pstInfo->pData, pstInfo->u16RegNum, HAL_DISP_VGA_ID_NUM, u16TimingId);
                }
            }
        }
    }
#endif
}

void __HalDispIfSetTgenConfig(HalDispDeviceTimingConfig_t *pstDeviceTimingCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)
    u16 u16HsyncSt, u16VsyncSt;

    u16HsyncSt = (pstDeviceTimingCfg->u16Hstart) ?
        pstDeviceTimingCfg->u16Hstart - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch :
        pstDeviceTimingCfg->u16Htotal - pstDeviceTimingCfg->u16HsyncWidth - pstDeviceTimingCfg->u16HsyncBackPorch;

    u16VsyncSt = (pstDeviceTimingCfg->u16Vstart) ?
        pstDeviceTimingCfg->u16Vstart - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch :
        pstDeviceTimingCfg->u16Vtotal - pstDeviceTimingCfg->u16VsyncWidth - pstDeviceTimingCfg->u16VsyncBackPorch;

    //u16VsyncSt -= 1 ;// patch HW

    HalDispSetTgenHtt(pstDeviceTimingCfg->u16Htotal - 1);
    HalDispSetTgenVtt(pstDeviceTimingCfg->u16Vtotal - 1);

    HalDispSetTgenHsyncSt(u16HsyncSt);
    HalDispSetTgenHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1);
    HalDispSetTgenVsyncSt(u16VsyncSt);
    HalDispSetTgenVsyncEnd(u16VsyncSt + pstDeviceTimingCfg->u16VsyncWidth - 1);


    HalDispSetTgenHfdeSt(pstDeviceTimingCfg->u16Hstart);
    HalDispSetTgenHfdeEnd(pstDeviceTimingCfg->u16Hstart + pstDeviceTimingCfg->u16Hactive - 1);
    HalDispSetTgenVfdeSt(pstDeviceTimingCfg->u16Vstart);
    HalDispSetTgenVfdeEnd(pstDeviceTimingCfg->u16Vstart + pstDeviceTimingCfg->u16Vactive - 1);

    //TgenDac
    HalDispSetTgenDacHsyncSt(u16HsyncSt);
    HalDispSetTgenDacHsyncEnd(u16HsyncSt + pstDeviceTimingCfg->u16HsyncWidth - 1);
    HalDispSetTgenDacHdeSt(pstDeviceTimingCfg->u16Hstart);
    HalDispSetTgenDacHdeEnd(pstDeviceTimingCfg->u16Hstart + pstDeviceTimingCfg->u16Hactive - 1);
    HalDispSetTgenDacVdeSt(pstDeviceTimingCfg->u16Vstart);
    HalDispSetTgenDacVdeEnd(pstDeviceTimingCfg->u16Vstart + pstDeviceTimingCfg->u16Vactive - 1);


    HalDispSetTgenHdeSt(pstDeviceTimingCfg->u16Hstart);
    HalDispSetTgenHdeEnd(pstDeviceTimingCfg->u16Hstart + pstDeviceTimingCfg->u16Hactive - 1);
    HalDispSetTgenVdeSt(pstDeviceTimingCfg->u16Vstart);
    HalDispSetTgenVdeEnd(pstDeviceTimingCfg->u16Vstart + pstDeviceTimingCfg->u16Vactive - 1);
#endif
}

// Outputs wider than 1920: the display runs at half the width, the HDMI side doubles the pixels
void __HalDispIfRefineTiming(HalDispDeviceTiming_e eTimeType)
{
    if(eTimeType == E_HAL_DISP_OUTPUT_2560x1440_30 || eTimeType == E_HAL_DISP_OUTPUT_3840x2160_30)
    {
        HalDispSetTgenHtt((HalDispGetTgenHtt() + 1) / 2);
        HalDispSetTgenHsyncSt(HalDispGetTgenHsyncSt() / 2);
        HalDispSetTgenHsyncEnd((HalDispGetTgenHsyncEnd() + 1) / 2);
        HalDispSetTgenHfdeSt(HalDispGetTgenHfdeSt() / 2);
        HalDispSetTgenHfdeEnd((HalDispGetTgenHfdeEnd() + 1) / 2);
        HalDispSetTgenHdeSt(HalDispGetTgenHdeSt() / 2);
        HalDispSetTgenHdeEnd((HalDispGetTgenHdeEnd() + 1) / 2);
        HalDispSetHdmiToOdclkRate(1);
    }
    else
    {
        HalDispSetHdmiToOdclkRate(0);
    }
}

// The matrix of the PQ file, BT.709 when no file brought one
void __HalDispIfSelectPqMatrix(u8 u8Id)
{
    HalDispPqHwContext_t *pstPqHwCtx = NULL;

    HalDispPqGetHwCtx(&pstPqHwCtx);

    if(HalDispPqCheckHwCtxFlag(E_HAL_DISP_PQ_FLAG_COLORMATRIX))
    {
        HalDispColorSeletYuvToRgbMatrix(u8Id, E_DISP_COLOR_YUV_2_RGB_MATRIX_USER, &pstPqHwCtx->stColorMatrixCfg.as16Coef[0][0]);
    }
    else
    {
        HalDispColorSeletYuvToRgbMatrix(u8Id, E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL);
    }
}

// What the output runs with in every timing of the tables: totals, pixel clock synthesizer and divider
typedef struct
{
    u16 u16Htt;
    u16 u16Vtt;
    u32 u32Synth;
    u8  u8Div;
}HalDispTimingInfo_t;

const HalDispTimingInfo_t gstTimingInfo[E_HAL_DISP_OUTPUT_MAX] =
{
    [E_HAL_DISP_OUTPUT_1080P24]      = {2750, 1125, 0x2E8BA2, 0x12},
    [E_HAL_DISP_OUTPUT_1080P25]      = {2640, 1125, 0x2E8BA2, 0x12},
    [E_HAL_DISP_OUTPUT_1080P30]      = {2200, 1125, 0x2E8BA2, 0x12},
    [E_HAL_DISP_OUTPUT_720P50]       = {1980,  750, 0x2E8BA2, 0x12},
    [E_HAL_DISP_OUTPUT_720P60]       = {1650,  750, 0x2E8BA2, 0x12},
    [E_HAL_DISP_OUTPUT_1080P50]      = {2640, 1125, 0x2E8BA2, 0x11},
    [E_HAL_DISP_OUTPUT_1080P60]      = {2200, 1125, 0x2E8BA2, 0x11},
    [E_HAL_DISP_OUTPUT_576P50]       = { 864,  625, 0x400000, 0x13},
    [E_HAL_DISP_OUTPUT_480P60]       = { 858,  525, 0x3FEFA1, 0x13},
    [E_HAL_DISP_OUTPUT_1024x768_60]  = {1344,  806, 0x352C31, 0x12},
    [E_HAL_DISP_OUTPUT_1280x1024_60] = {1680, 1066, 0x2002B1, 0x12},
    [E_HAL_DISP_OUTPUT_1366x768_60]  = {1792,  798, 0x28476E, 0x12},
    [E_HAL_DISP_OUTPUT_1440x900_60]  = {1904,  934, 0x2063CB, 0x12},
    [E_HAL_DISP_OUTPUT_1280x800_60]  = {1680,  831, 0x294225, 0x12},
    [E_HAL_DISP_OUTPUT_1600x1200_60] = {2160, 1250, 0x2AAAAA, 0x11},
    [E_HAL_DISP_OUTPUT_3840x2160_30] = {2200, 2250, 0x2E8BA2, 0x10},
};

bool __HalDispIfIsTimingRunning(HalDispDeviceTiming_e eTimeType)
{
    const HalDispTimingInfo_t *pstInfo;

    if(eTimeType >= E_HAL_DISP_OUTPUT_MAX)
    {
        return FALSE;
    }

    pstInfo = &gstTimingInfo[eTimeType];
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Cur(%d %d %lx %d), Set(%d %d %lx %d)\n", __FUNCTION__, __LINE__,
        HalDispGetTgenHtt() + 1, HalDispGetTgenVtt() + 1, HalDispGetSynthSet(), HalDispGetSynthDiv(),
        pstInfo->u16Htt, pstInfo->u16Vtt, pstInfo->u32Synth, pstInfo->u8Div);

    return pstInfo->u16Htt == HalDispGetTgenHtt() + 1 &&
           pstInfo->u16Vtt == HalDispGetTgenVtt() + 1 &&
           pstInfo->u32Synth == HalDispGetSynthSet() &&
           pstInfo->u8Div == HalDispGetSynthDiv();
}

void __HalDispIfReadDacTrim(void)
{
    if(!gbDacTrimRead)
    {
        HalDispGetDacTriming(&gu16DacTrimChip[0], &gu16DacTrimChip[1], &gu16DacTrimChip[2]);
        gbDacTrimRead = 1;
    }
}

// The trim of a channel is a signed number: bit 6 set is ~value, 0x40 = -1 ... 0x7F = -64
void __HalDispIfSetDacTrim(s16 s16Offset)
{
    u16 u16Trim[3];
    s16 s16Val;
    u8 i;

    __HalDispIfReadDacTrim();

    for(i=0; i<3; i++)
    {
        s16Val = gu16DacTrimChip[i] & 0x003F;
        if(gu16DacTrimChip[i] & 0x0040)
        {
            s16Val = ~s16Val;
        }

        s16Val += s16Offset;
        s16Val = (s16Val > 63) ? 63 : (s16Val < -64) ? -64 : s16Val;
        u16Trim[i] = (s16Val < 0) ? ((~s16Val & 0x003F) | 0x0040) : s16Val;
    }

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, ChipTrim(%x %x %x), Offset:%d, Trim(%x %x %x)\n", __FUNCTION__, __LINE__,
        gu16DacTrimChip[0], gu16DacTrimChip[1], gu16DacTrimChip[2], s16Offset, u16Trim[0], u16Trim[1], u16Trim[2]);

    HalDispSetDacTrimming(u16Trim[0], u16Trim[1], u16Trim[2]);
}

void __HalDispIfSetCscConfig(HalDispCscmatrix_e eCscMatrix, HalDispPictureConfig_t *pstPictureCfg)
{
    if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS)
    {
        HalDispColorSeletYuvToRgbMatrix(HAL_DISP_COLOR_CSC_ID, E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS, NULL);
    }
    else if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC)
    {
        HalDispColorSeletYuvToRgbMatrix(HAL_DISP_COLOR_CSC_ID, E_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV, NULL);
    }
    else if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC)
    {
        HalDispColorSeletYuvToRgbMatrix(HAL_DISP_COLOR_CSC_ID, E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV, NULL);
    }
    else if(eCscMatrix == E_HAL_DISP_CSC_MATRIX_USER)
    {
        __HalDispIfSelectPqMatrix(HAL_DISP_COLOR_CSC_ID);
    }

    HalDispColorAdjustHCS(HAL_DISP_COLOR_CSC_ID, pstPictureCfg->u16Hue, pstPictureCfg->u16Saturation, pstPictureCfg->u16Contrast);
    HalDispColorAdjustBrightness(HAL_DISP_COLOR_CSC_ID, pstPictureCfg->u16BrightnessR, pstPictureCfg->u16BrightnessG, pstPictureCfg->u16BrightnessB);
}

HalDispTimeZoneType_e __HalDispIfGetTimeZoneType(DrvDispCtxDeviceContain_t *pstDeviceContain)
{
    HalDispIrqTimeZoneStatus_t stTimeZoneStatus;
    HalDispTimeZoneType_e enTimeZoneType = E_HAL_DISP_TIMEZONE_NONE;
    HalDispDeviceTimingConfig_t *pstTimeCfg = &pstDeviceContain->stDevTimingCfg;
    u64 u64TimeDiff = 0, u64PeriodTime = 0;

    HalDispIrqIoCtl(E_HAL_DISP_IRQ_IOCTL_INTERNAL_GET_STATUS,
        E_HAL_DISP_IRQ_TYPE_INTERNAL_VSYNC_POSITIVE | E_HAL_DISP_IRQ_TYPE_INTERNAL_VDE_POSITIVE | E_HAL_DISP_IRQ_TYPE_INTERNAL_VDE_NEGATIVE,
        (void *)&stTimeZoneStatus);

    if(stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_INTERNAL_VSYNC_POSITIVE)
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp() - stTimeZoneStatus.u64TimeStamp[0];
        u64PeriodTime = pstTimeCfg->u32VBackPorchPeriod;
        enTimeZoneType = E_HAL_DISP_TIMEZONE_BACKPORCH;
    }
    else if((stTimeZoneStatus.u32IrqFlags & ~E_HAL_DISP_IRQ_TYPE_INTERNAL_VSYNC_POSITIVE) == E_HAL_DISP_IRQ_TYPE_INTERNAL_VDE_POSITIVE)
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp() - stTimeZoneStatus.u64TimeStamp[2];
        u64PeriodTime = pstTimeCfg->u32VActivePeriod;
        enTimeZoneType = (u64TimeDiff > u64PeriodTime) ? E_HAL_DISP_TIMEZONE_FRONTPORCH : E_HAL_DISP_TIMEZONE_ACTIVE;
    }
    else if(stTimeZoneStatus.u32IrqFlags == E_HAL_DISP_IRQ_TYPE_INTERNAL_VDE_NEGATIVE)
    {
        u64TimeDiff = DrvDispOsGetSystemTimeStamp() - stTimeZoneStatus.u64TimeStamp[3];
        u64PeriodTime = pstTimeCfg->u32VFrontPorchPeriod;
        enTimeZoneType = E_HAL_DISP_TIMEZONE_FRONTPORCH;
    }

    DISP_DBG(DISP_DBG_LEVEL_IRQ_INTERNAL, "%s %d, IrqFlag=%lx Zone:%-12s T(%5lld, %5lld), (%10lld %10lld %10lld)\n",
        __FUNCTION__, __LINE__, stTimeZoneStatus.u32IrqFlags, PARSING_HAL_TIMEZONE(enTimeZoneType),
        u64PeriodTime, u64TimeDiff,
        stTimeZoneStatus.u64TimeStamp[0], stTimeZoneStatus.u64TimeStamp[2], stTimeZoneStatus.u64TimeStamp[3]);

    return enTimeZoneType;
}

void __HalDispIfUpdatePqConfig(DrvDispOsTextConfig_t *pstTxtCfg, HalDispPqHwContext_t *pstPqCfg, HalDispPqFlag_e enPqType)
{
    DrvDispOsTextItemConfig_t *pstTxtItem;
    u32 i;
    u16 u16Value;
    u8 *pu8Digits;
    HalDispPqBwExtensionConfig_t *pstBwCfg = &pstPqCfg->stBwExtCfg;
    HalDispPqDlcDcrConfig_t *pstDlcDcrCfg = &pstPqCfg->stDlcDcrCfg;
    HalDispPqLpfConfig_t *pstLpfCfg = &pstPqCfg->stLpfCfg;
    HalDispPqHCoringConfig_t *pstHCoringCfg = &pstPqCfg->stHCoringCfg;
    HalDispPqPeakingConfig_t *pstPeakingCfg = &pstPqCfg->stPeakingCfg;
    HalDispPqFccConfig_t *pstFccCfg = &pstPqCfg->stFccCfg;
    HalDispPqGammaConfig_t *pstGammaCfg = &pstPqCfg->stGammaCfg;
    HalDispPq3x3MatrixConfig_t *pst3x3MatrixCfg = &pstPqCfg->st3x3MatrixCfg;
    HalDispPqPictureConfig_t *pstPictureCfg = &pstPqCfg->stPictureCfg;
    HalDispPqColorMatrixConfig_t *pstColorMatrixCfg = &pstPqCfg->stColorMatrixCfg;

    for(i=0; i<pstTxtCfg->u32Size; i++)
    {
        pstTxtItem = &pstTxtCfg->pstItem[i];

        pu8Digits = pstTxtItem->pu8Value;
        if(pu8Digits[0] == '-')
        {
            pu8Digits++;
        }

        if(pu8Digits[0]=='0' && pu8Digits[1]=='x')
        {
            DrvDispOsStrToL(&pu8Digits[2], 16, &u16Value);
        }
        else
        {
            DrvDispOsStrToL(pu8Digits, 10, &u16Value);
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_COLORMATRIX)
        {
            // colormatrix_00 ... colormatrix_22
            u8 *pu8Name = pstTxtItem->pu8Name;

            pstColorMatrixCfg->bUpdate = 1;
            if(strncmp((char *)pu8Name, "colormatrix_", 12) == 0 &&
               pu8Name[12] >= '0' && pu8Name[12] <= '2' && pu8Name[13] >= '0' && pu8Name[13] <= '2' && pu8Name[14] == '\0')
            {
                pstColorMatrixCfg->as16Coef[pu8Name[12] - '0'][pu8Name[13] - '0'] =
                    (pstTxtItem->pu8Value[0] == '-') ? -(s16)u16Value : (s16)u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_BW)
        {
            pstBwCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "bw2sbri") == 0)
            {
                pstBwCfg->u8Bw2sbri = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "ble_en") == 0)
            {
                 pstBwCfg->u8BleEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "black_start") == 0)
            {
                 pstBwCfg->u8BlackStart = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "black_slop") == 0)
            {
                 pstBwCfg->u8BlackSlop = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "wle_en") == 0)
            {
                 pstBwCfg->u8WleEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "white_start") == 0)
            {
                 pstBwCfg->u8WhiteStart = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "white_slop") == 0)
            {
                 pstBwCfg->u8WhiteSlop = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_LPF)
        {
            pstLpfCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "LpfY") == 0)
            {
                 pstLpfCfg->u8LpfY = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "LpfC") == 0)
            {
                 pstLpfCfg->u8LpfC = u16Value;
            }
        }


        if(enPqType & E_HAL_DISP_PQ_FLAG_DLC_DCR)
        {
            pstDlcDcrCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dcr_En") == 0)
            {
                 pstDlcDcrCfg->u16DcrEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dcr_Offset") == 0)
            {
                 pstDlcDcrCfg->u16DcrOffset= u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_Hact") == 0)
            {
                 pstDlcDcrCfg->u16Hactive = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_Vact") == 0)
            {
                 pstDlcDcrCfg->u16Vactive = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_Hblank") == 0)
            {
                 pstDlcDcrCfg->u16Hblank = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_PwmDuty") == 0)
            {
                 pstDlcDcrCfg->u16PwmDuty = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_PwmPeriod") == 0)
            {
                 pstDlcDcrCfg->u16PwmPeriod = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_En") == 0)
            {
                 pstDlcDcrCfg->u16DlcEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_Gain") == 0)
            {
                 pstDlcDcrCfg->u16DlcGain = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_Offset") == 0)
            {
                 pstDlcDcrCfg->u16DlcOffset = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_YGain") == 0)
            {
                 pstDlcDcrCfg->u16YGain = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "Dlc_YGainOffset") == 0)
            {
                 pstDlcDcrCfg->u16YGainOffset = u16Value;
            }
        }


        if(enPqType & E_HAL_DISP_PQ_FLAG_HCORING)
        {
            pstHCoringCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "y_band1_h_coring_en") == 0)
            {
                 pstHCoringCfg->u8YBand1HCoringEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "y_band2_h_coring_en") == 0)
            {
                 pstHCoringCfg->u8YBand2HCoringEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "h_coring_y_dither_en") == 0)
            {
                 pstHCoringCfg->u8HCoringYDither_En = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "y_table_step") == 0)
            {
                 pstHCoringCfg->u8YTableStep= u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "c_band1_h_coring_en") == 0)
            {
                 pstHCoringCfg->u8CBand1HCoringEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "c_band2_h_coring_en") == 0)
            {
                 pstHCoringCfg->u8CBand2HCoringEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "h_coring_c_dither_en") == 0)
            {
                 pstHCoringCfg->u8HCoringCDither_En = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "c_table_step") == 0)
            {
                 pstHCoringCfg->u8CTableStep= u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "pc_mode") == 0)
            {
                 pstHCoringCfg->u8PcMode= u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "high_pass_en") == 0)
            {
                 pstHCoringCfg->u8HighPassEn= u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_table0") == 0)
            {
                 pstHCoringCfg->u8CoringTable0 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_table1") == 0)
            {
                 pstHCoringCfg->u8CoringTable1 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_table2") == 0)
            {
                 pstHCoringCfg->u8CoringTable2 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_table3") == 0)
            {
                 pstHCoringCfg->u8CoringTable3 = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_PEAKING)
        {
            pstPeakingCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "peak_en") == 0)
            {
                pstPeakingCfg->u8PeakingEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "lti_en") == 0)
            {
                pstPeakingCfg->u8LtiEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "lti_median_filter_on") == 0)
            {
                pstPeakingCfg->u8LtiMediaFilterOn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cit_en") == 0)
            {
                pstPeakingCfg->u8CtiEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cti_median_filter_on") == 0)
            {
                pstPeakingCfg->u8CtiMediaFilterOn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "diff_adap_en") == 0)
            {
                pstPeakingCfg->u8DiffAdapEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band1_coef") == 0)
            {
                pstPeakingCfg->u8Band1Coef = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band1_step") == 0)
            {
                pstPeakingCfg->u8Band1Step = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "bnad2_coef") == 0)
            {
                pstPeakingCfg->u8Band2Coef = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band2_step") == 0)
            {
                pstPeakingCfg->u8Band2Step = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "lti_coef") == 0)
            {
                pstPeakingCfg->u8LtiCoef = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "lti_step") == 0)
            {
                pstPeakingCfg->u8LtiStep = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "peaking_term1_sel") == 0)
            {
                pstPeakingCfg->u8PeakingTerm1Sel = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "peaking_term2_sel") == 0)
            {
                pstPeakingCfg->u8PeakingTerm2Sel = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "peaking_term3_sel") == 0)
            {
                pstPeakingCfg->u8PeakingTerm3Sel = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "peaking_term4_sel") == 0)
            {
                pstPeakingCfg->u8PeakingTerm4Sel = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_th1") == 0)
            {
                pstPeakingCfg->u8CoringTh1 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "coring_th2") == 0)
            {
                pstPeakingCfg->u8CoringTh2 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cti_coef") == 0)
            {
                pstPeakingCfg->u8CtiCoef = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cti_step") == 0)
            {
                pstPeakingCfg->u8CtiStep = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band1_pos_limit_th") == 0)
            {
                pstPeakingCfg->u8Band1PosLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band1_neg_limit_th") == 0)
            {
                pstPeakingCfg->u8Band1NegLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band2_pos_limit_th") == 0)
            {
                pstPeakingCfg->u8Band2PosLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band2_neg_limit_th") == 0)
            {
                pstPeakingCfg->u8Band2NegLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "pos_limit_th") == 0)
            {
                pstPeakingCfg->u8PosLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "neg_limit_th") == 0)
            {
                pstPeakingCfg->u8NegLimitTh = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band2_diff_adp_en") == 0)
            {
                pstPeakingCfg->u8Band2DiffAdapEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "band1_diff_adp_en") == 0)
            {
                pstPeakingCfg->u8Band1DiffAdapEn = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_FCC)
        {
            pstFccCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t1") == 0)
            {
                pstFccCfg->u8Cb_T1 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t1") == 0)
            {
                pstFccCfg->u8Cr_T1 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t2") == 0)
            {
                pstFccCfg->u8Cb_T2 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t2") == 0)
            {
                pstFccCfg->u8Cr_T2 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t3") == 0)
            {
                pstFccCfg->u8Cb_T3 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t3") == 0)
            {
                pstFccCfg->u8Cr_T3 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t4") == 0)
            {
                pstFccCfg->u8Cb_T4 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t4") == 0)
            {
                pstFccCfg->u8Cr_T4 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t5") == 0)
            {
                pstFccCfg->u8Cb_T5 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t5") == 0)
            {
                pstFccCfg->u8Cr_T5 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t6") == 0)
            {
                pstFccCfg->u8Cb_T6 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t6") == 0)
            {
                pstFccCfg->u8Cr_T6 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t7") == 0)
            {
                pstFccCfg->u8Cb_T7 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t7") == 0)
            {
                pstFccCfg->u8Cr_T7 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cb_t8") == 0)
            {
                pstFccCfg->u8Cb_T8 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cr_t8") == 0)
            {
                pstFccCfg->u8Cr_T8 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d1d_d1u") == 0)
            {
                pstFccCfg->u8CbCr_D1D_D1U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d2d_d2u") == 0)
            {
                pstFccCfg->u8CbCr_D2D_D2U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d3d_d3u") == 0)
            {
                pstFccCfg->u8CbCr_D3D_D3U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d4d_d4u") == 0)
            {
                pstFccCfg->u8CbCr_D4D_D4U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d5d_d5u") == 0)
            {
                pstFccCfg->u8CbCr_D5D_D5U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d6d_d6u") == 0)
            {
                pstFccCfg->u8CbCr_D6D_D6U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d7d_d7u") == 0)
            {
                pstFccCfg->u8CbCr_D7D_D7U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d8d_d8u") == 0)
            {
                pstFccCfg->u8CbCr_D8D_D8U = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "cbcr_d9") == 0)
            {
                pstFccCfg->u8CbCr_D9 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "k_t2_k_t1") == 0)
            {
                pstFccCfg->u8K_T2_K_T1 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "k_t4_k_t3") == 0)
            {
                pstFccCfg->u8K_T4_K_T3 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "k_t6_k_t5") == 0)
            {
                pstFccCfg->u8K_T6_K_T5 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "k_t8_k_t7") == 0)
            {
                pstFccCfg->u8K_T8_K_T7 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "fcc_en") == 0)
            {
                pstFccCfg->u8En = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_3X3MATRIX)
        {
            pst3x3MatrixCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_id") == 0)
            {
                pst3x3MatrixCfg->u8Id = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_en") == 0)
            {
                pst3x3MatrixCfg->bEn = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_range_r") == 0)
            {
                pst3x3MatrixCfg->u8RangeR = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_range_g") == 0)
            {
                pst3x3MatrixCfg->u8RangeG = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_range_b") == 0)
            {
                pst3x3MatrixCfg->u8RangeB = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef11") == 0)
            {
                pst3x3MatrixCfg->u16Coef11 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef12") == 0)
            {
                pst3x3MatrixCfg->u16Coef12 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef13") == 0)
            {
                pst3x3MatrixCfg->u16Coef13 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef21") == 0)
            {
                pst3x3MatrixCfg->u16Coef21 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef22") == 0)
            {
                pst3x3MatrixCfg->u16Coef22 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef23") == 0)
            {
                pst3x3MatrixCfg->u16Coef23 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef31") == 0)
            {
                pst3x3MatrixCfg->u16Coef31 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef32") == 0)
            {
                pst3x3MatrixCfg->u16Coef32 = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "3x3_coef33") == 0)
            {
                pst3x3MatrixCfg->u16Coef33 = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_PICTURE)
        {
            pstPictureCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_source") == 0)
            {
                pstPictureCfg->enSrcType = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_hue") == 0)
            {
                pstPictureCfg->u16Hue = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_saturation") == 0)
            {
                pstPictureCfg->u16Saturation = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_r_gain") == 0)
            {
                pstPictureCfg->u16RGain = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_g_gain") == 0)
            {
                pstPictureCfg->u16GGain = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_b_gain") == 0)
            {
                pstPictureCfg->u16BGain = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_contrast") == 0)
            {
                pstPictureCfg->u16Contrast = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_r_brightness") == 0)
            {
                pstPictureCfg->u16BrightnessR = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_g_brightness") == 0)
            {
                pstPictureCfg->u16BrightnessG = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "picture_b_brightness") == 0)
            {
                pstPictureCfg->u16BrightnessB = u16Value;
            }
        }

        if(enPqType & E_HAL_DISP_PQ_FLAG_GAMMA)
        {
            pstGammaCfg->bUpdate = 1;
            if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_en") == 0)
            {
                pstGammaCfg->u8En = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r00") == 0)
            {
                pstGammaCfg->u8R[0] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r01") == 0)
            {
                pstGammaCfg->u8R[1] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r02") == 0)
            {
                pstGammaCfg->u8R[2] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r03") == 0)
            {
                pstGammaCfg->u8R[3] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r04") == 0)
            {
                pstGammaCfg->u8R[4] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r05") == 0)
            {
                pstGammaCfg->u8R[5] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r06") == 0)
            {
                pstGammaCfg->u8R[6] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r07") == 0)
            {
                pstGammaCfg->u8R[7] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r08") == 0)
            {
                pstGammaCfg->u8R[8] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r09") == 0)
            {
                pstGammaCfg->u8R[9] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r10") == 0)
            {
                pstGammaCfg->u8R[10] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r11") == 0)
            {
                pstGammaCfg->u8R[11] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r12") == 0)
            {
                pstGammaCfg->u8R[12] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r13") == 0)
            {
                pstGammaCfg->u8R[13] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r14") == 0)
            {
                pstGammaCfg->u8R[14] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r15") == 0)
            {
                pstGammaCfg->u8R[15] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r16") == 0)
            {
                pstGammaCfg->u8R[16] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r17") == 0)
            {
                pstGammaCfg->u8R[17] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r18") == 0)
            {
                pstGammaCfg->u8R[18] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r19") == 0)
            {
                pstGammaCfg->u8R[19] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r20") == 0)
            {
                pstGammaCfg->u8R[20] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r21") == 0)
            {
                pstGammaCfg->u8R[21] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r22") == 0)
            {
                pstGammaCfg->u8R[22] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r23") == 0)
            {
                pstGammaCfg->u8R[23] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r24") == 0)
            {
                pstGammaCfg->u8R[24] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r25") == 0)
            {
                pstGammaCfg->u8R[25] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r26") == 0)
            {
                pstGammaCfg->u8R[26] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r27") == 0)
            {
                pstGammaCfg->u8R[27] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r28") == 0)
            {
                pstGammaCfg->u8R[28] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r29") == 0)
            {
                pstGammaCfg->u8R[29] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r30") == 0)
            {
                pstGammaCfg->u8R[30] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r31") == 0)
            {
                pstGammaCfg->u8R[31] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_r32") == 0)
            {
                pstGammaCfg->u8R[32] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g00") == 0)
            {
                pstGammaCfg->u8G[0] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g01") == 0)
            {
                pstGammaCfg->u8G[1] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g02") == 0)
            {
                pstGammaCfg->u8G[2] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g03") == 0)
            {
                pstGammaCfg->u8G[3] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g04") == 0)
            {
                pstGammaCfg->u8G[4] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g05") == 0)
            {
                pstGammaCfg->u8G[5] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g06") == 0)
            {
                pstGammaCfg->u8G[6] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g07") == 0)
            {
                pstGammaCfg->u8G[7] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g08") == 0)
            {
                pstGammaCfg->u8G[8] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g09") == 0)
            {
                pstGammaCfg->u8G[9] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g10") == 0)
            {
                pstGammaCfg->u8G[10] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g11") == 0)
            {
                pstGammaCfg->u8G[11] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g12") == 0)
            {
                pstGammaCfg->u8G[12] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g13") == 0)
            {
                pstGammaCfg->u8G[13] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g14") == 0)
            {
                pstGammaCfg->u8G[14] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g15") == 0)
            {
                pstGammaCfg->u8G[15] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g16") == 0)
            {
                pstGammaCfg->u8G[16] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g17") == 0)
            {
                pstGammaCfg->u8G[17] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g18") == 0)
            {
                pstGammaCfg->u8G[18] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g19") == 0)
            {
                pstGammaCfg->u8G[19] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g20") == 0)
            {
                pstGammaCfg->u8G[20] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g21") == 0)
            {
                pstGammaCfg->u8G[21] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g22") == 0)
            {
                pstGammaCfg->u8G[22] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g23") == 0)
            {
                pstGammaCfg->u8G[23] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g24") == 0)
            {
                pstGammaCfg->u8G[24] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g25") == 0)
            {
                pstGammaCfg->u8G[25] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g26") == 0)
            {
                pstGammaCfg->u8G[26] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g27") == 0)
            {
                pstGammaCfg->u8G[27] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g28") == 0)
            {
                pstGammaCfg->u8G[28] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g29") == 0)
            {
                pstGammaCfg->u8G[29] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g30") == 0)
            {
                pstGammaCfg->u8G[30] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g31") == 0)
            {
                pstGammaCfg->u8G[31] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_g32") == 0)
            {
                pstGammaCfg->u8G[32] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b00") == 0)
            {
                pstGammaCfg->u8B[0] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b01") == 0)
            {
                pstGammaCfg->u8B[1] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b02") == 0)
            {
                pstGammaCfg->u8B[2] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b03") == 0)
            {
                pstGammaCfg->u8B[3] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b04") == 0)
            {
                pstGammaCfg->u8B[4] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b05") == 0)
            {
                pstGammaCfg->u8B[5] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b06") == 0)
            {
                pstGammaCfg->u8B[6] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b07") == 0)
            {
                pstGammaCfg->u8B[7] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b08") == 0)
            {
                pstGammaCfg->u8B[8] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b09") == 0)
            {
                pstGammaCfg->u8B[9] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b10") == 0)
            {
                pstGammaCfg->u8B[10] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b11") == 0)
            {
                pstGammaCfg->u8B[11] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b12") == 0)
            {
                pstGammaCfg->u8B[12] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b13") == 0)
            {
                pstGammaCfg->u8B[13] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b14") == 0)
            {
                pstGammaCfg->u8B[14] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b15") == 0)
            {
                pstGammaCfg->u8B[15] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b16") == 0)
            {
                pstGammaCfg->u8B[16] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b17") == 0)
            {
                pstGammaCfg->u8B[17] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b18") == 0)
            {
                pstGammaCfg->u8B[18] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b19") == 0)
            {
                pstGammaCfg->u8B[19] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b20") == 0)
            {
                pstGammaCfg->u8B[20] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b21") == 0)
            {
                pstGammaCfg->u8B[21] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b22") == 0)
            {
                pstGammaCfg->u8B[22] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b23") == 0)
            {
                pstGammaCfg->u8B[23] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b24") == 0)
            {
                pstGammaCfg->u8B[24] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b25") == 0)
            {
                pstGammaCfg->u8B[25] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b26") == 0)
            {
                pstGammaCfg->u8B[26] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b27") == 0)
            {
                pstGammaCfg->u8B[27] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b28") == 0)
            {
                pstGammaCfg->u8B[28] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b29") == 0)
            {
                pstGammaCfg->u8B[29] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b30") == 0)
            {
                pstGammaCfg->u8B[30] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b31") == 0)
            {
                pstGammaCfg->u8B[31] = u16Value;
            }
            else if(DrvDispOsStrCmp(pstTxtItem->pu8Name, "gamma_b32") == 0)
            {
                pstGammaCfg->u8B[32] = u16Value;
            }
        }
    }
}

void __HalDispIfGetVPeriod(HalDispDeviceTimingConfig_t *pstDevTimingCfg, HalDispTimeZoneConfig_t *pstTimeZoneCfg)
{
    u32 u32Tmp, u32Tmp1;
    u16 u16FrontPorch;

    u32Tmp = 1000000UL / pstDevTimingCfg->u16Fps;

    u32Tmp1 = u32Tmp * pstDevTimingCfg->u16VsyncWidth / pstDevTimingCfg->u16Vtotal;
    pstDevTimingCfg->u32VSyncPeriod = u32Tmp1 * (100 - pstTimeZoneCfg->u16InvalidArea[E_HAL_DISP_TIMEZONE_SYNC]) / 100;

    u32Tmp1 = u32Tmp * pstDevTimingCfg->u16VsyncBackPorch / pstDevTimingCfg->u16Vtotal;
    pstDevTimingCfg->u32VBackPorchPeriod = u32Tmp1 * (100 - pstTimeZoneCfg->u16InvalidArea[E_HAL_DISP_TIMEZONE_BACKPORCH]) / 100;

    u32Tmp1 = u32Tmp * pstDevTimingCfg->u16Vactive / pstDevTimingCfg->u16Vtotal;
    pstDevTimingCfg->u32VActivePeriod = u32Tmp1 * (100 - pstTimeZoneCfg->u16InvalidArea[E_HAL_DISP_TIMEZONE_ACTIVE]) / 100;

    u16FrontPorch = pstDevTimingCfg->u16Vtotal - pstDevTimingCfg->u16VsyncWidth - pstDevTimingCfg->u16VsyncBackPorch - pstDevTimingCfg->u16Vactive;
    u32Tmp1 = u32Tmp * u16FrontPorch / pstDevTimingCfg->u16Vtotal;
    pstDevTimingCfg->u32VFrontPorchPeriod = u32Tmp1 * (100 - pstTimeZoneCfg->u16InvalidArea[E_HAL_DISP_TIMEZONE_FRONTPORCH]) / 100;
}

// Level 50 is the value of the PQ file, the levels 25 and 75 lie half way to the ends of the curve
void __HalDispIfUpdateNonLinearCurveOsd50(HalDispPictureNonLinearCurveType_t *pstCurve, u16 u16Osd50)
{
    pstCurve->u16OSD_50 = u16Osd50;
    pstCurve->u16OSD_25 = (pstCurve->u16OSD_0 + u16Osd50) / 2;
    pstCurve->u16OSD_75 = (u16Osd50 + pstCurve->u16OSD_100) / 2;

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d, (%d %d %d %d %d)\n", __FUNCTION__, __LINE__,
        pstCurve->u16OSD_0, pstCurve->u16OSD_25, pstCurve->u16OSD_50, pstCurve->u16OSD_75, pstCurve->u16OSD_100);
}

void __HalDispIfUpdatePictureCurve(HalDispPictureNonLinearCurveType_t *pstCurve, HalDispPqPictureConfig_t *pstPictureCfg)
{
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_CONTRAST], pstPictureCfg->u16Contrast);
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_R_BRIGHTNESS], pstPictureCfg->u16BrightnessR);
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_G_BRIGHTNESS], pstPictureCfg->u16BrightnessG);
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_B_BRIGHTNESS], pstPictureCfg->u16BrightnessB);
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_HUE], pstPictureCfg->u16Hue);
    __HalDispIfUpdateNonLinearCurveOsd50(&pstCurve[E_HAL_DISP_PICTURE_SATURATION], pstPictureCfg->u16Saturation);
}

void __HalDispIfSetNonLinearCurveOsd50Color(HalDispPqPictureConfig_t *pstPictureCfg)
{
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Src:0x%x, Hue:0x%x, Sat:0x%x, Gain:(0x%x 0x%x 0x%x), Con:0x%x, Bri:(0x%x, 0x%x, 0x%x)\n",
        __FUNCTION__, __LINE__, pstPictureCfg->enSrcType,
        pstPictureCfg->u16Hue, pstPictureCfg->u16Saturation,
        pstPictureCfg->u16RGain, pstPictureCfg->u16GGain, pstPictureCfg->u16BGain,
        pstPictureCfg->u16Contrast,
        pstPictureCfg->u16BrightnessR, pstPictureCfg->u16BrightnessG, pstPictureCfg->u16BrightnessB);

    if(pstPictureCfg->enSrcType & E_HAL_DISP_PQ_PICTURE_SRC_HDMI)
    {
        __HalDispIfUpdatePictureCurve(stPictureNonLinearSetting.stHdmiPictureCurve, pstPictureCfg);
    }

    if(pstPictureCfg->enSrcType & E_HAL_DISP_PQ_PICTURE_SRC_VGA)
    {
        __HalDispIfUpdatePictureCurve(stPictureNonLinearSetting.stVgaPictureCurve, pstPictureCfg);
    }

    if(pstPictureCfg->enSrcType & E_HAL_DISP_PQ_PICTURE_SRC_LCD)
    {
        __HalDispIfUpdatePictureCurve(stPictureNonLinearSetting.stLcdPictureCurve, pstPictureCfg);
    }
}

void __HalDispIfSetNonLinearCurveOsd50Sharpness(u8 u8Band1, u8 u8Band2)
{
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stHdmiPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS], u8Band1);
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stHdmiPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS_BAND2], u8Band2);
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stVgaPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS], u8Band1);
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stVgaPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS_BAND2], u8Band2);
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stLcdPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS], u8Band1);
    __HalDispIfUpdateNonLinearCurveOsd50(&stPictureNonLinearSetting.stLcdPictureCurve[E_HAL_DISP_PICTURE_SHARPNESS_BAND2], u8Band2);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    pstDeviceContain->stHdmiParam.stCsc.u32Contrast = 50;
    pstDeviceContain->stHdmiParam.stCsc.u32Hue = 50;
    pstDeviceContain->stHdmiParam.stCsc.u32Saturation = 50;
    pstDeviceContain->stHdmiParam.stCsc.u32Luma = 50;

    pstDeviceContain->stVgaParam.stCsc.u32Contrast = 50;
    pstDeviceContain->stVgaParam.stCsc.u32Hue = 50;
    pstDeviceContain->stVgaParam.stCsc.u32Saturation = 50;
    pstDeviceContain->stVgaParam.stCsc.u32Luma = 50;

    pstDeviceContain->stLcdParam.stCsc.u32Contrast = 50;
    pstDeviceContain->stLcdParam.stCsc.u32Hue = 50;
    pstDeviceContain->stLcdParam.stCsc.u32Saturation = 50;
    pstDeviceContain->stLcdParam.stCsc.u32Luma = 50;

    pstDeviceContain->u32BgColor = 0;

    return enRet;
}

void _HalDispIfSetDeviceInit(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispPictureConfig_t stPictureCfg;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];

    // scaler_e
    HalDispSetMaceSrc(1); // extVideo

    HalDispSetFrameColor(0x10, 0, 0x10); // frameColor
    HalDispSetDispWinColor(0x10, 0, 0x10); // DispWinColor
    HalDispSetDispWinColorForce(1);

    // color
    HalDispColorInitVar();
    HalDispColorSetColorCorrectMatrix(0, tVideoColorCorrectionMatrix);
    HalDispColorSetColorCorrectMatrix(1, tVideoColorCorrectionMatrix);
    __HalDispIfSelectPqMatrix(0);
    __HalDispIfSelectPqMatrix(1);


    __HalDispIfPictureTransNonLinear(HAL_DISP_INTF_HDMI, &pstDeviceContain->stHdmiParam.stCsc, NULL, &stPictureCfg);
    HalDispColorDisable(!HAL_DISP_COLOR_CSC_ID);
    HalDispColorAdjustHCS(HAL_DISP_COLOR_CSC_ID, stPictureCfg.u16Hue, stPictureCfg.u16Saturation, stPictureCfg.u16Contrast);
    HalDispColorAdjustBrightness(HAL_DISP_COLOR_CSC_ID, stPictureCfg.u16BrightnessR, stPictureCfg.u16BrightnessG, stPictureCfg.u16BrightnessB);

    __HalDispIfSetTimingTable(E_HAL_DISP_OUTPUT_480P60, TRUE);

#if defined(HDMITX_VGA_SUPPORTED)
    __HalDispIfReadDacTrim();
    //HalDispSetVgaHpdInit();
#endif
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    bool *pbEn;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pbEn = (bool *)pCfg;

    pstDeviceContain->bEnable = *pbEn;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Enable:%x\n",
        __FUNCTION__, __LINE__, pstDeviceContain->bEnable);

    return enRet;
}

void _HalDispIfSetDeviceEnable(void *pCtx, void *pCfg)
{
    bool bEn;

    bEn = *(bool *)pCfg;
    HalDispSetDispWinColorForce(bEn ? 0 : 1);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceAttach(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetDeviceAttach(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDeviceDetach(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetDeviceDetach(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    u32 *pu32BgColor;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pu32BgColor = (u32 *)pCfg;

    pstDeviceContain->u32BgColor = *pu32BgColor;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, BgColor:%lx\n",
        __FUNCTION__, __LINE__, pstDeviceContain->u32BgColor);

    return enRet;
}

void _HalDispIfSetDeviceBackGroundColor(void *pCtx, void *pCfg)
{
    u32 *pu32BgColor;
    u8 u8R, u8G, u8B;

    pu32BgColor = (u32 *)pCfg;

    u8R = (*pu32BgColor & 0x000000FF) >> 3; // HW is 5 bits
    u8G = (*pu32BgColor & 0x0000FF00) >> (8+3);
    u8B = (*pu32BgColor & 0x00FF0000) >> (16+3);
    HalDispSetFrameColor(u8R, u8G, u8B);
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceInterface(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    u32 *pu32Interface;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pu32Interface = (u32 *)pCfg;

    if( *pu32Interface & HAL_DISP_INTF_CVBS)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
    }
    else
    {
        pstDeviceContain->u32Interface |= *pu32Interface;
    }

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Interface:%s, DeviceContain:%lx\n",
        __FUNCTION__, __LINE__,
        PARSING_HAL_INTERFACE(*pu32Interface), pstDeviceContain->u32Interface);

    return enRet;
}

void _HalDispIfSetDeviceInterface(void *pCtx, void *pCfg)
{
    u32 *pu32Interface;

    pu32Interface = (u32 *)pCfg;

    if(*pu32Interface & (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA))
    {
        // For HDMI & VGA
        if(*pu32Interface & HAL_DISP_INTF_HDMI)
        {
            HalDispSetDispToHdmiMd(1);
        }
    }
    else if(*pu32Interface & HAL_DISP_INTF_LCD)
    {
        // For LCD
    }
    else
    {

    }
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceOutputTiming(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispDeviceTimingInfo_t *pstDeviceTimingCfg;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDeviceTimingCfg = (HalDispDeviceTimingInfo_t *)pCfg;

    memcpy(&pstDeviceContain->stDevTimingCfg, &pstDeviceTimingCfg->stDeviceTimingCfg, sizeof(HalDispDeviceTimingConfig_t));
    __HalDispIfGetVPeriod(&pstDeviceContain->stDevTimingCfg, &pstDeviceContain->stTimeZoneCfg);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, H(%d %d %d %d %d) V(%d %d %d %d %d) Fps:%d, Ssc(%x %x), Peroid(%ld %ld %ld %ld)\n",
        __FUNCTION__, __LINE__,
        pstDeviceContain->stDevTimingCfg.u16HsyncWidth, pstDeviceContain->stDevTimingCfg.u16HsyncBackPorch,
        pstDeviceContain->stDevTimingCfg.u16Hstart, pstDeviceContain->stDevTimingCfg.u16Hactive,
        pstDeviceContain->stDevTimingCfg.u16Htotal,
        pstDeviceContain->stDevTimingCfg.u16VsyncWidth, pstDeviceContain->stDevTimingCfg.u16VsyncBackPorch,
        pstDeviceContain->stDevTimingCfg.u16Vstart, pstDeviceContain->stDevTimingCfg.u16Vactive,
        pstDeviceContain->stDevTimingCfg.u16Vtotal,
        pstDeviceContain->stDevTimingCfg.u16Fps,
        pstDeviceContain->stDevTimingCfg.u16SscStep, pstDeviceContain->stDevTimingCfg.u16SscSpan,
        pstDeviceContain->stDevTimingCfg.u32VSyncPeriod, pstDeviceContain->stDevTimingCfg.u32VBackPorchPeriod,
        pstDeviceContain->stDevTimingCfg.u32VActivePeriod, pstDeviceContain->stDevTimingCfg.u32VFrontPorchPeriod);

    return enRet;
}

void _HalDispIfSetDeviceOutputTiming(void *pCtx, void *pCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)

    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispDeviceTimingInfo_t *pstDeviceTimingCfg;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDeviceTimingCfg = (HalDispDeviceTimingInfo_t *)pCfg;

    if((pstDeviceContain->u32Interface & ~(HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA | HAL_DISP_INTF_LCD)))
    {
        DISP_ERR("%s %d, Unknown Interface:%lx\n", __FUNCTION__, __LINE__, pstDeviceContain->u32Interface);
    }
    else
    {
        if(pstDeviceContain->u32Interface & (HAL_DISP_INTF_HDMI | HAL_DISP_INTF_VGA))
        {
            if(!gstInterCfg.bBootlogoEn || !__HalDispIfIsTimingRunning(pstDeviceTimingCfg->eTimeType))
            {
                HalDispSetFpllEn(0); //Disable Fpll En
                HalDispSetSwReste(1);

                __HalDispIfSetTgenConfig(&pstDeviceTimingCfg->stDeviceTimingCfg);
                __HalDispIfSetTimingTable(pstDeviceTimingCfg->eTimeType, FALSE);
                __HalDispIfRefineTiming(pstDeviceTimingCfg->eTimeType);

                HalDispSetHdmitxSsc(
                    pstDeviceTimingCfg->stDeviceTimingCfg.u16SscStep,
                    pstDeviceTimingCfg->stDeviceTimingCfg.u16SscSpan);

                HalDispSetFpllEn(1); //Disable Fpll En

                HalDispSetSwReste(0);
                DrvDispOsMsSleep(200);

                HalDispSetDacReset(1);
                DrvDispOsMsSleep(100);
                HalDispSetDacReset(0);
            }

            if(pstDeviceContain->u32Interface & HAL_DISP_INTF_VGA)
            {
                HalDispIrqSetDacEn(1);
                if(DrvDispOsPadMuxActive() == 0)
                {
                    HalDispSetDacMux(1);
                }
            }
            else
            {
                HalDispIrqSetDacEn(0);

                if(DrvDispOsPadMuxActive() == 0)
                {
                    HalDispSetDacMux(0);
                }
            }
        }
        else
        {  // LCD: the panel driver owns the timing and the reset
        }
    }
#endif
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceVgaParam(void *pCtx, void *pCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispVgaParam_t *pstVgaParm = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstVgaParm = (HalDispVgaParam_t *)pCfg;

    if(pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS ||
       pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC ||
       pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC ||
       pstVgaParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_USER)
    {
        memcpy(&pstDeviceContain->stVgaParam, pstVgaParm, sizeof(HalDispVgaParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Gain:%ld Sharp:%ld\n",
            __FUNCTION__, __LINE__,
            PARSING_HAL_CSC_MATRIX(pstVgaParm->stCsc.eCscMatrix),
            pstVgaParm->stCsc.u32Luma, pstVgaParm->stCsc.u32Contrast,
            pstVgaParm->stCsc.u32Hue, pstVgaParm->stCsc.u32Saturation,
            pstVgaParm->u32Gain, pstVgaParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, __LINE__, PARSING_HAL_CSC_MATRIX(pstVgaParm->stCsc.eCscMatrix));
    }

    return enRet;
#else
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
#endif
}

void _HalDispIfSetDeviceVgaParam(void *pCtx, void *pCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)
    HalDispVgaParam_t *pstVgaParm = NULL;
    HalDispPqHwContext_t *pstPqHwCtx;
    HalDispPictureConfig_t stPictureCfg;

    pstVgaParm = (HalDispVgaParam_t *)pCfg;
    HalDispPqGetHwCtx(&pstPqHwCtx);

    if(__HalDispIfPictureTransNonLinear(HAL_DISP_INTF_VGA, &pstVgaParm->stCsc, &pstVgaParm->u32Sharpness, &stPictureCfg))
    {
        __HalDispIfSetCscConfig(pstVgaParm->stCsc.eCscMatrix, &stPictureCfg);

        if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_PEAKING)
        {
            pstPqHwCtx->stPeakingCfg.bUpdate = 1;
            pstPqHwCtx->stPeakingCfg.u8Band1Coef = (u8)stPictureCfg.u16Sharpness;
            pstPqHwCtx->stPeakingCfg.u8Band2Coef = (u8)stPictureCfg.u16SharpnessBand2;
            HalDispPqSetPeaking(&pstPqHwCtx->stPeakingCfg);
        }
        else
        {
            DISP_ERR("%s %d, Peaking is not set\n", __FUNCTION__, __LINE__);
        }

        // level 50 is the trim of the chip
        __HalDispIfSetDacTrim(gs16DacTrimOffset + (s16)pstVgaParm->u32Gain - 50);
    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, __LINE__);
    }
#endif
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceHdmiParam(void *pCtx, void *pCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispHdmiParam_t *pstHdmiParm = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHdmiParm = (HalDispHdmiParam_t *)pCfg;

    if(pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS ||
       pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC ||
       pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC ||
       pstHdmiParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_USER)
    {
        memcpy(&pstDeviceContain->stHdmiParam, pstHdmiParm, sizeof(HalDispHdmiParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrsat:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
            __FUNCTION__, __LINE__,
            PARSING_HAL_CSC_MATRIX(pstHdmiParm->stCsc.eCscMatrix),
            pstHdmiParm->stCsc.u32Luma, pstHdmiParm->stCsc.u32Contrast,
            pstHdmiParm->stCsc.u32Hue, pstHdmiParm->stCsc.u32Saturation,
            pstHdmiParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, __LINE__, PARSING_HAL_CSC_MATRIX(pstHdmiParm->stCsc.eCscMatrix));
    }

    return enRet;
#else
    return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
#endif
}

void _HalDispIfSetDeviceHdmiParam(void *pCtx, void *pCfg)
{
#if defined(HDMITX_VGA_SUPPORTED)
    HalDispHdmiParam_t *pstHdmiParm = NULL;
    HalDispPqHwContext_t *pstPqHwCtx = NULL;;
    HalDispPictureConfig_t stPictureCfg;

    pstHdmiParm = (HalDispHdmiParam_t *)pCfg;
    HalDispPqGetHwCtx(&pstPqHwCtx);

    if(__HalDispIfPictureTransNonLinear(HAL_DISP_INTF_HDMI, &pstHdmiParm->stCsc, &pstHdmiParm->u32Sharpness, &stPictureCfg))
    {
        __HalDispIfSetCscConfig(pstHdmiParm->stCsc.eCscMatrix, &stPictureCfg);

        if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_PEAKING)
        {
            pstPqHwCtx->stPeakingCfg.bUpdate = 1;
            pstPqHwCtx->stPeakingCfg.u8Band1Coef = (u8)stPictureCfg.u16Sharpness;
            pstPqHwCtx->stPeakingCfg.u8Band2Coef = (u8)stPictureCfg.u16SharpnessBand2;
            HalDispPqSetPeaking(&pstPqHwCtx->stPeakingCfg);
        }
        else
        {
            DISP_ERR("%s %d, Peaking is not set\n", __FUNCTION__, __LINE__);
        }

    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, __LINE__);
    }
#endif
}

HalDispQueryRet_e _HalDispIfGetInfoDeviceLcdParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispLcdParam_t *pstLcdParm = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstLcdParm = (HalDispLcdParam_t *)pCfg;

    if(pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BYPASS ||
       pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT601_TO_RGB_PC ||
       pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_BT709_TO_RGB_PC ||
       pstLcdParm->stCsc.eCscMatrix == E_HAL_DISP_CSC_MATRIX_USER)
    {
        memcpy(&pstDeviceContain->stLcdParam, pstLcdParm, sizeof(HalDispLcdParam_t));

        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Matrix:%s, Luma:%ld, Contrast:%ld, Hue:%ld, Sat:%ld, Sharp:%ld\n",
            __FUNCTION__, __LINE__,
            PARSING_HAL_CSC_MATRIX(pstLcdParm->stCsc.eCscMatrix),
            pstLcdParm->stCsc.u32Luma, pstLcdParm->stCsc.u32Contrast,
            pstLcdParm->stCsc.u32Hue, pstLcdParm->stCsc.u32Saturation,
            pstLcdParm->u32Sharpness);
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Not Support %s\n", __FUNCTION__, __LINE__, PARSING_HAL_CSC_MATRIX(pstLcdParm->stCsc.eCscMatrix));
    }

    return enRet;
}

void _HalDispIfSetDeviceLcdParam(void *pCtx, void *pCfg)
{
    HalDispLcdParam_t *pstLcdParm = NULL;
    HalDispPqHwContext_t *pstPqHwCtx = NULL;
    HalDispPictureConfig_t stPictureCfg;

    pstLcdParm = (HalDispLcdParam_t *)pCfg;
    HalDispPqGetHwCtx(&pstPqHwCtx);

    if(__HalDispIfPictureTransNonLinear(HAL_DISP_INTF_LCD, &pstLcdParm->stCsc, &pstLcdParm->u32Sharpness, &stPictureCfg))
    {
        __HalDispIfSetCscConfig(pstLcdParm->stCsc.eCscMatrix, &stPictureCfg);

        if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_PEAKING)
        {
            pstPqHwCtx->stPeakingCfg.bUpdate = 1;
            pstPqHwCtx->stPeakingCfg.u8Band1Coef = (u8)stPictureCfg.u16Sharpness;
            pstPqHwCtx->stPeakingCfg.u8Band2Coef = (u8)stPictureCfg.u16SharpnessBand2;
            HalDispPqSetPeaking(&pstPqHwCtx->stPeakingCfg);
        }
        else
        {
            DISP_ERR("%s %d, Peaking is not set\n", __FUNCTION__, __LINE__);
        }
    }
    else
    {
        DISP_ERR("%s %d, Trans NonLiear Fail\n", __FUNCTION__, __LINE__);
    }
}


HalDispQueryRet_e _HalDispIfGetInfoDeviceGammaParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispGammaParam_t *pstGammaParam = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstGammaParam = (HalDispGammaParam_t *)pCfg;


    if(pstGammaParam->bEn && pstGammaParam->u16EntryNum != 33)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, ColorEntyr is %d, not 32\n", __FUNCTION__, __LINE__, pstGammaParam->u16EntryNum);
    }
    else
    {
        if(pstDeviceContain->stGammaParam.pu8ColorR == NULL &&
           pstDeviceContain->stGammaParam.pu8ColorB == NULL &&
           pstDeviceContain->stGammaParam.pu8ColorG == NULL)
        {
            pstDeviceContain->stGammaParam.pu8ColorR = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDeviceContain->stGammaParam.pu8ColorG = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDeviceContain->stGammaParam.pu8ColorB = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
        }
        else if(pstDeviceContain->stGammaParam.u16EntryNum < pstGammaParam->u16EntryNum)
        {
            DrvDispOsMemRelease(pstDeviceContain->stGammaParam.pu8ColorR);
            DrvDispOsMemRelease(pstDeviceContain->stGammaParam.pu8ColorG);
            DrvDispOsMemRelease(pstDeviceContain->stGammaParam.pu8ColorB);
            pstDeviceContain->stGammaParam.pu8ColorR = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDeviceContain->stGammaParam.pu8ColorG = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
            pstDeviceContain->stGammaParam.pu8ColorB = DrvDispOsMemAlloc(pstGammaParam->u16EntryNum);
        }


        if(pstDeviceContain->stGammaParam.pu8ColorR == NULL ||
           pstDeviceContain->stGammaParam.pu8ColorG == NULL ||
           pstDeviceContain->stGammaParam.pu8ColorB == NULL)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, Alloc Memory Fail\n", __FUNCTION__, __LINE__);
        }
        else
        {
            memcpy(pstDeviceContain->stGammaParam.pu8ColorR, pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
            memcpy(pstDeviceContain->stGammaParam.pu8ColorG, pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
            memcpy(pstDeviceContain->stGammaParam.pu8ColorB, pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
            pstDeviceContain->stGammaParam.u16EntryNum = pstGammaParam->u16EntryNum;
            pstDeviceContain->stGammaParam.bEn = pstGammaParam->bEn;
        }
    }
    return enRet;
}

void _HalDispIfSetDeviceGammaParam(void *pCtx, void *pCfg)
{
    HalDispGammaParam_t *pstGammaParam = NULL;
    HalDispPqGammaConfig_t stHalPqGammaCfg;

    pstGammaParam = (HalDispGammaParam_t *)pCfg;

    stHalPqGammaCfg.bUpdate = 1;
    stHalPqGammaCfg.u8En = pstGammaParam->bEn;
    memcpy(stHalPqGammaCfg.u8R, pstGammaParam->pu8ColorR, 33);
    memcpy(stHalPqGammaCfg.u8G, pstGammaParam->pu8ColorG, 33);
    memcpy(stHalPqGammaCfg.u8B, pstGammaParam->pu8ColorB, 33);

    HalDispPqSetGammaConfig(&stHalPqGammaCfg);
}


HalDispQueryRet_e _HalDispIfGetInfoDeviceCvbsParam(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetDeviceCvbsParam(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDeviceColorTemp(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispColorTemp_t *pstColorTemp = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstColorTemp = (HalDispColorTemp_t *)pCfg;

    memcpy(&pstDeviceContain->stColorTemp, pstColorTemp, sizeof(HalDispColorTemp_t));

    return enRet;
}

void _HalDispIfSetDeviceColorTemp(void *pCtx, void *pCfg)
{
    HalDispColorTemp_t *pstColorTemp = NULL;

    pstColorTemp = (HalDispColorTemp_t *)pCfg;
    HalDispColorAdjustVideoRGB(HAL_DISP_COLOR_CSC_ID, pstColorTemp->u16RedColor, pstColorTemp->u16GreenColor, pstColorTemp->u16BlueColor);
}

HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZone(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispTimeZone_t *pstTimeZone = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[0];
    pstTimeZone = (HalDispTimeZone_t *)pCfg;

    pstTimeZone->enType = __HalDispIfGetTimeZoneType(pstDeviceContain);

    return enRet;
}

void _HalDispIfSetDeviceTimeZone(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoDevicTimeZoneConfig(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispTimeZoneConfig_t *pstTimeZoneCfg = NULL;
    u16 i;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstTimeZoneCfg = (HalDispTimeZoneConfig_t *)pCfg;

    for(i=0; i<5; i++)
    {
        if(pstTimeZoneCfg->u16InvalidArea[i] > 100)
        {
            enRet = E_HAL_DISP_QUERY_RET_CFGERR;
            DISP_ERR("%s %d, The data is out of Range\n", __FUNCTION__, __LINE__);
            break;
        }
    }

    if(enRet == E_HAL_DISP_QUERY_RET_OK)
    {
        memcpy(&pstDeviceContain->stTimeZoneCfg, pstTimeZoneCfg, sizeof(HalDispTimeZoneConfig_t));
        __HalDispIfGetVPeriod(&pstDeviceContain->stDevTimingCfg, &pstDeviceContain->stTimeZoneCfg);
    }

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, InvalidArea(%d %d %d %d %d), Period(%ld %ld %ld %ld)\n",
        __FUNCTION__, __LINE__,
        pstTimeZoneCfg->u16InvalidArea[0], pstTimeZoneCfg->u16InvalidArea[1], pstTimeZoneCfg->u16InvalidArea[2],
        pstTimeZoneCfg->u16InvalidArea[3], pstTimeZoneCfg->u16InvalidArea[4],
        pstDeviceContain->stDevTimingCfg.u32VSyncPeriod, pstDeviceContain->stDevTimingCfg.u32VBackPorchPeriod,
        pstDeviceContain->stDevTimingCfg.u32VActivePeriod, pstDeviceContain->stDevTimingCfg.u32VFrontPorchPeriod);

    return enRet;
}

void _HalDispIfSetDeviceTimeZoneConfig(void *pCtx, void *pCfg)
{

}


HalDispQueryRet_e _HalDispIfGetInfoDevicDisplayInfo(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispDeviceTimingConfig_t *pstDevTimingCfg = NULL;
    HalDispDisplayInfo_t *pstDisplayInfo = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstDevTimingCfg = &pstDeviceContain->stDevTimingCfg;
    pstDisplayInfo = (HalDispDisplayInfo_t *)pCfg;

    pstDisplayInfo->u16Htotal = pstDevTimingCfg->u16Htotal;
    pstDisplayInfo->u16Vtotal = pstDevTimingCfg->u16Vtotal;
    pstDisplayInfo->u16HdeStart = pstDevTimingCfg->u16Hstart;
    pstDisplayInfo->u16VdeStart = pstDevTimingCfg->u16Vstart;
    pstDisplayInfo->u16Width = pstDevTimingCfg->u16Hactive;
    pstDisplayInfo->u16Height = pstDevTimingCfg->u16Vactive;
    pstDisplayInfo->bInterlace = FALSE;
    pstDisplayInfo->bYuvOutput = FALSE;

    return enRet;
}

void _HalDispIfSetDeviceDisplayInfo(void *pCtx, void *pCfg)
{

}

//-------------------------------------------------------------------------------
// VidLayer
//-------------------------------------------------------------------------------
HalDispQueryRet_e _HalDispIfGetInfoVidLayerInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    return enRet;
}

void _HalDispIfSetVidLayerInit(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NONEED;
    return enRet;
}

void _HalDispIfSetVidLayerEnable(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NONEED;
    return enRet;
}

void _HalDispIfSetVidLayerBind(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerUnBind(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NONEED;
    return enRet;
}

void _HalDispIfSetVidLayerUnBind(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NONEED;
    return enRet;
}

void _HalDispIfSetVidLayerAttr(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCompress(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerComporess(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerPriority(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerPriority(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerBufferFire(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerBufferFire(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoVidLayerCheckFire(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetVidLayerCheckFire(void *pCtx, void *pCfg)
{

}

//-------------------------------------------------------------------------------
// InputPort
//-------------------------------------------------------------------------------
HalDispQueryRet_e _HalDispIfGetInfoInputPortInit(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];

    pstInputPortContain->u16FlipFrontPorchCnt = 0;

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void _HalDispIfSetInputPortInit(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    static bool sbMopgHwInit = 0;
    static bool sbMopsHwInit = 0;
    static bool sbMopRotHwInit = 0;
    static bool sbMopsSwShadowInit = 0;
    HalDispMopgGwinId_e stTemp = 0;
    u8 i = 0;
    u8 j = 0;
    bool bPortInit = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;

    //init MOP rotate HW
    if(!sbMopRotHwInit)
    {
        HalDispMopRotInit();
        sbMopRotHwInit=1;
        if(!sbMopsSwShadowInit)
        {
            HalMopsShadowInit();
            sbMopsSwShadowInit=1;
        }
    }

    if(pstVidLayerContain)
    {
        if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
           (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//init mopg
        {
            if(sbMopgHwInit==0)
            {
                HalDispMopgInit(gstInterCfg.bBootlogoEn);
                sbMopgHwInit=1;
            }
            //reset gwin register when create instance
            DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, init Port_id:%ld\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
            HalDispMopgGwinEn((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, FALSE);
            HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 1, 1);
            HalDispMopgSetGwinParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0, 0, 1, 1);
            for(i=0;i<gbMopgInitNum;i++)//find this id is init or not
            {
                if(gpMopgLbOdTbl[i].eMopgId == pstInputPortContain->u32PortId)
                {
                    bPortInit=1;
                    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Port_id:%ld has been initialized, reinit\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
                    break;
                }
            }
            if(bPortInit)//reinit for lb count list
            {
                stTemp = gpMopgLbOdTbl[i].eMopgId;
                for(j=i;j>0;j--)//shift all member to next
                {
                    gpMopgLbOdTbl[j].eMopgId = gpMopgLbOdTbl[j-1].eMopgId;
                    gpMopgLbOdTbl[j].u16GwinHst = gpMopgLbOdTbl[j-1].u16GwinHst;
                    gpMopgLbOdTbl[j].u16GwinVst = gpMopgLbOdTbl[j-1].u16GwinVst;
                    gpMopgLbOdTbl[j].u8RealOrder = gpMopgLbOdTbl[j-1].u8RealOrder;
                    gpMopgLbOdTbl[j].bIsAttred = gpMopgLbOdTbl[j-1].bIsAttred;
                }
                gpMopgLbOdTbl[0].eMopgId = stTemp;//add new member at [0]
                gpMopgLbOdTbl[0].u16GwinHst = 0;
                gpMopgLbOdTbl[0].u16GwinVst = 0;
                gpMopgLbOdTbl[0].u8RealOrder = 0;
                gpMopgLbOdTbl[0].bIsAttred = 0;
            }
            if(!bPortInit && (gbMopgInitNum<E_HAL_DISP_MOPG_ID_NUM))//add new member into lb count list
            {
                for(i=gbMopgInitNum;i>0;i--)//shift all member to next
                {
                    gpMopgLbOdTbl[i].eMopgId = gpMopgLbOdTbl[i-1].eMopgId;
                    gpMopgLbOdTbl[i].u16GwinHst = gpMopgLbOdTbl[i-1].u16GwinHst;
                    gpMopgLbOdTbl[i].u16GwinVst = gpMopgLbOdTbl[i-1].u16GwinVst;
                    gpMopgLbOdTbl[i].u8RealOrder = gpMopgLbOdTbl[i-1].u8RealOrder;
                    gpMopgLbOdTbl[i].bIsAttred = gpMopgLbOdTbl[i-1].bIsAttred;
                }
                gpMopgLbOdTbl[0].eMopgId = (HalDispMopgGwinId_e)pstInputPortContain->u32PortId;//add new member at [0]
                gpMopgLbOdTbl[0].u16GwinHst = 0;
                gpMopgLbOdTbl[0].u16GwinVst = 0;
                gpMopgLbOdTbl[0].u8RealOrder = 0;
                gpMopgLbOdTbl[0].bIsAttred = 0;
                gbMopgInitNum++;
            }
        }
        else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
                (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//init mops
        {
            if(sbMopsHwInit==0)
            {
                HalDispMopsInit(gstInterCfg.bBootlogoEn);
                sbMopsHwInit=1;
                if(!sbMopsSwShadowInit)
                {
                    HalMopsShadowInit();
                    sbMopsSwShadowInit=1;
                }
                //mops will work when mopg is init...
                if(!sbMopgHwInit)
                {
                    HalDispMopgInit(gstInterCfg.bBootlogoEn);
                    sbMopgHwInit=1;
                }
            }
            //reset gwin register when create instance
            HalDispMopsGwinEn(FALSE);
            HalDispMopsSetSourceParam(0, 0);
            HalDispMopsSetGwinParam(0, 0, 1, 1);
        }
        else
        {
            DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld VidoeLayer Not Bind\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }
}

// Is no other window before this place, counted line by line from the top?
bool _HalDispIfIsMopg0First(u16 u16Hst, u16 u16Vst)
{
    u8 i;

    for(i=0; i<gbMopgInitNum; i++)
    {
        if(gpMopgLbOdTbl[i].eMopgId != E_HAL_DISP_MOPG_ID_00 && gpMopgLbOdTbl[i].bIsAttred &&
           (gpMopgLbOdTbl[i].u16GwinVst < u16Vst ||
            (gpMopgLbOdTbl[i].u16GwinVst == u16Vst && gpMopgLbOdTbl[i].u16GwinHst < u16Hst)))
        {
            return FALSE;
        }
    }

    return TRUE;
}

void _HalDispIfSetAllMopgLineBufVal(void)
{
    bool bFirstAttred=0;
    int i=0;
    u16 u16TmpHstr=0;
    u8 u8Order=0, u8Gap;

    for(i=0;i<gbMopgInitNum;i++)//find real order for those actually setting attr
    {
        gpMopgLbOdTbl[i].u8RealOrder=0;
        if(gpMopgLbOdTbl[i].bIsAttred)
        {
            if(bFirstAttred && gpMopgLbOdTbl[i].u16GwinHst != u16TmpHstr)
            {
                u8Order++;
            }
            gpMopgLbOdTbl[i].u8RealOrder = u8Order;
            u16TmpHstr = gpMopgLbOdTbl[i].u16GwinHst;
            bFirstAttred=1;
        }
    }

    // The line buffer has 256 units, 1920 pixels take 240: 4 units between the columns fit for five of them
    u8Gap = (u8Order <= 4) ? 4 : 2;

    for(i=0;i<gbMopgInitNum;i++)//set line_buffer_start
    {
        if(gpMopgLbOdTbl[i].bIsAttred)
        {
            u8Order = gpMopgLbOdTbl[i].u8RealOrder;
            if(gpMopgLbOdTbl[i].eMopgId == E_HAL_DISP_MOPG_ID_00 &&
               _HalDispIfIsMopg0First(gpMopgLbOdTbl[i].u16GwinHst, gpMopgLbOdTbl[i].u16GwinVst))
            {
                u8Order = 0;
            }

            HalDispMopgSetLineBufStr(gpMopgLbOdTbl[i].eMopgId, gpMopgLbOdTbl[i].u16GwinHst, u8Order * u8Gap);
        }
        DISP_DBG(DISP_DBG_LEVEL_HAL, "[%d] ID=%d, Win_st=%d, order=%d, attred=%d\n",i, gpMopgLbOdTbl[i].eMopgId,gpMopgLbOdTbl[i].u16GwinHst,gpMopgLbOdTbl[i].u8RealOrder,gpMopgLbOdTbl[i].bIsAttred);
    }
}


HalDispQueryRet_e _HalDispIfGetInfoInputPortEnable(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    bool *pbEnable = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pbEnable = (bool *)pCfg;

    if(pstInputPortContain->bEnable == 0 && *pbEnable == 1)
    {
        pstInputPortContain->u16FlipFrontPorchCnt = 0;
    }

    pstInputPortContain->bEnable = *pbEnable;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, __LINE__,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, En:%d\n", __FUNCTION__, __LINE__, *pbEnable);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void _HalDispIfSetMopgWinIsUsedForLbstart(HalDispMopgGwinId_e eMopgId,bool bAttred)
{
    int i=0;
    for(i=0;i<gbMopgInitNum;i++)//set line_buffer_start
    {
        if(gpMopgLbOdTbl[i].eMopgId == eMopgId)
        {
            gpMopgLbOdTbl[i].bIsAttred = bAttred;
        }
    }
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, MOPG num=%d in use, set gop=%d, en=%d\n", __FUNCTION__, __LINE__, gbMopgInitNum,eMopgId,bAttred);
    _HalDispIfSetAllMopgLineBufVal();
}

void _HalDispIfSetInputPortEnable(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    bool *pbEnable = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pbEnable = (bool *)pCfg;

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        //go to lb start algorithm
        _HalDispIfSetMopgWinIsUsedForLbstart((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, *pbEnable);

        HalDispMopgGwinEn((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, *pbEnable);

    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        HalDispMopsGwinEn(*pbEnable);
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

}

HalDispQueryRet_e _HalDispIfGetInfoInputPortAttr(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortAttr_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortAttr_t *)pCfg;

    memcpy(&pstInputPortContain->stAttr, pstHalInputPortCfg, sizeof(HalDispInputPortAttr_t));

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, __LINE__,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Disp(%d %d %d %d) Src(%d %d)\n",
        __FUNCTION__, __LINE__,
        pstHalInputPortCfg->stDispWin.u16X, pstHalInputPortCfg->stDispWin.u16Y,
        pstHalInputPortCfg->stDispWin.u16Width, pstHalInputPortCfg->stDispWin.u16Height,
        pstHalInputPortCfg->u16SrcWidth, pstHalInputPortCfg->u16SrcHeight);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    return enRet;
}


void _HalDispIfSetMopgLineBufOrder(HalDispMopgGwinId_e eMopgId,u16 Hstr, bool bEn, u16 Vstr)
{
    u8 i=0;
    bool bFoundOrder=0;
    bool bFoundId=0;
    HalDispMopgGwinId_e eTmpId=0;
    HalDispMopgGwinId_e eTmpId2=0;
    u16 u16TmpHstr=0;
    u16 u16TmpHstr2=0;
    u16 u16TmpVstr=0;
    u16 u16TmpVstr2=0;
    //u8 u8TmpOrder=0;
    bool bTmpAttred=0;
    bool bTmpAttred2=0;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, set MOPG_id=%d Hst=%d\n", __FUNCTION__, __LINE__, eMopgId,Hstr);

    for(i=0;i<gbMopgInitNum;i++)
    {
        if(i==(gbMopgInitNum-1))//last one case
        {
            if(!bFoundOrder)
            {
                bFoundId=1;
                bFoundOrder = 1;
                gpMopgLbOdTbl[i].eMopgId = eMopgId;
                gpMopgLbOdTbl[i].u16GwinHst = Hstr;
                gpMopgLbOdTbl[i].u16GwinVst = Vstr;
                //gpMopgLbOdTbl[i].bIsAttred = 1;
                gpMopgLbOdTbl[i].bIsAttred = bEn;
                break;
            }
        }
        if(!bFoundId)
        {
            if(!bFoundOrder)//id not found, order not found
            {
                if(gpMopgLbOdTbl[i].eMopgId ==eMopgId)
                {
                    bFoundId=1;
                    gpMopgLbOdTbl[i].eMopgId = gpMopgLbOdTbl[i+1].eMopgId;
                    gpMopgLbOdTbl[i].u16GwinHst = gpMopgLbOdTbl[i+1].u16GwinHst;
                    gpMopgLbOdTbl[i].u16GwinVst = gpMopgLbOdTbl[i+1].u16GwinVst;
                    gpMopgLbOdTbl[i].bIsAttred = gpMopgLbOdTbl[i+1].bIsAttred;
                    if(gpMopgLbOdTbl[i].u16GwinHst < Hstr)
                    {
                        bFoundOrder=0;
                    }
                    else
                    {
                        bFoundOrder = 1;
                        gpMopgLbOdTbl[i].eMopgId = eMopgId;
                        gpMopgLbOdTbl[i].u16GwinHst = Hstr;
                        gpMopgLbOdTbl[i].u16GwinVst = Vstr;
                        //gpMopgLbOdTbl[i].bIsAttred = 1;
                        gpMopgLbOdTbl[i].bIsAttred = bEn;
                    }
                }
                else
                {
                    if(gpMopgLbOdTbl[i].u16GwinHst < Hstr)
                    {
                        bFoundOrder=0;
                    }
                    else
                    {
                        bFoundOrder = 1;
                        eTmpId = gpMopgLbOdTbl[i].eMopgId;
                        u16TmpHstr = gpMopgLbOdTbl[i].u16GwinHst;
                        u16TmpVstr = gpMopgLbOdTbl[i].u16GwinVst;
                        bTmpAttred = gpMopgLbOdTbl[i].bIsAttred;
                        gpMopgLbOdTbl[i].eMopgId = eMopgId;
                        gpMopgLbOdTbl[i].u16GwinHst = Hstr;
                        gpMopgLbOdTbl[i].u16GwinVst = Vstr;
                        //gpMopgLbOdTbl[i].bIsAttred = 1;
                        gpMopgLbOdTbl[i].bIsAttred = bEn;
                    }
                }
            }
            else//id not found, order found
            {
                if(gpMopgLbOdTbl[i].eMopgId ==eMopgId)
                {
                    bFoundId=1;
                    gpMopgLbOdTbl[i].eMopgId = eTmpId;
                    gpMopgLbOdTbl[i].u16GwinHst = u16TmpHstr;
                    gpMopgLbOdTbl[i].u16GwinVst = u16TmpVstr;
                    gpMopgLbOdTbl[i].bIsAttred = bTmpAttred;
                }
                else
                {
                    bFoundId=0;
                    eTmpId2 = gpMopgLbOdTbl[i].eMopgId;
                    u16TmpHstr2 = gpMopgLbOdTbl[i].u16GwinHst;
                    u16TmpVstr2 = gpMopgLbOdTbl[i].u16GwinVst;
                    bTmpAttred2 = gpMopgLbOdTbl[i].bIsAttred;
                    gpMopgLbOdTbl[i].eMopgId = eTmpId;
                    gpMopgLbOdTbl[i].u16GwinHst = u16TmpHstr;
                    gpMopgLbOdTbl[i].u16GwinVst = u16TmpVstr;
                    gpMopgLbOdTbl[i].bIsAttred = bTmpAttred;
                    eTmpId = eTmpId2;
                    u16TmpHstr = u16TmpHstr2;
                    u16TmpVstr = u16TmpVstr2;
                    bTmpAttred = bTmpAttred2;
                }
            }
        }
        else
        {
            if(!bFoundOrder)//id found, order not found
            {
                gpMopgLbOdTbl[i].eMopgId = gpMopgLbOdTbl[i+1].eMopgId;
                gpMopgLbOdTbl[i].u16GwinHst = gpMopgLbOdTbl[i+1].u16GwinHst;
                gpMopgLbOdTbl[i].u16GwinVst = gpMopgLbOdTbl[i+1].u16GwinVst;
                gpMopgLbOdTbl[i].bIsAttred = gpMopgLbOdTbl[i+1].bIsAttred;
                if(gpMopgLbOdTbl[i].u16GwinHst < Hstr)
                {
                    bFoundOrder=0;
                }
                else
                {
                    bFoundOrder = 1;
                    gpMopgLbOdTbl[i].eMopgId = eMopgId;
                    gpMopgLbOdTbl[i].u16GwinHst = Hstr;
                    gpMopgLbOdTbl[i].u16GwinVst = Vstr;
                    //gpMopgLbOdTbl[i].bIsAttred = 1;
                    gpMopgLbOdTbl[i].bIsAttred = bEn;
                }
            }
            else//id found, order found
            {
                break;
            }
        }
    }

    u16TmpHstr=0;
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, MOPG num=%d in use\n", __FUNCTION__, __LINE__, gbMopgInitNum);

    _HalDispIfSetAllMopgLineBufVal();


}

void _HalDispIfSetInputPortAttr(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortAttr_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    u16 u16Hratio = 0x1000;
    u16 u16Vratio = 0x1000;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortAttr_t *)pCfg;

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->u16SrcWidth,
                                                                              pstHalInputPortCfg->u16SrcHeight);
        HalDispMopgSetGwinParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->stDispWin.u16X,
                                                                            pstHalInputPortCfg->stDispWin.u16Y,
                                                                            pstHalInputPortCfg->stDispWin.u16Width,
                                                                            pstHalInputPortCfg->stDispWin.u16Height);
        _HalDispIfSetMopgLineBufOrder((HalDispMopgGwinId_e)pstInputPortContain->u32PortId,pstHalInputPortCfg->stDispWin.u16X
                                                                                         ,pstInputPortContain->bEnable, pstHalInputPortCfg->stDispWin.u16Y);
        if(pstHalInputPortCfg->stDispWin.u16Width > pstHalInputPortCfg->u16SrcWidth)
        {
            u16Hratio = ((pstHalInputPortCfg->u16SrcWidth*4096)/pstHalInputPortCfg->stDispWin.u16Width);
            HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
        }
        else
        {
            u16Hratio = 0x1000;
            HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
        }
        if(pstHalInputPortCfg->stDispWin.u16Height > pstHalInputPortCfg->u16SrcHeight)
        {
            u16Vratio = ((pstHalInputPortCfg->u16SrcHeight*4096)/pstHalInputPortCfg->stDispWin.u16Height);
            HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
        }
        else
        {
            u16Vratio = 0x1000;
            HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
        }
    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        HalDispMopsSetSourceParam(pstHalInputPortCfg->u16SrcWidth,
                                  pstHalInputPortCfg->u16SrcHeight);
        HalDispMopsSetGwinParam(pstHalInputPortCfg->stDispWin.u16X,
                                pstHalInputPortCfg->stDispWin.u16Y,
                                pstHalInputPortCfg->stDispWin.u16Width,
                                pstHalInputPortCfg->stDispWin.u16Height);
        if(pstHalInputPortCfg->stDispWin.u16Width > pstHalInputPortCfg->u16SrcWidth)
        {
            u16Hratio = ((pstHalInputPortCfg->u16SrcWidth*4096)/pstHalInputPortCfg->stDispWin.u16Width);
            HalDispMopsSetHScaleFac(u16Hratio);
        }
        else
        {
            u16Hratio = 0x1000;
            HalDispMopsSetHScaleFac(u16Hratio);
        }
        if(pstHalInputPortCfg->stDispWin.u16Height > pstHalInputPortCfg->u16SrcHeight)
        {
            u16Vratio = ((pstHalInputPortCfg->u16SrcHeight*4096)/pstHalInputPortCfg->stDispWin.u16Height);
            HalDispMopsSetVScaleFac(u16Vratio);
        }
        else
        {
            u16Vratio = 0x1000;
            HalDispMopsSetVScaleFac(u16Vratio);
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortShow(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortShow(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoInputPortHide(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortHide(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoInputPortBegin(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortBegin(void *pCtx, void *pCfg)
{

}

HalDispQueryRet_e _HalDispIfGetInfoInputPortEnd(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
    return enRet;
}

void _HalDispIfSetInputPortEnd(void *pCtx, void *pCfg)
{

}

void _HalDispIfSetMopRotImiAddrManage(bool bMopRotId, u32 u32Ysize, u32 u32Csize)//Id=0: Rot0; Id=1: Rot1
{
    u32 u32TmpSize=0;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, rot_id=%d, Ysize=0x%lx, Csize=0x%lx\n",
            __FUNCTION__, __LINE__,
            bMopRotId,u32Ysize,u32Csize);
    //imi property: Rot0_Y -> Rot0_C -> Rot1_Y -> Rot1_C
    if(bMopRotId==0)//Rot0
    {
        u32TmpSize = u32Rot1ImiCaddr - u32Rot1ImiYaddr;
        u32Rot0ImiCaddr = u32Rot0ImiYaddr + u32Ysize;
        u32Rot1ImiYaddr = u32Rot0ImiCaddr + u32Csize;
        u32Rot1ImiCaddr = u32Rot1ImiYaddr + u32TmpSize;
    }
    else//Rot1
    {
        u32Rot1ImiCaddr = u32Rot1ImiYaddr + u32Ysize;
    }
}

HalDispQueryRet_e _HalDispIfGetInfoInputPortFlip(void *pCtx, void *pCfg)
{
    u16 i;
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVideoFrameData_t *pstFramedata = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxDeviceContain_t *pstDeviceContain = NULL;
    HalDispTimeZoneType_e enTimeZone;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstDeviceContain = pstDispCtxCfg->pstCtxContain->pstDevContain[0];
    pstFramedata = (HalDispVideoFrameData_t *)pCfg;

    // The new address is taken over in the front porch. The rotation works through the active time too.
    enTimeZone = __HalDispIfGetTimeZoneType(pstDeviceContain);
    if(enTimeZone == E_HAL_DISP_TIMEZONE_FRONTPORCH ||
       (_gstMopgRotRec.bRotEn && enTimeZone == E_HAL_DISP_TIMEZONE_ACTIVE))
    {
        pstInputPortContain->u16FlipFrontPorchCnt++;
        DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Flip at %s\n", __FUNCTION__, __LINE__, PARSING_HAL_TIMEZONE(enTimeZone));
        return E_HAL_DISP_QUERY_RET_IMPLICIT_ERR;
    }

    memcpy(&pstInputPortContain->stFrameData, pstFramedata, sizeof(HalDispVideoFrameData_t));

    for(i=0; i<3; i++)
     {
         if(pstInputPortContain->stFrameData.au64PhyAddr[i]&0xF)//physical address should be 16 align
         {
             enRet = E_HAL_DISP_QUERY_RET_CFGERR;
             DISP_ERR("%s %d, PHY_ADDR should be 16 align, addr[%d](%08llx)\n", __FUNCTION__, __LINE__,i, pstInputPortContain->stFrameData.au64PhyAddr[i]);
         }

         if(pstInputPortContain->stFrameData.au32Stride[i]&0xF)//stride should be 16 align
         {
             enRet = E_HAL_DISP_QUERY_RET_CFGERR;
             DISP_ERR("%s %d, Stride should be 16 align, addr[%d](%ld)\n", __FUNCTION__, __LINE__,i, pstInputPortContain->stFrameData.au32Stride[i]);
         }
     }

    if(pstFramedata->ePixelFormat == E_HAL_DISP_PIXEL_FRAME_YUV422_YUYV ||
       pstFramedata->ePixelFormat == E_HAL_DISP_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        for(i=0; i<3; i++)
        {
            pstInputPortContain->stFrameData.au32Stride[i] /= 2;

           if(i==1)
           {
               pstInputPortContain->stFrameData.au64PhyAddr[1] =
                pstInputPortContain->stFrameData.au64PhyAddr[0] + 0x10;
           }
        }
    }

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Fmt:%s, PhyAddr(%08llx, %08llx, %08llx), Stride(%ld %ld %ld)\n",
        __FUNCTION__, __LINE__,
        PARSING_HAL_PIXEL_FMT(pstInputPortContain->stFrameData.ePixelFormat),
        pstInputPortContain->stFrameData.au64PhyAddr[0], pstInputPortContain->stFrameData.au64PhyAddr[1], pstInputPortContain->stFrameData.au64PhyAddr[2],
        pstInputPortContain->stFrameData.au32Stride[0], pstInputPortContain->stFrameData.au32Stride[1], pstInputPortContain->stFrameData.au32Stride[2]);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    return enRet;
}

void _HalDispIfSetInputPortFlip(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    u64 u64Yaddr=0;
    u64 u64Caddr=0;
    u8 u8AddrOffset=0;
    u16 u16tempRotInW = 0;
    u16 u16RotDummyPix = 0;
    u16 u16tempRotInH = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;

    //Y Address, after counting crop, Yaddr = Yaddr + offset_y*stride + offset_x
    u64Yaddr = pstInputPortContain->stFrameData.au64PhyAddr[0] +
               pstInputPortContain->stCrop.u16Y * pstInputPortContain->stFrameData.au32Stride[0]+
               pstInputPortContain->stCrop.u16X;
    //C Address, after counting crop, Caddr = Caddr + offset_y/2*stride + offset_x
    u64Caddr = pstInputPortContain->stFrameData.au64PhyAddr[1] +
               (pstInputPortContain->stCrop.u16Y/2) * pstInputPortContain->stFrameData.au32Stride[0]+
               pstInputPortContain->stCrop.u16X;

    u8AddrOffset = (u8)(pstInputPortContain->stCrop.u16X & 0xF);

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
        {
            u16tempRotInW = pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }
            //rot_r source_width=source_width align 16
            HalDispMopRot0SourceWidth(u16tempRotInW);
            //calculate width in imi (mop pitch)(~source height)
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            //pitch is the same as source height, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispIfSetMopRotImiAddrManage(0, (u16tempRotInH*16), (u16tempRotInH*8));

            //set rot_r read address
            HalDispMopRot0SetReadYAddr(u64Yaddr);
            HalDispMopRot0SetReadCAddr(u64Caddr);
            //set rot_r write imi address
            HalDispMopRot0SetWriteYAddr(u32Rot0ImiYaddr);
            HalDispMopRot0SetWriteCAddr(u32Rot0ImiCaddr);
            //set MOPG read imi address
            HalDispMopgSetYAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiYaddr);
            HalDispMopgSetCAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u32Rot0ImiCaddr);
            //pitch is set in rotate/crop config
            //crop offset 16 change to dummy pixel in imi
            HalDispMopRot0SetPixDummy(u8AddrOffset);

            //reset Rot1 imi address because the change in management function
            //set rot_r write imi address
            HalDispMopRot1SetWriteYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopRot1SetWriteCAddr((u32)u32Rot1ImiCaddr);
            //set MOPG read imi address
            HalDispMopsSetYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopsSetCAddr((u32)u32Rot1ImiCaddr);

        }
        else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
        {
            u16tempRotInW = pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }
            //rot_r source_width=source_width align 16
            HalDispMopRot0SourceWidth(u16tempRotInW);
            //calculate width in imi (mop pitch)(~source height)
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            //pitch is the same as source height, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispIfSetMopRotImiAddrManage(0, (u16tempRotInH*16), (u16tempRotInH*8));

            //set rot_r read address
            HalDispMopRot0SetReadYAddr(u64Yaddr);
            HalDispMopRot0SetReadCAddr(u64Caddr);
            //set rot_r write imi address
            HalDispMopRot0SetWriteYAddr((u32)u32Rot0ImiYaddr);
            HalDispMopRot0SetWriteCAddr((u32)u32Rot0ImiCaddr);
            //set MOPG read imi address
            HalDispMopgSetYAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, (u32)u32Rot0ImiYaddr);
            HalDispMopgSetCAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, (u32)u32Rot0ImiCaddr);
            //pitch is set in rotate/crop config
            //crop offset 16 change to cooperated with dummy pixel in imi
            u8AddrOffset = u16tempRotInW-u8AddrOffset-pstInputPortContain->stAttr.u16SrcWidth;
            HalDispMopRot0SetPixDummy(u8AddrOffset);

            //reset Rot1 imi address because the change in management function
            //set rot_r write imi address
            HalDispMopRot1SetWriteYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopRot1SetWriteCAddr((u32)u32Rot1ImiCaddr);
            //set MOPG read imi address
            HalDispMopsSetYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopsSetCAddr((u32)u32Rot1ImiCaddr);
        }
        else
        {
            HalDispMopgSetYAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u64Yaddr);
            HalDispMopgSetCAddr((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u64Caddr);
            HalDispMopgSetPitch((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstInputPortContain->stFrameData.au32Stride[0]);
            HalDispMopgSetAddr16Offset((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u8AddrOffset);
            if(u8AddrOffset)
            {
                HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                    pstInputPortContain->stAttr.u16SrcWidth + u8AddrOffset, pstInputPortContain->stAttr.u16SrcHeight);
            }
        }
    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
        {
            u16tempRotInW = pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }
            //rot_r source_width=source_width align 16
            HalDispMopRot1SourceWidth(u16tempRotInW);
            //calculate width in imi (mop pitch)(~source height)
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            //pitch is the same as source height, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispIfSetMopRotImiAddrManage(1, (u16tempRotInH*16), (u16tempRotInH*8));
            //set rot_r read address
            HalDispMopRot1SetReadYAddr(u64Yaddr);
            HalDispMopRot1SetReadCAddr(u64Caddr);
            //set rot_r write imi address
            HalDispMopRot1SetWriteYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopRot1SetWriteCAddr((u32)u32Rot1ImiCaddr);
            //set MOPG read imi address
            HalDispMopsSetYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopsSetCAddr((u32)u32Rot1ImiCaddr);
            //pitch is set in rotate/crop config
            //crop offset 16 change to dummy pixel in imi
            HalDispMopRot1SetPixDummy(u8AddrOffset);
        }
        else if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270)
        {
            u16tempRotInW = pstInputPortContain->stAttr.u16SrcWidth;
            u16RotDummyPix = (u16tempRotInW & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInW = ((u16tempRotInW>>4) + 1)<<4;
            }
            //rot_r source_width=source_width align 16
            HalDispMopRot1SourceWidth(u16tempRotInW);
            //calculate width in imi (mop pitch)(~source height)
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            //pitch is the same as source height, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            _HalDispIfSetMopRotImiAddrManage(1, (u16tempRotInH*16), (u16tempRotInH*8));
            //set rot_r read address
            HalDispMopRot1SetReadYAddr(u64Yaddr);
            HalDispMopRot1SetReadCAddr(u64Caddr);
            //set rot_r write imi address
            HalDispMopRot1SetWriteYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopRot1SetWriteCAddr((u32)u32Rot1ImiCaddr);
            //set MOPG read imi address
            HalDispMopsSetYAddr((u32)u32Rot1ImiYaddr);
            HalDispMopsSetCAddr((u32)u32Rot1ImiCaddr);
            //pitch is set in rotate/crop config
            //crop offset 16 change to cooperated with dummy pixel in imi
            u8AddrOffset = u16tempRotInW-u8AddrOffset-pstInputPortContain->stAttr.u16SrcWidth;
            HalDispMopRot1SetPixDummy(u8AddrOffset);
        }
        else
        {
            HalDispMopsSetYAddr(u64Yaddr);
            HalDispMopsSetCAddr(u64Caddr);
            HalDispMopsSetPitch(pstInputPortContain->stFrameData.au32Stride[0]);
            HalDispMopsSetAddr16Offset(u8AddrOffset);
            if(u8AddrOffset)
            {
                HalDispMopsSetSourceParam(pstInputPortContain->stAttr.u16SrcWidth + u8AddrOffset, pstInputPortContain->stAttr.u16SrcHeight);
            }
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }
}


HalDispQueryRet_e _HalDispIfGetInfoInputPortRotate(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortRotate_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    s32 imi_ret;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortRotate_t *)pCfg;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, video_id=%ld, Port_id:%ld settings\n", __FUNCTION__, __LINE__,pstVidLayerContain->u32VidLayerId, pstInputPortContain->u32PortId);

    if(!bImiInit)
    {
        imi_ret = DrvDispOsImiHeapAlloc(0xC000, &u32MopRotImiTotalAddr);
        if(imi_ret)
        {
            DISP_ERR("%s %d, imi_heap init Rot 0x4000 fail, err=%ld\n", __FUNCTION__, __LINE__, imi_ret);
        }
        u32Rot0ImiYaddr=(u32)u32MopRotImiTotalAddr;
        u32Rot0ImiCaddr=(u32)u32MopRotImiTotalAddr;
        u32Rot1ImiYaddr=(u32)u32MopRotImiTotalAddr;
        u32Rot1ImiCaddr=(u32)u32MopRotImiTotalAddr;
        bImiInit=1;
    }

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        if((_gstMopgRotRec.bRotEn)&&(pstInputPortContain->u32PortId!=_gstMopgRotRec.eMopgId))
        {
            DISP_ERR("%s error, MOPG rotate only support one window\n", __FUNCTION__);
            DISP_ERR("%s %d, MOPG rotate is used by mopg_id=%d\n", __FUNCTION__, __LINE__, _gstMopgRotRec.eMopgId);
            return E_HAL_DISP_QUERY_RET_CFGERR;
        }
        else
        {
            if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
            {
                _gstMopgRotRec.bRotEn = 0;
            }
            else if((pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)||
                    (pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270))
            {
                _gstMopgRotRec.bRotEn = 1;
            }
            else
            {
                _gstMopgRotRec.bRotEn = 0;
                DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, __LINE__, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
                return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            }
            _gstMopgRotRec.eMopgId = (HalDispMopgGwinId_e)pstInputPortContain->u32PortId;
            _gstMopgRotRec.stRotAng = pstHalInputPortCfg->enRotate;
        }
    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        if((pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_NONE)&&
           (pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_90)&&
           (pstHalInputPortCfg->enRotate!=E_HAL_DISP_ROTATE_270))
        {
            DISP_ERR("%s %d, MOPS %s is not supported\n", __FUNCTION__, __LINE__, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
            return E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        }
    }
    else
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    memcpy(&pstInputPortContain->stRot, pstHalInputPortCfg, sizeof(HalDispInputPortRotate_t));

    return enRet;
}

void _HalDispIfSetInputPortRotate(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispInputPortRotate_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    u16 u16Hratio = 0x1000;
    u16 u16Vratio = 0x1000;
    u16 u16tempRotInH = 0;
    u16 u16RotDummyPix = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispInputPortRotate_t *)pCfg;

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
   (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
        {
            HalDispMopRot0En(FALSE);
            HalDispMopRot0SetRotateMode(pstHalInputPortCfg->enRotate);
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)
        {
            HalDispMopRot0En(TRUE);
            HalDispMopRot0SetRotateMode(pstHalInputPortCfg->enRotate);
            //Rot_r input_width=pitch, height=source_height align 16
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopgSetPitch((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempRotInH);

            HalDispMopgSetAddr16Offset((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16RotDummyPix);

            //rotate, exchange source W&H
            HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                                       pstInputPortContain->stAttr.u16SrcHeight,
                                       pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270)
        {
            HalDispMopRot0En(TRUE);
            HalDispMopRot0SetRotateMode(pstHalInputPortCfg->enRotate);
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopgSetPitch((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempRotInH);

            //rotate, exchange source W&H
            HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId,
                                       pstInputPortContain->stAttr.u16SrcHeight,
                                       pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }

            //reset to 0, 270 no need
            HalDispMopgSetAddr16Offset((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0);
        }
        else
        {
            HalDispMopRot0En(FALSE);
            HalDispMopRot0SetRotateMode(E_HAL_DISP_ROTATE_NONE);
            DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, __LINE__, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
        }

    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_NONE)
        {
            HalDispMopRot1En(FALSE);
            HalDispMopRot1SetRotateMode(pstHalInputPortCfg->enRotate);
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_90)
        {
            HalDispMopRot1En(TRUE);
            HalDispMopRot1SetRotateMode(pstHalInputPortCfg->enRotate);
            //Rot_r input_width=pitch, height=source_height align 16
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(u16tempRotInH);

            HalDispMopsSetAddr16Offset(u16RotDummyPix);

            //rotate, exchange source W&H
            HalDispMopsSetSourceParam(pstInputPortContain->stAttr.u16SrcHeight,
                                      pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(u16Vratio);
            }
        }
        else if(pstHalInputPortCfg->enRotate==E_HAL_DISP_ROTATE_270)
        {
            HalDispMopRot1En(TRUE);
            HalDispMopRot1SetRotateMode(pstHalInputPortCfg->enRotate);
            //Rot_r input_width=pitch, height=source_height align 16
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(u16tempRotInH);

            //rotate, exchange source W&H
            HalDispMopsSetSourceParam(pstInputPortContain->stAttr.u16SrcHeight,
                                      pstInputPortContain->stAttr.u16SrcWidth);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstInputPortContain->stAttr.u16SrcHeight)
            {
                u16Hratio = ((pstInputPortContain->stAttr.u16SrcHeight*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstInputPortContain->stAttr.u16SrcWidth)
            {
                u16Vratio = ((pstInputPortContain->stAttr.u16SrcWidth*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(u16Vratio);
            }

            //reset to 0, 270 no need
            HalDispMopsSetAddr16Offset(0);
        }
        else
        {
            HalDispMopRot1En(FALSE);
            HalDispMopRot1SetRotateMode(E_HAL_DISP_ROTATE_NONE);
            DISP_ERR("%s %d, MOPG %s is not supported\n", __FUNCTION__, __LINE__, PARSING_MOP_ROT_ANGLE(pstHalInputPortCfg->enRotate));
        }
    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

}

HalDispQueryRet_e _HalDispIfGetInfoInputPortCrop(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVidWinRect_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstHalInputPortCfg = (HalDispVidWinRect_t *)pCfg;

    if((pstHalInputPortCfg->u16X&0x1)||
       (pstHalInputPortCfg->u16Y&0x1)||
       (pstHalInputPortCfg->u16Width&0x1)||
       (pstHalInputPortCfg->u16Height&0x1))//crop parameters should be all 2 align
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, crop parameters should be 2 align\n", __FUNCTION__, __LINE__);
        DISP_ERR("%s %d, Crop(%d %d %d %d) not support\n",
        __FUNCTION__, __LINE__,
        pstHalInputPortCfg->u16X, pstHalInputPortCfg->u16Y,
        pstHalInputPortCfg->u16Width, pstHalInputPortCfg->u16Height);
    }

    memcpy(&pstInputPortContain->stCrop, pstHalInputPortCfg, sizeof(HalDispVidWinRect_t));

    pstInputPortContain->stAttr.u16SrcWidth = pstHalInputPortCfg->u16Width;
    pstInputPortContain->stAttr.u16SrcHeight = pstHalInputPortCfg->u16Height;

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Crop(%d %d %d %d)\n",
        __FUNCTION__, __LINE__,
        pstHalInputPortCfg->u16X, pstHalInputPortCfg->u16Y,
        pstHalInputPortCfg->u16Width, pstHalInputPortCfg->u16Height);

    if(pstInputPortContain->u32PortId > E_HAL_DISP_MOPG_ID_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }

    return enRet;
}
void _HalDispIfSetInputPortCrop(void *pCtx, void *pCfg)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispVidWinRect_t *pstHalInputPortCfg = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain;
    u16 u16Hratio = 0x1000;
    u16 u16Vratio = 0x1000;
    u16 u16tempRotInH = 0;
    u16 u16RotDummyPix = 0;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstInputPortContain = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32Idx];
    pstVidLayerContain = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    pstHalInputPortCfg = (HalDispVidWinRect_t *)pCfg;

    if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPG_ID)&&
       (pstInputPortContain->u32PortId < E_HAL_DISP_MOPG_ID_NUM))//mopg
    {
        if((pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)||
           (pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270))//rotate case
        {
            //rotate, exchange source W&H
            HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->u16Height,
                                                                                  pstHalInputPortCfg->u16Width);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Height)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Width)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }

            //Rot_r input_width=pitch, height=source_height align 16
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot0SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopgSetPitch((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16tempRotInH);

            if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
            {
                HalDispMopgSetAddr16Offset((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16RotDummyPix);
            }
            else
            {
                //reset to 0, 270 no need
                HalDispMopgSetAddr16Offset((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, 0);
            }
        }
        else//not rotate case
        {
            HalDispMopgSetSourceParam((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, pstHalInputPortCfg->u16Width,
                                                                                  pstHalInputPortCfg->u16Height);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Width)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopgSetHScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Height)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopgSetVScaleFac((HalDispMopgGwinId_e)pstInputPortContain->u32PortId, u16Vratio);
            }
        }
    }
    else if((pstVidLayerContain->u32VidLayerId==E_HAL_DISP_LAYER_MOPS_ID)&&
            (pstInputPortContain->u32PortId == E_HAL_DISP_MOPS_ID_00))//mops
    {
        if((pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)||
           (pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_270))//rotate case
        {
            //rotate, exchange source W&H
            HalDispMopsSetSourceParam(pstHalInputPortCfg->u16Height,
                                      pstHalInputPortCfg->u16Width);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Height)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Width)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(u16Vratio);
            }
            //Rot_r input_width=pitch, height=source_height align 16
            u16tempRotInH = pstInputPortContain->stAttr.u16SrcHeight;
            u16RotDummyPix = (u16tempRotInH & 0xF);
            if(u16RotDummyPix)
            {
                u16tempRotInH = ((u16tempRotInH>>4) + 1)<<4;
            }
            HalDispMopRot1SourceHeight(u16tempRotInH);
            //pitch is the same as source width, but 256 align
            if((u16tempRotInH & 0xFF))
            {
                u16tempRotInH = ((u16tempRotInH>>8) + 1)<<8;
            }
            HalDispMopsSetPitch(u16tempRotInH);

            if(pstInputPortContain->stRot.enRotate==E_HAL_DISP_ROTATE_90)
            {
                HalDispMopsSetAddr16Offset(u16RotDummyPix);
            }
            else
            {
                //reset to 0, 270 no need
                HalDispMopsSetAddr16Offset(0);
            }
        }
        else//not rotate case
        {
            HalDispMopsSetSourceParam(pstHalInputPortCfg->u16Width,
                                      pstHalInputPortCfg->u16Height);
            if(pstInputPortContain->stAttr.stDispWin.u16Width > pstHalInputPortCfg->u16Width)
            {
                u16Hratio = ((pstHalInputPortCfg->u16Width*4096)/pstInputPortContain->stAttr.stDispWin.u16Width);
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            else
            {
                u16Hratio = 0x1000;
                HalDispMopsSetHScaleFac(u16Hratio);
            }
            if(pstInputPortContain->stAttr.stDispWin.u16Height > pstHalInputPortCfg->u16Height)
            {
                u16Vratio = ((pstHalInputPortCfg->u16Height*4096)/pstInputPortContain->stAttr.stDispWin.u16Height);
                HalDispMopsSetVScaleFac(u16Vratio);
            }
            else
            {
                u16Vratio = 0x1000;
                HalDispMopsSetVScaleFac(u16Vratio);
            }
        }

    }
    else
    {
        DISP_ERR("%s %d, Port_id:%ld not support\n", __FUNCTION__, __LINE__, pstInputPortContain->u32PortId);
    }
}


HalDispQueryRet_e _HalDispIfGetInfoClkGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    HalDispClkConfig_t *pHalClkCfg = (HalDispClkConfig_t *)pCfg;
    u32 u32ClkRate;
    bool bEn;

    pHalClkCfg->u32Num = HAL_DISP_CLK_NUM;

    HalDispMopGetClk(&bEn, &u32ClkRate);
    pHalClkCfg->bEn[0] = bEn;
    pHalClkCfg->u32Rate[0] = u32ClkRate;

#if defined(HDMITX_VGA_SUPPORTED)
    HalDispGetClkHdmi(&bEn, &u32ClkRate);
    pHalClkCfg->bEn[1] = bEn;
    pHalClkCfg->u32Rate[1] = u32ClkRate;

    HalDispGetClkDac(&bEn, &u32ClkRate);
    pHalClkCfg->bEn[2] = bEn;
    pHalClkCfg->u32Rate[2] = u32ClkRate;

    HalDispGetClkDisp432(&bEn, &u32ClkRate);
    pHalClkCfg->bEn[3] = bEn;
    pHalClkCfg->u32Rate[3] = u32ClkRate;


    HalDispGetClkDisp216(&bEn, &u32ClkRate);
    pHalClkCfg->bEn[4] = bEn;
    pHalClkCfg->u32Rate[4] = u32ClkRate;


    DISP_DBG(DISP_DBG_LEVEL_HAL,"%s %d, Num:%ld, Mop(%d, %ld), Hdmi(%d, %ld), Dac(%d, %ld), Disp432(%d, %ld), Disp216(%d, %ld)\n",
        __FUNCTION__, __LINE__,
        pHalClkCfg->u32Num,
        pHalClkCfg->bEn[0], pHalClkCfg->u32Rate[0],
        pHalClkCfg->bEn[1], pHalClkCfg->u32Rate[1],
        pHalClkCfg->bEn[2], pHalClkCfg->u32Rate[2],
        pHalClkCfg->bEn[3], pHalClkCfg->u32Rate[3],
        pHalClkCfg->bEn[4], pHalClkCfg->u32Rate[4]);
#else
    DISP_DBG(DISP_DBG_LEVEL_HAL,"%s %d, Num:%ld, Mop(%d, %ld)\n",
        __FUNCTION__, __LINE__,
        pHalClkCfg->u32Num,
        pHalClkCfg->bEn[0], pHalClkCfg->u32Rate[0]);
#endif
    return enRet;
}

void _HalDispIfSetClkGet(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoClkSet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    HalDispClkConfig_t *pHalClkCfg = (HalDispClkConfig_t *)pCfg;

    if(pHalClkCfg->u32Num != HAL_DISP_CLK_NUM)
    {
        enRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Clk Num is not Correct %ld != %d\n",
            __FUNCTION__, __LINE__, pHalClkCfg->u32Num, HAL_DISP_CLK_NUM);
    }

    return enRet;
}

void _HalDispIfSetClkSet(void *pCtx, void *pCfg)
{
    HalDispClkConfig_t *pHalClkCfg = (HalDispClkConfig_t *)pCfg;

    HalDispMopSetClk(pHalClkCfg->bEn[0], pHalClkCfg->u32Rate[0]);

#if defined(HDMITX_VGA_SUPPORTED)
    HalDispSetClkHdmi(pHalClkCfg->bEn[1], pHalClkCfg->u32Rate[1]);
    HalDispSetClkDac(pHalClkCfg->bEn[2], pHalClkCfg->u32Rate[2]);
    HalDispSetClkDisp432(pHalClkCfg->bEn[3], pHalClkCfg->u32Rate[3]);
    HalDispSetClkDisp216(pHalClkCfg->bEn[4], pHalClkCfg->u32Rate[4]);
    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Mop(%d, %ld), Hdmi(%d, %ld), Dac(%d, %ld), Disp432(%d, %ld), Disp216(%d, %ld)\n",
        __FUNCTION__, __LINE__,
        pHalClkCfg->bEn[0], pHalClkCfg->u32Rate[0],
        pHalClkCfg->bEn[1], pHalClkCfg->u32Rate[1],
        pHalClkCfg->bEn[2], pHalClkCfg->u32Rate[2],
        pHalClkCfg->bEn[3], pHalClkCfg->u32Rate[3],
        pHalClkCfg->bEn[4], pHalClkCfg->u32Rate[4]);
#else
    HalDispSetClkDisp432(pHalClkCfg->bEn[1], pHalClkCfg->u32Rate[1]);
    HalDispSetClkDisp216(pHalClkCfg->bEn[2], pHalClkCfg->u32Rate[2]);

    DISP_DBG(DISP_DBG_LEVEL_HAL, "%s %d, Mop(%d, %ld), Disp432(%d, %ld), Disp216(%d, %ld)\n",
        __FUNCTION__, __LINE__,
        pHalClkCfg->bEn[0], pHalClkCfg->u32Rate[0],
        pHalClkCfg->bEn[1], pHalClkCfg->u32Rate[1],
        pHalClkCfg->bEn[2], pHalClkCfg->u32Rate[2]);
#endif
}

HalDispQueryRet_e _HalDispIfGetInfoPqSet(void *pCtx, void *pCfg)
{
    HalDispPqConfig_t *pstPqCfg = (HalDispPqConfig_t *)pCfg;
    HalDispPqHwContext_t *pstPqHwCtx = NULL;
    DrvDispOsTextConfig_t *pstTxtCfg;
    u16 u16Id;
    u32 i;

    if(pstPqCfg->pData == NULL)
    {
        return E_HAL_DISP_QUERY_RET_CFGERR;
    }

    if(pstPqCfg->u32PqFlags & E_HAL_DISP_PQ_FLAG_ID)
    {
        if(pstPqCfg->u32DataSize != sizeof(u32) || HalDispPqSetHwCtxId(*(u32 *)pstPqCfg->pData) == FALSE)
        {
            return E_HAL_DISP_QUERY_RET_CFGERR;
        }
        return E_HAL_DISP_QUERY_RET_OK;
    }

    pstTxtCfg = (DrvDispOsTextConfig_t *)pstPqCfg->pData;
    for(i=0; i<pstTxtCfg->u32Size; i++)
    {
        if(DrvDispOsStrCmp(pstTxtCfg->pstItem[i].pu8Name, "pq_id") == 0)
        {
            DrvDispOsStrToL(pstTxtCfg->pstItem[i].pu8Value, 0, &u16Id);
            if(HalDispPqSetHwCtxId(u16Id) == FALSE)
            {
                return E_HAL_DISP_QUERY_RET_CFGERR;
            }
        }
    }

    HalDispPqGetHwCtx(&pstPqHwCtx);
    __HalDispIfUpdatePqConfig(pstTxtCfg, pstPqHwCtx, pstPqCfg->u32PqFlags);

    if(pstPqCfg->u32PqFlags & E_HAL_DISP_PQ_FLAG_PEAKING)
    {
        pstPqHwCtx->u8Band1Osd50 = pstPqHwCtx->stPeakingCfg.u8Band1Coef;
        pstPqHwCtx->u8Band2Osd50 = pstPqHwCtx->stPeakingCfg.u8Band2Coef;
    }

    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetPqSet(void *pCtx, void *pCfg)
{
    HalDispPqConfig_t *pstPqCfg = (HalDispPqConfig_t *)pCfg;
    HalDispPqHwContext_t *pstPqHwCtx = NULL;
    HalDispPqFlag_e enPqType;

    HalDispPqGetHwCtx(&pstPqHwCtx);
    enPqType = pstPqCfg->u32PqFlags;

    if(enPqType & E_HAL_DISP_PQ_FLAG_ID)
    {
        // write again everything this set has
        enPqType = pstPqHwCtx->enFlag;
        pstPqHwCtx->stBwExtCfg.bUpdate = 1;
        pstPqHwCtx->stLpfCfg.bUpdate = 1;
        pstPqHwCtx->stDlcDcrCfg.bUpdate = 1;
        pstPqHwCtx->stHCoringCfg.bUpdate = 1;
        pstPqHwCtx->stPeakingCfg.bUpdate = 1;
        pstPqHwCtx->stPeakingCfg.u8Band1Coef = pstPqHwCtx->u8Band1Osd50;
        pstPqHwCtx->stPeakingCfg.u8Band2Coef = pstPqHwCtx->u8Band2Osd50;
        pstPqHwCtx->stFccCfg.bUpdate = 1;
        pstPqHwCtx->stGammaCfg.bUpdate = 1;
        pstPqHwCtx->st3x3MatrixCfg.bUpdate = 1;
        pstPqHwCtx->stPictureCfg.bUpdate = 1;
        pstPqHwCtx->stColorMatrixCfg.bUpdate = 1;
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_BW)
    {
        HalDispPqSetBwExtensionConfig(&pstPqHwCtx->stBwExtCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_DLC_DCR)
    {
        HalDispPqSetDlcDcrConfig(&pstPqHwCtx->stDlcDcrCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_LPF)
    {
        HalDispPqSetLpfConfig(&pstPqHwCtx->stLpfCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_HCORING)
    {
        HalDispPqSetHCoringConfig(&pstPqHwCtx->stHCoringCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_PEAKING)
    {
        HalDispPqSetPeaking(&pstPqHwCtx->stPeakingCfg);
        __HalDispIfSetNonLinearCurveOsd50Sharpness(pstPqHwCtx->u8Band1Osd50, pstPqHwCtx->u8Band2Osd50);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_FCC)
    {
        HalDispPqSetFccConfig(&pstPqHwCtx->stFccCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_GAMMA)
    {
        HalDispPqSetGammaConfig(&pstPqHwCtx->stGammaCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_3X3MATRIX)
    {
        HalDispPqSet3x3MatrixConfig(&pstPqHwCtx->st3x3MatrixCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_PICTURE)
    {
        HalDispPqSetPictureConfig(&pstPqHwCtx->stPictureCfg);
        __HalDispIfSetNonLinearCurveOsd50Color(&pstPqHwCtx->stPictureCfg);
    }

    if(enPqType & E_HAL_DISP_PQ_FLAG_COLORMATRIX)
    {
        HalDispPqSetColorMatrixConfig(&pstPqHwCtx->stColorMatrixCfg);
    }
}

HalDispQueryRet_e _HalDispIfGetInfoPqGet(void *pCtx, void *pCfg)
{
    HalDispQueryRet_e enRet = E_HAL_DISP_QUERY_RET_OK;
    HalDispPqHwContext_t *pstPqHwCtx = NULL;
    HalDispPqConfig_t *pstPqCfg = (HalDispPqConfig_t *)pCfg;
    u8 i;
    u8 *pu8Buf = (u8 *)pstPqCfg->pData;

    HalDispPqGetHwCtx(&pstPqHwCtx);
    HAL_DISP_SPRINTF_STRCAT(pu8Buf, "Flag:%x \n", pstPqHwCtx->enFlag);

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_BW)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- BW Extension --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "bs2sbri", pstPqHwCtx->stBwExtCfg.u8Bw2sbri);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "ble_en", pstPqHwCtx->stBwExtCfg.u8BleEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "black_start", pstPqHwCtx->stBwExtCfg.u8BlackStart);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "black_slop", pstPqHwCtx->stBwExtCfg.u8BlackSlop);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "wle_en", pstPqHwCtx->stBwExtCfg.u8WleEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "white_start", pstPqHwCtx->stBwExtCfg.u8WhiteStart);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "white_slop", pstPqHwCtx->stBwExtCfg.u8WhiteSlop);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_LPF)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- LPF --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "LpfY", pstPqHwCtx->stLpfCfg.u8LpfY);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "LpfC", pstPqHwCtx->stLpfCfg.u8LpfC);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_DLC_DCR)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- DLC / DCR --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dcr_En", pstPqHwCtx->stDlcDcrCfg.u16DcrEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dcr_Offset", pstPqHwCtx->stDlcDcrCfg.u16DcrOffset);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_Hac", pstPqHwCtx->stDlcDcrCfg.u16Hactive);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_Vac", pstPqHwCtx->stDlcDcrCfg.u16Vactive);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_Hblank", pstPqHwCtx->stDlcDcrCfg.u16Hblank);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_PwmDuty", pstPqHwCtx->stDlcDcrCfg.u16PwmDuty);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_PwmPeriod", pstPqHwCtx->stDlcDcrCfg.u16PwmPeriod);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_En", pstPqHwCtx->stDlcDcrCfg.u16DlcEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_Offset", pstPqHwCtx->stDlcDcrCfg.u16DlcOffset);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_Gain", pstPqHwCtx->stDlcDcrCfg.u16DlcGain);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_YGainOffset", pstPqHwCtx->stDlcDcrCfg.u16YGainOffset);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "Dlc_YGain", pstPqHwCtx->stDlcDcrCfg.u16YGain);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_HCORING)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- H Coring --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "y_band1_h_coring_en", pstPqHwCtx->stHCoringCfg.u8YBand1HCoringEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "y_band2_h_coring_en", pstPqHwCtx->stHCoringCfg.u8YBand2HCoringEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "h_coring_y_dither_en", pstPqHwCtx->stHCoringCfg.u8HCoringYDither_En);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "y_table_step", pstPqHwCtx->stHCoringCfg.u8YTableStep);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "c_band1_h_coring_en", pstPqHwCtx->stHCoringCfg.u8CBand1HCoringEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "c_band2_h_coring_en", pstPqHwCtx->stHCoringCfg.u8CBand2HCoringEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "h_coring_c_dither_en", pstPqHwCtx->stHCoringCfg.u8HCoringCDither_En);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "c_table_step", pstPqHwCtx->stHCoringCfg.u8CTableStep);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "pc_mode", pstPqHwCtx->stHCoringCfg.u8PcMode);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "high_pass_en", pstPqHwCtx->stHCoringCfg.u8HighPassEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_table0", pstPqHwCtx->stHCoringCfg.u8CoringTable0);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_table1", pstPqHwCtx->stHCoringCfg.u8CoringTable1);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_table2", pstPqHwCtx->stHCoringCfg.u8CoringTable2);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_table3", pstPqHwCtx->stHCoringCfg.u8CoringTable3);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_PEAKING)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- Peaking --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "peak_en", pstPqHwCtx->stPeakingCfg.u8PeakingEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "lti_en", pstPqHwCtx->stPeakingCfg.u8LtiEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "lti_median_filter_on", pstPqHwCtx->stPeakingCfg.u8LtiMediaFilterOn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cit_en", pstPqHwCtx->stPeakingCfg.u8CtiEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cti_median_filter_on", pstPqHwCtx->stPeakingCfg.u8CtiMediaFilterOn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "diff_adap_en", pstPqHwCtx->stPeakingCfg.u8DiffAdapEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band1_coef", pstPqHwCtx->stPeakingCfg.u8Band1Coef);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band1_step", pstPqHwCtx->stPeakingCfg.u8Band1Step);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band2_coef", pstPqHwCtx->stPeakingCfg.u8Band2Coef);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band2_step", pstPqHwCtx->stPeakingCfg.u8Band2Step);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "lti_coef", pstPqHwCtx->stPeakingCfg.u8LtiCoef);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "lti_step", pstPqHwCtx->stPeakingCfg.u8LtiStep);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "peaking_term1_sel", pstPqHwCtx->stPeakingCfg.u8PeakingTerm1Sel);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "peaking_term2_sel", pstPqHwCtx->stPeakingCfg.u8PeakingTerm2Sel);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "peaking_term3_sel", pstPqHwCtx->stPeakingCfg.u8PeakingTerm3Sel);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "peaking_term4_sel", pstPqHwCtx->stPeakingCfg.u8PeakingTerm4Sel);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_th1", pstPqHwCtx->stPeakingCfg.u8CoringTh1);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "coring_th2", pstPqHwCtx->stPeakingCfg.u8CoringTh2);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cti_coef", pstPqHwCtx->stPeakingCfg.u8CtiCoef);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cti_step", pstPqHwCtx->stPeakingCfg.u8CtiStep);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band1_pos_limit_th", pstPqHwCtx->stPeakingCfg.u8Band1PosLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band1_neg_limit_th", pstPqHwCtx->stPeakingCfg.u8Band1NegLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band2_pos_limit_th", pstPqHwCtx->stPeakingCfg.u8Band2PosLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band2_neg_limit_th", pstPqHwCtx->stPeakingCfg.u8Band2NegLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "pos_limit_th", pstPqHwCtx->stPeakingCfg.u8PosLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "neg_limit_th", pstPqHwCtx->stPeakingCfg.u8NegLimitTh);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band2_diff_adp_en", pstPqHwCtx->stPeakingCfg.u8Band2DiffAdapEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "band1_diff_adp_en", pstPqHwCtx->stPeakingCfg.u8Band1DiffAdapEn);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_FCC)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- FCC --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t1", pstPqHwCtx->stFccCfg.u8Cb_T1);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t1", pstPqHwCtx->stFccCfg.u8Cr_T1);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t2", pstPqHwCtx->stFccCfg.u8Cb_T2);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t2", pstPqHwCtx->stFccCfg.u8Cr_T2);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t3", pstPqHwCtx->stFccCfg.u8Cb_T3);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t3", pstPqHwCtx->stFccCfg.u8Cr_T3);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t4", pstPqHwCtx->stFccCfg.u8Cb_T4);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t4", pstPqHwCtx->stFccCfg.u8Cr_T4);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t5", pstPqHwCtx->stFccCfg.u8Cb_T5);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t5", pstPqHwCtx->stFccCfg.u8Cr_T5);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t6", pstPqHwCtx->stFccCfg.u8Cb_T6);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t6", pstPqHwCtx->stFccCfg.u8Cr_T6);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t7", pstPqHwCtx->stFccCfg.u8Cb_T7);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t7", pstPqHwCtx->stFccCfg.u8Cr_T7);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cb_t8", pstPqHwCtx->stFccCfg.u8Cb_T8);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cr_t8", pstPqHwCtx->stFccCfg.u8Cr_T8);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d1d_d1u", pstPqHwCtx->stFccCfg.u8CbCr_D1D_D1U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d2d_d2u", pstPqHwCtx->stFccCfg.u8CbCr_D2D_D2U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d3d_d3u", pstPqHwCtx->stFccCfg.u8CbCr_D3D_D3U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d4d_d4u", pstPqHwCtx->stFccCfg.u8CbCr_D4D_D4U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d5d_d5u", pstPqHwCtx->stFccCfg.u8CbCr_D5D_D5U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d6d_d6u", pstPqHwCtx->stFccCfg.u8CbCr_D6D_D6U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d7d_d7u", pstPqHwCtx->stFccCfg.u8CbCr_D7D_D7U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d8d_d8u", pstPqHwCtx->stFccCfg.u8CbCr_D8D_D8U);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "cbcr_d9", pstPqHwCtx->stFccCfg.u8CbCr_D9);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "k_t2_k_t1", pstPqHwCtx->stFccCfg.u8K_T2_K_T1);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "k_t4_k_t3", pstPqHwCtx->stFccCfg.u8K_T4_K_T3);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "k_t6_k_t5", pstPqHwCtx->stFccCfg.u8K_T6_K_T5);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "k_t8_k_t7", pstPqHwCtx->stFccCfg.u8K_T8_K_T7);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "fcc_en", pstPqHwCtx->stFccCfg.u8En);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_3X3MATRIX)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- 3x3Matrix --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "3x3_id", pstPqHwCtx->st3x3MatrixCfg.u8Id);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "3x3_en", pstPqHwCtx->st3x3MatrixCfg.bEn);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x %04x %04x\n", "3x3_range",
            pstPqHwCtx->st3x3MatrixCfg.u8RangeR, pstPqHwCtx->st3x3MatrixCfg.u8RangeG, pstPqHwCtx->st3x3MatrixCfg.u8RangeB);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x %04x %04x\n", "3x3_coef11-13",
            pstPqHwCtx->st3x3MatrixCfg.u16Coef11, pstPqHwCtx->st3x3MatrixCfg.u16Coef12, pstPqHwCtx->st3x3MatrixCfg.u16Coef13);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x %04x %04x\n", "3x3_coef21-23",
            pstPqHwCtx->st3x3MatrixCfg.u16Coef21, pstPqHwCtx->st3x3MatrixCfg.u16Coef22, pstPqHwCtx->st3x3MatrixCfg.u16Coef23);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x %04x %04x\n", "3x3_coef31-33",
            pstPqHwCtx->st3x3MatrixCfg.u16Coef31, pstPqHwCtx->st3x3MatrixCfg.u16Coef32, pstPqHwCtx->st3x3MatrixCfg.u16Coef33);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_PICTURE)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- Picture --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_souce", pstPqHwCtx->stPictureCfg.enSrcType);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_hue", pstPqHwCtx->stPictureCfg.u16Hue);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_saturation", pstPqHwCtx->stPictureCfg.u16Saturation);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_r_gain", pstPqHwCtx->stPictureCfg.u16RGain);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_g_gain", pstPqHwCtx->stPictureCfg.u16GGain);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_b_gain", pstPqHwCtx->stPictureCfg.u16BGain);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_contrast", pstPqHwCtx->stPictureCfg.u16Contrast);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_r_brightness", pstPqHwCtx->stPictureCfg.u16BrightnessR);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_g_brightness", pstPqHwCtx->stPictureCfg.u16BrightnessG);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "picture_b_brightness", pstPqHwCtx->stPictureCfg.u16BrightnessB);
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_COLORMATRIX)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- Color Matrix --\n");
        for(i=0; i<3; i++)
        {
            HAL_DISP_SPRINTF_STRCAT(pu8Buf, "colormatrix_%d0-%d2%8s = %d %d %d\n", i, i, "",
                pstPqHwCtx->stColorMatrixCfg.as16Coef[i][0], pstPqHwCtx->stColorMatrixCfg.as16Coef[i][1], pstPqHwCtx->stColorMatrixCfg.as16Coef[i][2]);
        }
    }

    if(pstPqHwCtx->enFlag & E_HAL_DISP_PQ_FLAG_GAMMA)
    {
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "-- Gamma --\n");
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s = 0x%04x\n", "gamma_en", pstPqHwCtx->stGammaCfg.u8En);
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%-25s\n", "gamma_r");
        for(i=0; i<33; i++)
        {
            HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%02x, ", pstPqHwCtx->stGammaCfg.u8R[i]);
        }
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "\n%-25s\n", "gamma_g");
        for(i=0; i<33; i++)
        {
            HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%02x, ", pstPqHwCtx->stGammaCfg.u8G[i]);
        }
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "\n%-25s\n", "gamma_b");
        for(i=0; i<33; i++)
        {
            HAL_DISP_SPRINTF_STRCAT(pu8Buf, "%02x, ", pstPqHwCtx->stGammaCfg.u8B[i]);
        }
        HAL_DISP_SPRINTF_STRCAT(pu8Buf, "\n");
    }

    return enRet;
}

void _HalDispIfSetPqGet(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoDrvTurningSet(void *pCtx, void *pCfg)
{
    HalDispDrvTurningConfig_t *pstTurnCfg = (HalDispDrvTurningConfig_t *)pCfg;

    if(pstTurnCfg->enType != E_HAL_DISP_DRV_TURNING_RGB ||
       pstTurnCfg->u16Trim[0] != pstTurnCfg->u16Trim[1] || pstTurnCfg->u16Trim[1] != pstTurnCfg->u16Trim[2])
    {
        return E_HAL_DISP_QUERY_RET_CFGERR;
    }

    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetDrvTurningSet(void *pCtx, void *pCfg)
{
    gs16DacTrimOffset = (s16)((HalDispDrvTurningConfig_t *)pCfg)->u16Trim[0];
    gs16DacTrimOffset = (gs16DacTrimOffset > 127) ? 127 : (gs16DacTrimOffset < -127) ? -127 : gs16DacTrimOffset;
    __HalDispIfSetDacTrim(gs16DacTrimOffset);
}

HalDispQueryRet_e _HalDispIfGetInfoDrvTurningGet(void *pCtx, void *pCfg)
{
    HalDispDrvTurningConfig_t *pstTurnCfg = (HalDispDrvTurningConfig_t *)pCfg;

    HalDispGetDacTriming(&pstTurnCfg->u16Trim[0], &pstTurnCfg->u16Trim[1], &pstTurnCfg->u16Trim[2]);
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetDrvTurningGet(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoHwInfo(void *pCtx, void *pCfg)
{
    HalDispHwInfo_t *pstHwInfo = (HalDispHwInfo_t *)pCfg;

    switch(pstHwInfo->enType)
    {
        case E_HAL_DISP_HWINFO_DEVICE:
            pstHwInfo->u32HwCount = 1;
            break;

        case E_HAL_DISP_HWINFO_VIDLAYER:
            pstHwInfo->u32HwCount = HAL_DISP_VIDLAYER_CNT;
            break;

        case E_HAL_DISP_HWINFO_INPUTPORT:
            if(pstHwInfo->u32VidLayerId >= HAL_DISP_VIDLAYER_CNT)
            {
                DISP_ERR("%s %d, VidLayerId:%ld, is out of range\n", __FUNCTION__, __LINE__, pstHwInfo->u32VidLayerId);
                return E_HAL_DISP_QUERY_RET_CFGERR;
            }
            pstHwInfo->u32HwCount = (pstHwInfo->u32VidLayerId == 0) ? HAL_DISP_MOPG_PORT_CNT : HAL_DISP_MOPS_PORT_CNT;
            break;

        default:
            return E_HAL_DISP_QUERY_RET_CFGERR;
    }

    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetHwInfo(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInterCfgSet(void *pCtx, void *pCfg)
{
    HalDispInterConfig_t *pstInterCfg = (HalDispInterConfig_t *)pCfg;

    if(pstInterCfg->u32Type & E_HAL_DISP_INTERCFG_BOOTLOGO)
    {
        gstInterCfg.bBootlogoEn = pstInterCfg->bBootlogoEn;
    }

    if(pstInterCfg->u32Type & E_HAL_DISP_INTERCFG_COLORID)
    {
        gstInterCfg.u8ColorId = (pstInterCfg->u8ColorId > 1) ? 0 : pstInterCfg->u8ColorId;
        HalDispPqSetColorId(gstInterCfg.u8ColorId);
    }

    gstInterCfg.u32Type |= pstInterCfg->u32Type;
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInterCfgSet(void *pCtx, void *pCfg)
{
}

HalDispQueryRet_e _HalDispIfGetInfoInterCfgGet(void *pCtx, void *pCfg)
{
    *(HalDispInterConfig_t *)pCfg = gstInterCfg;
    return E_HAL_DISP_QUERY_RET_OK;
}

void _HalDispIfSetInterCfgGet(void *pCtx, void *pCfg)
{
}

//-------------------------------------------------------------------------------------------------
//
//-------------------------------------------------------------------------------------------------

bool _HalDispIfGetCallBack(DrvDispCtxConfig_t *pstDispCfg, HalDispQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalDispQueryOutConfig_t));

    if(pstQueryCfg->stInCfg.u32CfgSize != gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_CFGERR;
        DISP_ERR("%s %d, Query:%s, Size %ld != %d\n",
            __FUNCTION__, __LINE__,
            PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
            pstQueryCfg->stInCfg.u32CfgSize,
            gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;

        if(pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_DISP_QUERY_RET_NOTSUPPORT;
            DISP_ERR("%s %d, Query:%s, SetFunc Empty\n",
                __FUNCTION__, __LINE__,
                PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType));
        }
        else
        {
            pstQueryCfg->stOutCfg.enQueryRet =
                gpDispCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstDispCfg, pstQueryCfg->stInCfg.pInCfg);

        }
    }

    return 1;
}

//-------------------------------------------------------------------------------------------------
//  Global Functions
//-------------------------------------------------------------------------------------------------
bool HalDispIfInit(void)
{
    void *pNull;
    //s32 imi_ret;
    if(gbDispHwIfInit)
    {
        return 1;
    }

    pNull = NULL;

    memset(gpDispCbTbl, 0, sizeof(HalDispQueryCallBackFunc_t)*E_HAL_DISP_QUERY_MAX);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].pGetInfoFunc = _HalDispIfGetInfoDeviceInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].pSetFunc     = _HalDispIfSetDeviceInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INIT].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].pGetInfoFunc = _HalDispIfGetInfoDeviceEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].pSetFunc     = _HalDispIfSetDeviceEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ENABLE].u16CfgSize   = sizeof(bool);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].pGetInfoFunc = _HalDispIfGetInfoDeviceAttach;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].pSetFunc     = _HalDispIfSetDeviceAttach;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_ATTACH].u16CfgSize   = sizeof(pNull);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].pGetInfoFunc = _HalDispIfGetInfoDeviceDetach;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].pSetFunc     = _HalDispIfSetDeviceDetach;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DETACH].u16CfgSize   = sizeof(pNull);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].pGetInfoFunc = _HalDispIfGetInfoDeviceBackGroundColor;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].pSetFunc     = _HalDispIfSetDeviceBackGroundColor;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_BACKGROUND_COLOR].u16CfgSize   = sizeof(u32);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].pGetInfoFunc = _HalDispIfGetInfoDeviceInterface;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].pSetFunc     = _HalDispIfSetDeviceInterface;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_INTERFACE].u16CfgSize   = sizeof(u32);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].pGetInfoFunc = _HalDispIfGetInfoDeviceOutputTiming;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].pSetFunc     = _HalDispIfSetDeviceOutputTiming;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_OUTPUTTIMING].u16CfgSize   = sizeof(HalDispDeviceTimingInfo_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceVgaParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].pSetFunc     = _HalDispIfSetDeviceVgaParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_VGA_PARAM].u16CfgSize   = sizeof(HalDispVgaParam_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].pGetInfoFunc = _HalDispIfGetInfoDeviceCvbsParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].pSetFunc     = _HalDispIfSetDeviceCvbsParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_CVBS_PARAM].u16CfgSize   = sizeof(HalDispCvbsParam_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].pGetInfoFunc = _HalDispIfGetInfoDeviceColorTemp;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].pSetFunc     = _HalDispIfSetDeviceColorTemp;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_COLORTEMP].u16CfgSize   = sizeof(HalDispColorTemp_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].pGetInfoFunc =_HalDispIfGetInfoDeviceHdmiParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].pSetFunc     = _HalDispIfSetDeviceHdmiParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_HDMI_PARAM].u16CfgSize   = sizeof(HalDispHdmiParam_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].pGetInfoFunc =_HalDispIfGetInfoDeviceLcdParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].pSetFunc     = _HalDispIfSetDeviceLcdParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_LCD_PARAM].u16CfgSize   = sizeof(HalDispLcdParam_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].pGetInfoFunc =_HalDispIfGetInfoDeviceGammaParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].pSetFunc     = _HalDispIfSetDeviceGammaParam;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_GAMMA_PARAM].u16CfgSize   = sizeof(HalDispGammaParam_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].pGetInfoFunc =_HalDispIfGetInfoDevicTimeZone;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].pSetFunc     = _HalDispIfSetDeviceTimeZone;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE].u16CfgSize   = sizeof(HalDispTimeZone_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].pGetInfoFunc = _HalDispIfGetInfoDevicTimeZoneConfig;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].pSetFunc     = _HalDispIfSetDeviceTimeZoneConfig;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_TIME_ZONE_CFG].u16CfgSize   = sizeof(HalDispTimeZoneConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].pGetInfoFunc =_HalDispIfGetInfoDevicDisplayInfo;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].pSetFunc     = _HalDispIfSetDeviceDisplayInfo;
    gpDispCbTbl[E_HAL_DISP_QUERY_DEVICE_DISPLAY_INFO].u16CfgSize   = sizeof(HalDispDisplayInfo_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].pGetInfoFunc = _HalDispIfGetInfoVidLayerInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].pSetFunc     = _HalDispIfSetVidLayerInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_INIT].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].pGetInfoFunc = _HalDispIfGetInfoVidLayerEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].pSetFunc     = _HalDispIfSetVidLayerEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ENABLE].u16CfgSize   = sizeof(bool);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].pGetInfoFunc = _HalDispIfGetInfoVidLayerBind;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].pSetFunc     = _HalDispIfSetVidLayerBind;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BIND].u16CfgSize   = sizeof(pNull);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].pGetInfoFunc = _HalDispIfGetInfoVidLayerUnBind;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].pSetFunc     = _HalDispIfSetVidLayerUnBind;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_UNBIND].u16CfgSize   = sizeof(pNull);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].pGetInfoFunc = _HalDispIfGetInfoVidLayerAttr;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].pSetFunc     = _HalDispIfSetVidLayerAttr;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_ATTR].u16CfgSize   = sizeof(HalDispVideoLayerAttr_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].pGetInfoFunc = _HalDispIfGetInfoVidLayerCompress;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].pSetFunc     = _HalDispIfSetVidLayerComporess;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_COMPRESS].u16CfgSize   = sizeof(HalDispVideoLayerCompressAttr_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].pGetInfoFunc = _HalDispIfGetInfoVidLayerPriority;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].pSetFunc     = _HalDispIfSetVidLayerPriority;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_PRIORITY].u16CfgSize   = sizeof(u32);

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].pGetInfoFunc = _HalDispIfGetInfoVidLayerBufferFire;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].pSetFunc     = _HalDispIfSetVidLayerBufferFire;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_BUFFER_FIRE].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].pGetInfoFunc = _HalDispIfGetInfoVidLayerCheckFire;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].pSetFunc     = _HalDispIfSetVidLayerCheckFire;
    gpDispCbTbl[E_HAL_DISP_QUERY_VIDEOLAYER_CHECK_FIRE].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].pGetInfoFunc = _HalDispIfGetInfoInputPortInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].pSetFunc     = _HalDispIfSetInputPortInit;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_INIT].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].pGetInfoFunc = _HalDispIfGetInfoInputPortEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].pSetFunc     = _HalDispIfSetInputPortEnable;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ENABLE].u16CfgSize   = sizeof(bool);

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].pGetInfoFunc = _HalDispIfGetInfoInputPortAttr;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].pSetFunc     = _HalDispIfSetInputPortAttr;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ATTR].u16CfgSize   = sizeof(HalDispInputPortAttr_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].pGetInfoFunc = _HalDispIfGetInfoInputPortShow;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].pSetFunc     = _HalDispIfSetInputPortShow;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_SHOW].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].pGetInfoFunc = _HalDispIfGetInfoInputPortHide;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].pSetFunc     = _HalDispIfSetInputPortHide;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_HIDE].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].pGetInfoFunc = _HalDispIfGetInfoInputPortBegin;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].pSetFunc     = _HalDispIfSetInputPortBegin;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_BEGIN].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].pGetInfoFunc = _HalDispIfGetInfoInputPortEnd;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].pSetFunc     = _HalDispIfSetInputPortEnd;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_END].u16CfgSize   = 0;

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].pGetInfoFunc = _HalDispIfGetInfoInputPortFlip;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].pSetFunc     = _HalDispIfSetInputPortFlip;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_FLIP].u16CfgSize   = sizeof(HalDispVideoFrameData_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].pGetInfoFunc = _HalDispIfGetInfoInputPortRotate;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].pSetFunc     = _HalDispIfSetInputPortRotate;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_ROTATE].u16CfgSize   = sizeof(HalDispInputPortRotate_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].pGetInfoFunc = _HalDispIfGetInfoInputPortCrop;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].pSetFunc     = _HalDispIfSetInputPortCrop;
    gpDispCbTbl[E_HAL_DISP_QUERY_INPUTPORT_CROP].u16CfgSize   = sizeof(HalDispVidWinRect_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].pGetInfoFunc = _HalDispIfGetInfoClkSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].pSetFunc     = _HalDispIfSetClkSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_SET].u16CfgSize   = sizeof(HalDispClkConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].pGetInfoFunc = _HalDispIfGetInfoClkGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].pSetFunc     = _HalDispIfSetClkGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_CLK_GET].u16CfgSize   = sizeof(HalDispClkConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].pGetInfoFunc = _HalDispIfGetInfoPqSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].pSetFunc     = _HalDispIfSetPqSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_SET].u16CfgSize   = sizeof(HalDispPqConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].pGetInfoFunc = _HalDispIfGetInfoPqGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].pSetFunc     = _HalDispIfSetPqGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_PQ_GET].u16CfgSize   = sizeof(HalDispPqConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].pGetInfoFunc = _HalDispIfGetInfoDrvTurningSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].pSetFunc     = _HalDispIfSetDrvTurningSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_SET].u16CfgSize   = sizeof(HalDispDrvTurningConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].pGetInfoFunc = _HalDispIfGetInfoDrvTurningGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].pSetFunc     = _HalDispIfSetDrvTurningGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_DRVTURNING_GET].u16CfgSize   = sizeof(HalDispDrvTurningConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_HWINFO].pGetInfoFunc = _HalDispIfGetInfoHwInfo;
    gpDispCbTbl[E_HAL_DISP_QUERY_HWINFO].pSetFunc     = _HalDispIfSetHwInfo;
    gpDispCbTbl[E_HAL_DISP_QUERY_HWINFO].u16CfgSize   = sizeof(HalDispHwInfo_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].pGetInfoFunc = _HalDispIfGetInfoInterCfgSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].pSetFunc     = _HalDispIfSetInterCfgSet;
    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_SET].u16CfgSize   = sizeof(HalDispInterConfig_t);

    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].pGetInfoFunc = _HalDispIfGetInfoInterCfgGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].pSetFunc     = _HalDispIfSetInterCfgGet;
    gpDispCbTbl[E_HAL_DISP_QUERY_INTERCFG_GET].u16CfgSize   = sizeof(HalDispInterConfig_t);

    gbDispHwIfInit = 1;

    //rotate init
    _gstMopgRotRec.bRotEn = 0;
    _gstMopgRotRec.eMopgId = E_HAL_DISP_MOPG_ID_NUM;
    _gstMopgRotRec.stRotAng = E_HAL_DISP_ROTATE_NONE;
    //allocate imi for rotate
    /*
    imi_ret = DrvDispOsImiHeapAlloc(0x4000, &u32Rot0ImiYaddr);
    if(imi_ret)
    {
        DISP_ERR("%s %d, imi_heap init Rot0 Y 0x4000 fail, err=%ld\n", __FUNCTION__, __LINE__, imi_ret);
    }

    imi_ret = DrvDispOsImiHeapAlloc(0x2000, &u32Rot0ImiCaddr);
    if(imi_ret)
    {
        DISP_ERR("%s %d, imi_heap init Rot0 C 0x2000 fail, err=%ld\n", __FUNCTION__, __LINE__, imi_ret);
    }

    imi_ret = DrvDispOsImiHeapAlloc(0x4000, &u32Rot1ImiYaddr);
    if(imi_ret)
    {
        DISP_ERR("%s %d, imi_heap init Rot1 Y 0x4000 fail, err=%ld\n", __FUNCTION__, __LINE__, imi_ret);
    }

    imi_ret = DrvDispOsImiHeapAlloc(0x2000, &u32Rot1ImiCaddr);
    if(imi_ret)
    {
        DISP_ERR("%s %d, imi_heap init Rot1 C 0x2000 fail, err=%ld\n", __FUNCTION__, __LINE__, imi_ret);
    }
    */

    return 1;
}

bool HalDispIfDeInit(void)
{
    if(gbDispHwIfInit == 0)
    {
        DISP_ERR("%s %d, HalIf not init\n", __FUNCTION__, __LINE__);
        return 0;
    }
    gbDispHwIfInit = 0;
    memset(gpDispCbTbl, 0, sizeof(HalDispQueryCallBackFunc_t)* E_HAL_DISP_QUERY_MAX);

    //rotate deinit
    _gstMopgRotRec.bRotEn = 0;
    _gstMopgRotRec.eMopgId = E_HAL_DISP_MOPG_ID_NUM;
    _gstMopgRotRec.stRotAng = E_HAL_DISP_ROTATE_NONE;
    //free imi
    if(bImiInit)
    {
        DrvDispOsImiHeapFree(u32MopRotImiTotalAddr);
        bImiInit=0;
    }
    /*
    DrvDispOsImiHeapFree(u32Rot0ImiYaddr);
    DrvDispOsImiHeapFree(u32Rot0ImiCaddr);
    DrvDispOsImiHeapFree(u32Rot1ImiYaddr);
    DrvDispOsImiHeapFree(u32Rot1ImiCaddr);
    */

    return 1;
}

bool HalDispIfQuery(void *pCtx,  void *pCfg)
{
    bool bRet = 1;

    if(pCtx == NULL)
    {
        DISP_ERR("%s %d, Input Ctx is Empty\n", __FUNCTION__, __LINE__);
        bRet = 0;
    }
    else if(pCfg == NULL)
    {
        DISP_ERR("%s %d, Input Cfg is Empty\n", __FUNCTION__, __LINE__);
        bRet = 0;
    }
    else
    {
        bRet = _HalDispIfGetCallBack((DrvDispCtxConfig_t *)pCtx, (HalDispQueryConfig_t *)pCfg);
    }

    return bRet;
}



