#include <linux/string.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../drv/hdmitx/src/drv/hdmitx/include/halHDMITx.h"
#include "hal_hdmitx_top_tbl.h"
#include "../../../drv/hdmitx/src/drv/hdmitx/include/drvHDMITx.h"
#include "include/halHDMIUtilTx.h"
#include "cam_os_wrapper.h"
#include "../../../drv/hdmitx/inc/drv_hdmitx_os.h"

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#define HAL_HDMITX_DBG(fmt, args...)    do { if (_bDbgHalHdmitxEn) { CamOsPrintf(fmt, ##args); } } while (0)
#define HAL_HDMITX_ERR(fmt, args...)    CamOsPrintf(fmt, ##args)

#define HDMITX_REG_BASE                 0x145900
#define HDMITX_ATOP_REG_BASE            0x145A00
#define HDMITX_CLKGEN_REG_BASE          0x103800

#define HDMITX_VS_INFO_PKT_TYPE         0x81
#define HDMITX_VS_INFO_PKT_VER          0x01
#define HDMITX_VS_INFO_PKT_LEN          0x1B
#define HDMITX_AVI_INFO_PKT_TYPE        0x82
#define HDMITX_AVI_INFO_PKT_VER         0x02
#define HDMITX_AVI_INFO_PKT_LEN         0x0D
#define HDMITX_SPD_INFO_PKT_TYPE        0x83
#define HDMITX_SPD_INFO_PKT_VER         0x01
#define HDMITX_SPD_INFO_PKT_LEN         0x19
#define HDMITX_AUD_INFO_PKT_TYPE        0x84
#define HDMITX_AUD_INFO_PKT_VER         0x01
#define HDMITX_AUD_INFO_PKT_LEN         0x0A

#define HDMITX_AUD_CH_STATUS_LEN        24

#define HAL_HDMITX_CLK_NUM              1
#define HAL_HDMITX_CLK_RATE             432000000

#define HDMITX_TOP_TBL_NUM              2
#define HDMITX_DTOP_TIMING_NUMS         29

#define PARSING_HAL_TOP_ID(x) ( \
    x == 0  ? "480_60P"        : \
    x == 1  ? "576_50P"        : \
    x == 2  ? "720_50P"        : \
    x == 3  ? "720_60P"        : \
    x == 4  ? "1080_24P"       : \
    x == 5  ? "1080_25P"       : \
    x == 6  ? "1080_30P"       : \
    x == 7  ? "1080_50P"       : \
    x == 8  ? "1080_60P"       : \
    x == 14 ? "2560x1440_30P"  : \
    x == 18 ? "3840x2160_30P"  : \
    x == 21 ? "1024x768_60P"   : \
    x == 23 ? "1280x1024_60P"  : \
    x == 24 ? "1366x768_60P"   : \
    x == 25 ? "1440x900_60P"   : \
    x == 22 ? "1280x800_60P"   : \
    x == 26 ? "1680x1050_60P"  : \
    x == 27 ? "1600x1200_60P"  : \
    x == 28 ? "1920x1200_60P"  : \
    x == 15 ? "2560x1440_50P"  : \
    x == 16 ? "2560x1440_60P"  : \
    x == 17 ? "3840x2160_25P"  : \
    x == 9  ? "1280x720_2997"  : \
    x == 10 ? "1280x720_5994"  : \
    x == 12 ? "1920x1080_2997" : \
    x == 13 ? "1920x1080_5994" : \
              "UNKWON")

typedef enum
{
    E_HDMITX_VIDEO_INTERLACE_MODE = 0,
    E_HDMITX_VIDEO_PROGRESSIVE_MODE = 1,
} MDrv_HDMITx_VIDEO_MODE;

typedef enum
{
    E_HDMITX_VIDEO_POLARITY_HIGH = 0,
    E_HDMITX_VIDEO_POLARITY_LOW = 1,
} MDrv_HDMITx_VIDEO_POLARITY;

typedef struct
{
    MDrv_HDMITx_VIDEO_MODE i_p_mode;
    MDrv_HDMITx_VIDEO_POLARITY h_polarity;
    MDrv_HDMITx_VIDEO_POLARITY v_polarity;
    MS_U32 pixel_clk;
} MDrv_HDMITx_VIDEO_MODE_INFO_TYPE;

struct PKT
{
    MS_BOOL User_Define;
    MsHDMITX_PACKET_PROCESS Define_Process;
    MS_U8 Define_FCnt;
};

typedef struct PKT PKT_Behavior;

typedef struct
{
    MS_U32 u32N;
    MS_U32 u32CTS;
} MDrv_HDMITx_AUDIO_CTS_N_TYPE;

typedef struct
{
    MS_U8 CH_Status3;
    MDrv_HDMITx_AUDIO_CTS_N_TYPE stCtsN;
} MDrv_HDMITx_AUDIO_FREQ_TYPE;

void MHal_HDMITx_SetChipVersion(MS_U8 u8ChipVer);
void MHal_HDMITx_Int_Disable(MS_U32 u32Int);
void MHal_HDMITx_Int_Enable(MS_U32 u32Int);
void MHal_HDMITx_PLLOnOff(MS_BOOL bflag);
void MHal_HDMITx_SetColorFormat(MS_BOOL bCSC, MS_BOOL bHdmi422b12, MS_BOOL b709format);
MS_U8 MHal_HDMITx_InfoFrameCheckSum(MsHDMITX_PACKET_TYPE packet_type);
void _MHal_HDMITx_DumpRegTab(MS_U8 *pdata, MS_U16 u16regnum, MS_U16 u16datasize, MS_U8 u8dataoffset);
void MHal_HDMITx_DumpAtopTable(MsHDMITX_VIDEO_TIMING video_idx, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val, MS_BOOL bIs420, MS_BOOL bCommon);
void MHal_HDMITx_Set_AVI_InfoFrame(MsHDMITX_PACKET_PROCESS packet_process, MsHDMITX_AVI_CONTENT_TYPE content_type, MS_U16 *data);
void MHal_HDMITx_SetPktAttribute(MsHDMITX_PACKET_TYPE enPktType, MS_BOOL bEnUserDef, MS_U8 u8FrmCntNum, MsHDMITX_PACKET_PROCESS enPktCtrl);
void MHal_HDMITx_EnableSSC(MS_BOOL bEnable, MS_U32 uiTMDSCLK, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val, MS_BOOL bIs420Fmt);
void MHal_HDMITx_SwReset(MS_BOOL bEn);

MS_U8 gDivider = 0x00;
MS_BOOL gDivFlag = FALSE;
static MS_U8 gu8ChipVerNum __attribute__((unused)) = 0x00;
MS_BOOL g_bSupportSCDC = FALSE;
MS_U8 ub148to165MHz = FALSE;

stHDMITx_PKT_ATTRIBUTE gbGeneralPktList[E_HDMITX_GM_PACKET + 1];
stHDMITx_PKT_ATTRIBUTE gbInfoFrmPktList[(E_HDMITX_HDR_INFOFRAME & 0x7F) + 1];

PKT_Behavior NULL_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior ACR_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior AS_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior GC_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior ACP_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior ISRC1_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior ISRC2_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior DSD_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior HBR_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior GM_PACKET = {FALSE, E_HDMITX_STOP_PACKET, 0};

PKT_Behavior VS_INFORAME = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior AVI_INFORAME = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior SPD_INFORAME = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior AUDIO_INFORAME = {FALSE, E_HDMITX_STOP_PACKET, 0};
PKT_Behavior MPEG_INFORAME = {FALSE, E_HDMITX_STOP_PACKET, 0};

