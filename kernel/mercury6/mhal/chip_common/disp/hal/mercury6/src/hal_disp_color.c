#define _HAL_DISP_COLOR_C_

#include "../../../drv/disp/inc/drv_disp_os.h"

#ifndef u64
#define u64 unsigned long long
#endif
#ifndef s64
#define s64 signed long long
#endif
#ifndef u32
#define u32 unsigned long
#endif
#ifndef s32
#define s32 signed long
#endif
#ifndef u16
#define u16 unsigned short
#endif
#ifndef s16
#define s16 signed short
#endif
#ifndef u8
#define u8 unsigned char
#endif
#ifndef s8
#define s8 signed char
#endif
#ifndef bool
#define bool unsigned char
#endif

#if !defined(TRUE) && !defined(FALSE)
#define TRUE 1
#define FALSE 0
#endif

#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../inc/hal_disp_color.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DEVICE_MAX  2

#define REG_DISP_TOP_OP2_0_BASE 0x115100UL
#define REG_DISP_TOP_OP2_1_BASE 0x116100UL

#define REG_DISP_TOP_OP2_0_30_L (REG_DISP_TOP_OP2_0_BASE + 0x60)
#define REG_DISP_TOP_OP2_0_31_L (REG_DISP_TOP_OP2_0_BASE + 0x62)
#define REG_DISP_TOP_OP2_0_3A_L (REG_DISP_TOP_OP2_0_BASE + 0x74)
#define REG_DISP_TOP_OP2_0_3B_L (REG_DISP_TOP_OP2_0_BASE + 0x76)
#define REG_DISP_TOP_OP2_0_3C_L (REG_DISP_TOP_OP2_0_BASE + 0x78)
#define REG_DISP_TOP_OP2_0_3D_L (REG_DISP_TOP_OP2_0_BASE + 0x7A)
#define REG_DISP_TOP_OP2_0_46_L (REG_DISP_TOP_OP2_0_BASE + 0x8C)
#define REG_DISP_TOP_OP2_0_47_L (REG_DISP_TOP_OP2_0_BASE + 0x8E)
#define REG_DISP_TOP_OP2_1_30_L (REG_DISP_TOP_OP2_1_BASE + 0x60)
#define REG_DISP_TOP_OP2_1_31_L (REG_DISP_TOP_OP2_1_BASE + 0x62)
#define REG_DISP_TOP_OP2_1_3A_L (REG_DISP_TOP_OP2_1_BASE + 0x74)
#define REG_DISP_TOP_OP2_1_3B_L (REG_DISP_TOP_OP2_1_BASE + 0x76)
#define REG_DISP_TOP_OP2_1_3C_L (REG_DISP_TOP_OP2_1_BASE + 0x78)
#define REG_DISP_TOP_OP2_1_3D_L (REG_DISP_TOP_OP2_1_BASE + 0x7A)
#define REG_DISP_TOP_OP2_1_46_L (REG_DISP_TOP_OP2_1_BASE + 0x8C)
#define REG_DISP_TOP_OP2_1_47_L (REG_DISP_TOP_OP2_1_BASE + 0x8E)

#define ACE_ENABLE_PC_YUV_TO_RGB    0x01
#define ACE_ENABLE_PC_SRGB          0x02
#define ACE_ENABLE_HUE_256_STEP     0x04

#define ENABLE_CBCR     1

typedef struct
{
    s16 *tSrgbMatrix;
    bool bColorCorrectMatrixUpdate;

    u8 u8ACEConfig;
    HalDispColorYuvToRgbMatrixType_e enMatrixType;

    u8 u8VideoRCon;
    u8 u8VideoGCon;
    u8 u8VideoBCon;
    u8 u8VideoContrast;
    u8 u8VideoSaturation;

    u8 u8BrightnessR;
    u8 u8BrightnessG;
    u8 u8BrightnessB;

#if ( ENABLE_CBCR )
    u8 u8VideoCb;
    u8 u8VideoCr;
#endif

    u8 u8VideoHue;

    s16 sYuvToRGBMatrix[3][3];
    s16 sVideoSatHueMatrix[3][3];
    s16 sVideoContrastMatrix[3][3];
    s16 sColorCorrrectMatrix[3][3];

    u8 u8PCRCon;
    u8 u8PCGCon;
    u8 u8PCBCon;
    u8 u8PCContrast;
    s16 sPCConRGBMatrix[3][3];
} HalDispColorConfig;

