#ifndef _DISP_MACROS_H_
#define _DISP_MACROS_H_

#include "cam_os_wrapper.h"
#include "disp_debug.h"
#include "drv_disp_os.h"

#define DISP_DBG_LEVEL_DRV          0x00000001
#define DISP_DBG_LEVEL_HAL          0x00000002
#define DISP_DBG_LEVEL_IO           0x00000004
#define DISP_DBG_LEVEL_CTX          0x00000008
#define DISP_DBG_LEVEL_COLOR        0x00000010
#define DISP_DBG_LEVEL_IRQ          0x00000020
#define DISP_DBG_LEVEL_IRQ_INTERNAL 0x00000040
#define DISP_DBG_LEVEL_IRQ_VGA_HPD  0x00000080
#define DISP_DBG_LEVEL_CLK          0x00000100
#define DISP_DBG_LEVEL_UTILITY      0x00000200
#define DISP_DBG_LEVEL_CMDQ         0x00000400
#define DISP_DBG_LEVEL_DMA          0x00000800
#define DISP_DBG_LEVEL_FRMSYNC      0x00002000
#define DISP_DBG_LEVEL_CMDQ_REG     0x00100000
#define DISP_DBG_LEVEL_RIU_REG      0x00200000
#define DISP_DBG_LEVEL_NOT_SUPPORT  0x01000000
#define DISP_DBG_LEVEL_PNL          0x04000000

#define DISP_DBG(line, lv, fmt, args...) DRV_DISP_OS_Printf(lv, "\001" "7%s %d" fmt, __FUNCTION__, line, ##args)
#define DISP_ERR(line, fmt, args...)     CamOsPrintf("\33[1;31m%s %d" fmt "\33[m", __FUNCTION__, line, ##args)

#define MHAL_DISP_INTF_HDMI       (0x01L << 0)
#define MHAL_DISP_INTF_CVBS       (0x01L << 1)
#define MHAL_DISP_INTF_VGA        (0x01L << 2)
#define MHAL_DISP_INTF_YPBPR      (0x01L << 3)
#define MHAL_DISP_INTF_LCD        (0x01L << 4)
#define MHAL_DISP_INTF_DMA        (0x01L << 5)
#define MHAL_DISP_INTF_HVP        (0x01L << 6)
#define MHAL_DISP_INTF_TTL        (0x01L << 16)
#define MHAL_DISP_INTF_MIPIDSI    (0x01L << 17)
#define MHAL_DISP_INTF_BT656      (0x01L << 18)
#define MHAL_DISP_INTF_BT601      (0x01L << 19)
#define MHAL_DISP_INTF_BT1120     (0x01L << 20)
#define MHAL_DISP_INTF_MCU        (0x01L << 21)
#define MHAL_DISP_INTF_SRGB       (0x01L << 22)
#define MHAL_DISP_INTF_MCU_NOFLM  (0x01L << 23)
#define MHAL_DISP_INTF_BT1120_DDR (0x01L << 24)
#define MHAL_DISP_INTF_LVDS       (0x01L << 25)
#define MHAL_DISP_INTF_LVDS1      (0x01L << 26)
#define MHAL_DISP_INTF_DUAL_LVDS  (0x01L << 27)
#define MHAL_DISP_INTF_MIPIDSI1   (0x01L << 28)
#define MHAL_DISP_INTF_HDMI_VGA   (MHAL_DISP_INTF_HDMI | MHAL_DISP_INTF_VGA)

#define HAL_DISP_INTF_NOT_SUPPORT \
    (MHAL_DISP_INTF_HDMI | MHAL_DISP_INTF_CVBS | MHAL_DISP_INTF_VGA | MHAL_DISP_INTF_YPBPR | MHAL_DISP_INTF_LCD \
     | MHAL_DISP_INTF_MIPIDSI | MHAL_DISP_INTF_BT601 | MHAL_DISP_INTF_MCU | MHAL_DISP_INTF_MCU_NOFLM \
     | MHAL_DISP_INTF_BT1120_DDR | MHAL_DISP_INTF_LVDS | MHAL_DISP_INTF_LVDS1 | MHAL_DISP_INTF_DUAL_LVDS \
     | MHAL_DISP_INTF_MIPIDSI1)

