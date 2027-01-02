#ifndef _MDRV_HVSP_IO_ST_H
#define _MDRV_HVSP_IO_ST_H

#define IOCTL_HVSP_VERSION 0x0100

typedef enum {
	E_IOCTL_HVSP_SRC_ISP,
	E_IOCTL_HVSP_SRC_BT656,
	E_IOCTL_HVSP_SRC_DRAM,
	E_IOCTL_HVSP_SRC_HVSP,
	E_IOCTL_HVSP_SRC_PAT_TGEN,
	E_IOCTL_HVSP_SRC_NUM,
} EN_IOCTL_HVSP_SRC_TYPE;

typedef enum {
	E_IOCTL_HVSP_COLOR_RGB,
	E_IOCTL_HVSP_COLOR_YUV444,
	E_IOCTL_HVSP_COLOR_YUV422,
	E_IOCTL_HVSP_COLOR_YUV420,
	E_IOCTL_HVSP_COLOR_NUM,
} EN_IOCTL_HVSP_COLOR_TYPE;

typedef enum {
	E_IOCTL_HVSP_MCNR_YCM_R = 0x1,
	E_IOCTL_HVSP_MCNR_YCM_W = 0x2,
	E_IOCTL_HVSP_MCNR_YCM_RW = 0x3,
	E_IOCTL_HVSP_MCNR_CIIR_R = 0x4,
	E_IOCTL_HVSP_MCNR_CIIR_W = 0x8,
	E_IOCTL_HVSP_MCNR_CIIR_RW = 0xC,
	E_IOCTL_HVSP_MCNR_NON = 0x10,
} EN_IOCTL_HVSP_MCNR_TYPE;

typedef enum {
	E_IOCTL_HVSP_OSD_LOC_AFTER = 0,
	E_IOCTL_HVSP_OSD_LOC_BEFORE = 1,
} EN_IOCTL_HVSP_OSD_LOC_TYPE;

typedef enum {
	EN_IOCTL_HVSP_FBMG_SET_LDCPATH_ON = 0x1,
	EN_IOCTL_HVSP_FBMG_SET_LDCPATH_OFF = 0x2,
	EN_IOCTL_HVSP_FBMG_SET_DNR_Read_ON = 0x4,
	EN_IOCTL_HVSP_FBMG_SET_DNR_Read_OFF = 0x8,
	EN_IOCTL_HVSP_FBMG_SET_DNR_Write_ON = 0x10,
	EN_IOCTL_HVSP_FBMG_SET_DNR_Write_OFF = 0x20,
	EN_IOCTL_HVSP_FBMG_SET_DNR_BUFFER_1 = 0x40,
	EN_IOCTL_HVSP_FBMG_SET_DNR_BUFFER_2 = 0x80,
	EN_IOCTL_HVSP_FBMG_SET_UNLOCK = 0x100,
	EN_IOCTL_HVSP_FBMG_SET_DNR_COMDE_ON = 0x200,
	EN_IOCTL_HVSP_FBMG_SET_DNR_COMDE_OFF = 0x400,
	EN_IOCTL_HVSP_FBMG_SET_DNR_COMDE_265OFF = 0x800,
	EN_IOCTL_HVSP_FBMG_SET_PRVCROP_ON = 0x1000,
	EN_IOCTL_HVSP_FBMG_SET_PRVCROP_OFF = 0x2000,
	EN_IOCTL_HVSP_FBMG_SET_CIIR_ON = 0x4000,
	EN_IOCTL_HVSP_FBMG_SET_CIIR_OFF = 0x8000,
} EN_IOCTL_HVSP_FBMG_SET_TYPE;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned int u32Version;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_VERSION_CONFIG;

typedef struct {
	unsigned short u16X;
	unsigned short u16Y;
	unsigned short u16Width;
	unsigned short u16Height;
} __attribute__ ((__packed__))ST_IOCTL_HVSP_WINDOW_CONFIG;

typedef struct {
	unsigned char bInterlace;
	unsigned short u16Htotal;
	unsigned short u16Vtotal;
	unsigned short u16Vfrequency;
} ST_IOCTL_HVSPTIMING_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_HVSP_SRC_TYPE enSrcType;
	EN_IOCTL_HVSP_COLOR_TYPE enColor;
	ST_IOCTL_HVSP_WINDOW_CONFIG stCaptureWin;
	ST_IOCTL_HVSPTIMING_CONFIG stTimingCfg;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_INPUT_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_HVSP_COLOR_TYPE enColor;
	ST_IOCTL_HVSP_WINDOW_CONFIG stDisplayWin;
	ST_IOCTL_HVSPTIMING_CONFIG stTimingCfg;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_OUTPUT_CONFIG;

typedef struct {
	struct clk* idclk;
	struct clk* fclk1;
	struct clk* fclk2;
	struct clk* odclk;
} ST_IOCTL_HVSP_CLK_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned short u16Src_Width;
	unsigned short u16Src_Height;
	unsigned short u16Dsp_Width;
	unsigned short u16Dsp_Height;
	unsigned char bCropEn;
	ST_IOCTL_HVSP_WINDOW_CONFIG stCropWin;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_SCALING_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned short u16Vsize;
	unsigned short u16Pitch;
	unsigned long u32MemSize;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_REQ_MEM_CONFIG;

typedef struct {
	unsigned char u8Cmd;
	unsigned long u32Size;
	unsigned long u32Addr;
} __attribute__ ((__packed__))ST_IOCTL_HVSP_MISC_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned char bCropEn;
	unsigned short u16X;
	unsigned short u16Y;
	unsigned short u16Width;
	unsigned short u16Height;
	unsigned char bFmCntEn;
	unsigned char u8FmCnt;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_POSTCROP_CONFIG;

typedef struct {
	unsigned short u16X;
	unsigned short u16Y;
	unsigned short u16Width;
	unsigned short u16Height;
	unsigned short u16crop2inWidth;
	unsigned short u16crop2inHeight;
	unsigned short u16crop2OutWidth;
	unsigned short u16crop2OutHeight;
} ST_IOCTL_HVSP_SCINFORM_CONFIG;

typedef struct {
	signed long s32Id;
} ST_IOCTL_HVSP_PRIVATE_ID_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned char bMask;
	unsigned char u8idx;
	ST_IOCTL_HVSP_WINDOW_CONFIG stMaskWin;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_PRIMASK_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned char bEn;
	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_PRIMASK_TRIGGER_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	unsigned char bEn;
	EN_IOCTL_HVSP_OSD_LOC_TYPE enOSD_loc;
	unsigned char bOSDBypass;
	unsigned char bWTMBypass;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_OSD_CONFIG;

typedef struct {
	unsigned int VerChk_Version ;
	EN_IOCTL_HVSP_FBMG_SET_TYPE enSet;

	unsigned int VerChk_Size;
} __attribute__ ((__packed__)) ST_IOCTL_HVSP_SET_FB_MANAGE_CONFIG;

#endif