s16 sine(u16 u16Hue, u8 b256Step);
s16 cosine(u16 u16Hue, u8 b256Step);
void _HalDispColorGetCmdqAndReg(DrvDispCtxConfig_t *pstDispCtx, void **pCmdqCtx, u32 *pu32Reg, u32 u32Reg0, u32 u32Reg1);
void _HalDispColorArrayMultiply(s16 sFirst[3][3], s16 sSecond[3][3], s16 sResult[3][3]);
HalDispColorConfig *_HalDispColorGetColorConfig(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetVideoSatHueMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetVideoContrastMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorWriteColorMatrix(u8 u8Id, s16 *psMatrix, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetPcConRGBMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetVideoColorMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetPCColorMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetBrightnessEn(u8 u8Id, u8 bEn, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorSetBrightness(u8 u8Id, u8 u8BrightnessR, u8 u8BrightnessG, u8 u8BrightnessB, DrvDispCtxConfig_t *pstDispCtx);
void _HalDispColorAdjustPCContrastRGB(u8 u8Id, u8 u8Contrast, u8 u8Red, u8 u8Green, u8 u8Blue, void *pCtx);
u8 HalDispColorInitVar(void *pCtx);
u8 HalDispColorSetColorCorrectMatrix(u8 u8Id, s16 *psColorCorrectMatrix, void *pCtx);
inline u8 HalDispColorSeletYuvToRgbMatrix(u8 u8Id, HalDispColorYuvToRgbMatrixType_e enType, s16 *psYuv2RgbMatrix, void *pCtx);
inline u8 HalDispColorAdjustBrightness(u8 u8Id, u8 u8BrightnessR, u8 u8BrightnessG, u8 u8BrightnessB, void *pCtx);
inline u8 HalDispColorAdjustHCS(u8 u8Id, u8 u8Hue, u8 u8Saturation, u8 u8Contrast, void *pCtx);
u8 HalDispColorAdjustVideoContrast(u8 u8Id, u8 u8Contrast, void *pCtx);
u8 HalDispColorAdjustVideoSaturation(u8 u8Id, u8 u8Saturation, void *pCtx);
u8 HalDispColorAdjustVideoCbCr(u8 u8Id, u8 u8Cb, u8 u8Cr, void *pCtx);
u8 HalDispColorAdjustVideoHue(u8 u8Id, u8 u8Hue, void *pCtx);
inline u8 HalDispColorAdjustVideoRGB(u8 u8Id, u8 u8RCon, u8 u8GCon, u8 u8BCon, void *pCtx);
u8 HalDispColorAdjustPCContrast(u8 u8Id, u8 u8Contrast, void *pCtx);
u8 HalDispColorAdjustPCRGB(u8 u8Id, u8 u8Red, u8 u8Green, u8 u8Blue, void *pCtx);
u8 HalDispColorSetYUV2RGBCtrl(u8 u8Id, u8 bEnable, void *pCtx);
u8 HalDispColorSetPCsRGBCtrl(u8 u8Id, u8 bEnable, void *pCtx);
u8 HalDispColorSetHue256StepCtrl(u8 u8Id, u8 bEnable, void *pCtx);

HalDispColorConfig g_tColorCfg[E_DISP_COLOR_CSC_ID_NUM];

s16 tSDTVYuv2rgb[3][3] =
{
    {   0x0662, 0x04A8,  0x0000 },
    {  -0x0341, 0x04A8, -0x0190 },
    {   0x0000, 0x04A8,  0x0812 }
};

s16 tHDTVYuv2rgb[3][3] =
{
    {   0x072C, 0x04A8,  0x0000 },
    {  -0x0223, 0x04A8, -0x00DA },
    {   0x0000, 0x04A8,  0x0876 }
};

s16 tByPassYuv2rgb[3][3] =
{
    {   0x0400, 0x0000, 0x0000 },
    {   0x0000, 0x0400, 0x0000 },
    {   0x0000, 0x0000, 0x0400 }
};

s16 sine(u16 u16Hue, bool b256Step)
{

    s16 tHueToSine100[101] =
    {
        784,
        772,
        760,
        748,
        736,
        724,
        711,
        698,
        685,
        671,
        658,
        644,
        630,
        616,
        601,
        587,
        572,
        557,
        542,
        527,
        511,
        496,
        480,
        464,
        448,
        432,
        416,
        400,
        383,
        366,
        350,
        333,
        316,
        299,
        282,
        265,
        247,
        230,
        212,
        195,
        177,
        160,
        142,
        124,
        107,
        89,
        71,
        53,
        35,
        17,
        0,
        -17,
        -35,
        -53,
        -71,
        -89,
        -107,
        -124,
        -142,
        -160,
        -177,
        -195,
        -212,
        -230,
        -247,
        -265,
        -282,
        -299,
        -316,
        -333,
        -350,
        -366,
        -383,
        -400,
        -416,
        -432,
        -448,
        -464,
        -480,
        -496,
        -512,
        -527,
        -542,
        -557,
        -572,
        -587,
        -601,
        -616,
        -630,
        -644,
        -658,
        -671,
        -685,
        -698,
        -711,
        -724,
        -736,
        -748,
        -760,
        -772,
        -784,
    };

    s16 tHueToSine256[257] =
    {
        806,
        817,
        828,
        838,
        848,
        858,
        868,
        877,
        886,
        895,
        904,
        912,
        920,
        928,
        935,
        942,
        949,
        955,
        962,
        968,
        973,
        979,
        984,
        989,
        993,
        997,
        1001,
        1005,
        1008,
        1011,
        1014,
        1016,
        1018,
        1020,
        1021,
        1022,
        1023,
        1023,
        1023,
        1023,
        1023,
        1022,
        1021,
        1020,
        1018,
        1016,
        1014,
        1011,
        1008,
        1005,
        1001,
        997,
        993,
        989,
        984,
        979,
        973,
        968,
        962,
        955,
        949,
        942,
        935,
        928,
        920,
        912,
        904,
        895,
        886,
        877,
        868,
        858,
        848,
        838,
        828,
        817,
        806,
        795,
        784,
        772,
        760,
        748,
        736,
        724,
        711,
        698,
        685,
        671,
        658,
        644,
        630,
        616,
        601,
        587,
        572,
        557,
        542,
        527,
        511,
        496,
        480,
        464,
        448,
        432,
        416,
        400,
        383,
        366,
        350,
        333,
        316,
        299,
        282,
        265,
        247,
        230,
        212,
        195,
        177,
        160,
        142,
        124,
        107,
        89,
        71,
        53,
        35,
        17,
        0,
        -17,
        -35,
        -53,
        -71,
        -89,
        -107,
        -124,
        -142,
        -160,
        -177,
        -195,
        -212,
        -230,
        -247,
        -265,
        -282,
        -299,
        -316,
        -333,
        -350,
        -366,
        -383,
        -400,
        -416,
        -432,
        -448,
        -464,
        -480,
        -496,
        -511,
        -527,
        -542,
        -557,
        -572,
        -587,
        -601,
        -616,
        -630,
        -644,
        -658,
        -671,
        -685,
        -698,
        -711,
        -724,
        -736,
        -748,
        -760,
        -772,
        -784,
        -795,
        -806,
        -817,
        -828,
        -838,
        -848,
        -858,
        -868,
        -877,
        -886,
        -895,
        -904,
        -912,
        -920,
        -928,
        -935,
        -942,
        -949,
        -955,
        -962,
        -968,
        -973,
        -979,
        -984,
        -989,
        -993,
        -997,
        -1001,
        -1005,
        -1008,
        -1011,
        -1014,
        -1016,
        -1018,
        -1020,
        -1021,
        -1022,
        -1023,
        -1023,
        -1023,
        -1023,
        -1023,
        -1022,
        -1021,
        -1020,
        -1018,
        -1016,
        -1014,
        -1011,
        -1008,
        -1005,
        -1001,
        -997,
        -993,
        -989,
        -984,
        -979,
        -973,
        -968,
        -962,
        -955,
        -949,
        -942,
        -935,
        -928,
        -920,
        -912,
        -904,
        -895,
        -886,
        -877,
        -868,
        -858,
        -848,
        -838,
        -828,
        -817,
        -806,
    };

    if ( b256Step )
    {
        if ( u16Hue > 256 )
        {
            u16Hue = 256;
        }
        return tHueToSine256[u16Hue];
    }
    else
    {
        if ( u16Hue > 100 )
        {
            u16Hue = 100;
        }
        return tHueToSine100[u16Hue];
    }
}

s16 cosine(u16 u16Hue, bool b256Step)
{

    s16 tHueToCosine100[101] =
    {
        658,
        671,
        685,
        698,
        711,
        724,
        736,
        748,
        760,
        772,
        784,
        795,
        806,
        817,
        828,
        838,
        848,
        858,
        868,
        877,
        886,
        895,
        904,
        912,
        920,
        928,
        935,
        942,
        949,
        955,
        962,
        968,
        973,
        979,
        984,
        989,
        993,
        997,
        1001,
        1005,
        1008,
        1011,
        1014,
        1016,
        1018,
        1020,
        1021,
        1022,
        1023,
        1023,
        1024,
        1023,
        1023,
        1022,
        1021,
        1020,
        1018,
        1016,
        1014,
        1011,
        1008,
        1005,
        1001,
        997,
        993,
        989,
        984,
        979,
        973,
        968,
        962,
        955,
        949,
        942,
        935,
        928,
        920,
        912,
        904,
        895,
        886,
        877,
        868,
        858,
        848,
        838,
        828,
        817,
        806,
        795,
        784,
        772,
        760,
        748,
        736,
        724,
        711,
        698,
        685,
        671,
        658,
    };

    s16 tHueToCosine256[257] =
    {
        -630,
        -616,
        -601,
        -587,
        -572,
        -557,
        -542,
        -527,
        -511,
        -496,
        -480,
        -464,
        -448,
        -432,
        -416,
        -400,
        -383,
        -366,
        -350,
        -333,
        -316,
        -299,
        -282,
        -265,
        -247,
        -230,
        -212,
        -195,
        -177,
        -160,
        -142,
        -124,
        -107,
        -89,
        -71,
        -53,
        -35,
        -17,
        0,
        17,
        35,
        53,
        71,
        89,
        107,
        124,
        142,
        160,
        177,
        195,
        212,
        230,
        247,
        265,
        282,
        299,
        316,
        333,
        350,
        366,
        383,
        400,
        416,
        432,
        448,
        464,
        480,
        496,
        512,
        527,
        542,
        557,
        572,
        587,
        601,
        616,
        630,
        644,
        658,
        671,
        685,
        698,
        711,
        724,
        736,
        748,
        760,
        772,
        784,
        795,
        806,
        817,
        828,
        838,
        848,
        858,
        868,
        877,
        886,
        895,
        904,
        912,
        920,
        928,
        935,
        942,
        949,
        955,
        962,
        968,
        973,
        979,
        984,
        989,
        993,
        997,
        1001,
        1005,
        1008,
        1011,
        1014,
        1016,
        1018,
        1020,
        1021,
        1022,
        1023,
        1023,
        1024,
        1023,
        1023,
        1022,
        1021,
        1020,
        1018,
        1016,
        1014,
        1011,
        1008,
        1005,
        1001,
        997,
        993,
        989,
        984,
        979,
        973,
        968,
        962,
        955,
        949,
        942,
        935,
        928,
        920,
        912,
        904,
        895,
        886,
        877,
        868,
        858,
        848,
        838,
        828,
        817,
        806,
        795,
        784,
        772,
        760,
        748,
        736,
        724,
        711,
        698,
        685,
        671,
        658,
        644,
        630,
        616,
        601,
        587,
        572,
        557,
        542,
        527,
        512,
        496,
        480,
        464,
        448,
        432,
        416,
        400,
        383,
        366,
        350,
        333,
        316,
        299,
        282,
        265,
        247,
        230,
        212,
        195,
        177,
        160,
        142,
        124,
        107,
        89,
        71,
        53,
        35,
        17,
        0,
        -17,
        -35,
        -53,
        -71,
        -89,
        -107,
        -124,
        -142,
        -160,
        -177,
        -195,
        -212,
        -230,
        -247,
        -265,
        -282,
        -299,
        -316,
        -333,
        -350,
        -366,
        -383,
        -400,
        -416,
        -432,
        -448,
        -464,
        -480,
        -496,
        -511,
        -527,
        -542,
        -557,
        -572,
        -587,
        -601,
        -616,
        -630,
    };

    if ( b256Step )
    {
        if ( u16Hue > 256 )
        {
            u16Hue = 256;
        }
        return tHueToCosine256[u16Hue];
    }
    else
    {
        if ( u16Hue > 100 )
        {
            u16Hue = 100;
        }
        return tHueToCosine100[u16Hue];
    }
}

void _HalDispColorGetCmdqAndReg(DrvDispCtxConfig_t *pstDispCtx, void **pCmdqCtx, u32 *pu32Reg, u32 u32Reg0, u32 u32Reg1)
{
    DrvDispCtxDeviceContain_t *pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];

    if (HalDispGetCmdqByCtx((void *)pstDispCtx, pCmdqCtx) == 0)
    {
        *pCmdqCtx = NULL;
        *pu32Reg = 0;
    }
    else
    {
        *pu32Reg = pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_0 ? u32Reg0 :
                   pstDevContain->u32DevId == HAL_DISP_DEVICE_ID_1 ? u32Reg1 :
                                              0;
    }
}

void _HalDispColorArrayMultiply(s16 sFirst[3][3], s16 sSecond[3][3], s16 sResult[3][3])
{
    u8 u8Row, u8Col;

    for (u8Row=0; u8Row!=3; u8Row++)
    {

        for (u8Col=0; u8Col!=3; u8Col++)
        {
            sResult[u8Row][u8Col] = (((long)sFirst[u8Row][0] * sSecond[0][u8Col]) +
                                     ((long)sFirst[u8Row][1] * sSecond[1][u8Col]) +
                                     ((long)sFirst[u8Row][2] * sSecond[2][u8Col])) >> 10;
        }
    }
}

HalDispColorConfig *_HalDispColorGetColorConfig(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    HalDispColorConfig *pstColorCfg;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];
    switch (pstDevContain->u32DevId)
    {
        case 0:
            pstColorCfg = u8Id == 0 ?
                &g_tColorCfg[E_DISP_COLOR_CSC_ID_0] :
                &g_tColorCfg[E_DISP_COLOR_CSC_ID_1];
            break;

        case 1:
            pstColorCfg = u8Id == 0 ?
                &g_tColorCfg[E_DISP_COLOR_CSC_ID_2] :
                &g_tColorCfg[E_DISP_COLOR_CSC_ID_3];
            break;

        default:
            pstColorCfg = NULL;
    }

    return pstColorCfg;
}

void _HalDispColorSetVideoSatHueMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    u16 u16Hue;
    HalDispColorConfig *pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
    void *pCmdqCtx = NULL;
#if (ENABLE_CBCR == 0)
    s16 s16Tmp;
#endif
    bool b256Step = (pstColorCfg->u8ACEConfig & ACE_ENABLE_HUE_256_STEP) ? 1 : 0;

    pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
    HalDispGetCmdqByCtx((void *)pstDispCtx, &pCmdqCtx);

    u16Hue = pstColorCfg->u8VideoHue;
#if ( ENABLE_CBCR )
    pstColorCfg->sVideoSatHueMatrix[2][2] = ((((long)cosine(u16Hue, b256Step) * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCb))>>14);
    pstColorCfg->sVideoSatHueMatrix[0][0] = ((((long)cosine(u16Hue, b256Step) * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCr))>>14);
    pstColorCfg->sVideoSatHueMatrix[2][0] = ((((long)sine(u16Hue, b256Step)   * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCr))>>14);
    pstColorCfg->sVideoSatHueMatrix[0][2] = (((-(long)sine(u16Hue, b256Step)  * pstColorCfg->u8VideoSaturation * pstColorCfg->u8VideoCb))>>14);

#else
    s16Tmp = ((s16)pstColorCfg->u8VideoSaturation * 8);
    pstColorCfg->sVideoSatHueMatrix[2][2] = ((((long)cosine(u16Hue, b256Step) * s16Tmp))>>10);
    pstColorCfg->sVideoSatHueMatrix[0][0] = ((((long)cosine(u16Hue, b256Step) * s16Tmp))>>10);
    pstColorCfg->sVideoSatHueMatrix[2][0] = ((((long)sine(u16Hue, b256Step)   * s16Tmp))>>10);
    pstColorCfg->sVideoSatHueMatrix[0][2] = (((-(long)sine(u16Hue, b256Step)  * s16Tmp))>>10);

#endif

    pstColorCfg->sVideoSatHueMatrix[1][1] = 1024;
    pstColorCfg->sVideoSatHueMatrix[0][1] = pstColorCfg->sVideoSatHueMatrix[1][0] = pstColorCfg->sVideoSatHueMatrix[1][2] = pstColorCfg->sVideoSatHueMatrix[2][1] = 0;

}

void _HalDispColorSetVideoContrastMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    HalDispColorConfig *pstColorCfg = NULL;
    void *pCmdqCtx = NULL;

    pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
    HalDispGetCmdqByCtx((void *)pstDispCtx, &pCmdqCtx);

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Con=%d, RCon=%d, GCon=%d BCon=%d\n",
        __FUNCTION__, 1004,
        pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
        u8Id,
        pstColorCfg->u8VideoContrast, pstColorCfg->u8VideoRCon, pstColorCfg->u8VideoGCon, pstColorCfg->u8VideoBCon);

    pstColorCfg->sVideoContrastMatrix[0][0] = ( (u16)pstColorCfg->u8VideoRCon * (pstColorCfg->u8VideoContrast)) >> 4;
    pstColorCfg->sVideoContrastMatrix[1][1] = ( (u16)pstColorCfg->u8VideoGCon * (pstColorCfg->u8VideoContrast)) >> 4;
    pstColorCfg->sVideoContrastMatrix[2][2] = ( (u16)pstColorCfg->u8VideoBCon * (pstColorCfg->u8VideoContrast)) >> 4;

}

void _HalDispColorWriteColorMatrix(u8 u8Id, s16 *psMatrix, DrvDispCtxConfig_t *pstDispCtx)
{
    void *pCmdqCtx = NULL;
    u8 i,j;
    u32 u32Addr;
    s16 s16Tmp;

    HalDispGetCmdqByCtx((void *)pstDispCtx, &pCmdqCtx);

    if (u8Id == 0)
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Addr, REG_DISP_TOP_OP2_0_31_L, REG_DISP_TOP_OP2_1_31_L);
    }
    else
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Addr, REG_DISP_TOP_OP2_0_3D_L, REG_DISP_TOP_OP2_1_3D_L);
    }

    if (pCmdqCtx && u32Addr)
    {
        for (i=0; i!=3; i++)
        {
            for (j=0; j!=3; j++)
            {
                s16Tmp = psMatrix[i*3+j];
                if ( s16Tmp >= 0 )
                {
                   if ( s16Tmp > 0xfff )
                    {
                        s16Tmp = 0xfff;
                    }
                }
                else
                {
                    s16Tmp = s16Tmp * -1;
                    if ( s16Tmp > 0xfff )
                    {
                        s16Tmp = 0xfff;
                    }
                    s16Tmp |= 0x1000;
                }
                HalDispUtilityW2BYTEMSK(u32Addr, s16Tmp, 0xFFFF, pCmdqCtx);
                u32Addr += 2;
            }
        }
    }
}

void _HalDispColorSetPcConRGBMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    HalDispColorConfig *pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

    pstColorCfg->sPCConRGBMatrix[0][0] = ( (u16)pstColorCfg->u8PCRCon * (pstColorCfg->u8PCContrast)) >> 4;
    pstColorCfg->sPCConRGBMatrix[1][1] = ( (u16)pstColorCfg->u8PCGCon * (pstColorCfg->u8PCContrast)) >> 4;
    pstColorCfg->sPCConRGBMatrix[2][2] = ( (u16)pstColorCfg->u8PCBCon * (pstColorCfg->u8PCContrast)) >> 4;
}

void _HalDispColorSetVideoColorMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    HalDispColorConfig *pstColorCfg = NULL;
    void *pCmdqCtx = NULL;
    s16 sResultTmp1[3][3];
    s16 sResultTmp2[3][3];
    s16* psOutTab = NULL;
    u32 u32CtrlReg ;

    pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

    if (u8Id == 0)
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32CtrlReg, REG_DISP_TOP_OP2_0_30_L, REG_DISP_TOP_OP2_1_30_L);
    }
    else
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32CtrlReg, REG_DISP_TOP_OP2_0_3C_L, REG_DISP_TOP_OP2_1_3C_L);
    }

    if (pCmdqCtx == NULL || u32CtrlReg == 0)
    {
        return;
    }

    _HalDispColorArrayMultiply( pstColorCfg->sYuvToRGBMatrix, pstColorCfg->sVideoSatHueMatrix, sResultTmp1 );

    _HalDispColorArrayMultiply( pstColorCfg->sVideoContrastMatrix, sResultTmp1, sResultTmp2 );

    if ( pstColorCfg->bColorCorrectMatrixUpdate)
    {
        _HalDispColorArrayMultiply( pstColorCfg->sColorCorrrectMatrix, sResultTmp2, sResultTmp1 );
        psOutTab = (s16*)sResultTmp1;
    }

    if (psOutTab)
    {
        _HalDispColorWriteColorMatrix( u8Id, psOutTab, pstDispCtx);
    }

    if (pstColorCfg->enMatrixType == E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS)
    {
        HalDispUtilityW2BYTEMSK(u32CtrlReg, 0x0001, 0x000F, pCmdqCtx);
    }
    else
    {
        HalDispUtilityW2BYTEMSK(u32CtrlReg, 0x000B, 0x000F, pCmdqCtx);
    }
}