MDrv_HDMITx_VIDEO_MODE_INFO_TYPE HDMITxVideoModeTbl[E_HDMITX_RES_MAX] =
{
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_LOW,  E_HDMITX_VIDEO_POLARITY_LOW,  25175000},
    {E_HDMITX_VIDEO_INTERLACE_MODE,   E_HDMITX_VIDEO_POLARITY_LOW,  E_HDMITX_VIDEO_POLARITY_LOW,  27000000},
    {E_HDMITX_VIDEO_INTERLACE_MODE,   E_HDMITX_VIDEO_POLARITY_LOW,  E_HDMITX_VIDEO_POLARITY_LOW,  27000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_LOW,  E_HDMITX_VIDEO_POLARITY_LOW,  27000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_LOW,  E_HDMITX_VIDEO_POLARITY_LOW,  27000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_INTERLACE_MODE,   E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_INTERLACE_MODE,   E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 594000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 594000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 594000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 94000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 162000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 106500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 108000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 65000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 59400000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 85800000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 83700000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 146300000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 193622000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 148500000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74250000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 37125000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 297000000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 296700000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 74180000},
    {E_HDMITX_VIDEO_PROGRESSIVE_MODE, E_HDMITX_VIDEO_POLARITY_HIGH, E_HDMITX_VIDEO_POLARITY_HIGH, 43760000},
};

MDrv_HDMITx_AUDIO_FREQ_TYPE TxAudioFreqTbl[E_HDMITX_AUDIO_FREQ_MAX_NUM] =
{
    {0x02, {0x001800, 0x006978}},
    {0x03, {0x001000, 0x006978}},
    {0x00, {0x001880, 0x007530}},
    {0x02, {0x001800, 0x006978}},
    {0x08, {0x003100, 0x007530}},
    {0x0A, {0x003000, 0x006978}},
    {0x0C, {0x006200, 0x007530}},
    {0x0E, {0x006000, 0x006978}},
};

MS_U8 HDMITX_AviCmrTbl[E_HDMITX_RES_MAX] =
{
    0x48, 0x48, 0x48, 0x48, 0x48, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8,
    0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0x48, 0xA8, 0x48, 0x48, 0xA8,
    0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0xA8, 0x00,
};

MS_U8 HDMITX_AviVicTbl[E_HDMITX_RES_MAX] =
{
    1, 6, 21, 2, 17, 19, 4, 20, 5, 32, 33, 34, 31, 16, 32, 19,
    4, 0, 0, 0, 96, 97, 0, 99, 100, 101, 102, 0, 0, 0, 0, 60,
    61, 62, 0, 0, 0, 0, 0, 16, 34, 4, 62, 0, 0, 0, 32, 0,
};

MS_U8 HDMITX_SPDData[25] =
{
    'S', 'I', 'G', 'M', 'A', ' ', ' ', ' ',
    'H', 'D', 'M', 'I', 'T', 'X', ' ', 'T', 'X', ' ', 'D', 'E', 'M', 'O', ' ', ' ',
    ' ',
};

MS_U16 HDMITX_SpdPktReg[HDMITX_SPD_INFO_PKT_LEN] =
{
    0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x94, 0x95, 0x96,
    0x97, 0x98, 0x99, 0x9A, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0,
};

MS_U16 HDMITX_AviPktReg[HDMITX_AVI_INFO_PKT_LEN] =
{
    0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76,
};

MS_U16 HDMITX_AdoPktReg[6] =
{
    0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E,
};

MS_U16 HDMITX_VsPktReg[HDMITX_VS_INFO_PKT_LEN] =
{
    0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB8, 0xB9, 0xBA,
    0xBB, 0xBC, 0xBD, 0xBE, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6,
};

static MS_BOOL _bDbgHalHdmitxEn = FALSE;

void MHal_HDMITx_HDCP2TxInit(MS_BOOL bEnable)
{
}

void MHal_HDMITx_HDCP2TxEnableEncryptEnable(MS_BOOL bEnable)
{
}

void MHal_HDMITx_HDCP2TxFillCipherKey(MS_U8 *pu8Riv, MS_U8 *pu8KsXORLC128)
{
}

void Mhal_HDMITx_SetSCDCCapability(MS_BOOL bFlag)
{
    g_bSupportSCDC = bFlag;
}

void MHal_HDMITx_SetChipVersion(MS_U8 u8ChipVer)
{
}

void MHal_HDMITx_Int_Disable(MS_U32 u32Int)
{
}

void MHal_HDMITx_Int_Enable(MS_U32 u32Int)
{
}

void MHal_HDMITx_Int_Clear(MS_U32 u32Int)
{
}

MS_U32 MHal_HDMITx_Int_Status(void)
{
    return 0;
}

MsHDMITX_RX_STATUS MHal_HDMITx_GetRXStatus(void)
{
    MS_BOOL dviclock_s, hpd_s;
    MsHDMITX_RX_STATUS state;

    dviclock_s = (MHal_HDMITx_Read(HDMITX_ATOP_REG_BASE, 0x18) & 0xCCCC) ? FALSE : TRUE;
    hpd_s = DrvHdmitxOsGetGpioValue(DrvHdmitxOsGetHpdGpinPin());

    if ((dviclock_s == FALSE) && (hpd_s == FALSE))
    {
        state = E_HDMITX_DVIClock_L_HPD_L;
    }
    else if ((dviclock_s == FALSE) && (hpd_s == TRUE))
    {
        state = E_HDMITX_DVIClock_L_HPD_H;
    }
    else if ((dviclock_s == TRUE) && (hpd_s == FALSE))
    {
        state = E_HDMITX_DVIClock_H_HPD_L;
    }
    else
    {
        state = E_HDMITX_DVIClock_H_HPD_H;
    }

    return state;
}

void MHal_HDMITX_SetHDCPConfig(MS_U8 HDCP_mode)
{
}

MS_U16 MHal_HDMITX_GetM02Bytes(MS_U16 idx)
{
    return 0;
}

void MHal_HDMITx_InitSeq(void)
{
    MHal_HDMITx_DumpAtopTable(E_HDMITX_RES_720x480p, E_HDMITX_VIDEO_CD_24Bits, FALSE, TRUE);

    if (MHal_HDMITx_Read(HDMITX_ATOP_REG_BASE, 0x19) == 0x0000)
    {
        MHal_HDMITx_Write(HDMITX_ATOP_REG_BASE, 0x19, 0x1B1A);
    }

    if (MHal_HDMITx_Read(HDMITX_ATOP_REG_BASE, 0x1A) == 0x0000)
    {
        MHal_HDMITx_Write(HDMITX_ATOP_REG_BASE, 0x1A, 0x1A19);
    }

    if (MHal_HDMITx_Read(HDMITX_ATOP_REG_BASE, 0x38) == 0x0000)
    {
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x38, 0x00FF, 0x001A);
    }

    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1F, 0x0001, 0x0001);
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1F, 0x0002, 0x0002);
}

void MHal_HDMITx_VideoInit(void)
{
}

void MHal_HDMITx_AudioInit(void)
{
}

void MHal_HDMITx_PLLOnOff(MS_BOOL bflag)
{
    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x34, 0x0001, bflag ? 0x0000 : 0x0001);
}

void MHal_HDMITx_PKT_User_Define_Clear(void)
{
    MS_U8 i;

    for (i = 0; i < (E_HDMITX_GM_PACKET + 1); i++)
    {
        gbGeneralPktList[i].EnableUserDef = FALSE;
        gbGeneralPktList[i].FrmCntNum = 0x00;
        gbGeneralPktList[i].enPktCtrl = E_HDMITX_STOP_PACKET;
        memset(&gbGeneralPktList[i].PktPara, 0x00, sizeof(gbGeneralPktList[i].PktPara));
    }

    for (i = 0; i < ((E_HDMITX_HDR_INFOFRAME & 0x7F) + 1); i++)
    {
        gbInfoFrmPktList[i].EnableUserDef = FALSE;
        gbInfoFrmPktList[i].FrmCntNum = 0x00;
        gbInfoFrmPktList[i].enPktCtrl = E_HDMITX_STOP_PACKET;
        memset(&gbInfoFrmPktList[i].PktPara, 0x00, sizeof(gbInfoFrmPktList[i].PktPara));
    }
}

void MHal_HDMITx_PKT_User_Define(MsHDMITX_PACKET_TYPE packet_type, MS_BOOL def_flag,
    MsHDMITX_PACKET_PROCESS def_process, MS_U8 def_fcnt)
{
    if (packet_type & 0x80)
    {
        gbInfoFrmPktList[packet_type & (~0x80)].EnableUserDef = def_flag;
        gbInfoFrmPktList[packet_type & (~0x80)].FrmCntNum = def_fcnt;
        gbInfoFrmPktList[packet_type & (~0x80)].enPktCtrl = def_process;
    }
    else
    {
        gbGeneralPktList[packet_type].EnableUserDef = def_flag;
        gbGeneralPktList[packet_type].FrmCntNum = def_fcnt;
        gbGeneralPktList[packet_type].enPktCtrl = def_process;
    }
}