#define HAL_DISP_DEVICE_MAX    1
#define HAL_DISP_VIDLAYER_MAX  1
#define HAL_DISP_INPUTPORT_MAX 1
#define HAL_DISP_DMA_MAX       0

#define DISP_BIT0  0x0001
#define DISP_BIT1  0x0002
#define DISP_BIT2  0x0004
#define DISP_BIT3  0x0008
#define DISP_BIT4  0x0010
#define DISP_BIT5  0x0020
#define DISP_BIT6  0x0040
#define DISP_BIT7  0x0080
#define DISP_BIT8  0x0100
#define DISP_BIT9  0x0200
#define DISP_BIT10 0x0400
#define DISP_BIT11 0x0800
#define DISP_BIT12 0x1000
#define DISP_BIT13 0x2000
#define DISP_BIT14 0x4000
#define DISP_BIT15 0x8000

#define PARSING_CTX_TYPE(x)                        \
    ((x) == E_DRV_DISP_CTX_TYPE_DEVICE      ? "DEVICE"    \
     : (x) == E_DRV_DISP_CTX_TYPE_VIDLAYER  ? "VIDLAYER"  \
     : (x) == E_DRV_DISP_CTX_TYPE_INPUTPORT ? "INPUTPORT" \
     : (x) == E_DRV_DISP_CTX_TYPE_DMA       ? "DMA"       \
                                            : "UNKNOWN")