void _HalDispColorSetPCColorMatrix(u8 u8Id, DrvDispCtxConfig_t *pstDispCtx)
{
    HalDispColorConfig *pstColorCfg = NULL;
    void *pCmdqCtx = NULL;
    s16 sResultTmp1[3][3];
    s16 sResultTmp2[3][3];
    s16 ColorMatrix_1[3][3];
    s16* psOutTab;
    u8 u8ColorMatrixCtl;
    u8 i,j;
    u32 u32CtrlReg;

    pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

    if (u8Id == 0)
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32CtrlReg, REG_DISP_TOP_OP2_0_30_L, REG_DISP_TOP_OP2_1_30_L);
    }
    else
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32CtrlReg, REG_DISP_TOP_OP2_0_3C_L, REG_DISP_TOP_OP2_1_3C_L);
    }

    if (pCmdqCtx == NULL || u32CtrlReg == 0)
    {
        return;
    }

    psOutTab = (s16*)pstColorCfg->sPCConRGBMatrix;

    if ( pstColorCfg->u8ACEConfig & ACE_ENABLE_PC_YUV_TO_RGB )
    {
        _HalDispColorArrayMultiply( pstColorCfg->sPCConRGBMatrix,  pstColorCfg->sYuvToRGBMatrix, sResultTmp1 );
        psOutTab = (s16*)sResultTmp1;
        u8ColorMatrixCtl = 0x35;
    }
    else
    {
        u8ColorMatrixCtl = 0x30;
        for (i=0; i<3; i++)
        {
            for (j=0; j<3; j++)
            {
                sResultTmp1[i][j] = pstColorCfg->sPCConRGBMatrix[i][j];
            }
        }
    }

    if ( pstColorCfg->u8ACEConfig & ACE_ENABLE_PC_SRGB && pstColorCfg->tSrgbMatrix != NULL )
    {
        for ( i=0;i<3;i++ )
        {
            for ( j=0;j<3;j++ )
            {
               ColorMatrix_1[i][j]=*(pstColorCfg->tSrgbMatrix +(i*3)+j);
            }
        }

        _HalDispColorArrayMultiply( ColorMatrix_1, sResultTmp1, sResultTmp2 );
        psOutTab = (s16*)sResultTmp2;
    }

    _HalDispColorWriteColorMatrix( u8Id, psOutTab, pstDispCtx );
    HalDispUtilityW2BYTEMSK(u32CtrlReg, u8ColorMatrixCtl, 0x000F, pCmdqCtx);
}