MS_BOOL MHal_HDMITx_PKT_Content_Define(MsHDMITX_PACKET_TYPE packet_type, MS_U8 *data, MS_U8 length)
{
    MS_BOOL bRet = TRUE;
    MS_U8 i, *ptr;

    ptr = data;

    switch (packet_type)
    {
        case E_HDMITX_VS_INFOFRAME:
            for (i = 0; i < length; i++)
            {
                if (i >= HDMITX_VS_INFO_PKT_LEN)
                {
                    HAL_HDMITX_DBG("VS packet over size, length = %d \n", length);
                    break;
                }

                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_VsPktReg[i], 0xFF, *(ptr + i));
            }
            break;

        case E_HDMITX_AVI_INFOFRAME:
            for (i = 0; i < length; i++)
            {
                if (length > HDMITX_AVI_INFO_PKT_LEN)
                {
                    HAL_HDMITX_DBG("AVI packet over size, length = %d \n", length);
                    break;
                }

                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_AviPktReg[i], 0xFF, *ptr);
                ptr++;
            }
            break;

        case E_HDMITX_SPD_INFOFRAME:
            for (i = 0; i < length; i++)
            {
                if (i >= HDMITX_SPD_INFO_PKT_LEN)
                {
                    HAL_HDMITX_DBG("VS packet over size, length = %d \n", length);
                    break;
                }

                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_SpdPktReg[i], 0xFF, *(ptr + i));
            }
            break;

        case E_HDMITX_AUDIO_INFOFRAME:
            for (i = 0; i < ((length > HDMITX_AUD_CH_STATUS_LEN) ? HDMITX_AUD_CH_STATUS_LEN : length); i++)
            {
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x42 + i, 0xFF, *(ptr + i));
            }
            break;

        case E_HDMITX_HDR_INFOFRAME:
            break;

        default:
            HAL_HDMITX_DBG("Not implemented, packet type = %u\n", packet_type);
            bRet = FALSE;
            break;
    }

    return bRet;
}

void MHal_HDMITx_SetTMDSOnOff(MS_BOOL bRB_Swap, MS_BOOL bTMDS)
{
    if (bTMDS == TRUE)
    {
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x16, 0x00FF, 0x00F0);
    }
    else
    {
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x16, 0x00FF, 0x0000);
    }
}

MsHDMITx_TMDS_STATUS MHal_HDMITx_GetTMDSStatus(void)
{
    MsHDMITx_TMDS_STATUS enTMDSStatus;

    enTMDSStatus = MHal_HDMITx_Read(HDMITX_ATOP_REG_BASE, 0x16) ? E_HDMITX_TMDS_FULL_ON : E_HDMITX_TMDS_OFF;

    return enTMDSStatus;
}

void MHal_HDMITx_SetVideoOnOff(MS_BOOL bVideo, MS_BOOL bCSC, MS_BOOL b709format)
{
    if (bVideo == TRUE)
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0008, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0010, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0020, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x2000, 0x0000);
    }
    else
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0008, 0x0008);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0010, 0x0010);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x05, 0x0020, 0x0020);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x2000, 0x2000);
    }
}

void MHal_HDMITx_SetColorFormat(MS_BOOL bCSC, MS_BOOL bHdmi422b12, MS_BOOL b709format)
{
    if (bCSC)
    {
        HAL_HDMITX_DBG("RGB->YUV \n");
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x06, 0x000F, 0x0004);
    }
    else
    {
        HAL_HDMITX_DBG("bypass \n");
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x06, 0x000F, 0x0000);
    }
}

MS_BOOL MHal_HDMITx_CSC_Support_R2Y(void *pDatatIn)
{
    return TRUE;
}

MS_BOOL MHal_HDMITx_ColorandRange_Transform(MsHDMITX_VIDEO_COLOR_FORMAT incolor, MsHDMITX_VIDEO_COLOR_FORMAT outcolor,
    MsHDMITX_YCC_QUANT_RANGE inrange, MsHDMITX_YCC_QUANT_RANGE outrange)
{
    MS_BOOL bRet = TRUE;

    if ((incolor == E_HDMITX_VIDEO_COLOR_RGB444) && (outcolor == E_HDMITX_VIDEO_COLOR_YUV444))
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x06, 0x000F, 0x0004);
    }
    else if ((incolor == E_HDMITX_VIDEO_COLOR_YUV444) && (outcolor == E_HDMITX_VIDEO_COLOR_RGB444))
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x06, 0x000F, 0x0002);
    }
    else if (((incolor == E_HDMITX_VIDEO_COLOR_RGB444) && (outcolor == E_HDMITX_VIDEO_COLOR_RGB444))
             || ((incolor == E_HDMITX_VIDEO_COLOR_YUV444) && (outcolor == E_HDMITX_VIDEO_COLOR_YUV444)))
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x06, 0x000F, 0x0000);
    }
    else
    {
        HAL_HDMITX_ERR("%s %d, InColor=%d, OutColor=%d, Not Supported\n", __FUNCTION__, 826, incolor, outcolor);
        bRet = FALSE;
    }

    return bRet;
}

void MHal_HDMITx_EnablePacketGen(MS_BOOL bflag)
{
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x08, 0x00FF, bflag ? 0x0021 : 0x0000);
}

void MHal_HDMITx_SetHDMImode(MS_BOOL bflag, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val)
{
    HAL_HDMITX_DBG("[%s][%d]HDMI mode = %d, Color Depth = %d \n", __FUNCTION__, 850, bflag, cd_val);

    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x0001, bflag ? 0x0001 : 0x0000);
}

void MHal_HDMITx_SetAudioOnOff(MS_BOOL bflag)
{
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x1000, bflag ? 0x0000 : 0x1000);
}

void MHal_HDMITx_SetAudioFrequency(MsHDMITX_AUDIO_FREQUENCY afidx, MsHDMITX_AUDIO_CHANNEL_COUNT achidx,
    MsHDMITX_AUDIO_CODING_TYPE actidx, MsHDMITX_VIDEO_TIMING vidtiming)
{
    MS_U32 u32CTS, u32N;

    if (achidx == E_HDMITX_AUDIO_CH_2)
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x0002, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x0F00, 0x0000);
    }
    else
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x0002, 0x0002);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x0F00, 0x0F00);
    }

    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x20, 0x000F, 0x0000);

    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x42, 0xFF, (actidx == E_HDMITX_AUDIO_PCM) ? 0x00 : 0x02);
    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x43, 0xFF, 0x00);
    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x44, 0xFF, achidx << 4);
    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x45, 0xFF, TxAudioFreqTbl[afidx].CH_Status3);
    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x46, 0xFF, 0x00);
    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x47, 0xFF, 0x00);

    u32CTS = TxAudioFreqTbl[afidx].stCtsN.u32CTS;
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x31, 0x00FF, (MS_U16)(u32CTS & 0x0000FF));
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x31, 0xFF00, (MS_U16)(u32CTS & 0x00FF00));
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x33, 0x000F, (MS_U16)((u32CTS & 0x0F0000) >> 16));

    u32N = TxAudioFreqTbl[afidx].stCtsN.u32N;
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x32, 0x00FF, (MS_U16)(u32N & 0x0000FF));
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x32, 0xFF00, (MS_U16)(u32N & 0x00FF00));
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x33, 0x00F0, (MS_U16)((u32N & 0x0F0000) >> 8));
}

void MHal_HDMITx_SetAudioSourceFormat(MsHDMITX_AUDIO_SOURCE_FORMAT fmt)
{
}

MS_U32 MHal_HDMITx_GetAudioCTS(void)
{
    return 0;
}

void MHal_HDMITx_MuteAudioFIFO(MS_BOOL bflag)
{
}

void MHal_HDMITx_SetHDCPOnOff(MS_BOOL hdcp_flag, MS_BOOL hdmi_flag)
{
}

