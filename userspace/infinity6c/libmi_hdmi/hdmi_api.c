#define MI_MODULE_NAME "hdmi"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_hdmi_datatype.h"
#include "hdmi_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_HDMI_INIT              _IO('i', 0)
#define MI_HDMI_DEINIT            _IO('i', 1)
#define MI_HDMI_OPEN              _IOW('i', 2, MI_HDMI_DeviceId_e)
#define MI_HDMI_CLOSE             _IOW('i', 3, MI_HDMI_DeviceId_e)
#define MI_HDMI_SET_ATTR          _IOW('i', 4, MI_HDMI_SetAttr_t)
#define MI_HDMI_GET_ATTR          _IOWR('i', 5, MI_HDMI_GetAttr_t)
#define MI_HDMI_START             _IOW('i', 6, MI_HDMI_DeviceId_e)
#define MI_HDMI_STOP              _IOW('i', 7, MI_HDMI_DeviceId_e)
#define MI_HDMI_SET_AV_MUTE       _IOW('i', 8, MI_HDMI_SetAvMute_t)
#define MI_HDMI_FROCE_GET_EDID    _IOWR('i', 9, MI_HDMI_FroceGetEdid_t)
#define MI_HDMI_SET_INFO_FRAME    _IOW('i', 10, MI_HDMI_SetInfoFrame_t)
#define MI_HDMI_GET_INFO_FRAME    _IOWR('i', 11, MI_HDMI_GetInfoFrame_t)
#define MI_HDMI_SET_ANALOG_DRVCUR _IOW('i', 12, MI_HDMI_SetAnalogDrvCurrent_t)
#define MI_HDMI_IS_SUPPORT_TIMING _IOWR('i', 13, MI_HDMI_IsSupportTiming_t)

#define MI_HDMI_EXEC_FUNC(func, ret)                                       \
    do                                                                     \
    {                                                                      \
        ret = func;                                                        \
        if (ret != MI_SUCCESS)                                             \
        {                                                                  \
            DBG_ERR("[%s][%d]exec function failed\n", __FILE__, __LINE__); \
            return ret;                                                    \
        }                                                                  \
    } while (0)

#define MI_HDMI_PARSE_DTD(pu8Dtd, pSinkInfo, bNative)                                                 \
    do                                                                                                \
    {                                                                                                 \
        MI_HDMITX_TimingVic_e TVic = _MI_HDMI_Dtd2Vic(pu8Dtd);                                        \
        MI_HDMI_TimingType_e timing = _MI_HDMI_GetTimingMapFromVic(TVic)->eTimingType;                \
        MI_HDMI_DetailedTiming_t Dtb;                                                                 \
        DBG_INFO("\tDTD support timing:%s \n", _MI_HDMI_GetTimingMapFromVic(TVic)->pName);            \
        Dtb.u32Vic = TVic;                                                                            \
        memcpy(Dtb.au8PixelClk, pu8Dtd, 18);                                                          \
        if (TVic != E_HDMITX_TIMVIC_MAX)                                                              \
        {                                                                                             \
            if (timing != E_MI_HDMI_TIMING_MAX)                                                       \
            {                                                                                         \
                pSinkInfo->abVideoFmtSupported[timing] = TRUE;                                        \
            }                                                                                         \
            if (bNative)                                                                              \
            {                                                                                         \
                pSinkInfo->eNativeTimingType = timing;                                                \
            }                                                                                         \
        }                                                                                             \
        {                                                                                             \
            MI_U32 u32Htotal = (((Dtb.u8HActiveBlank & 0x0F) << 8) | Dtb.u8HBlank)                    \
                               + (((Dtb.u8HActiveBlank & 0xF0) << 4) | Dtb.u8HActive);                \
            MI_U32 u32Vtotal = (((Dtb.u8VActiveBlank & 0x0F) << 8) | Dtb.u8VBlank)                    \
                               + (((Dtb.u8VActiveBlank & 0xF0) << 4) | Dtb.u8VActive);                \
            DBG_INFO("\tMode \t\"%dx%d\"\n", ((Dtb.u8HActiveBlank & 0xF0) << 4) | Dtb.u8HActive,      \
                     ((Dtb.u8VActiveBlank & 0xF0) << 4) | Dtb.u8VActive);                             \
            DBG_INFO("\t# vfreq %3.3fHz, hfreq %6.3fkHz\n",                                           \
                     (double)(((Dtb.au8PixelClk[1] << 8) | Dtb.au8PixelClk[0]) * 10000)               \
                         / ((double)u32Vtotal * (double)u32Htotal),                                   \
                     (double)(((Dtb.au8PixelClk[1] << 8) | Dtb.au8PixelClk[0]) * 10000)               \
                         / (double)(u32Htotal * 1000));                                               \
            DBG_INFO("\t\t DotClock\t%f\n",                                                           \
                     (double)(((Dtb.au8PixelClk[1] << 8) | Dtb.au8PixelClk[0]) * 10000) / 1000000.0); \
            DBG_INFO("\t\t HTimings\tHActive: %u HTotal:%u\n",                                        \
                     ((Dtb.u8HActiveBlank & 0xF0) << 4) | Dtb.u8HActive, u32Htotal);                  \
            DBG_INFO("\t\t VTimings\tVActive: %u VTotal:%u\n",                                        \
                     ((Dtb.u8VActiveBlank & 0xF0) << 4) | Dtb.u8VActive, u32Vtotal);                  \
            if (Dtb.u8Flags & 0x80)                                                                   \
            {                                                                                         \
                DBG_INFO("\t\t Sync Profile\t%s\n", "\"Interlace\" ");                                \
            }                                                                                         \
            DBG_INFO("\tEndMode\n");                                                                  \
        }                                                                                             \
    } while (0)

MI_S32 MI_HDMI_GetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr);

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

typedef struct MI_HDMI_BlockZero_s
{
    MI_U8 au8Header[8];
    MI_U8 au8ManufactureId[2];
    MI_U8 au8ProductCode[2];
    MI_U8 au8SerialNumber[4];
    MI_U8 u8ManufactureWeek;
    MI_U8 u8ManufactureYear;
    MI_U8 u8Version;
    MI_U8 u8Revision;
    MI_U8 u8Input;
    MI_U8 u8MaxWidthCm;
    MI_U8 u8MaxHeightCm;
    MI_U8 u8Gamma;
    MI_U8 u8Features;
    MI_U8 u8RedGreenLow;
    MI_U8 u8BlackWhiteLow;
    MI_U8 u8RedX;
    MI_U8 u8RedY;
    MI_U8 u8GreenX;
    MI_U8 u8GreenY;
    MI_U8 u8BlueX;
    MI_U8 u8BlueY;
    MI_U8 u8WhiteX;
    MI_U8 u8WhiteY;
    MI_U8 au8EstablishTiming[3];
    MI_U8 au8StdTiming[16];
    MI_U8 au8DetailedTiming[72];
    MI_U8 u8ExtBlocks;
    MI_U8 u8CheckSum;
} MI_HDMI_BlockZero_t;

typedef struct MI_HDMI_DetailedTiming_s
{
    MI_U32 u32Vic;
    MI_U8 au8PixelClk[2];
    MI_U8 u8HActive;
    MI_U8 u8HBlank;
    MI_U8 u8HActiveBlank;
    MI_U8 u8VActive;
    MI_U8 u8VBlank;
    MI_U8 u8VActiveBlank;
    MI_U8 u8HSyncOffset;
    MI_U8 u8HSyncPulseWidth;
    MI_U8 u8VsOffsetPulseWidth;
    MI_U8 u8HsOffsetVsOffset;
    MI_U8 u8HImageSize;
    MI_U8 u8VImageSize;
    MI_U8 u8HVImageSize;
    MI_U8 u8HBorder;
    MI_U8 u8VBorder;
    MI_U8 u8Flags;
} MI_HDMI_DetailedTiming_t;

typedef struct MI_HDMI_TimingInfo_s
{
    MI_U32 u32HActive;
    MI_U32 u32VActive;
    MI_U32 u32ScanMode;
    MI_U32 u32HTotal;
    MI_U32 u32VTotal;
    MI_U32 u32VFreq;
    MI_U32 u32PixelClock;
} MI_HDMI_TimingInfo_t;

typedef struct MI_HDMI_TimingMap_s
{
    MI_S32 s32Vic;
    MI_HDMI_TimingType_e eTimingType;
    const char *pName;
    MI_HDMI_TimingInfo_t stTimingInfo;
} MI_HDMI_TimingMap_t;