#define PARSING_QUERY_TYPE(x) \
    ((x) == E_HAL_DISP_ST_QUERY_DEVICE_INIT              ? "DEVICE_INIT" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_DEINIT            ? "DEVICE_DEINIT" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_ENABLE            ? "DEVICE_ENABLE" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_ATTACH            ? "DEVICE_ATTACH" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_DETACH            ? "DEVICE_DETACH" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_BACKGROUND_COLOR  ? "DEVICE_BACKGROUND_COLOR" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_INTERFACE         ? "DEVICE_INTERFACE" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_OUTPUTTIMING      ? "DEVICE_OUTPUTTIMING" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_COLORTEMP         ? "DEVICE_COLORTEMP" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_GAMMA_PARAM       ? "DEVICE_GAMMA_PARAM" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE         ? "DEVICE_TIME_ZONE" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_TIME_ZONE_CFG     ? "DEVICE_TIME_ZONE_CFG" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_DISPLAY_INFO      ? "DEVICE_DISPLAY_INFO" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_INIT          ? "VIDEOLAYER_INIT" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_ENABLE        ? "VIDEOLAYER_ENABLE" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_BIND          ? "VIDEOLAYER_BIND" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_UNBIND        ? "VIDEOLAYER_UNBIND" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_ATTR          ? "VIDEOLAYER_ATTR" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_COMPRESS      ? "VIDEOLAYER_COMPRESS" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_PRIORITY      ? "VIDEOLAYER_PRIORITY" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_BUFFER_FIRE   ? "VIDEOLAYER_BUFFER_FIRE" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDEOLAYER_CHECK_FIRE    ? "VIDEOLAYER_CHECK_FIRE" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_INIT           ? "INPUTPORT_INIT" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_ENABLE         ? "INPUTPORT_ENABLE" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_ATTR           ? "INPUTPORT_ATTR" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_SHOW           ? "INPUTPORT_SHOW" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_HIDE           ? "INPUTPORT_HIDEN" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_BEGIN          ? "INPUTPORT_BEGIN" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_END            ? "INPUTPORT_END" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_FLIP           ? "INPUTPORT_FLIP" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_ROTATE         ? "INPUTPORT_ROTATE" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_CROP           ? "INPUTPORT_CROP" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_RING_BUFF_ATTR ? "INPUTPORT_RING_BUFF_ATTR" \
     : (x) == E_HAL_DISP_ST_QUERY_INPUTPORT_IMIADDR        ? "INPUTPORT_IMIADDR" \
     : (x) == E_HAL_DISP_ST_QUERY_CLK_SET                  ? "CLK_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_CLK_GET                  ? "CLK_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_PQ_SET                   ? "PQ_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_PQ_GET                   ? "PQ_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_DRVTURNING_SET           ? "DRVTURNING_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_DRVTURNING_GET           ? "DRVTURNING_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_DBGMG_GET                ? "DBGMG_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_REG_ACCESS               ? "REG_ACESS" \
     : (x) == E_HAL_DISP_ST_QUERY_REG_FLIP                 ? "REG_FLIP" \
     : (x) == E_HAL_DISP_ST_QUERY_REG_WAITDONE             ? "REG_WAITDONE" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_INIT                 ? "DMA_INIT" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_DEINIT               ? "DMA_DEINIT" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_BIND                 ? "DMA_BIND" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_UNBIND               ? "DMA_UNBIND" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_ATTR                 ? "DMA_ATTR" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_BUFFERATTR           ? "DMA_BUFFERATTR" \
     : (x) == E_HAL_DISP_ST_QUERY_HW_INFO                  ? "HW_INFO" \
     : (x) == E_HAL_DISP_ST_QUERY_CLK_INIT                 ? "CLK_INIT" \
     : (x) == E_HAL_DISP_ST_QUERY_CMDQINF                  ? "CMDQINF" \
     : (x) == E_HAL_DISP_ST_QUERY_INTERCFG_SET             ? "INTERCFG_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_INTERCFG_GET             ? "INTERCFG_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_DEVICE_CAPABILITY_GET    ? "DEVICE_CAPABILITY" \
     : (x) == E_HAL_DISP_ST_QUERY_VIDLAYER_CAPABILITY_GET  ? "VIDLAYER_CAPABILITY" \
     : (x) == E_HAL_DISP_ST_QUERY_INTERFACE_CAPABILITY_GET ? "INTERFACE_CAPABILITY" \
     : (x) == E_HAL_DISP_ST_QUERY_DMA_CAPABILITY_GET       ? "DMA_CAPABILITY" \
     : (x) == E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_SET    ? "PNL_UNIFIED_PARAM_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_PNL_UNIFIED_PARAM_GET    ? "PNL_UNIFIED_PARAM_GET" \
     : (x) == E_HAL_DISP_ST_QUERY_PNL_POWER_SET            ? "PNL_POWER_SET" \
     : (x) == E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_WRITE    ? "PNL_MIPIDSI_CMD_WRITE" \
     : (x) == E_HAL_DISP_ST_QUERY_PNL_MIPIDSI_CMD_READ     ? "PNL_MIPIDSI_CMD_READ" \
     : "UNKNOWN")

#define PARSING_QUERY_RET(x)                                    \
    ((x) == E_HAL_DISP_ST_QUERY_RET_CFGERR       ? "RET_CFGERR" \
     : (x) == E_HAL_DISP_ST_QUERY_RET_NOTSUPPORT ? "RET_NOT_SUPPORT" \
                                                 : "UNKNOWN")