MS_U8 MHal_HDMITx_InfoFrameCheckSum(MsHDMITX_PACKET_TYPE packet_type)
{
    MS_U32 u32SumVal = 0;
    MS_U8 i;

    switch (packet_type)
    {
        case E_HDMITX_VS_INFOFRAME:
            u32SumVal += (HDMITX_VS_INFO_PKT_TYPE + HDMITX_VS_INFO_PKT_VER + MHal_HDMITx_ReadByte(HDMITX_REG_BASE, 0xA6));
            for (i = 0; i < HDMITX_VS_INFO_PKT_LEN; i++)
            {
                u32SumVal += MHal_HDMITx_ReadByte(HDMITX_REG_BASE, HDMITX_VsPktReg[i]);
            }
            break;

        case E_HDMITX_AVI_INFOFRAME:
            u32SumVal += (HDMITX_AVI_INFO_PKT_TYPE + HDMITX_AVI_INFO_PKT_VER + HDMITX_AVI_INFO_PKT_LEN);
            for (i = 0; i < HDMITX_AVI_INFO_PKT_LEN; i++)
            {
                u32SumVal += MHal_HDMITx_ReadByte(HDMITX_REG_BASE, HDMITX_AviPktReg[i]);
            }
            break;

        case E_HDMITX_SPD_INFOFRAME:
            u32SumVal += (HDMITX_SPD_INFO_PKT_TYPE + HDMITX_SPD_INFO_PKT_VER + HDMITX_SPD_INFO_PKT_LEN);
            for (i = 0; i < HDMITX_SPD_INFO_PKT_LEN; i++)
            {
                u32SumVal += MHal_HDMITx_ReadByte(HDMITX_REG_BASE, HDMITX_SpdPktReg[i]);
            }
            break;

        case E_HDMITX_AUDIO_INFOFRAME:
            u32SumVal += (HDMITX_AUD_INFO_PKT_TYPE + HDMITX_AUD_INFO_PKT_VER + HDMITX_AUD_INFO_PKT_LEN);
            for (i = 0; i < 6; i++)
            {
                u32SumVal += MHal_HDMITx_ReadByte(HDMITX_REG_BASE, HDMITX_AdoPktReg[i]);
            }
            break;

        default:
            break;
    }

    return (MS_U8)(0x100 - (u32SumVal & 0xFF));
}

void _MHal_HDMITx_DumpRegTab(MS_U8 *pdata, MS_U16 u16regnum, MS_U16 u16datasize, MS_U8 u8dataoffset)
{
    MS_U16 i, j;

    for (i = 0, j = 0; i < u16regnum; i++)
    {
        MS_U32 base;
        MS_U16 addr, mask, value;

        base = ((MS_U32)pdata[j] << 16) | ((MS_U32)pdata[j + 1] << 8);
        addr = pdata[j + 2] >> 1;
        mask = pdata[j + 3];
        value = pdata[j + 4 + u8dataoffset];

        if (pdata[j + 2] & 0x01)
        {
            mask = mask << 8;
            value = value << 8;
        }

        MHal_HDMITx_Mask_Write(base, addr, mask, value);

        j += (u16datasize + 4);
    }
}

void MHal_HDMITx_DumpAtopTable(MsHDMITX_VIDEO_TIMING video_idx, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val, MS_BOOL bIs420, MS_BOOL bCommon)
{
    MS_U16 u16TopId;

    switch (video_idx)
    {
        case E_HDMITX_RES_720x480p:
            u16TopId = 0;
            break;
        case E_HDMITX_RES_720x576p:
            u16TopId = 1;
            break;
        case E_HDMITX_RES_1280x720p_50Hz:
            u16TopId = 2;
            break;
        case E_HDMITX_RES_1280x720p_60Hz:
            u16TopId = 3;
            break;
        case E_HDMITX_RES_1920x1080p_24Hz:
            u16TopId = 4;
            break;
        case E_HDMITX_RES_1920x1080p_25Hz:
            u16TopId = 5;
            break;
        case E_HDMITX_RES_1920x1080p_30Hz:
            u16TopId = 6;
            break;
        case E_HDMITX_RES_1920x1080p_50Hz:
            u16TopId = 7;
            break;
        case E_HDMITX_RES_1920x1080p_60Hz:
            u16TopId = 8;
            break;
        case E_HDMITX_RES_1280x720p_2997Hz:
            u16TopId = 9;
            break;
        case E_HDMITX_RES_1280x720p_5994Hz:
            u16TopId = 10;
            break;
        case E_HDMITX_RES_1920x1080p_2398Hz:
            u16TopId = 11;
            break;
        case E_HDMITX_RES_1920x1080p_2997Hz:
            u16TopId = 12;
            break;
        case E_HDMITX_RES_1920x1080p_5994Hz:
            u16TopId = 13;
            break;
        case E_HDMITX_RES_2560x1440p_30Hz:
            u16TopId = 14;
            break;
        case E_HDMITX_RES_2560x1440p_50Hz:
            u16TopId = 15;
            break;
        case E_HDMITX_RES_2560x1440p_60Hz:
            u16TopId = 16;
            break;
        case E_HDMITX_RES_3840x2160p_25Hz:
            u16TopId = 17;
            break;
        case E_HDMITX_RES_3840x2160p_30Hz:
            u16TopId = 18;
            break;
        case E_HDMITX_RES_3840x2160p_2997Hz:
            u16TopId = 19;
            break;
        case E_HDMITX_RES_800x600p_60Hz:
            u16TopId = 20;
            break;
        case E_HDMITX_RES_1024x768p_60Hz:
            u16TopId = 21;
            break;
        case E_HDMITX_RES_1280x800p_60Hz:
            u16TopId = 22;
            break;
        case E_HDMITX_RES_1280x1024p_60Hz:
            u16TopId = 23;
            break;
        case E_HDMITX_RES_1366x768p_60Hz:
            u16TopId = 24;
            break;
        case E_HDMITX_RES_1440x900p_60Hz:
            u16TopId = 25;
            break;
        case E_HDMITX_RES_1680x1050p_60Hz:
            u16TopId = 26;
            break;
        case E_HDMITX_RES_1600x1200p_60Hz:
            u16TopId = 27;
            break;
        case E_HDMITX_RES_1920x1200p_60Hz:
            u16TopId = 28;
            break;
        default:
            HAL_HDMITX_ERR("%s %d, Atop id fail, video=%d, cd=%d \n", __FUNCTION__, 1224, video_idx, cd_val);
            return;
    }

    HAL_HDMITX_DBG("%s %d, Atop=%s\n", __FUNCTION__, 1232, PARSING_HAL_TOP_ID(u16TopId));

    {
        HAL_HDMITX_INFO *ptxatopinfo;
        MS_U16 i;
        MS_BOOL bWrite;

        ptxatopinfo = stHAL_HDMITX_TOP_TBL;

        for (i = 0; i < HDMITX_TOP_TBL_NUM; i++)
        {
            bWrite = bCommon ? (ptxatopinfo[i].enIPType == HAL_HDMITX_IP_COMMON ? TRUE : FALSE)
                             : (ptxatopinfo[i].enIPType == HAL_HDMITX_IP_NORMAL ? TRUE : FALSE);

            if (bWrite)
            {
                _MHal_HDMITx_DumpRegTab(ptxatopinfo[i].pData,
                                        ptxatopinfo[i].u16RegNum,
                                        ptxatopinfo[i].enIPType == HAL_HDMITX_IP_COMMON ? 1 : HDMITX_DTOP_TIMING_NUMS,
                                        ptxatopinfo[i].enIPType == HAL_HDMITX_IP_COMMON ? 0 : u16TopId);
            }
        }
    }
}