typedef enum
{
    E_HDMITX_VIC_MIN,
    E_HDMITX_VIC_640x480P_60_4_3,
    E_HDMITX_VIC_720x480P_60_4_3,
    E_HDMITX_VIC_720x480P_60_16_9,
    E_HDMITX_VIC_1280x720P_60_16_9,
    E_HDMITX_VIC_1920x1080I_60_16_9,
    E_HDMITX_VIC_720x480I_60_4_3,
    E_HDMITX_VIC_720x480I_60_16_9,
    E_HDMITX_VIC_720x240P_60_4_3,
    E_HDMITX_VIC_720x240P_60_16_9,
    E_HDMITX_VIC_2880x480I_60_4_3,
    E_HDMITX_VIC_2880x480I_60_16_9,
    E_HDMITX_VIC_2880x240P_60_4_3,
    E_HDMITX_VIC_2880x240P_60_16_9,
    E_HDMITX_VIC_1440x480P_60_4_3,
    E_HDMITX_VIC_1440x480P_60_16_9,
    E_HDMITX_VIC_1920x1080P_60_16_9,
    E_HDMITX_VIC_720x576P_50_4_3,
    E_HDMITX_VIC_720x576P_50_16_9,
    E_HDMITX_VIC_1280x720P_50_16_9,
    E_HDMITX_VIC_1920x1080I_50_16_9,
    E_HDMITX_VIC_720x576I_50_4_3,
    E_HDMITX_VIC_720x576I_50_16_9,
    E_HDMITX_VIC_720x288P_50_4_3,
    E_HDMITX_VIC_720x288P_50_16_9,
    E_HDMITX_VIC_2880x576I_50_4_3,
    E_HDMITX_VIC_2880x576I_50_16_9,
    E_HDMITX_VIC_2880x288P_50_4_3,
    E_HDMITX_VIC_2880x288P_50_16_9,
    E_HDMITX_VIC_1440x576P_50_4_3,
    E_HDMITX_VIC_1440x576P_50_16_9,
    E_HDMITX_VIC_1920x1080P_50_16_9,
    E_HDMITX_VIC_1920x1080P_24_16_9,
    E_HDMITX_VIC_1920x1080P_25_16_9,
    E_HDMITX_VIC_1920x1080P_30_16_9,
    E_HDMITX_VIC_2880x480P_60_4_3,
    E_HDMITX_VIC_2880x480P_60_16_9,
    E_HDMITX_VIC_2880x576P_50_4_3,
    E_HDMITX_VIC_2880x576P_50_16_9,
    E_HDMITX_VIC_1280x720P_30_16_9 = 62,
    E_HDMITX_VIC_3840x2160P_24_16_9 = 93,
    E_HDMITX_VIC_3840x2160P_25_16_9,
    E_HDMITX_VIC_3840x2160P_30_16_9,
    E_HDMITX_VIC_3840x2160P_50_16_9,
    E_HDMITX_VIC_3840x2160P_60_16_9,
    E_HDMITX_VIC_4096x2160p_24_256_135,
    E_HDMITX_VIC_4096x2160p_25_256_135,
    E_HDMITX_VIC_4096x2160p_30_256_135,
    E_HDMITX_VIC_4096x2160p_50_256_135,
    E_HDMITX_VIC_4096x2160p_60_256_135,
    E_HDMITX_VIC_MAX,
    E_HDMITX_ESTB_800x600_60 = 0x1000,
    E_HDMITX_ESTB_800x600_56,
    E_HDMITX_ESTB_640x480_75,
    E_HDMITX_ESTB_640x480_72,
    E_HDMITX_ESTB_640x480_67,
    E_HDMITX_ESTB_640x480_60,
    E_HDMITX_ESTB_720x400_88,
    E_HDMITX_ESTB_720x400_70,
    E_HDMITX_ESTB_1280x1024_75,
    E_HDMITX_ESTB_1024x768_75,
    E_HDMITX_ESTB_1024x768_70,
    E_HDMITX_ESTB_1024x768_60,
    E_HDMITX_ESTB_1024x768_87,
    E_HDMITX_ESTB_832x624_75,
    E_HDMITX_ESTB_800x600_75,
    E_HDMITX_ESTB_800x600_70,
    E_HDMITX_ESTB_1152x870_75 = 0x1017,
    E_HDMITX_ESTB_MAX,
    E_HDMITX_VESA_800X600P60 = 0x2000,
    E_HDMITX_VESA_1024X768P60,
    E_HDMITX_VESA_1280X768P60,
    E_HDMITX_VESA_1280X800P60,
    E_HDMITX_VESA_1280X960P60,
    E_HDMITX_VESA_1280X1024P60,
    E_HDMITX_VESA_1360X768P60,
    E_HDMITX_VESA_1366X768P60,
    E_HDMITX_VESA_1400X1050P60,
    E_HDMITX_VESA_1440X900P60,
    E_HDMITX_VESA_1600X900P60,
    E_HDMITX_VESA_1600X1200P60,
    E_HDMITX_VESA_1680X1050P60,
    E_HDMITX_VESA_1920X1200P60,
    E_HDMITX_VESA_2560X1600P60,
    E_HDMITX_VESA_MAX,
    E_HDMITX_TIMVIC_MAX,
} MI_HDMITX_TimingVic_e;