#define PARSING_OUTPUT_TIMING(x) \
    ((x) == E_MI_DISP_OUTPUT_PAL            ? "PAL" \
     : (x) == E_MI_DISP_OUTPUT_NTSC           ? "NTSC" \
     : (x) == E_MI_DISP_OUTPUT_960H_PAL       ? "960H_PAL" \
     : (x) == E_MI_DISP_OUTPUT_960H_NTSC      ? "960H_NTSC" \
     : (x) == E_MI_DISP_OUTPUT_720P24         ? "720P24" \
     : (x) == E_MI_DISP_OUTPUT_720P25         ? "720P25" \
     : (x) == E_MI_DISP_OUTPUT_1280x720_2997  ? "720P29D97" \
     : (x) == E_MI_DISP_OUTPUT_720P30         ? "720P30" \
     : (x) == E_MI_DISP_OUTPUT_720P50         ? "720P50" \
     : (x) == E_MI_DISP_OUTPUT_1280x720_5994  ? "720P59D94" \
     : (x) == E_MI_DISP_OUTPUT_720P60         ? "720P60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_2398 ? "1080P23D98" \
     : (x) == E_MI_DISP_OUTPUT_1080P24        ? "1080P24" \
     : (x) == E_MI_DISP_OUTPUT_1080P25        ? "1080P25" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_2997 ? "1080P29D97" \
     : (x) == E_MI_DISP_OUTPUT_1080P30        ? "1080P30" \
     : (x) == E_MI_DISP_OUTPUT_1080P50        ? "1080P50" \
     : (x) == E_MI_DISP_OUTPUT_1920x1080_5994 ? "1080P59D94" \
     : (x) == E_MI_DISP_OUTPUT_1080P60        ? "1080P60" \
     : (x) == E_MI_DISP_OUTPUT_1080I50        ? "1080I50" \
     : (x) == E_MI_DISP_OUTPUT_1080I60        ? "1080I60" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_30   ? "2560x1440_30" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_50   ? "2560x1440_50" \
     : (x) == E_MI_DISP_OUTPUT_2560x1440_60   ? "2560x1440_60" \
     : (x) == E_MI_DISP_OUTPUt_3840x2160_24   ? "3840x2160_24" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_25   ? "3840x2160_25" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_2997 ? "3840x2160_29D97" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_30   ? "3840x2160_30" \
     : (x) == E_MI_DISP_OUTPUT_3840x2160_60   ? "3840x2160_60" \
     : (x) == E_MI_DISP_OUTPUT_640x480_60     ? "640x480_60" \
     : (x) == E_MI_DISP_OUTPUT_480P60         ? "480P60" \
     : (x) == E_MI_DISP_OUTPUT_576P50         ? "576P50" \
     : (x) == E_MI_DISP_OUTPUT_800x600_60     ? "800x600_60" \
     : (x) == E_MI_DISP_OUTPUT_848x480_60     ? "848x480_60" \
     : (x) == E_MI_DISP_OUTPUT_1024x768_60    ? "1024x768_60" \
     : (x) == E_MI_DISP_OUTPUT_1280x768_60    ? "1280x768_60" \
     : (x) == E_MI_DISP_OUTPUT_1280x800_60    ? "1280x800_60" \
     : (x) == E_MI_DISP_OUTPUT_1280x960_60    ? "1280x960_60" \
     : (x) == E_MI_DISP_OUTPUT_1280x1024_60   ? "1280x1024_60" \
     : (x) == E_MI_DISP_OUTPUT_1360x768_60    ? "1360x768_60" \
     : (x) == E_MI_DISP_OUTPUT_1366x768_60    ? "1366x768_60" \
     : (x) == E_MI_DISP_OUTPUT_1400x1050_60   ? "1400x1050_60" \
     : (x) == E_MI_DISP_OUTPUT_1440x900_60    ? "1440x900_60" \
     : (x) == E_MI_DISP_OUTPUT_1600x900_60    ? "1600x900_60" \
     : (x) == E_MI_DISP_OUTPUT_1600x1200_60   ? "1600x1200_60" \
     : (x) == E_MI_DISP_OUTPUT_1680x1050_60   ? "1680x1050_60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1200_60   ? "1920x1200_60" \
     : (x) == E_MI_DISP_OUTPUT_1920x1440_60   ? "1920x1440_60" \
     : (x) == E_MI_DISP_OUTPUT_1920x2160_30   ? "1920x2160_30" \
     : (x) == E_MI_DISP_OUTPUT_2560x1600_60   ? "2560x1600_60" \
     : (x) == E_MI_DISP_OUTPUT_USER           ? "USER" \
     : "UNKNOWN")