void MHal_HDMITx_SetAnalogDrvCur(MsHDMITX_ANALOG_TUNING *pInfo)
{
    if ((pInfo->u8DrvCurTap1Ch0 == 0) && (pInfo->u8DrvCurTap1Ch1 == 0) && (pInfo->u8DrvCurTap1Ch2 == 0)
        && (pInfo->u8DrvCurTap1Ch3 == 0) && (pInfo->u8DrvCurTap2Ch0 == 0) && (pInfo->u8DrvCurTap2Ch1 == 0)
        && (pInfo->u8DrvCurTap2Ch2 == 0) && (pInfo->u8DrvCurTap2Ch3 == 0) && (pInfo->u8DrvCurPdRtermCh == 0)
        && (pInfo->u8DrvCurPdLdoPreDrvCh == 0) && (pInfo->u8DrvCurPdLdoMuxCh == 0))
    {
        return;
    }

    HAL_HDMITX_DBG("%s %d, DrvCur Tap1(%x %x %x %x) Tap2(%x %x %x %x), Pd(%x %x %x)",
                   __FUNCTION__, 1273,
                   pInfo->u8DrvCurPdRtermCh,
                   pInfo->u8DrvCurTap1Ch0, pInfo->u8DrvCurTap1Ch1, pInfo->u8DrvCurTap1Ch2, pInfo->u8DrvCurTap1Ch3,
                   pInfo->u8DrvCurTap2Ch0, pInfo->u8DrvCurTap1Ch1, pInfo->u8DrvCurTap2Ch2, pInfo->u8DrvCurTap2Ch3,
                   pInfo->u8DrvCurPdRtermCh, pInfo->u8DrvCurPdLdoPreDrvCh, pInfo->u8DrvCurPdLdoMuxCh);

    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x22, 0x3F3F, ((MS_U16)pInfo->u8DrvCurTap1Ch1 << 8) | pInfo->u8DrvCurTap1Ch0);
    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x23, 0x3F3F, ((MS_U16)pInfo->u8DrvCurTap1Ch3 << 8) | pInfo->u8DrvCurTap1Ch2);
    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x24, 0x3F3F, ((MS_U16)pInfo->u8DrvCurTap2Ch1 << 8) | pInfo->u8DrvCurTap2Ch0);
    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x25, 0x3F3F, ((MS_U16)pInfo->u8DrvCurTap2Ch3 << 8) | pInfo->u8DrvCurTap2Ch2);
    MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x32, 0x0FFF,
                           ((MS_U16)pInfo->u8DrvCurPdLdoMuxCh << 8) | ((MS_U16)pInfo->u8DrvCurPdLdoPreDrvCh << 4) | pInfo->u8DrvCurPdRtermCh);
}

void MHal_HDMITx_SetVideoOutputMode(MsHDMITX_VIDEO_TIMING idx, MS_BOOL bflag, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val,
    MsHDMITX_ANALOG_TUNING *pInfo, MS_U8 ubSSCEn)
{
    MS_BOOL bIsHDMI20 = FALSE;
    MS_BOOL bIs420Fmt = FALSE;
    MS_U32 uiTMDSCLK = 0;

    HAL_HDMITX_DBG("video idx = %d, color depth = %d \r\n", idx, cd_val);

    bIs420Fmt = (gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enColorFmt == E_HDMITX_VIDEO_COLOR_YUV420) ? TRUE : FALSE;

    if (bIs420Fmt)
    {
        if ((idx == E_HDMITX_RES_3840x2160p_50Hz) || (idx == E_HDMITX_RES_3840x2160p_60Hz)
            || (idx == E_HDMITX_RES_4096x2160p_50Hz) || (idx == E_HDMITX_RES_4096x2160p_60Hz))
        {
            bIsHDMI20 = ((cd_val == E_HDMITX_VIDEO_CD_NoID) || (cd_val == E_HDMITX_VIDEO_CD_24Bits)) ? FALSE : TRUE;
        }
    }
    else
    {
        if ((idx == E_HDMITX_RES_3840x2160p_50Hz) || (idx == E_HDMITX_RES_3840x2160p_60Hz)
            || (idx == E_HDMITX_RES_4096x2160p_50Hz) || (idx == E_HDMITX_RES_4096x2160p_60Hz))
        {
            bIsHDMI20 = TRUE;
        }
        else if ((idx == E_HDMITX_RES_1280x1470p_60Hz)
                 || (idx == E_HDMITX_RES_3840x2160p_24Hz) || (idx == E_HDMITX_RES_3840x2160p_25Hz)
                 || (idx == E_HDMITX_RES_3840x2160p_30Hz) || (idx == E_HDMITX_RES_4096x2160p_24Hz)
                 || (idx == E_HDMITX_RES_4096x2160p_25Hz) || (idx == E_HDMITX_RES_4096x2160p_30Hz)
                 || (idx == E_HDMITX_RES_3840x2160p_2997Hz))
        {
            bIsHDMI20 = ((cd_val == E_HDMITX_VIDEO_CD_NoID) || (cd_val == E_HDMITX_VIDEO_CD_24Bits)) ? FALSE : TRUE;
        }
    }

    uiTMDSCLK = MHal_HDMITx_GetPixelClk_ByTiming(idx, gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enColorFmt, cd_val);
    ub148to165MHz = ((uiTMDSCLK / 1000) >= 148 && (uiTMDSCLK / 1000) <= 165) ? TRUE : FALSE;

    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x0F, 0x0004, (HDMITxVideoModeTbl[idx].v_polarity == E_HDMITX_VIDEO_POLARITY_LOW) ? 0x0004 : 0x0000);
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x0F, 0x0008, (HDMITxVideoModeTbl[idx].h_polarity == E_HDMITX_VIDEO_POLARITY_LOW) ? 0x0008 : 0x0000);

    if (bIsHDMI20)
    {
        HAL_HDMITX_DBG("%s %d, Hdmi20 not support\n", __FUNCTION__, 1367);
    }
    else
    {
        MHal_HDMITx_DumpAtopTable(idx, cd_val, bIs420Fmt, FALSE);
    }

    MHal_HDMITx_SetAnalogDrvCur(pInfo);
}

void MHal_HDMITx_Power_OnOff(MS_BOOL bEnable)
{
    if (bEnable)
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x00, 0x0001, 0x0001);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x33, 0x0001, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x34, 0x0001, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x35, 0x001F, 0x0000);
    }
    else
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x00, 0x0001, 0x0000);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x33, 0x0001, 0x0001);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x34, 0x0001, 0x0001);
        MHal_HDMITx_Mask_Write(HDMITX_ATOP_REG_BASE, 0x35, 0x001F, 0x001F);
    }
}

MS_BOOL MHal_HDMITx_RxBypass_Mode(MsHDMITX_INPUT_FREQ freq, MS_BOOL bflag)
{
    return FALSE;
}

MS_BOOL MHal_HDMITx_Disable_RxBypass(void)
{
    return FALSE;
}

void MHal_HDMITx_SetHPDGpioPin(MS_U8 u8pin)
{
    HAL_HDMITX_DBG("_gHPDGpioPin = 0x%x\r\n", u8pin);
    DrvHdmitxOsSetHpdGpinPin(u8pin);
    DrvHdmitxOsGpioRequestInput(u8pin);
}

MS_BOOL MHal_HDMITx_IsSupportDVIMode(void)
{
    return TRUE;
}

MS_BOOL MHal_HDMITx_IsSupportHDCP(void)
{
    return FALSE;
}

void MHal_HDMITx_Set_AVI_InfoFrame(MsHDMITX_PACKET_PROCESS packet_process, MsHDMITX_AVI_CONTENT_TYPE content_type, MS_U16 *data)
{
    MS_U8 u8ChkSum;
    MS_U8 *pu8Data;

    if (packet_process & E_HDMITX_STOP_PACKET)
    {
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0020, 0x0000);
    }
    else
    {
        pu8Data = (MS_U8 *)data;

        switch (content_type)
        {
            case E_HDMITX_AVI_PIXEL_FROMAT:
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x69, 0x60, pu8Data[0]);
                break;

            case E_HDMITX_AVI_ASPECT_RATIO:
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x69, 0x1F, pu8Data[0]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6A, 0x3F, pu8Data[1]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6B, 0x03, pu8Data[2]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x70, 0xFF, pu8Data[6]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x71, 0xFF, pu8Data[7]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x72, 0xFF, pu8Data[8]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x73, 0xFF, pu8Data[9]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x74, 0xFF, pu8Data[10]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x75, 0xFF, pu8Data[11]);
                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x76, 0xFF, pu8Data[12]);
                break;

            case E_HDMITX_AVI_COLORIMETRY:
                MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x6A, 0x00C0, pu8Data[0]);
                MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x6B, 0x0030, pu8Data[1]);
                break;

            default:
                break;
        }

        u8ChkSum = MHal_HDMITx_InfoFrameCheckSum(E_HDMITX_AVI_INFOFRAME);
        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x68, 0xFF, u8ChkSum);
        MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0020, 0x0020);
    }
}