static const MI_HDMI_DetailedTiming_t DtbInfoList[35] = {
    {E_HDMITX_VIC_640x480P_60_4_3, {0xd5, 0x09}, 0x80, 0xa0, 0x20, 0xe0, 0x2d, 0x10, 0x10, 0x60, 0xa2, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x18},
    {E_HDMITX_VIC_720x480I_60_4_3, {0x8c, 0x0a}, 0xa0, 0x14, 0x51, 0xf0, 0x16, 0x00, 0x26, 0x7c, 0x43, 0x00, 0x13, 0x8e, 0x21, 0x00, 0x00, 0x98},
    {E_HDMITX_VIC_720x480I_60_16_9, {0x8c, 0x0a}, 0xa0, 0x14, 0x51, 0xf0, 0x16, 0x00, 0x26, 0x7c, 0x43, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x98},
    {E_HDMITX_VIC_720x576I_50_4_3, {0x8c, 0x0a}, 0xa0, 0x20, 0x51, 0x20, 0x18, 0x10, 0x18, 0x7e, 0x23, 0x00, 0x13, 0x8e, 0x21, 0x00, 0x00, 0x98},
    {E_HDMITX_VIC_720x576I_50_16_9, {0x8c, 0x0a}, 0xa0, 0x20, 0x51, 0x20, 0x18, 0x10, 0x18, 0x7e, 0x23, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x98},
    {E_HDMITX_VIC_720x480P_60_4_3, {0x8c, 0x0a}, 0xd0, 0x8a, 0x20, 0xe0, 0x2d, 0x10, 0x10, 0x3e, 0x96, 0x00, 0x13, 0x8e, 0x21, 0x00, 0x00, 0x18},
    {E_HDMITX_VIC_720x480P_60_16_9, {0x8c, 0x0a}, 0xd0, 0x8a, 0x20, 0xe0, 0x2d, 0x10, 0x10, 0x3e, 0x96, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x18},
    {E_HDMITX_VIC_720x576P_50_4_3, {0x8c, 0x0a}, 0xd0, 0x90, 0x20, 0x40, 0x31, 0x20, 0x0c, 0x40, 0x55, 0x00, 0x13, 0x8e, 0x21, 0x00, 0x00, 0x18},
    {E_HDMITX_VIC_720x576P_50_16_9, {0x8c, 0x0a}, 0xd0, 0x90, 0x20, 0x40, 0x31, 0x20, 0x0c, 0x40, 0x55, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x18},
    {E_HDMITX_VIC_1280x720P_50_16_9, {0x01, 0x1d}, 0x00, 0xbc, 0x52, 0xd0, 0x1e, 0x20, 0xb8, 0x28, 0x55, 0x40, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_1280x720P_60_16_9, {0x01, 0x1d}, 0x00, 0x72, 0x51, 0xd0, 0x1e, 0x20, 0x6e, 0x28, 0x55, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_1920x1080I_50_16_9, {0x01, 0x1d}, 0x80, 0xd0, 0x72, 0x1c, 0x16, 0x20, 0x10, 0x2c, 0x25, 0x80, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x9e},
    {E_HDMITX_VIC_1920x1080I_60_16_9, {0x01, 0x1d}, 0x80, 0x18, 0x71, 0x1c, 0x16, 0x20, 0x58, 0x2c, 0x25, 0x00, 0xc4, 0x8e, 0x21, 0x00, 0x00, 0x9e},
    {E_HDMITX_VIC_1920x1080P_30_16_9, {0x01, 0x1d}, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c, 0x45, 0x00, 0xba, 0x88, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_1920x1080P_50_16_9, {0x02, 0x3a}, 0x80, 0xd0, 0x72, 0x38, 0x2d, 0x40, 0x10, 0x2c, 0x45, 0x80, 0xba, 0x88, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_1920x1080P_60_16_9, {0x02, 0x3a}, 0x80, 0x18, 0x71, 0x38, 0x2d, 0x40, 0x58, 0x2c, 0x45, 0x00, 0xba, 0x88, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_3840x2160P_30_16_9, {0x04, 0x74}, 0x00, 0x30, 0xf2, 0x70, 0x5a, 0x80, 0xb0, 0x58, 0x8a, 0x00, 0x55, 0x50, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_3840x2160P_60_16_9, {0x08, 0xe8}, 0x00, 0x30, 0xf2, 0x70, 0x5a, 0x80, 0xb0, 0x58, 0x8a, 0x00, 0x55, 0x50, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_4096x2160p_30_256_135, {0x04, 0x74}, 0x00, 0x30, 0x01, 0x70, 0x5a, 0x80, 0x58, 0x58, 0x8a, 0x00, 0x55, 0x50, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VIC_4096x2160p_60_256_135, {0x08, 0xe8}, 0x00, 0x30, 0x01, 0x70, 0x5a, 0x80, 0x58, 0x58, 0x8a, 0x00, 0x55, 0x50, 0x21, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_800X600P60, {0xa0, 0x0f}, 0x20, 0x00, 0x31, 0x58, 0x1c, 0x20, 0x28, 0x80, 0x14, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1024X768P60, {0x64, 0x19}, 0x00, 0x40, 0x41, 0x00, 0x26, 0x30, 0x18, 0x88, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1280X768P60, {0x0e, 0x1f}, 0x00, 0x80, 0x51, 0x00, 0x1e, 0x30, 0x40, 0x80, 0x37, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1280X800P60, {0x9e, 0x20}, 0x00, 0x90, 0x51, 0x20, 0x1f, 0x30, 0x48, 0x80, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1280X960P60, {0x30, 0x2a}, 0x00, 0x08, 0x52, 0xc0, 0x28, 0x30, 0x60, 0x70, 0x13, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1280X1024P60, {0x30, 0x2a}, 0x00, 0x98, 0x51, 0x00, 0x2a, 0x40, 0x30, 0x70, 0x13, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1360X768P60, {0x66, 0x21}, 0x50, 0xb0, 0x51, 0x00, 0x1b, 0x30, 0x40, 0x70, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1366X768P60, {0x66, 0x21}, 0x56, 0xaa, 0x51, 0x00, 0x1e, 0x30, 0x46, 0x8f, 0x33, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1400X1050P60, {0x8f, 0x2f}, 0x78, 0xd0, 0x51, 0x1a, 0x27, 0x40, 0x58, 0x90, 0x34, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1440X900P60, {0x9a, 0x29}, 0xa0, 0xd0, 0x51, 0x84, 0x22, 0x30, 0x50, 0x98, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1600X900P60, {0x30, 0x2a}, 0x40, 0xc8, 0x60, 0x84, 0x64, 0x30, 0x18, 0x50, 0x13, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1600X1200P60, {0x48, 0x3f}, 0x40, 0x30, 0x62, 0xb0, 0x32, 0x40, 0x40, 0xc0, 0x13, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1680X1050P60, {0x21, 0x39}, 0x90, 0x30, 0x62, 0x1a, 0x27, 0x40, 0x68, 0xb0, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_1920X1200P60, {0x7d, 0x4b}, 0x80, 0xa0, 0x72, 0xb0, 0x2d, 0x40, 0x88, 0xc8, 0x36, 0x00, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
    {E_HDMITX_VESA_2560X1600P60, {0x22, 0x88}, 0x00, 0xb0, 0xa3, 0x40, 0x3a, 0x60, 0xc0, 0x18, 0x36, 0x10, 0x50, 0x1d, 0x74, 0x00, 0x00, 0x1e},
};

static const MI_HDMI_TimingMap_t allTimingTable[63] = {
    {E_HDMITX_VIC_1920x1080P_24_16_9, E_MI_HDMI_TIMING_1080_24P, "1920x1080p@24", {1920, 1080, 0, 2750, 1125, 24, 74250}},
    {E_HDMITX_VIC_1920x1080P_25_16_9, E_MI_HDMI_TIMING_1080_25P, "1920x1080p@25", {1920, 1080, 0, 2640, 1125, 25, 74250}},
    {E_HDMITX_VIC_1920x1080P_30_16_9, E_MI_HDMI_TIMING_1080_30P, "1920x1080p@30", {1920, 1080, 0, 2200, 1125, 30, 74250}},
    {E_HDMITX_VIC_3840x2160P_24_16_9, E_MI_HDMI_TIMING_4K2K_24P, "3840x2160p@24", {3840, 2160, 0, 5500, 2250, 24, 297000}},
    {E_HDMITX_VIC_3840x2160P_25_16_9, E_MI_HDMI_TIMING_4K2K_25P, "3840x2160p@25", {3840, 2160, 0, 5280, 2250, 25, 297000}},
    {E_HDMITX_VIC_3840x2160P_30_16_9, E_MI_HDMI_TIMING_4K2K_30P, "3840x2160p@30", {3840, 2160, 0, 4400, 2250, 30, 297000}},
    {E_HDMITX_VIC_4096x2160p_24_256_135, E_MI_HDMI_TIMING_4096x2160_24P, "4096x2160p@24", {4096, 2160, 0, 5500, 2250, 24, 297000}},
    {E_HDMITX_VIC_4096x2160p_25_256_135, E_MI_HDMI_TIMING_4096x2160_25P, "4096x2160p@25", {4096, 2160, 0, 5280, 2250, 25, 297000}},
    {E_HDMITX_VIC_4096x2160p_30_256_135, E_MI_HDMI_TIMING_4096x2160_30P, "4096x2160p@30", {4096, 2160, 0, 4400, 2250, 30, 297000}},
    {E_HDMITX_VIC_720x576P_50_4_3, E_MI_HDMI_TIMING_576_50P, "720x576p@50 4:3", {720, 576, 0, 864, 625, 50, 27000}},
    {E_HDMITX_VIC_720x576P_50_16_9, E_MI_HDMI_TIMING_576_50P, "720x576p@50 16:9", {720, 576, 0, 864, 625, 50, 27000}},
    {E_HDMITX_VIC_1280x720P_50_16_9, E_MI_HDMI_TIMING_720_50P, "1280x720p@50", {1280, 720, 0, 1980, 750, 50, 74250}},
    {E_HDMITX_VIC_1920x1080I_50_16_9, E_MI_HDMI_TIMING_1080_50I, "1920x1080i@50", {1920, 540, 1, 2640, 562, 50, 74250}},
    {E_HDMITX_VIC_720x576I_50_4_3, E_MI_HDMI_TIMING_576_50I, "720x576i@50 4:3", {720, 288, 1, 864, 312, 50, 27000}},
    {E_HDMITX_VIC_720x576I_50_4_3, E_MI_HDMI_TIMING_576_50I, "720x576i@50 4:3", {1440, 288, 1, 1728, 312, 50, 27000}},
    {E_HDMITX_VIC_720x576I_50_16_9, E_MI_HDMI_TIMING_576_50I, "720x576i@50 16:9", {1440, 288, 1, 1728, 312, 50, 27000}},
    {E_HDMITX_VIC_1920x1080P_50_16_9, E_MI_HDMI_TIMING_1080_50P, "1920x1080p@50", {1920, 1080, 0, 2640, 1125, 50, 148500}},
    {E_HDMITX_VIC_3840x2160P_50_16_9, E_MI_HDMI_TIMING_4K2K_50P, "3840x2160p@50", {3840, 2160, 0, 5280, 2250, 50, 594000}},
    {E_HDMITX_VIC_4096x2160p_50_256_135, E_MI_HDMI_TIMING_4096x2160_50P, "4096x2160p@50", {4096, 2160, 0, 5280, 2250, 50, 594000}},
    {E_HDMITX_VIC_640x480P_60_4_3, E_MI_HDMI_TIMING_MAX, "640x480p@60", {640, 480, 0, 800, 525, 60, 25175}},
    {E_HDMITX_VIC_720x480P_60_4_3, E_MI_HDMI_TIMING_480_60P, "720x480p@60 4:3", {720, 480, 0, 858, 525, 60, 27000}},
    {E_HDMITX_VIC_720x480P_60_16_9, E_MI_HDMI_TIMING_480_60P, "720x480p@60 16:9", {720, 480, 0, 858, 525, 60, 27000}},
    {E_HDMITX_VIC_1280x720P_60_16_9, E_MI_HDMI_TIMING_720_60P, "1280x720p@60", {1280, 720, 0, 1650, 750, 60, 74250}},
    {E_HDMITX_VIC_1920x1080I_60_16_9, E_MI_HDMI_TIMING_1080_60I, "1920x1080i@60", {1920, 540, 1, 2200, 562, 60, 74250}},
    {E_HDMITX_VIC_720x480I_60_4_3, E_MI_HDMI_TIMING_480_60I, "720x480i@60 4:3", {720, 240, 1, 858, 262, 60, 27000}},
    {E_HDMITX_VIC_720x480I_60_4_3, E_MI_HDMI_TIMING_480_60I, "720x480i@60 4:3", {1440, 240, 1, 1716, 262, 60, 27000}},
    {E_HDMITX_VIC_720x480I_60_16_9, E_MI_HDMI_TIMING_480_60I, "720x480i@60 16:9", {1440, 240, 1, 1716, 262, 60, 27000}},
    {E_HDMITX_VIC_1920x1080P_60_16_9, E_MI_HDMI_TIMING_1080_60P, "1920x1080p@60", {1920, 1080, 0, 2200, 1125, 60, 148500}},
    {E_HDMITX_VIC_3840x2160P_60_16_9, E_MI_HDMI_TIMING_4K2K_60P, "3840x2160p@60", {3840, 2160, 0, 4400, 2250, 60, 594000}},
    {E_HDMITX_VIC_4096x2160p_60_256_135, E_MI_HDMI_TIMING_4096x2160_60P, "4096x2160p@60", {4096, 2160, 0, 4400, 2250, 60, 594000}},
    {E_HDMITX_ESTB_800x600_60, E_MI_HDMI_TIMING_MAX, "800x600@60 VESA", {800, 600, 0, 0, 0, 60, 0}},
    {E_HDMITX_ESTB_800x600_56, E_MI_HDMI_TIMING_MAX, "800x600@56 VESA", {800, 600, 0, 0, 0, 56, 0}},
    {E_HDMITX_ESTB_640x480_75, E_MI_HDMI_TIMING_MAX, "640x480@75 VESA", {640, 480, 0, 0, 0, 75, 0}},
    {E_HDMITX_ESTB_640x480_72, E_MI_HDMI_TIMING_MAX, "640x480@72 VESA", {640, 480, 0, 0, 0, 72, 0}},
    {E_HDMITX_ESTB_640x480_67, E_MI_HDMI_TIMING_MAX, "640x480@67 Apple, Mac II", {640, 480, 0, 0, 0, 67, 0}},
    {E_HDMITX_ESTB_640x480_60, E_MI_HDMI_TIMING_MAX, "640x480@60 IBM, VGA", {640, 480, 0, 0, 0, 60, 0}},
    {E_HDMITX_ESTB_720x400_88, E_MI_HDMI_TIMING_MAX, "720x400@88 IBM, XGA2", {720, 400, 0, 0, 0, 88, 0}},
    {E_HDMITX_ESTB_720x400_70, E_MI_HDMI_TIMING_MAX, "720x400@70 IBM, VGA", {720, 400, 0, 0, 0, 70, 0}},
    {E_HDMITX_ESTB_1280x1024_75, E_MI_HDMI_TIMING_MAX, "1280x1024@75 VESA", {1280, 1024, 0, 0, 0, 75, 0}},
    {E_HDMITX_ESTB_1024x768_75, E_MI_HDMI_TIMING_MAX, "1024x768@75 VESA", {1024, 768, 0, 0, 0, 75, 0}},
    {E_HDMITX_ESTB_1024x768_70, E_MI_HDMI_TIMING_MAX, "1024x768@70 VESA", {1024, 768, 0, 0, 0, 70, 0}},
    {E_HDMITX_ESTB_1024x768_60, E_MI_HDMI_TIMING_1024x768_60P, "1024x768@60 VESA", {1024, 768, 0, 0, 0, 60, 0}},
    {E_HDMITX_ESTB_1024x768_87, E_MI_HDMI_TIMING_MAX, "1024x768@87 IBM", {1024, 768, 0, 0, 0, 87, 0}},
    {E_HDMITX_ESTB_832x624_75, E_MI_HDMI_TIMING_MAX, "832x624@75 Apple, Mac II", {832, 624, 0, 0, 0, 75, 0}},
    {E_HDMITX_ESTB_800x600_75, E_MI_HDMI_TIMING_MAX, "800x600@75 VESA", {800, 600, 0, 0, 0, 75, 0}},
    {E_HDMITX_ESTB_800x600_70, E_MI_HDMI_TIMING_MAX, "800x600@70 VESA", {800, 600, 0, 0, 0, 70, 0}},
    {E_HDMITX_ESTB_1152x870_75, E_MI_HDMI_TIMING_MAX, "1152x870@75 Apple, Mac II", {1152, 870, 0, 0, 0, 75, 0}},
    {E_HDMITX_VESA_800X600P60, E_MI_HDMI_TIMING_MAX, "800x600p@60", {800, 600, 0, 1056, 628, 60, 40000}},
    {E_HDMITX_VESA_1024X768P60, E_MI_HDMI_TIMING_1024x768_60P, "1024x768p@60", {1024, 768, 0, 1344, 806, 60, 65000}},
    {E_HDMITX_VESA_1280X768P60, E_MI_HDMI_TIMING_MAX, "1280x768p@60", {1280, 768, 0, 1644, 798, 60, 79500}},
    {E_HDMITX_VESA_1280X800P60, E_MI_HDMI_TIMING_1280x800_60P, "1280x800p@60", {1280, 800, 0, 1680, 831, 60, 83500}},
    {E_HDMITX_VESA_1280X960P60, E_MI_HDMI_TIMING_MAX, "1280x960p@60", {1280, 960, 0, 1800, 1000, 60, 108000}},
    {E_HDMITX_VESA_1280X1024P60, E_MI_HDMI_TIMING_1280x1024_60P, "1280x1024p@60", {1280, 1024, 0, 1688, 1066, 60, 108000}},
    {E_HDMITX_VESA_1360X768P60, E_MI_HDMI_TIMING_MAX, "1360x768p@60", {1360, 768, 0, 1792, 795, 60, 85500}},
    {E_HDMITX_VESA_1366X768P60, E_MI_HDMI_TIMING_MAX, "1366x768p@60", {1366, 768, 0, 1792, 798, 60, 85588}},
    {E_HDMITX_VESA_1400X1050P60, E_MI_HDMI_TIMING_MAX, "1400x1050p@60", {1400, 1050, 0, 1864, 1089, 60, 121750}},
    {E_HDMITX_VESA_1440X900P60, E_MI_HDMI_TIMING_1440x900_60P, "1440x900p@60", {1440, 900, 0, 1904, 934, 60, 106500}},
    {E_HDMITX_VESA_1600X900P60, E_MI_HDMI_TIMING_MAX, "1600x900p@60", {1600, 900, 0, 1800, 1000, 60, 108000}},
    {E_HDMITX_VESA_1600X1200P60, E_MI_HDMI_TIMING_1600x1200_60P, "1600x1200p@60", {1600, 1200, 0, 2160, 1250, 60, 162000}},
    {E_HDMITX_VESA_1680X1050P60, E_MI_HDMI_TIMING_1680x1050_60P, "1680x1050p@60", {1680, 1050, 0, 2240, 1089, 60, 146250}},
    {E_HDMITX_VESA_1920X1200P60, E_MI_HDMI_TIMING_MAX, "1920x1200p@60", {1920, 1200, 0, 2592, 1245, 60, 193250}},
    {E_HDMITX_VESA_2560X1600P60, E_MI_HDMI_TIMING_MAX, "2560x1600p@60", {2560, 1600, 0, 3504, 1658, 60, 348500}},
    {E_HDMITX_TIMVIC_MAX, E_MI_HDMI_TIMING_MAX, "none", {0, 0, 0, 0, 0, 0, 0}},
};

static CamOsThread _HdmiTid;
static MI_BOOL _bThreadRunning = FALSE;
static MI_HDMI_EventCallBack _gEventCallback = NULL;

static void *mi_hdmi_process(void *args)
{
    MI_S32 s32RetVal = MI_SUCCESS;
    MI_BOOL bLastStatus, bCurStatus;
    MI_HDMI_Attr_t stAttr;
    MI_HDMI_EventType_e eEventType;

    memset(&stAttr, 0, sizeof(MI_HDMI_Attr_t));
    MI_HDMI_GetAttr(E_MI_HDMI_ID_0, &stAttr);
    bLastStatus = stAttr.bConnect;

    while (_bThreadRunning)
    {
        memset(&stAttr, 0, sizeof(MI_HDMI_Attr_t));
        s32RetVal = MI_HDMI_GetAttr(E_MI_HDMI_ID_0, &stAttr);
        if (s32RetVal == MI_SUCCESS)
        {
            bCurStatus = stAttr.bConnect;
            if (bCurStatus != bLastStatus)
            {
                if (bCurStatus == TRUE)
                {
                    eEventType = E_MI_HDMI_EVENT_HOTPLUG;
                }
                else
                {
                    eEventType = E_MI_HDMI_EVENT_NO_PLUG;
                }
                bLastStatus = bCurStatus;
                if (_gEventCallback != NULL)
                {
                    _gEventCallback(E_MI_HDMI_ID_0, eEventType, NULL, args);
                }
            }
        }
        CamOsMsSleep(500);
    }

    return NULL;
}

static inline MI_S32 _MI_HDMI_CheckHeader(MI_U8 *pu8Data)
{
    MI_U32 u32u32Index = 0;
    const MI_U8 au8BlockZeroHeader[8] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};

    for (u32u32Index = 0; u32u32Index < sizeof(au8BlockZeroHeader); u32u32Index++)
    {
        if (pu8Data[u32u32Index] != au8BlockZeroHeader[u32u32Index])
        {
            DBG_ERR("Index:%d, 0x%02x\n", u32u32Index, pu8Data[u32u32Index]);
            return MI_ERR_HDMI_EDID_HEADER_ERR;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseVendorInfo(MI_HDMI_BlockZero_t *pstData, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_U16 u16u32Index, u16Data;

    u16Data = (pstData->au8ManufactureId[0] << 8) | pstData->au8ManufactureId[1];

    for (u16u32Index = 0; u16u32Index < 3; u16u32Index++)
    {
        pSinkInfo->au8IdManufactureName[2 - u16u32Index] = (u16Data >> (u16u32Index * 5)) & 0x1F;
        if ((pSinkInfo->au8IdManufactureName[2 - u16u32Index] > 0)
            && (pSinkInfo->au8IdManufactureName[2 - u16u32Index] <= 26))
        {
            pSinkInfo->au8IdManufactureName[2 - u16u32Index] += 'A' - 1;
        }
        else
        {
            DBG_INFO("Can't parse manufacture name\n");
            return MI_ERR_HDMI_EDID_DATA_ERR;
        }
    }

    pSinkInfo->u32IdProductCode = (pstData->au8ProductCode[1] << 8) | pstData->au8ProductCode[0];
    pSinkInfo->u32IdSerialNumber = (pstData->au8SerialNumber[3] << 24) | (pstData->au8SerialNumber[2] << 16)
                                   | (pstData->au8SerialNumber[1] << 8) | pstData->au8SerialNumber[0];
    pSinkInfo->u32WeekOfManufacture = pstData->u8ManufactureWeek;
    pSinkInfo->u32YearOfManufacture = pstData->u8ManufactureYear + 1990;

    DBG_INFO("Edid info manufacture name: %s\n", pSinkInfo->au8IdManufactureName);
    DBG_INFO("Edid info code: %x\n", pSinkInfo->u32IdProductCode);
    DBG_INFO("Edid info serial: %d\n", pSinkInfo->u32IdSerialNumber);
    DBG_INFO("Edid info year:%d ,week:%d\n", pSinkInfo->u32WeekOfManufacture, pSinkInfo->u32YearOfManufacture);

    return MI_SUCCESS;
}

static inline const MI_HDMI_TimingMap_t *_MI_HDMI_GetTimingMapFromTiming(MI_HDMI_TimingType_e eTimingType)
{
    MI_U32 u32u32Index = 0, U32TableSize = sizeof(allTimingTable) / sizeof(allTimingTable[0]);

    for (u32u32Index = 0; u32u32Index < U32TableSize; u32u32Index++)
    {
        if (allTimingTable[u32u32Index].eTimingType == eTimingType)
        {
            return &allTimingTable[u32u32Index];
        }
    }

    return &allTimingTable[U32TableSize - 1];
}

static inline const MI_HDMI_TimingMap_t *_MI_HDMI_GetTimingMapFromVic(MI_HDMITX_TimingVic_e eTimingVic)
{
    MI_U32 u32u32Index = 0, U32TableSize = sizeof(allTimingTable) / sizeof(allTimingTable[0]);

    for (u32u32Index = 0; u32u32Index < U32TableSize; u32u32Index++)
    {
        if (allTimingTable[u32u32Index].s32Vic == eTimingVic)
        {
            return &allTimingTable[u32u32Index];
        }
    }

    return &allTimingTable[U32TableSize - 1];
}

static inline MI_S32 _MI_HDMI_SetSinkInfoBySupportVicArray(MI_BOOL *pbTimmingSupport, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_U32 u32u32Index = 0;

    for (u32u32Index = 0; u32u32Index < E_HDMITX_TIMVIC_MAX; u32u32Index++)
    {
        if (pbTimmingSupport[u32u32Index])
        {
            MI_HDMI_TimingType_e timing = _MI_HDMI_GetTimingMapFromVic(u32u32Index)->eTimingType;
            if (timing != E_MI_HDMI_TIMING_MAX)
            {
                pSinkInfo->abVideoFmtSupported[timing] = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseEstablishTiming(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_BOOL bTimmingSupport[E_HDMITX_TIMVIC_MAX] = {0};
    MI_U32 index = 0, u32Bit = 0, u32Offset = 0;

    DBG_INFO("Established Timings\n");
    DBG_INFO("\tEstablished Timings I\n");

    for (index = 0; index < 24; index++)
    {
        u32Offset = index / 8;
        u32Bit = index % 8;
        if ((pu8Data[u32Offset] >> u32Bit) & 0x01)
        {
            DBG_INFO("\t\t %s \n", _MI_HDMI_GetTimingMapFromVic(E_HDMITX_ESTB_800x600_60 + index)->pName);
            bTimmingSupport[E_HDMITX_ESTB_800x600_60 + index] = TRUE;
        }
    }

    _MI_HDMI_SetSinkInfoBySupportVicArray(bTimmingSupport, pSinkInfo);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseStdTiming(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_S32 i = 0, j = 0;

    for (i = 0; i < 8; i++)
    {
        DBG_INFO("\tStandard Timing %d\n", i + 1);
        if ((pu8Data[i * 2] == 0x01) && (pu8Data[i * 2 + 1] == 0x01))
        {
            DBG_INFO("\t\t Unused\n");
        }
        else
        {
            MI_U32 HActive = (pu8Data[i * 2] + 31) * 8;
            MI_U32 VActive = 0;
            MI_U8 u8Rate = 0;

            DBG_INFO("\t\t Horizontal active pixels: %d\n", HActive);

            switch (pu8Data[i * 2 + 1] >> 6)
            {
                case 0x00: DBG_INFO("\t\t Image Aspect ratio: 16:10\n"); VActive = HActive * 10 / 16; break;
                case 0x01: DBG_INFO("\t\t Image Aspect ratio: 4:3\n"); VActive = HActive * 3 / 4; break;
                case 0x02: DBG_INFO("\t\t Image Aspect ratio: 5:4\n"); VActive = HActive * 4 / 5; break;
                case 0x03: DBG_INFO("\t\t Image Aspect ratio: 16:9\n"); VActive = HActive * 9 / 16; break;
            }

            u8Rate = (pu8Data[i * 2 + 1] & 0x3F) + 60;
            DBG_INFO("\t\t Refresh Rate: %d Hz\n", u8Rate);

            if (u8Rate == 60)
            {
                for (j = 0; j < sizeof(allTimingTable) / sizeof(allTimingTable[0]); j++)
                {
                    if ((allTimingTable[j].stTimingInfo.u32HActive == HActive)
                        && (allTimingTable[j].stTimingInfo.u32VActive == VActive)
                        && (allTimingTable[j].stTimingInfo.u32VFreq == 60))
                    {
                        MI_HDMI_TimingType_e timing = _MI_HDMI_GetTimingMapFromVic(allTimingTable[j].s32Vic)->eTimingType;
                        if (timing != E_MI_HDMI_TIMING_MAX)
                        {
                            pSinkInfo->abVideoFmtSupported[timing] = TRUE;
                        }
                        break;
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_HDMITX_TimingVic_e _MI_HDMI_Dtd2Vic(MI_U8 *pu8Data)
{
    MI_S32 i = 0, j = 0;
    MI_S32 s32Vic = E_HDMITX_TIMVIC_MAX;
    MI_U8 u8Valid = 0;

    for (i = 0; i < sizeof(DtbInfoList) / sizeof(DtbInfoList[0]); i++)
    {
        u8Valid = 0;
        MI_U8 *DtbInfo = (MI_U8 *)DtbInfoList[i].au8PixelClk;

        if ((pu8Data[0] == DtbInfo[0]) && (pu8Data[1] == DtbInfo[1]))
        {
            for (j = 2; j < 12; j++)
            {
                if (pu8Data[j] == DtbInfo[j])
                {
                    u8Valid++;
                }
            }

            if (u8Valid == 10)
            {
                s32Vic = DtbInfoList[i].u32Vic;
                break;
            }
        }
    }

    return s32Vic;
}

static inline MI_S32 _MI_HDMI_ParseBlock0DtdTiming(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_U8 *pu8Block = NULL;
    MI_U32 u32Index = 0, j = 0;
    MI_U8 u8DisplayDescriptorFlag[2] = {0x00, 0x00};
    MI_S32 s32DetailTimingBlockType = 0;
    MI_U8 u8ProductName[13] = {0};

    for (u32Index = 0; u32Index < 4; u32Index++)
    {
        pu8Block = pu8Data + u32Index * 18;

        if (memcmp(pu8Block, u8DisplayDescriptorFlag, sizeof(u8DisplayDescriptorFlag)) == 0)
        {
            if (pu8Block[2] != 0x00)
            {
                s32DetailTimingBlockType = -1;
            }
            else
            {
                s32DetailTimingBlockType = pu8Block[3];
            }
        }
        else
        {
            s32DetailTimingBlockType = 0;
        }

        DBG_INFO("Block0 Detailed Timing Descriptor %d\n", u32Index + 1);
        switch (s32DetailTimingBlockType)
        {
            case 0x00:
                if (u32Index == 0)
                {
                    MI_HDMI_PARSE_DTD(pu8Block, pSinkInfo, TRUE);
                }
                else
                {
                    MI_HDMI_PARSE_DTD(pu8Block, pSinkInfo, FALSE);
                }
                break;
            case 0xFC:
                for (j = 0; j < sizeof(u8ProductName); j++)
                {
                    u8ProductName[j] = pu8Block[5 + j];
                    if (u8ProductName[j] == 0x0A)
                    {
                        u8ProductName[j] = '\0';
                        break;
                    }
                }
                DBG_INFO("\tMonitor name: %s\n", u8ProductName);
                break;
            case 0xFD:
                DBG_INFO("\tMin. Vertical rate (Hz): %d\n", pu8Block[5]);
                DBG_INFO("\tMax. Vertical rate (Hz): %d\n", pu8Block[6]);
                DBG_INFO("\tMin. Horizontal rate (KHz): %d\n", pu8Block[7]);
                DBG_INFO("\tMax. Horizontal rate (KHz): %d\n", pu8Block[8]);
                DBG_INFO("\tMax. Supported Pixel Clock rate (KHz): %d\n", pu8Block[9] * 10);
                if (pu8Block[10] == 0x00)
                {
                    DBG_INFO("\tDefault GTF supported\n");
                }
                else if (pu8Block[10] == 0x02)
                {
                    DBG_INFO("\tSecondary GTF supported\n");
                }
                break;
            case 0xFF:
                DBG_INFO("\tProduct Serial Number: ");
                for (int k = 5; k < 18; k++)
                {
                    DBG_INFO("%c", pu8Block[k]);
                    if (pu8Block[k] == 0x0A)
                    {
                        break;
                    }
                }
                break;
            default:
                break;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseYcbcrSupport(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    pSinkInfo->bSupportYCbCr422 = (pu8Data[0] & 0x10) >> 4;
    pSinkInfo->bSupportYCbCr444 = (pu8Data[0] & 0x20) >> 5;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseAudioDataBlock(MI_U8 *pu8Data, MI_U8 u8Len, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_U16 u8Length = u8Len, u8Offset = 0;
    MI_U16 i = 0;
    MI_U32 u32Channels = 0;

    for (i = 0; i + 2 < u8Length; i += 3)
    {
        u8Offset = i;
        switch ((pu8Data[u8Offset] & 0x78) >> 3)
        {
            case 1:
                u32Channels = (pu8Data[u8Offset] & 0x07) + 1;
                if (u32Channels > pSinkInfo->u32MaxPcmChannels)
                {
                    pSinkInfo->u32MaxPcmChannels = u32Channels;
                }
                pSinkInfo->abAudioFmtSupported[0] = TRUE;
                DBG_INFO("0 output E_MI_HDMI_AUDIO_CODING_PCM");
                break;
            case 2:
                pSinkInfo->abAudioFmtSupported[1] = TRUE;
                DBG_INFO("1 output E_MI_HDMI_AUDIO_CODING_AC3");
                break;
            case 3:
                pSinkInfo->abAudioFmtSupported[2] = TRUE;
                DBG_INFO("2 output E_MI_HDMI_AUDIO_CODING_MPEG1");
                break;
            case 4:
                pSinkInfo->abAudioFmtSupported[3] = TRUE;
                DBG_INFO("3 output E_MI_HDMI_AUDIO_CODING_MP3");
                break;
            case 5:
                pSinkInfo->abAudioFmtSupported[4] = TRUE;
                DBG_INFO("4 output E_MI_HDMI_AUDIO_CODING_MPEG2");
                break;
            case 6:
                pSinkInfo->abAudioFmtSupported[5] = TRUE;
                DBG_INFO("5 output E_MI_HDMI_AUDIO_CODING_AAC");
                break;
            case 7:
                pSinkInfo->abAudioFmtSupported[6] = TRUE;
                DBG_INFO("6 output E_MI_HDMI_AUDIO_CODING_DTS");
                break;
            default:
                DBG_INFO("resvered block tag code define");
                break;
        }

        if (pu8Data[u8Offset + 1] & 0x01)
        {
            pSinkInfo->au32AudioSampleRateSupported[1] = 32000;
        }
        if (pu8Data[u8Offset + 1] & 0x02)
        {
            pSinkInfo->au32AudioSampleRateSupported[2] = 44100;
        }
        if (pu8Data[u8Offset + 1] & 0x04)
        {
            pSinkInfo->au32AudioSampleRateSupported[3] = 48000;
        }
        if (pu8Data[u8Offset + 1] & 0x08)
        {
            pSinkInfo->au32AudioSampleRateSupported[4] = 88200;
        }
        if (pu8Data[u8Offset + 1] & 0x10)
        {
            pSinkInfo->au32AudioSampleRateSupported[5] = 96000;
        }
        if (pu8Data[u8Offset + 1] & 0x20)
        {
            pSinkInfo->au32AudioSampleRateSupported[6] = 176400;
        }
        if (pu8Data[u8Offset + 1] & 0x40)
        {
            pSinkInfo->au32AudioSampleRateSupported[7] = 192000;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseVideoDataBlock(MI_U8 *pu8Data, MI_U8 u8Offset, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    MI_S32 s32Index = 0;
    unsigned char u8Len = pu8Data[u8Offset] & 0x1F;
    unsigned char u8TmpVic = 0;

    DBG_INFO(" Video Data Block\n");
    for (s32Index = 0; s32Index < u8Len; s32Index++)
    {
        u8TmpVic = pu8Data[u8Offset + 1 + s32Index] & 0x7F;
        if ((u8TmpVic < 1) || (u8TmpVic > 64))
        {
            u8TmpVic = pu8Data[u8Offset + 1 + s32Index];
        }

        DBG_INFO("\t\t %s \n", _MI_HDMI_GetTimingMapFromVic(u8TmpVic)->pName);
        if (_MI_HDMI_GetTimingMapFromVic(u8TmpVic)->eTimingType != E_MI_HDMI_TIMING_MAX)
        {
            pSinkInfo->abVideoFmtSupported[_MI_HDMI_GetTimingMapFromVic(u8TmpVic)->eTimingType] = TRUE;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseVendorSpecDataBlock(MI_U8 *pu8Data, MI_U8 u8Len, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    pSinkInfo->au8IeeRegId[0] = pu8Data[0];
    pSinkInfo->au8IeeRegId[1] = pu8Data[1];
    pSinkInfo->au8IeeRegId[2] = pu8Data[2];
    if ((pu8Data[0] == 0x03) && (pu8Data[1] == 0x0C) && (pu8Data[2] == 0x00))
    {
        DBG_INFO("This is HDMI Device\n");
        pSinkInfo->bSupportHdmi = TRUE;
    }
    else
    {
        pSinkInfo->bSupportHdmi = FALSE;
        DBG_INFO("This is DVI Device, we don't parse it\n");
        return MI_SUCCESS;
    }

    if (u8Len < 4)
    {
        DBG_INFO("len:%d\n", u8Len);
        return MI_SUCCESS;
    }
    pSinkInfo->u8PhyAddr_A = (pu8Data[3] & 0xF0) >> 4;
    pSinkInfo->u8PhyAddr_B = pu8Data[3] & 0x0F;
    pSinkInfo->u8PhyAddr_C = (pu8Data[4] & 0xF0) >> 4;
    pSinkInfo->u8PhyAddr_D = pu8Data[4] & 0x0F;

    if (u8Len < 6)
    {
        DBG_INFO("len:%d\n", u8Len);
        return MI_SUCCESS;
    }
    pSinkInfo->bSupportDviDual = pu8Data[5] & 0x01;
    pSinkInfo->bSupportAi = (pu8Data[5] & 0x80) >> 7;
    pSinkInfo->bSupportDeepColorYcbcr444 = (pu8Data[5] & 0x08) >> 3;
    pSinkInfo->bSupportDeepColor30Bit = (pu8Data[5] & 0x10) >> 4;
    pSinkInfo->bSupportDeepColor36Bit = (pu8Data[5] & 0x20) >> 5;
    pSinkInfo->bSupportDeepColor48Bit = (pu8Data[5] & 0x40) >> 6;

    if (u8Len == 6)
    {
        DBG_INFO("len:%d\n", u8Len);
        return MI_SUCCESS;
    }
    pSinkInfo->u8MaxTmdsClock = pu8Data[6] * 5;

    if (u8Len == 7)
    {
        DBG_INFO("len:%d\n", u8Len);
        return MI_SUCCESS;
    }
    DBG_INFO("support 3d:%d\n", (pu8Data[7] >> 5) & 0x01);
    DBG_INFO("CNC:%d\n", pu8Data[7] & 0x0F);
    pSinkInfo->bLatencyFieldsPresent = (pu8Data[7] & 0x80) >> 7;
    pSinkInfo->bILatencyFieldsPresent = (pu8Data[7] & 0x40) >> 6;
    pSinkInfo->bHdmiVideoPresent = (pu8Data[7] & 0x20) >> 5;

    if (u8Len == 8)
    {
        DBG_INFO("len:%d\n", u8Len);
        return MI_SUCCESS;
    }
    pSinkInfo->u8VideoLatency = pu8Data[8];
    pSinkInfo->u8AudioLatency = pu8Data[9];
    pSinkInfo->u8InterlacedVideoLatency = pu8Data[10];
    pSinkInfo->u8InterlacedVideoLatency = pu8Data[11];

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseSpeakerDataBlock(MI_U8 *pu8Data, MI_U8 u8Len, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    DBG_INFO("Speaker Data[0]:0x%x Data[0]:0x%x\n", pu8Data[0], pu8Data[1]);
    if ((pu8Data[0] != 0) || (pu8Data[1] != 0))
    {
        pSinkInfo->u8Speaker = TRUE;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseExtDataBlock(MI_U8 *pu8Data, MI_U8 u8Len, MI_HDMI_SinkInfo_t *pSinkInfo)
{
    switch (pu8Data[0])
    {
        case 0x00:
            DBG_INFO("Video Capability Data Block\n");
            break;
        case 0x01:
            DBG_INFO("vendor specific data block\n");
            break;
        case 0x02:
            DBG_INFO("reserved vesa display device\n");
            break;
        case 0x03:
            DBG_INFO("reserved vesa video data block\n");
            break;
        case 0x04:
            DBG_INFO("reserved hdmi video data block\n");
            break;
        case 0x05:
            if (pu8Data[1] & 0x01)
            {
                pSinkInfo->bSupportxvYcc601 = TRUE;
            }
            if (pu8Data[1] & 0x02)
            {
                pSinkInfo->bSupportxvYcc709 = TRUE;
            }
            DBG_INFO("Colorimetry:0x%02x\n", pu8Data[1]);
            break;
        case 0x10:
            DBG_INFO("CEA miscellanenous audio data fileds\n");
            break;
        case 0x11:
            DBG_INFO("vendor specific audio data block\n");
            break;
        case 0x12:
            DBG_INFO("reserved hdmi audio data block\n");
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ParseEdidBlock0(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pstSinkInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Sum = 0;
    MI_U8 u8CheckSum = 0, i = 0;
    MI_HDMI_BlockZero_t *pstBlockZero = (MI_HDMI_BlockZero_t *)pu8Data;

    DBG_INFO("Start Parse EDID Block0\n");
    s32Ret = _MI_HDMI_CheckHeader(pu8Data);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstSinkInfo->u8Version = pstBlockZero->u8Version;
    pstSinkInfo->u8Revision = pstBlockZero->u8Revision;
    pstSinkInfo->u8EdidExternBlockNum = (pstBlockZero->u8ExtBlocks > 3) ? 3 : pstBlockZero->u8ExtBlocks;
    DBG_INFO("EDID Struct Version: %d , Revision: %d , ExtBlockNum: %d\n", pstSinkInfo->u8Version,
             pstSinkInfo->u8Revision, pstSinkInfo->u8EdidExternBlockNum);

    MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseVendorInfo(pstBlockZero, pstSinkInfo), s32Ret);
    MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseEstablishTiming(pstBlockZero->au8EstablishTiming, pstSinkInfo), s32Ret);
    MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseStdTiming(pstBlockZero->au8StdTiming, pstSinkInfo), s32Ret);
    MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseBlock0DtdTiming(pstBlockZero->au8DetailedTiming, pstSinkInfo), s32Ret);

    for (i = 0; i < 127; i++)
    {
        u16Sum += pu8Data[i];
    }
    u8CheckSum = 0x100 - (u16Sum & 0xFF);
    DBG_INFO("Checksum: EDID Block0 checksum: %X\n", u8CheckSum);

    return s32Ret;
}

static inline MI_S32 _MI_HDMI_ParseEdidBlock1(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pstSinkInfo)
{
    MI_U8 u8DtdOffset = 0, u8Len = 0, u8Tmp = 0;
    MI_U16 u8Length = 0, u8Offset = 0;
    MI_S32 u32Index = 0;

    DBG_INFO("Start Parse EDID Block1\n");
    if (pu8Data[128] != 0x02)
    {
        DBG_ERR("Extern block version err!\n");
        return MI_ERR_HDMI_EDID_DATA_ERR;
    }

    if (pu8Data[129] < 3)
    {
        DBG_ERR("Extern block version err!\n");
        return MI_ERR_HDMI_EDID_DATA_ERR;
    }

    u8DtdOffset = pu8Data[130];
    if (u8DtdOffset == 0)
    {
        DBG_ERR("No detailed timing data!\n");
        return MI_ERR_HDMI_EDID_DATA_ERR;
    }

    _MI_HDMI_ParseYcbcrSupport(&pu8Data[131], pstSinkInfo);
    if (u8DtdOffset <= 4)
    {
        DBG_ERR("No reserved provided! len:%d\n", u8DtdOffset);
        return MI_ERR_HDMI_EDID_DATA_ERR;
    }

    if (u8DtdOffset > 127)
    {
        u8DtdOffset = 127;
    }

    u8Offset = 128 + 4;
    u8Length = 128 + u8DtdOffset;

    while (u8Offset < u8Length)
    {
        u8Tmp = pu8Data[u8Offset];
        u8Len = u8Tmp & 0x1F;
        DBG_INFO("TAG:0x%x\n", u8Tmp);
        switch (u8Tmp >> 5)
        {
            case 1:
                _MI_HDMI_ParseAudioDataBlock(&pu8Data[u8Offset + 1], u8Len, pstSinkInfo);
                break;
            case 2:
                _MI_HDMI_ParseVideoDataBlock(pu8Data, u8Offset, pstSinkInfo);
                break;
            case 3:
                _MI_HDMI_ParseVendorSpecDataBlock(&pu8Data[u8Offset + 1], u8Len, pstSinkInfo);
                break;
            case 4:
                _MI_HDMI_ParseSpeakerDataBlock(&pu8Data[u8Offset + 1], u8Len, pstSinkInfo);
                break;
            case 5:
                DBG_INFO("VESA_DTC parase\n");
                break;
            case 7:
                _MI_HDMI_ParseExtDataBlock(&pu8Data[u8Offset + 1], u8Len, pstSinkInfo);
                break;
            default:
                DBG_INFO("resvered block tag code define");
                break;
        }
        u8Offset += u8Len + 1;
    }

    u8Tmp = 127 - u8DtdOffset;
    u8Len = u8Tmp / 18;
    for (u32Index = 0; u32Index < u8Len; u32Index++)
    {
        MI_U8 *pu8DtD = &pu8Data[u8Length + u32Index * 18];
        DBG_INFO("Block1 Detailed Timing Descriptor %d\n", u32Index + 1);
        MI_HDMI_PARSE_DTD(pu8DtD, pstSinkInfo, FALSE);
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_HDMI_ScreenSupportTimming(MI_HDMI_SinkInfo_t *pstSinkInfo)
{
    MI_S32 s32Ret = MI_SUCCESS, s32Index = 0;
    MI_HDMI_IsSupportTiming_t stTiming = {0};

    for (s32Index = -1; s32Index < E_MI_HDMI_TIMING_MAX; s32Index++)
    {
        if (s32Index == -1)
        {
            stTiming.eTiming = pstSinkInfo->eNativeTimingType;
        }
        else if (pstSinkInfo->abVideoFmtSupported[s32Index])
        {
            stTiming.eTiming = s32Index;
        }

        s32Ret = MI_SYSCALL(0, MI_HDMI_IS_SUPPORT_TIMING, &stTiming);
        if ((s32Ret == MI_SUCCESS) && (stTiming.bSupport == FALSE))
        {
            if (s32Index == -1)
            {
                pstSinkInfo->eNativeTimingType = E_MI_HDMI_TIMING_MAX;
            }
            else
            {
                pstSinkInfo->abVideoFmtSupported[s32Index] = FALSE;
            }
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_HDMI_PraseEdid(MI_U8 *pu8Data, MI_HDMI_SinkInfo_t *pstSinkInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32Index = 0;

    MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseEdidBlock0(pu8Data, pstSinkInfo), s32Ret);
    if (pstSinkInfo->u8EdidExternBlockNum)
    {
        MI_HDMI_EXEC_FUNC(_MI_HDMI_ParseEdidBlock1(pu8Data, pstSinkInfo), s32Ret);
    }
    MI_HDMI_EXEC_FUNC(_MI_HDMI_ScreenSupportTimming(pstSinkInfo), s32Ret);
    DBG_INFO("Platform Support Timing: \n");
    DBG_INFO("\t NAtive Timing: %s \n", _MI_HDMI_GetTimingMapFromTiming(pstSinkInfo->eNativeTimingType)->pName);
    for (s32Index = 0; s32Index < E_MI_HDMI_TIMING_MAX; s32Index++)
    {
        if (pstSinkInfo->abVideoFmtSupported[s32Index])
        {
            DBG_INFO("\t Timing: %s \n", _MI_HDMI_GetTimingMapFromTiming(s32Index)->pName);
        }
    }

    return s32Ret;
}

MI_S32 MI_HDMI_Init(MI_HDMI_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamOsThreadAttrb_t tAttr = {0};

    if (pstInitParam == NULL)
    {
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    s32Ret = MI_SYSCALL_VOID(MI_HDMI_INIT);
    if (s32Ret == MI_SUCCESS)
    {
        if (_bThreadRunning)
        {
            DBG_INFO("Thread alrady running...\n");
        }
        else
        {
            if (pstInitParam->pfnHdmiEventCallback != NULL)
            {
                _gEventCallback = pstInitParam->pfnHdmiEventCallback;
            }
            tAttr.nPriority = 50;
            tAttr.szName = "mi_hdmi_process";
            _bThreadRunning = TRUE;
            if (CamOsThreadCreate(&_HdmiTid, &tAttr, mi_hdmi_process, pstInitParam->pCallBackArgs) != CAM_OS_OK)
            {
                _bThreadRunning = FALSE;
                _HdmiTid = NULL;
                MI_SYSCALL_VOID(MI_HDMI_DEINIT);
                return MI_ERR_HDMI_DRV_FAILED;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_HDMI_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _bThreadRunning = FALSE;
    CamOsThreadJoin(_HdmiTid);
    _HdmiTid = NULL;
    _gEventCallback = NULL;
    s32Ret = MI_SYSCALL_VOID(MI_HDMI_DEINIT);

    return s32Ret;
}

MI_S32 MI_HDMI_Open(MI_HDMI_DeviceId_e eHdmi)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_HDMI_OPEN, &eHdmi);

    return s32Ret;
}

MI_S32 MI_HDMI_Close(MI_HDMI_DeviceId_e eHdmi)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_HDMI_CLOSE, &eHdmi);

    return s32Ret;
}

MI_S32 MI_HDMI_SetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_SetAttr_t stSetAttr;

    if (pstAttr == NULL)
    {
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stSetAttr.eHdmi = eHdmi;
    memcpy(&stSetAttr.stAttr, pstAttr, sizeof(stSetAttr.stAttr));
    s32Ret = MI_SYSCALL(0, MI_HDMI_SET_ATTR, &stSetAttr);

    return s32Ret;
}

MI_S32 MI_HDMI_GetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_GetAttr_t stGetAttr;

    if (pstAttr == NULL)
    {
        DBG_ERR("[%s][%d]MI_HDMI_GetAttr param invaild!\n", __FILE__, __LINE__);
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stGetAttr.eHdmi = eHdmi;
    s32Ret = MI_SYSCALL(0, MI_HDMI_GET_ATTR, &stGetAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstAttr, &stGetAttr.stAttr, sizeof(stGetAttr.stAttr));
    }

    return s32Ret;
}

MI_S32 MI_HDMI_Start(MI_HDMI_DeviceId_e eHdmi)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_HDMI_START, &eHdmi);

    return s32Ret;
}

MI_S32 MI_HDMI_Stop(MI_HDMI_DeviceId_e eHdmi)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(0, MI_HDMI_STOP, &eHdmi);

    return s32Ret;
}

MI_S32 MI_HDMI_ForceGetEdid(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Edid_t *pstEdidData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_FroceGetEdid_t stGetEdid;

    if (pstEdidData == NULL)
    {
        DBG_ERR("[%s][%d]MI_HDMI_ForceGetEdid param invaild!\n", __FILE__, __LINE__);
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stGetEdid.eHdmi = eHdmi;
    s32Ret = MI_SYSCALL(0, MI_HDMI_FROCE_GET_EDID, &stGetEdid);
    if (s32Ret == MI_SUCCESS)
    {
        *pstEdidData = stGetEdid.stEdidData;
    }
    else
    {
        s32Ret = MI_ERR_HDMI_EDID_DATA_ERR;
    }

    return s32Ret;
}

MI_S32 MI_HDMI_GetSinkInfo(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_SinkInfo_t *pstSinkInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_FroceGetEdid_t stGetEdid = {0};
    MI_HDMI_Edid_t stEdidData = {0};
    MI_HDMI_Attr_t stAttr = {0};

    if (pstSinkInfo == NULL)
    {
        DBG_ERR("MI_ERR_INVALID_PARAMETER!\n");
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    memset(pstSinkInfo, 0, sizeof(MI_HDMI_SinkInfo_t));
    s32Ret = MI_HDMI_GetAttr(E_MI_HDMI_ID_0, &stAttr);
    if (s32Ret == MI_SUCCESS)
    {
        pstSinkInfo->bConnected = stAttr.bConnect;
    }

    if (pstSinkInfo->bConnected == FALSE)
    {
        return MI_SUCCESS;
    }

    stGetEdid.eHdmi = eHdmi;
    s32Ret = MI_SYSCALL(0, MI_HDMI_FROCE_GET_EDID, &stGetEdid);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(&stEdidData, &stGetEdid.stEdidData, sizeof(MI_HDMI_Edid_t));
        if (stEdidData.bEdidValid && stEdidData.u32Edidlength)
        {
            s32Ret = _MI_HDMI_PraseEdid(stEdidData.au8Edid, pstSinkInfo);
            if (s32Ret == MI_SUCCESS)
            {
                DBG_INFO("_MI_HDMI_PraseEdid.OK..\n");
            }
            else
            {
                DBG_ERR("[%s][%d]Prase Edid fail\n", __FILE__, __LINE__);
                s32Ret = MI_ERR_HDMI_EDID_PRASE_ERR;
            }
        }
    }
    else
    {
        DBG_ERR("[%s][%d]Get Edid fail!\n", __FILE__, __LINE__);
        s32Ret = MI_ERR_HDMI_EDID_PRASE_ERR;
    }

    return s32Ret;
}

MI_S32 MI_HDMI_SetAvMute(MI_HDMI_DeviceId_e eHdmi, MI_BOOL bAvMute)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_SetAvMute_t stAvMute;

    stAvMute.eHdmi = eHdmi;
    stAvMute.bAvMute = bAvMute;
    s32Ret = MI_SYSCALL(0, MI_HDMI_SET_AV_MUTE, &stAvMute);

    return s32Ret;
}

MI_S32 MI_HDMI_SetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrame_t *pstInfoFrame)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_SetInfoFrame_t stInfoFrame;

    if (pstInfoFrame == NULL)
    {
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stInfoFrame.eHdmi = eHdmi;
    memcpy(&stInfoFrame.stInfoFrame, pstInfoFrame, sizeof(stInfoFrame.stInfoFrame));
    s32Ret = MI_SYSCALL(0, MI_HDMI_SET_INFO_FRAME, &stInfoFrame);

    return s32Ret;
}

MI_S32 MI_HDMI_GetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrameType_e eInfoFrameType, MI_HDMI_InfoFrame_t *pstInfoFrame)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_GetInfoFrame_t stInfoFrame;

    if (pstInfoFrame == NULL)
    {
        DBG_ERR("[%s][%d]MI_HDMI_GetInfoFrame param invaild!\n", __FILE__, __LINE__);
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stInfoFrame.eHdmi = eHdmi;
    stInfoFrame.eInfoFrameType = eInfoFrameType;
    s32Ret = MI_SYSCALL(0, MI_HDMI_GET_INFO_FRAME, &stInfoFrame);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstInfoFrame, &stInfoFrame.stInfoFrame, sizeof(stInfoFrame.stInfoFrame));
    }

    return s32Ret;
}

MI_S32 MI_HDMI_SetAnalogDrvCurrent(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_AnalogDrvCurrent_t *pstAnalogDrvCurrent)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_HDMI_SetAnalogDrvCurrent_t stSetAnaLogDrvCurInfo;

    if (pstAnalogDrvCurrent == NULL)
    {
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    stSetAnaLogDrvCurInfo.eHdmi = eHdmi;
    memcpy(&stSetAnaLogDrvCurInfo.stAnalogDrvCurrent, pstAnalogDrvCurrent, sizeof(stSetAnaLogDrvCurInfo.stAnalogDrvCurrent));
    s32Ret = MI_SYSCALL(0, MI_HDMI_SET_ANALOG_DRVCUR, &stSetAnaLogDrvCurInfo);

    return s32Ret;
}

MI_S32 MI_HDMI_InitDev(MI_HDMI_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamOsThreadAttrb_t tAttr = {0};

    if (pstInitParam == NULL)
    {
        return MI_ERR_HDMI_INVALID_PARAM;
    }

    if (_MI_WRAPPER_DEVICE_Open(TRUE) < 0)
    {
        return E_MI_ERR_FAILED;
    }

    s32Ret = MI_SYSCALL_VOID(MI_HDMI_INIT);
    if (s32Ret == MI_SUCCESS)
    {
        if (_bThreadRunning)
        {
            DBG_INFO("Thread alrady running...\n");
        }
        else
        {
            if (pstInitParam->pfnHdmiEventCallback != NULL)
            {
                _gEventCallback = pstInitParam->pfnHdmiEventCallback;
            }
            tAttr.nPriority = 50;
            tAttr.szName = "mi_hdmi_process";
            _bThreadRunning = TRUE;
            if (CamOsThreadCreate(&_HdmiTid, &tAttr, mi_hdmi_process, pstInitParam->pCallBackArgs) != CAM_OS_OK)
            {
                _bThreadRunning = FALSE;
                _HdmiTid = NULL;
                MI_SYSCALL_VOID(MI_HDMI_DEINIT);
                return MI_ERR_HDMI_DRV_FAILED;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_HDMI_DeInitDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    _bThreadRunning = FALSE;
    CamOsThreadJoin(_HdmiTid);
    _HdmiTid = NULL;
    _gEventCallback = NULL;
    s32Ret = MI_SYSCALL_VOID(MI_HDMI_DEINIT);
    s32Ret = MI_SYSCALL_CLOSE();

    return s32Ret;
}