#define PARSING_CSC_MATRIX(x) \
    ((x) == E_MI_DISP_CSC_MATRIX_BYPASS          ? "BYPASS" \
     : (x) == E_MI_DISP_CSC_MATRIX_BT601_TO_BT709  ? "BT601_TO_BT709 " \
     : (x) == E_MI_DISP_CSC_MATRIX_BT709_TO_BT601  ? "BT709_TO_BT601 " \
     : (x) == E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC ? "BT601_TO_RGB_PC" \
     : (x) == E_MI_DISP_CSC_MATRIX_BT709_TO_RGB_PC ? "BT709_TO_RGB_PC" \
     : (x) == E_MI_DISP_CSC_MATRIX_RGB_TO_BT601_PC ? "RGB_TO_BT601_PC" \
     : (x) == E_MI_DISP_CSC_MATRIX_RGB_TO_BT709_PC ? "RGB_TO_BT709_PC" \
     : (x) == E_MI_DISP_CSC_MATRIX_USER            ? "USER" \
     : "UNKNOWN")

#define PARSING_VIDLAYER_TYPE(x) \
    ((x) == E_MI_DISP_VIDEOLAYER_SINGLEWIN   ? "SINGLEWIN" \
     : (x) == E_MI_DISP_VIDEOLAYER_MULTIWIN    ? "MULTIWIN" \
     : (x) == E_MI_DISP_VIDEOLAYER_REALTIMEWIN ? "REALTIMEWIN" \
     : (x) == E_MI_DISP_VIDEOLAYER_UI          ? "UI" \
     : (x) == E_MI_DISP_VIDEOLAYER_CURSOR      ? "CURSOR" \
     : (x) == E_MI_DISP_VIDEOLAYER_LOWLATENCY  ? "LOWLATENCY" \
     : "UNKNOWN")