void _HalDispColorSetBrightnessEn(u8 u8Id, bool bEn, DrvDispCtxConfig_t *pstDispCtx)
{
    void *pCmdqCtx = NULL;
    u32 u32Reg;

    if (u8Id == 0)
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_30_L, REG_DISP_TOP_OP2_1_30_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, bEn ? 0x0100 : 0x0000, 0x0100, pCmdqCtx);
        }
    }
    else
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_3C_L, REG_DISP_TOP_OP2_1_3C_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, bEn ? 0x0100 : 0x0000, 0x0100, pCmdqCtx);
        }
    }
}

void _HalDispColorSetBrightness(u8 u8Id, u8 u8BrightnessR, u8 u8BrightnessG, u8 u8BrightnessB, DrvDispCtxConfig_t *pstDispCtx)
{
    void *pCmdqCtx = NULL;
    u32 u32Reg = 0;

    if (u8Id == 0)
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_3A_L, REG_DISP_TOP_OP2_1_3A_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessR) << 0, 0x00FF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessG) << 8, 0xFF00, pCmdqCtx);
        }

        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_3B_L, REG_DISP_TOP_OP2_1_3B_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessB) << 0, 0x00FF, pCmdqCtx);
        }
    }
    else
    {
        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_46_L, REG_DISP_TOP_OP2_1_46_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessR) << 0, 0x00FF, pCmdqCtx);
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessG) << 8, 0xFF00, pCmdqCtx);
        }

        _HalDispColorGetCmdqAndReg(pstDispCtx, &pCmdqCtx, &u32Reg, REG_DISP_TOP_OP2_0_47_L, REG_DISP_TOP_OP2_1_47_L);
        if (pCmdqCtx && u32Reg)
        {
            HalDispUtilityW2BYTEMSK(u32Reg, ((u16)u8BrightnessB) << 0, 0x00FF, pCmdqCtx);
        }
    }
}

void _HalDispColorAdjustPCContrastRGB(u8 u8Id, u8 u8Contrast, u8 u8Red, u8 u8Green, u8 u8Blue, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;

    DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, R=%d G=%d B=%d\n",
        __FUNCTION__, 1265,
        pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
        u8Id, u8Red, u8Green ,u8Blue);

    pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
    pstColorCfg->u8PCContrast = u8Contrast;
    pstColorCfg->u8PCRCon = u8Red;
    pstColorCfg->u8PCGCon = u8Green;
    pstColorCfg->u8PCBCon = u8Blue;
    _HalDispColorSetPcConRGBMatrix(u8Id, pstDispCtx);
    _HalDispColorSetPCColorMatrix(u8Id, pstDispCtx);
}

