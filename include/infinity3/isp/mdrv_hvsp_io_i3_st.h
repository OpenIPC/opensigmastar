#ifndef _MDRV_HVSP_IO_I3_ST_H_
#define _MDRV_HVSP_IO_I3_ST_H_

typedef enum
{
    E_IOCTL_HVSP_SRC_ISP = 0,
    E_IOCTL_HVSP_SRC_BT656 = 1,
    E_IOCTL_HVSP_SRC_DRAM = 2,
    E_IOCTL_HVSP_SRC_HVSP = 3,
    E_IOCTL_HVSP_SRC_PAT_TGEN = 4,
    E_IOCTL_HVSP_SRC_NUM = 5,
} EN_IOCTL_HVSP_SRC_TYPE;

typedef enum
{
    E_IOCTL_HVSP_COLOR_RGB = 0,
    E_IOCTL_HVSP_COLOR_YUV444 = 1,
    E_IOCTL_HVSP_COLOR_YUV422 = 2,
    E_IOCTL_HVSP_COLOR_YUV420 = 3,
    E_IOCTL_HVSP_COLOR_NUM = 4,
} EN_IOCTL_HVSP_COLOR_TYPE;

typedef struct
{
    unsigned short u16X;
    unsigned short u16Y;
    unsigned short u16Width;
    unsigned short u16Height;
} ST_IOCTL_HVSP_WINDOW_CONFIG;

typedef struct
{
    unsigned char bInterlace;
    unsigned short u16Htotal;
    unsigned short u16Vtotal;
    unsigned short u16Vfrequency;
} ST_IOCTL_HVSPTIMING_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    EN_IOCTL_HVSP_SRC_TYPE enSrcType;
    EN_IOCTL_HVSP_COLOR_TYPE enColor;
    ST_IOCTL_HVSP_WINDOW_CONFIG stCaptureWin;
    ST_IOCTL_HVSPTIMING_CONFIG stTimingCfg;
    unsigned int VerChk_Size;
} ST_IOCTL_HVSP_INPUT_CONFIG;

typedef struct
{
    unsigned int VerChk_Version;
    unsigned short u16Vsize;
    unsigned short u16Pitch;
    unsigned long u32MemSize;
    unsigned int VerChk_Size;
} ST_IOCTL_HVSP_REQ_MEM_CONFIG;

typedef struct
{
    unsigned short u16X;
    unsigned short u16Y;
    unsigned short u16Width;
    unsigned short u16Height;
    unsigned short u16crop2inWidth;
    unsigned short u16crop2inHeight;
    unsigned short u16crop2OutWidth;
    unsigned short u16crop2OutHeight;
} ST_IOCTL_HVSP_SCINFORM_CONFIG;

#endif