#define PARSING_IRQ_IOCTL_TYPE(x)                                            \
    ((x) == E_HAL_DISP_IRQ_IOCTL_ENABLE               ? "ENABLE"             \
     : (x) == E_HAL_DISP_IRQ_IOCTL_GET_FLAG           ? "GET_FLAG"           \
     : (x) == E_HAL_DISP_IRQ_IOCTL_CLEAR              ? "CLEAR"              \
     : (x) == E_HAL_DISP_IRQ_IOCTL_GET_ID             ? "GET_ID"             \
     : (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED ? "TIMEZONE_SUPPORTED" \
     : (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID    ? "TIMEZONE_GET_ID"    \
     : (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE    ? "TIMEZONE_ENABLE"    \
     : (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG  ? "TIMEZONE_GET_FLAG"  \
     : (x) == E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR     ? "TIMEZONE_CLEAR"     \
     : (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_SUPPORTED  ? "VGA_HPD_SUPPORTED"  \
     : (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_ID     ? "VGA_HPD_GET_ID"     \
     : (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_ENABLE     ? "VGA_HPD_ENABLE"     \
     : (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_FLAG   ? "VGA_HPD_GET_FLAG"   \
     : (x) == E_HAL_DISP_IRQ_IOCTL_VGA_HPD_CLEAR      ? "VGA_HPD_CLEAR"      \
     : (x) == E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE         ? "DMA_ENABLE"         \
     : (x) == E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG       ? "DMA_GET_FLAG"       \
     : (x) == E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR          ? "DMA_CLEAR"          \
     : (x) == E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID         ? "DMA_GET_ID"         \
     : (x) == E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE         ? "LCD_ENABLE"         \
     : (x) == E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG       ? "LCD_GET_FLAG"       \
     : (x) == E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR          ? "LCD_CLEAR"          \
     : (x) == E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID         ? "LCD_GET_ID"         \
                                                      : "UNKNOWN")

#define PARSING_IRQ_TYPE(x)                                                                                  \
    ((x) == E_HAL_DISP_IRQ_TYPE_NONE                                             ? "NONE"                    \
     : (x) == E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC                                   ? "INPORT_VSYNC"            \
     : (x) == E_HAL_DISP_IRQ_TYPE_INPORT_VDE                                     ? "INPORT_VDE"              \
     : (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE                          ? "TIMEZONE_VDE_NEGATIVE"   \
     : (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_FPLL_UNLOCK                           ? "TIMEZONE_FPLL_UNLOCK"    \
     : (x) == E_HAL_DISP_IRQ_TYPE_TIMEZONE_FPLL_LOCKED                           ? "TIMEZONE_FPLL_LOCKED"    \
     : (x) & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE                           ? "TIMEZONE_TIME_ZONE"      \
     : (x) == E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON                                     ? "VGP_HPD_ON"              \
     : (x) == E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF                                    ? "VGP_HPD_OFF"             \
     : (x) == (E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON | E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF) ? "VGA_HPD_ON_OFF"          \
     : (x) == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON                                  ? "DMA_ACTIVE_ON"           \
     : (x) == E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF                                 ? "DMA_ACTIVE_OFF"          \
     : (x) == E_HAL_DISP_IRQ_TYPE_DMA_REALDONE                                   ? "DMA_DONE"                \
     : (x) == E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL                                   ? "DMA_FIFOFULL"            \
     : (x) == E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL                                 ? "DMA_REG_SET_FAIL"        \
     : (x) & (E_HAL_DISP_IRQ_TYPE_DMA_REALDONE | E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON                           \
              | E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL | E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL)                       \
         ? "DMA_INT"                                                                                         \
         : "UNKNOWN")

#define PARSING_INTERFACE_TYPE(x) \
    ((x) == MHAL_DISP_INTF_HDMI ? "HDMI" \
     : (x) == MHAL_DISP_INTF_CVBS ? "CVBS" \
     : (x) == MHAL_DISP_INTF_VGA ? "VGA" \
     : (x) == MHAL_DISP_INTF_DMA ? "DMA" \
     : (x) == MHAL_DISP_INTF_HVP ? "HVP" \
     : (x) == MHAL_DISP_INTF_LCD ? "LCD" \
     : (x) == MHAL_DISP_INTF_TTL ? "TTL" \
     : (x) == MHAL_DISP_INTF_MIPIDSI ? "MIPIDSI" \
     : (x) == MHAL_DISP_INTF_MIPIDSI1 ? "MIPIDSI_1" \
     : (x) == MHAL_DISP_INTF_BT656 ? "BT656" \
     : (x) == MHAL_DISP_INTF_BT601 ? "BT601" \
     : (x) == MHAL_DISP_INTF_BT1120 ? "BT1120" \
     : (x) == MHAL_DISP_INTF_MCU ? "MCU" \
     : (x) == MHAL_DISP_INTF_MCU_NOFLM ? "MCU_NO_FLM" \
     : (x) == MHAL_DISP_INTF_SRGB ? "SRGB" \
     : (x) == MHAL_DISP_INTF_HDMI_VGA ? "HDMI_VGA" \
     : (x) == MHAL_DISP_INTF_BT1120_DDR ? "BT1120_DDR" \
     : (x) == MHAL_DISP_INTF_LVDS ? "LVDS" \
     : (x) == MHAL_DISP_INTF_LVDS1 ? "LVDS_1" \
     : (x) == MHAL_DISP_INTF_DUAL_LVDS ? "DUAL_LVDS" \
     : "UNKNOWN")

#define PARSING_RGB_DTYPE(x) \
    ((x) == 0x20 ? "YUV422_8BIT_UY0VY1" \
     : (x) == 0x21 ? "YUV422_8BIT_VY0UY1" \
     : (x) == 0x22 ? "YUV422_8BIT_UY1VY0" \
     : (x) == 0x23 ? "YUV422_8BIT_VY1UY0" \
     : (x) == 0x24 ? "YUV422_8BIT_Y0UY1V" \
     : (x) == 0x25 ? "YUV422_8BIT_Y0VY1U" \
     : (x) == 0x26 ? "YUV422_8BIT_Y1UY0V" \
     : (x) == 0x27 ? "YUV422_8BIT_Y1UY0V" \
     : (x) == 0x10 ? "YUV422_16BIT_[UY0][VY1]" \
     : (x) == 0x11 ? "YUV422_16BIT_[VY0][UY1]" \
     : (x) == 0x12 ? "YUV422_16BIT_[UY1][VY0]" \
     : (x) == 0x13 ? "YUV422_16BIT_[VY1][UY0]" \
     : (x) == 0x14 ? "YUV422_16BIT_[Y0U][Y1V]" \
     : (x) == 0x15 ? "YUV422_16BIT_[Y0V][Y1U]" \
     : (x) == 0x16 ? "YUV422_16BIT_[Y1U][Y0V]" \
     : (x) == 0x17 ? "YUV422_16BIT_[Y1U][Y0V]" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB888 ? "24BIT_RGB_888" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB666 ? "24BIT_6BIT0_RGB_666" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB565 ? "24BIT_8BIT0_RGB_565" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB444 ? "24BIT_12BIT0_RGB_444" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB333 ? "24BIT_15BIT0_RGB_333" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_RGB332 ? "24BIT_16BIT0_RGB_332" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR888 ? "24BIT_BGR_888" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR666 ? "24BIT_6BIT0_BGR_666" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR565 ? "24BIT_8BIT0_BGR_565" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR444 ? "24BIT_12BIT0_BGR_444" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR333 ? "24BIT_15BIT0_BGR_333" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DTYPE_BGR332 ? "24BIT_16BIT0_BGR_332" \
     : "UNKNOWN")

#define PARSING_RGB_SWAP(x) \
    ((x) == 3 ? "SWAP_R" \
     : (x) == 2 ? "SWAP_G" \
     : (x) == 1 ? "SWAP_B" \
     : (x) == 0 ? "SWAP_NONE" \
     : "UNKNOWN")

#define PARSING_RGB_DELTA_MODE(x) \
    ((x) == E_MI_DISP_MHALPNL_RGB_DELTA_RGB_MODE ? "RGB_ORDER" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DELTA_RBG_MODE ? "RBG_ORDER" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DELTA_GRB_MODE ? "GRB_ORDER" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DELTA_GBR_MODE ? "GBR_ORDER" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DELTA_BRG_MODE ? "BRG_ORDER" \
     : (x) == E_MI_DISP_MHALPNL_RGB_DELTA_BGR_MODE ? "BGR_ORDER" \
     : "UNKNOWN")

#define PARSING_PIXEL_FORMAT(x) \
    ((x) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? "YUV422_YUYV" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB8888 ? "ARGB8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ABGR8888 ? "ABGR8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_BGRA8888 ? "BGRA8888" \
     : (x) == E_MI_SYS_PIXEL_FRAME_RGB565 ? "RGB565" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB1555 ? "ARGB1555" \
     : (x) == E_MI_SYS_PIXEL_FRAME_ARGB4444 ? "ARGB4444" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 ? "YUV_SEMIPLANAR_422" \
     : (x) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ? "YUV_SEMIPLANAR_420" \
     : "UNKNOWN")

#define PARSING_REG_ACCESS_MODE(x) \
    ((x) == E_MI_DISP_REG_ACCESS_CPU ? "CPU" \
     : (x) == E_MI_DISP_REG_ACCESS_CMDQ ? "CMDQ" \
     : "UNKNOWN")

#define PARSING_PQ_TYPE(x) \
    ((x) == E_MI_DISP_DEV_PQ_MACE ? "MACE" \
     : (x) == E_MI_DISP_DEV_PQ_HPQ ? "HPQ" \
     : (x) == E_MI_DISP_DEV_PQ_LITE ? "LITE" \
     : "UNKNOWN")

#endif