bool HalDispColorInitVar(void *pCtx)
{

    u8 i;
    static bool bInit[HAL_DISP_DEVICE_MAX] ={ FALSE, FALSE};
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        if (bInit[pstDispCtx->u32Idx] == FALSE)
        {
            for (i=0; i<E_DISP_COLOR_CSC_ID_NUM; i++)
            {
                pstColorCfg = _HalDispColorGetColorConfig(i, pstDispCtx);

                pstColorCfg->u8VideoRCon = 0x80;
                pstColorCfg->u8VideoGCon = 0x80;
                pstColorCfg->u8VideoBCon = 0x80;
                pstColorCfg->u8VideoContrast = 0x80;
                pstColorCfg->u8VideoSaturation = 0x80;
#if ( ENABLE_CBCR )
                pstColorCfg->u8VideoCb = 0x80;
                pstColorCfg->u8VideoCr = 0x80;
#endif
                pstColorCfg->u8VideoHue = 50;

                pstColorCfg->u8BrightnessR = 0x80;
                pstColorCfg->u8BrightnessG = 0x80;
                pstColorCfg->u8BrightnessB = 0x80;

                pstColorCfg->sVideoSatHueMatrix[0][0] = pstColorCfg->sVideoSatHueMatrix[1][1] = pstColorCfg->sVideoSatHueMatrix[2][2] = 1024;
                pstColorCfg->sVideoSatHueMatrix[0][1] = pstColorCfg->sVideoSatHueMatrix[1][0] = pstColorCfg->sVideoSatHueMatrix[2][0] =
                pstColorCfg->sVideoSatHueMatrix[0][2] = pstColorCfg->sVideoSatHueMatrix[1][2] = pstColorCfg->sVideoSatHueMatrix[2][1] = 0;

                pstColorCfg->sVideoContrastMatrix[0][0] = pstColorCfg->sVideoContrastMatrix[1][1] = pstColorCfg->sVideoContrastMatrix[2][2] = 1024;
                pstColorCfg->sVideoContrastMatrix[0][1] = pstColorCfg->sVideoContrastMatrix[1][0] = pstColorCfg->sVideoContrastMatrix[2][0] =
                pstColorCfg->sVideoContrastMatrix[0][2] = pstColorCfg->sVideoContrastMatrix[1][2] = pstColorCfg->sVideoContrastMatrix[2][1] = 0;

                pstColorCfg->enMatrixType = E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS;
                pstColorCfg->sYuvToRGBMatrix[0][0] = pstColorCfg->sYuvToRGBMatrix[1][1] = pstColorCfg->sYuvToRGBMatrix[2][2] = 1024;
                pstColorCfg->sYuvToRGBMatrix[0][1] = pstColorCfg->sYuvToRGBMatrix[1][0] = pstColorCfg->sYuvToRGBMatrix[2][0] =
                pstColorCfg->sYuvToRGBMatrix[0][2] = pstColorCfg->sYuvToRGBMatrix[1][2] = pstColorCfg->sYuvToRGBMatrix[2][1] = 0;

                pstColorCfg->sColorCorrrectMatrix[0][0] = pstColorCfg->sColorCorrrectMatrix[1][1] = pstColorCfg->sColorCorrrectMatrix[2][2] = 1024;
                pstColorCfg->sColorCorrrectMatrix[0][1] = pstColorCfg->sColorCorrrectMatrix[1][0] = pstColorCfg->sColorCorrrectMatrix[2][0] =
                pstColorCfg->sColorCorrrectMatrix[0][2] = pstColorCfg->sColorCorrrectMatrix[1][2] = pstColorCfg->sColorCorrrectMatrix[2][1] = 0;

                pstColorCfg->u8PCRCon = 0x80;
                pstColorCfg->u8PCGCon = 0x80;
                pstColorCfg->u8PCBCon = 0x80;
                pstColorCfg->u8PCContrast = 0x80;

                pstColorCfg->sPCConRGBMatrix[0][0] = pstColorCfg->sPCConRGBMatrix[1][1] = pstColorCfg->sPCConRGBMatrix[2][2] = 1024;
                pstColorCfg->sPCConRGBMatrix[0][1] = pstColorCfg->sPCConRGBMatrix[1][0] = pstColorCfg->sPCConRGBMatrix[2][0] =
                pstColorCfg->sPCConRGBMatrix[0][2] = pstColorCfg->sPCConRGBMatrix[1][2] = pstColorCfg->sPCConRGBMatrix[2][1] = 0;

                pstColorCfg->tSrgbMatrix = NULL;

                pstColorCfg->bColorCorrectMatrixUpdate = 0;

                pstColorCfg->u8ACEConfig = 0;
            }

            bInit[pstDispCtx->u32Idx] = TRUE;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1356, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorSetColorCorrectMatrix(u8 u8Id, s16 *psColorCorrectMatrix, void *pCtx)
{
    u8 i, j;
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

        if (psColorCorrectMatrix)
        {
            for (i=0; i<3; i++)
            {
                for (j=0; j<3; j++)
                {
                    pstColorCfg->sColorCorrrectMatrix[i][j] = *(psColorCorrectMatrix +(i*3)+j);
                }
            }

            pstColorCfg->bColorCorrectMatrixUpdate = 1;
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld Id:%d, \n %d %d %d \n %d %d %d \n %d %d %d \n",
            __FUNCTION__, 1387,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id,
            pstColorCfg->sColorCorrrectMatrix[0][0], pstColorCfg->sColorCorrrectMatrix[0][1], pstColorCfg->sColorCorrrectMatrix[0][2],
            pstColorCfg->sColorCorrrectMatrix[1][0], pstColorCfg->sColorCorrrectMatrix[1][1], pstColorCfg->sColorCorrrectMatrix[1][2],
            pstColorCfg->sColorCorrrectMatrix[2][0], pstColorCfg->sColorCorrrectMatrix[2][1], pstColorCfg->sColorCorrrectMatrix[2][2]);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1398, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

inline bool HalDispColorSeletYuvToRgbMatrix(u8 u8Id, HalDispColorYuvToRgbMatrixType_e enType, s16 *psYuv2RgbMatrix, void *pCtx)
{
    s16 *psMatrix = NULL;
    u8 i,j;
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

        if (enType == E_DISP_COLOR_YUV_2_RGB_MATRIX_USER)
        {
            psMatrix = psYuv2RgbMatrix;
        }
        else if (enType == E_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV)
        {
            psMatrix = &tSDTVYuv2rgb[0][0];
        }
        else if (enType == E_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS)
        {
            psMatrix = &tByPassYuv2rgb[0][0];
        }
        else  if (enType == E_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV)
        {
            psMatrix = &tHDTVYuv2rgb[0][0];
        }
        else
        {
            DISP_ERR("%s %d, MatrixType(%d) is not correct\n", __FUNCTION__, 1434, enType);
            bRet = 0;
        }

        if (psMatrix)
        {
            pstColorCfg->enMatrixType = enType;

            for (i=0; i<3; i++)
            {
                for (j=0; j<3; j++)
                {
                    pstColorCfg->sYuvToRGBMatrix[i][j] = *(psMatrix +(i*3)+j);
                }
            }
        }

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld Id:%d, \n %04x %04x %04x \n %04x %04x %04x \n %04x %04x %04x \n",
            __FUNCTION__, 1451,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id,
            pstColorCfg->sYuvToRGBMatrix[0][0], pstColorCfg->sYuvToRGBMatrix[0][1], pstColorCfg->sYuvToRGBMatrix[0][2],
            pstColorCfg->sYuvToRGBMatrix[1][0], pstColorCfg->sYuvToRGBMatrix[1][1], pstColorCfg->sYuvToRGBMatrix[1][2],
            pstColorCfg->sYuvToRGBMatrix[2][0], pstColorCfg->sYuvToRGBMatrix[2][1], pstColorCfg->sYuvToRGBMatrix[2][2]);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1462, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

inline bool HalDispColorAdjustBrightness(u8 u8Id, u8 u8BrightnessR, u8 u8BrightnessG, u8 u8BrightnessB, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);

        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Brightness=%d %d %d\n",
            __FUNCTION__, 1479,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8BrightnessR, u8BrightnessG, u8BrightnessB);

        pstColorCfg->u8BrightnessR = u8BrightnessR;
        pstColorCfg->u8BrightnessG = u8BrightnessG;
        pstColorCfg->u8BrightnessB = u8BrightnessB;

        _HalDispColorSetBrightnessEn(u8Id, 1, pstDispCtx);
        _HalDispColorSetBrightness(u8Id, u8BrightnessR, u8BrightnessG, u8BrightnessB, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1494, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

inline bool HalDispColorAdjustHCS(u8 u8Id, u8 u8Hue, u8 u8Saturation, u8 u8Contrast, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Hue=%d, Sat=%d, Con=%d\n",
            __FUNCTION__, 1508,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Hue, u8Saturation, u8Contrast);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoSaturation = u8Saturation;
        pstColorCfg->u8VideoContrast = u8Contrast;
        pstColorCfg->u8VideoHue = u8Hue;
        _HalDispColorSetVideoSatHueMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoContrastMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1524, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorAdjustVideoContrast(u8 u8Id, u8 u8Contrast, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Con=%d\n",
            __FUNCTION__, 1538,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Contrast);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoContrast = u8Contrast;
        _HalDispColorSetVideoContrastMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1551, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;

}

bool HalDispColorAdjustVideoSaturation(u8 u8Id, u8 u8Saturation, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld Id:%d, Sat=%d\n",
            __FUNCTION__, 1566,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Saturation);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoSaturation = u8Saturation;
        _HalDispColorSetVideoSatHueMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1579, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;

}

bool HalDispColorAdjustVideoCbCr(u8 u8Id, u8 u8Cb, u8 u8Cr, void *pCtx)
{
#if ( ENABLE_CBCR )
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Cb=%d, Cr=%d\n",
            __FUNCTION__, 1595,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Cb, u8Cr);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoCb = u8Cb;
        pstColorCfg->u8VideoCr = u8Cr;
        _HalDispColorSetVideoSatHueMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1609, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
#endif
}