void MHal_HDMITx_SetGCPParameter(stGC_PktPara stPktPara)
{
    gbGeneralPktList[E_HDMITX_GC_PACKET].PktPara.GCPktPara.enAVMute = stPktPara.enAVMute;
    gbGeneralPktList[E_HDMITX_GC_PACKET].PktPara.GCPktPara.enColorDepInfo = stPktPara.enColorDepInfo;
}

void MHal_HDMITx_SetPktAttribute(MsHDMITX_PACKET_TYPE enPktType, MS_BOOL bEnUserDef, MS_U8 u8FrmCntNum, MsHDMITX_PACKET_PROCESS enPktCtrl)
{
    if (enPktType & 0x80)
    {
        gbInfoFrmPktList[enPktType & (~0x80)].EnableUserDef = bEnUserDef;
        gbInfoFrmPktList[enPktType & (~0x80)].FrmCntNum = u8FrmCntNum;
        gbInfoFrmPktList[enPktType & (~0x80)].enPktCtrl = enPktCtrl;
    }
    else
    {
        gbGeneralPktList[enPktType].EnableUserDef = bEnUserDef;
        gbGeneralPktList[enPktType].FrmCntNum = u8FrmCntNum;
        gbGeneralPktList[enPktType].enPktCtrl = enPktCtrl;
    }
}

void MHal_HDMITx_SetAVIInfoParameter(stAVIInfo_PktPara stPktPara)
{
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enColorFmt = stPktPara.enColorFmt;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enableAFDoverWrite = stPktPara.enableAFDoverWrite;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.A0Value = stPktPara.A0Value;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enColorimetry = stPktPara.enColorimetry;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enExtColorimetry = stPktPara.enExtColorimetry;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enYCCQuantRange = stPktPara.enYCCQuantRange;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enRGBQuantRange = stPktPara.enRGBQuantRange;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enVidTiming = stPktPara.enVidTiming;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enAFDRatio = stPktPara.enAFDRatio;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enScanInfo = stPktPara.enScanInfo;
    gbInfoFrmPktList[E_HDMITX_AVI_INFOFRAME & 0x7F].PktPara.AVIInfoPktPara.enAspectRatio = stPktPara.enAspectRatio;
}

void MHal_HDMITx_SetVSInfoParameter(stVSInfo_PktPara stPktPara)
{
    gbInfoFrmPktList[E_HDMITX_VS_INFOFRAME & 0x7F].PktPara.VSInfoPktPara.en3DStruct = stPktPara.en3DStruct;
    gbInfoFrmPktList[E_HDMITX_VS_INFOFRAME & 0x7F].PktPara.VSInfoPktPara.en4k2kVIC = stPktPara.en4k2kVIC;
    gbInfoFrmPktList[E_HDMITX_VS_INFOFRAME & 0x7F].PktPara.VSInfoPktPara.enVSFmt = stPktPara.enVSFmt;
}

void MHal_HDMITx_SetAudioInfoParameter(stAUDInfo_PktPara stPktPara)
{
    gbInfoFrmPktList[E_HDMITX_AUDIO_INFOFRAME & 0x7F].PktPara.AUDInfoPktPara.enAudChCnt = stPktPara.enAudChCnt;
    gbInfoFrmPktList[E_HDMITX_AUDIO_INFOFRAME & 0x7F].PktPara.AUDInfoPktPara.enAudType = stPktPara.enAudType;
    gbInfoFrmPktList[E_HDMITX_AUDIO_INFOFRAME & 0x7F].PktPara.AUDInfoPktPara.enAudFreq = stPktPara.enAudFreq;
}