bool HalDispColorAdjustVideoHue(u8 u8Id, u8 u8Hue, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d, Hue=%d\n",
            __FUNCTION__, 1624,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Hue);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoHue = u8Hue;
        _HalDispColorSetVideoSatHueMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1637, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

inline bool HalDispColorAdjustVideoRGB(u8 u8Id, u8 u8RCon, u8 u8GCon, u8 u8BCon, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld Id:%d, R=%d G=%d B=%d\n",
            __FUNCTION__, 1651,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8RCon, u8GCon ,u8BCon);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoRCon = u8RCon;
        pstColorCfg->u8VideoGCon = u8GCon;
        pstColorCfg->u8VideoBCon = u8BCon;
        _HalDispColorSetVideoContrastMatrix(u8Id, pstDispCtx);
        _HalDispColorSetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1666, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorAdjustPCContrast(u8 u8Id, u8 u8Contrast, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d Con=%d\n",
            __FUNCTION__, 1681,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Contrast);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        _HalDispColorAdjustPCContrastRGB( u8Id, u8Contrast, pstColorCfg->u8PCRCon, pstColorCfg->u8PCGCon, pstColorCfg->u8PCBCon, pCtx );
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1692, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorAdjustPCRGB(u8 u8Id, u8 u8Red, u8 u8Green, u8 u8Blue, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        DISP_DBG(DISP_DBG_LEVEL_COLOR, "%s %d: DevId:%ld, Id:%d R=%d G=%d B=%d\n",
            __FUNCTION__, 1706,
            pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx]->u32DevId,
            u8Id, u8Red, u8Green ,u8Blue);

        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        _HalDispColorAdjustPCContrastRGB( u8Id, pstColorCfg->u8PCContrast, u8Red, u8Green, u8Blue, pCtx );
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1717, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorSetYUV2RGBCtrl(u8 u8Id, bool bEnable, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        if ( bEnable )
        {
            pstColorCfg->u8ACEConfig |= ACE_ENABLE_PC_YUV_TO_RGB;
        }
        else
        {
            pstColorCfg->u8ACEConfig &= ~ACE_ENABLE_PC_YUV_TO_RGB;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1745, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorSetPCsRGBCtrl(u8 u8Id, bool bEnable, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        if ( bEnable )
        {
            pstColorCfg->u8ACEConfig |= ACE_ENABLE_PC_SRGB;
        }
        else
        {
            pstColorCfg->u8ACEConfig &= ~ACE_ENABLE_PC_SRGB;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1772, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}

bool HalDispColorSetHue256StepCtrl(u8 u8Id, bool bEnable, void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    HalDispColorConfig *pstColorCfg = NULL;
    bool bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HalDispColorGetColorConfig(u8Id, pstDispCtx);
        if ( bEnable )
        {
            pstColorCfg->u8ACEConfig |= ACE_ENABLE_HUE_256_STEP;
        }
        else
        {
            pstColorCfg->u8ACEConfig &= ~ACE_ENABLE_HUE_256_STEP;
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxType is not Device, %s\n",
            __FUNCTION__, 1799, PARSING_CTX_TYPE(pstDispCtx->enCtxType));
    }
    return bRet;
}