void MHal_HDMITx_SendPacket(MsHDMITX_PACKET_TYPE enPktType, MsHDMITX_PACKET_PROCESS packet_process)
{
    if (enPktType & 0x80)
    {
        MS_U8 ucInfoPktType;
        MS_U8 u8ChkSum;
        MS_U8 u8Idx;

        ucInfoPktType = enPktType & 0x7F;
        gbInfoFrmPktList[ucInfoPktType].enPktCtrl = packet_process;

        switch (enPktType)
        {
            case E_HDMITX_VS_INFOFRAME:
                if (packet_process == E_HDMITX_STOP_PACKET)
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0002, 0x0000);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1D, 0x0002, 0x0000);
                }
                else
                {
                    if (gbInfoFrmPktList[ucInfoPktType].EnableUserDef != TRUE)
                    {
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA4, 0xFF, HDMITX_VS_INFO_PKT_TYPE);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA5, 0xFF, HDMITX_VS_INFO_PKT_VER);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA9, 0xFF, 0x03);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAA, 0xFF, 0x0C);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAB, 0xFF, 0x00);
                        for (u8Idx = 3; u8Idx < HDMITX_VS_INFO_PKT_LEN; u8Idx++)
                        {
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_VsPktReg[u8Idx], 0xFF, 0x00);
                        }

                        if (gbInfoFrmPktList[ucInfoPktType].PktPara.VSInfoPktPara.enVSFmt == E_HDMITX_VIDEO_VS_3D)
                        {
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA6, 0xFF, gbInfoFrmPktList[ucInfoPktType].PktPara.VSInfoPktPara.en3DStruct >= E_HDMITX_VIDEO_3D_SidebySide_Half ? 6 : 5);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAC, 0xE0, E_HDMITX_VIDEO_VS_3D << 5);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAD, 0xFF, (gbInfoFrmPktList[ucInfoPktType].PktPara.VSInfoPktPara.en3DStruct & 0x0F) << 4);
                        }
                        else if (gbInfoFrmPktList[ucInfoPktType].PktPara.VSInfoPktPara.enVSFmt == E_HDMITX_VIDEO_VS_4k_2k)
                        {
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA6, 0xFF, 5);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAC, 0xE0, E_HDMITX_VIDEO_VS_4k_2k << 5);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAD, 0xFF, gbInfoFrmPktList[ucInfoPktType].PktPara.VSInfoPktPara.en4k2kVIC);
                        }
                        else
                        {
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA6, 0xFF, 4);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAC, 0xE0, E_HDMITX_VIDEO_VS_No_Addition << 5);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xAD, 0xFF, 0x00);
                        }
                    }
                    else
                    {
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA6, 0xFF, HDMITX_VS_INFO_PKT_LEN);
                    }

                    u8ChkSum = MHal_HDMITx_InfoFrameCheckSum(E_HDMITX_VS_INFOFRAME);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0xA8, 0xFF, u8ChkSum);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0002, 0x0002);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1D, 0x0002, 0x0002);
                }
                break;

            case E_HDMITX_AVI_INFOFRAME:
                if (packet_process == E_HDMITX_STOP_PACKET)
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0020, 0x0000);
                }
                else
                {
                    if (gbInfoFrmPktList[ucInfoPktType].EnableUserDef != TRUE)
                    {
                        MS_U16 u16PktVal;

                        u16PktVal = ((gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.A0Value == TRUE) ? 0x10 : 0x00)
                                    | (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enColorFmt << 5);
                        u16PktVal |= gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enScanInfo;
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x69, 0xFF, (MS_U8)u16PktVal);

                        u16PktVal = HDMITX_AviCmrTbl[gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming];

                        if ((gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming >= E_HDMITX_RES_720x480i)
                            && (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming <= E_HDMITX_RES_720x576p))
                        {
                            u16PktVal |= (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enAspectRatio << 4);
                        }

                        if (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enableAFDoverWrite == TRUE)
                        {
                            u16PktVal |= (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enAFDRatio & 0x0F);
                        }

                        if (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enColorimetry != E_HDMITX_COLORIMETRY_MAX)
                        {
                            u16PktVal = (u16PktVal & 0x3F) | ((gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enColorimetry << 6) & 0xC0);
                        }

                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6A, 0xFF, (MS_U8)u16PktVal);

                        u16PktVal = (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enExtColorimetry > E_HDMITX_EXT_COLORIMETRY_BT2020YCC)
                                    ? E_HDMITX_EXT_COLORIMETRY_BT2020YCC
                                    : gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enExtColorimetry;
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6B, 0x70, (MS_U8)(u16PktVal << 4));

                        if (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enColorFmt == E_HDMITX_VIDEO_COLOR_RGB444)
                        {
                            switch (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enRGBQuantRange)
                            {
                                case E_HDMITX_RGB_QUANT_LIMIT:
                                    u16PktVal = 1;
                                    break;
                                case E_HDMITX_RGB_QUANT_FULL:
                                    u16PktVal = 2;
                                    break;
                                default:
                                    u16PktVal = 0;
                                    break;
                            }

                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6B, 0x0C, (MS_U8)(u16PktVal << 2));
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6D, 0xC0, 0x00);
                        }
                        else
                        {
                            switch (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enYCCQuantRange)
                            {
                                case E_HDMITX_YCC_QUANT_LIMIT:
                                    u16PktVal = 0;
                                    break;
                                case E_HDMITX_YCC_QUANT_FULL:
                                    u16PktVal = 1;
                                    break;
                                default:
                                    u16PktVal = 3;
                                    break;
                            }

                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6B, 0x0C, 0x00);
                            MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6D, 0xC0, (MS_U8)(u16PktVal << 6));
                        }

                        u16PktVal = HDMITX_AviVicTbl[gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming];

                        if ((gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming >= E_HDMITX_RES_720x480i)
                            && (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming <= E_HDMITX_RES_720x576p)
                            && (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enAspectRatio == E_HDMITX_VIDEO_AR_16_9))
                        {
                            u16PktVal = u16PktVal + 1;
                        }
                        else if (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enAspectRatio == E_HDMITX_VIDEO_AR_21_9)
                        {
                            MS_U8 AR21_9MappingTbl[14][2] =
                            {
                                {E_HDMITX_VIC_1280x720p_24_16_9,  E_HDMITX_VIC_1280x720p_24_21_9},
                                {E_HDMITX_VIC_1280x720p_25_16_9,  E_HDMITX_VIC_1280x720p_25_21_9},
                                {E_HDMITX_VIC_1280x720p_30_16_9,  E_HDMITX_VIC_1280x720p_30_21_9},
                                {E_HDMITX_VIC_1280x720p_50_16_9,  E_HDMITX_VIC_1280x720p_50_21_9},
                                {E_HDMITX_VIC_1280x720p_60_16_9,  E_HDMITX_VIC_1280x720p_60_21_9},
                                {E_HDMITX_VIC_1280x720p_100_16_9, E_HDMITX_VIC_1280x720p_100_21_9},
                                {E_HDMITX_VIC_1280x720p_120_16_9, E_HDMITX_VIC_1280x720p_120_21_9},
                                {E_HDMITX_VIC_1920x1080p_24_16_9,  E_HDMITX_VIC_1920x1080p_24_21_9},
                                {E_HDMITX_VIC_1920x1080p_25_16_9,  E_HDMITX_VIC_1920x1080p_25_21_9},
                                {E_HDMITX_VIC_1920x1080p_30_16_9,  E_HDMITX_VIC_1920x1080p_30_21_9},
                                {E_HDMITX_VIC_1920x1080p_50_16_9,  E_HDMITX_VIC_1920x1080p_50_21_9},
                                {E_HDMITX_VIC_1920x1080p_60_16_9,  E_HDMITX_VIC_1920x1080p_60_21_9},
                                {E_HDMITX_VIC_1920x1080p_100_16_9, E_HDMITX_VIC_1920x1080p_100_21_9},
                                {E_HDMITX_VIC_1920x1080p_120_16_9, E_HDMITX_VIC_1920x1080p_120_21_9},
                            };

                            if ((u16PktVal >= E_HDMITX_VIC_3840x2160p_24_16_9) && (u16PktVal <= E_HDMITX_VIC_3840x2160p_60_16_9))
                            {
                                u16PktVal = u16PktVal + 10;
                            }
                            else if ((gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming >= E_HDMITX_RES_3840x2160p_24Hz)
                                     && (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming <= E_HDMITX_RES_3840x2160p_30Hz))
                            {
                                u16PktVal = u16PktVal + E_HDMITX_VIC_3840x2160p_24_64_27
                                            + (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming - E_HDMITX_RES_3840x2160p_24Hz);
                            }
                            else if (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming == E_HDMITX_RES_3840x2160p_2997Hz)
                            {
                                u16PktVal = u16PktVal + E_HDMITX_VIC_3840x2160p_30_64_27;
                            }
                            else if ((u16PktVal < E_HDMITX_VIC_1680x720p_24_21_9) || (u16PktVal > E_HDMITX_VIC_2560x1080p_120_21_9))
                            {
                                MS_U8 i;
                                MS_BOOL bValidVIC = FALSE;

                                for (i = 0; i < 14; i++)
                                {
                                    if (AR21_9MappingTbl[i][0] == u16PktVal)
                                    {
                                        u16PktVal = AR21_9MappingTbl[i][1];
                                        bValidVIC = TRUE;
                                        break;
                                    }
                                }

                                if (bValidVIC == FALSE)
                                {
                                    HAL_HDMITX_ERR("%s :: Invalid VIC Code for 21:9 Aspect Ratio!!!\r\n", __FUNCTION__);
                                }
                            }
                        }

                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6C, 0x7F, (MS_U8)u16PktVal);

                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x6D, 0x0F,
                                                   ((HDMITxVideoModeTbl[gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming].i_p_mode == E_HDMITX_VIDEO_INTERLACE_MODE)
                                                    && (gbInfoFrmPktList[ucInfoPktType].PktPara.AVIInfoPktPara.enVidTiming <= E_HDMITX_RES_720x576i)) ? 0x01 : 0x00);
                    }

                    u8ChkSum = MHal_HDMITx_InfoFrameCheckSum(E_HDMITX_AVI_INFOFRAME);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x68, 0xFF, u8ChkSum);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0020, 0x0020);
                }
                break;

            case E_HDMITX_SPD_INFOFRAME:
                if (packet_process == E_HDMITX_STOP_PACKET)
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0001, 0x0000);
                }
                else
                {
                    if (gbInfoFrmPktList[ucInfoPktType].EnableUserDef != TRUE)
                    {
                        MS_U8 i;

                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x80, 0xFF, HDMITX_SPD_INFO_PKT_TYPE);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x81, 0xFF, HDMITX_SPD_INFO_PKT_VER);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x82, 0xFF, HDMITX_SPD_INFO_PKT_LEN);

                        for (i = 0; i < HDMITX_SPD_INFO_PKT_LEN; i++)
                        {
                            if (i == (HDMITX_SPD_INFO_PKT_LEN - 1))
                            {
                                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_SpdPktReg[i], 0xFF, 0x01);
                            }
                            else
                            {
                                MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, HDMITX_SpdPktReg[i], 0xFF, HDMITX_SPDData[i]);
                            }
                        }
                    }

                    u8ChkSum = MHal_HDMITx_InfoFrameCheckSum(E_HDMITX_SPD_INFOFRAME);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x84, 0xFF, u8ChkSum);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0001, 0x0001);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1D, 0x0001, 0x0001);
                }
                break;

            case E_HDMITX_AUDIO_INFOFRAME:
                if (packet_process == E_HDMITX_STOP_PACKET)
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0014, 0x0000);
                }
                else
                {
                    if (gbInfoFrmPktList[ucInfoPktType].PktPara.AUDInfoPktPara.enAudChCnt == E_HDMITX_AUDIO_CH_2)
                    {
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x79, 0xFF, 0x01);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7A, 0xFF, 0x00);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7B, 0xFF, 0x00);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7C, 0xFF, 0x00);
                    }
                    else
                    {
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x79, 0xFF, 0x07);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7A, 0xFF, 0x00);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7B, 0xFF, 0x00);
                        MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7C, 0xFF, 0x1F);
                    }

                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x7D, 0x01, 0x00);

                    u8ChkSum = MHal_HDMITx_InfoFrameCheckSum(E_HDMITX_AUDIO_INFOFRAME);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x78, 0xFF, u8ChkSum);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0014, 0x0014);
                }

                if (gbInfoFrmPktList[ucInfoPktType].EnableUserDef == FALSE)
                {
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x42, 0xFF,
                                               (gbInfoFrmPktList[ucInfoPktType].PktPara.AUDInfoPktPara.enAudType == E_HDMITX_AUDIO_PCM) ? 0x00 : 0x02);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x43, 0xFF, 0x00);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x44, 0xFF, gbInfoFrmPktList[ucInfoPktType].PktPara.AUDInfoPktPara.enAudChCnt << 4);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x45, 0xFF,
                                               TxAudioFreqTbl[gbInfoFrmPktList[ucInfoPktType].PktPara.AUDInfoPktPara.enAudFreq].CH_Status3);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x46, 0xFF, 0x00);
                    MHal_HDMITx_Mask_WriteByte(HDMITX_REG_BASE, 0x47, 0xFF, 0x00);
                }
                break;

            case E_HDMITX_MPEG_INFOFRAME:
            case E_HDMITX_HDR_INFOFRAME:
                break;

            default:
                CamOsPrintf("hal_HDMITx_SendPacket():: Invalid Packet Type!!\r\n");
                break;
        }
    }
    else
    {
        gbGeneralPktList[enPktType].enPktCtrl = packet_process;

        switch (enPktType)
        {
            case E_HDMITX_NULL_PACKET:
                MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0080, (packet_process == E_HDMITX_STOP_PACKET) ? 0x0000 : 0x0080);
                break;

            case E_HDMITX_ACR_PACKET:
                MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0008, (packet_process == E_HDMITX_STOP_PACKET) ? 0x0000 : 0x0008);
                break;

            case E_HDMITX_AS_PACKET:
                MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0004, (packet_process == E_HDMITX_STOP_PACKET) ? 0x0000 : 0x0004);
                break;

            case E_HDMITX_GC_PACKET:
                if (packet_process == E_HDMITX_STOP_PACKET)
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0040, 0x0000);
                }
                else
                {
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x01, 0x4000,
                                           (gbGeneralPktList[enPktType].PktPara.GCPktPara.enAVMute == E_HDMITX_GCP_SET_AVMUTE) ? 0x4000 : 0x0000);
                    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x1B, 0x0040, 0x0040);
                }
                break;

            case E_HDMITX_ACP_PACKET:
            case E_HDMITX_ISRC1_PACKET:
            case E_HDMITX_ISRC2_PACKET:
            case E_HDMITX_DSD_PACKET:
            case E_HDMITX_HBR_PACKET:
            case E_HDMITX_GM_PACKET:
                break;

            default:
                CamOsPrintf("hal_HDMITx_SendPacket():: Invalid Packet Type!!\r\n");
                break;
        }
    }
}

void MHal_HDMITx_EnableSSC(MS_BOOL bEnable, MS_U32 uiTMDSCLK, MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLORDEPTH_VAL cd_val, MS_BOOL bIs420Fmt)
{
}

MS_U32 MHal_HDMITx_GetPixelClk_ByTiming(MsHDMITX_VIDEO_TIMING idx, MsHDMITX_VIDEO_COLOR_FORMAT color_fmt, MsHDMITX_VIDEO_COLORDEPTH_VAL color_depth)
{
    MS_U32 dwTMDSDataRate = 0;
    MS_U8 ubBitNum = 0;

    switch (color_depth)
    {
        case E_HDMITX_VIDEO_CD_30Bits:
            ubBitNum = 10;
            break;
        case E_HDMITX_VIDEO_CD_36Bits:
            ubBitNum = 12;
            break;
        case E_HDMITX_VIDEO_CD_48Bits:
            ubBitNum = 16;
            break;
        default:
            ubBitNum = 8;
            break;
    }

    dwTMDSDataRate = (HDMITxVideoModeTbl[idx].pixel_clk / 1000) * ubBitNum / 8;

    if (color_fmt == E_HDMITX_VIDEO_COLOR_YUV420)
    {
        dwTMDSDataRate = dwTMDSDataRate / 2;
    }

    return dwTMDSDataRate;
}

MS_U32 MHal_HDMITx_GetMaxPixelClk(void)
{
    return 597000;
}

MsHDMITX_VIDEO_COLOR_FORMAT MHal_HDMITx_GetAVIInfo_ColorFmt(void)
{
    MsHDMITX_VIDEO_COLOR_FORMAT enOutColorFmt;
    MS_U16 usAVI09;

    usAVI09 = MHal_HDMITx_Read(HDMITX_REG_BASE, 0x69);

    switch ((usAVI09 & 0x00E0) >> 5)
    {
        case 1:
            enOutColorFmt = E_HDMITX_VIDEO_COLOR_YUV422;
            break;
        case 2:
            enOutColorFmt = E_HDMITX_VIDEO_COLOR_YUV444;
            break;
        case 3:
            enOutColorFmt = E_HDMITX_VIDEO_COLOR_YUV420;
            break;
        default:
            enOutColorFmt = E_HDMITX_VIDEO_COLOR_RGB444;
            break;
    }

    return enOutColorFmt;
}

MsHDMITX_VIDEO_COLORDEPTH_VAL MHal_HDMITx_GetGC_ColorDepth(void)
{
    return E_HDMITX_VIDEO_CD_24Bits;
}

void MHal_HDMITx_Init_PadTop(void)
{
}

MS_U32 MHal_HDMITX_GetClkNum(void)
{
    return HAL_HDMITX_CLK_NUM;
}

MS_BOOL MHal_HDMITX_GetDefaultClkRate(MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    MS_U32 au32ClkRate[HAL_HDMITX_CLK_NUM] = {HAL_HDMITX_CLK_RATE};
    MS_BOOL bRet = TRUE;

    if ((u32Size == HAL_HDMITX_CLK_NUM) && pu32ClkRate)
    {
        memcpy(pu32ClkRate, au32ClkRate, sizeof(au32ClkRate));
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL MHal_HDMITx_GetDefaultClkMuxAttr(MS_BOOL *pbClkMuxAttr, MS_U32 u32Size)
{
    MS_BOOL abClkMuxAttr[HAL_HDMITX_CLK_NUM] = {0};
    MS_BOOL bRet = TRUE;

    if ((u32Size == HAL_HDMITX_CLK_NUM) && pbClkMuxAttr)
    {
        memcpy(pbClkMuxAttr, abClkMuxAttr, sizeof(abClkMuxAttr));
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL MHal_HDMITx_GetDefualtClkOnOff(MS_BOOL bEn, MS_BOOL *pbClkEn, MS_U32 u32Size)
{
    MS_BOOL abClkOn[HAL_HDMITX_CLK_NUM] = {1};
    MS_BOOL abClkOff[HAL_HDMITX_CLK_NUM] = {0};
    MS_BOOL bRet = TRUE;

    if ((u32Size == HAL_HDMITX_CLK_NUM) && pbClkEn)
    {
        if (bEn)
        {
            memcpy(pbClkEn, abClkOn, sizeof(abClkOn));
        }
        else
        {
            memcpy(pbClkEn, abClkOff, sizeof(abClkOff));
        }
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL MHal_HDMITx_SetClk(MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    u16 u16RegVal;
    MS_BOOL bRet = TRUE;

    if (pbEn && pu32ClkRate && (u32Size == HAL_HDMITX_CLK_NUM))
    {
        u16RegVal = pbEn[0] ? 0x0000 : 0x0100;
        MHal_HDMITx_Mask_Write(HDMITX_CLKGEN_REG_BASE, 0x48, 0x0F00, u16RegVal);
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

MS_BOOL MHal_HDMITx_GetClk(MS_BOOL *pbEn, MS_U32 *pu32ClkRate, MS_U32 u32Size)
{
    u16 u16RegVal;
    MS_BOOL bRet = TRUE;

    if (pbEn && pu32ClkRate && (u32Size == HAL_HDMITX_CLK_NUM))
    {
        u16RegVal = MHal_HDMITx_Read(HDMITX_CLKGEN_REG_BASE, 0x48);
        pbEn[0] = (u16RegVal & 0x0100) ? 0 : 1;
        pu32ClkRate[0] = ((u16RegVal & 0x0C00) == 0x0000) ? HAL_HDMITX_CLK_RATE : 0;
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

void MHal_HDMITx_SwReset(MS_BOOL bEn)
{
    MHal_HDMITx_Mask_Write(HDMITX_REG_BASE, 0x00, 0x0002, bEn ? 0x0002 : 0x0000);
}

void MHal_HDMITx_DebugEnable(MS_BOOL bEn)
{
    _bDbgHalHdmitxEn = bEn;
}
