#ifndef _MDRV_FB_ST_H
#define _MDRV_FB_ST_H

typedef enum {
	COLORFMT_ARGB8888 = 0,
	COLORFMT_RGB565 = 1,
	COLORFMT_YUV422 = 2,
	COLORFMT_I8PALETTE= 3,
	COLORFMT_MAX = 4,
} FB_GOP_COLORFORMAT_TYPE;

typedef enum {
	PIXEL_ALPHA = 0,
	CONST_ALPHA = 1,
} FB_GOP_ALPHA_TYPE;

typedef enum {
	FB_SINGLE_BUFFER = 1,
	FB_DOUBLE_BUFFER = 2,
} FB_GOP_BUFFER_NUM;

typedef enum {
	FB_STRETCH_H_RATIO_1 = 1,
	FB_STRETCH_H_RATIO_2 = 2,
	FB_STRETCH_H_RATIO_4 = 4,
	FB_STRETCH_H_RATIO_8 = 8,
} FB_GOP_STRETCH_H_RATIO;

typedef enum {
	FB_INV_COLOR_ROTATE_CLOCKWISE_0 = 0,
	FB_INV_COLOR_ROTATE_CLOCKWISE_90 = 1,
	FB_INV_COLOR_ROTATE_CLOCKWISE_180 = 2,
	FB_INV_COLOR_ROTATE_CLOCKWISE_270 = 3,
} FB_GOP_INV_COLOR_ROTATE;

typedef struct {
	unsigned char bKeyAlpha;
	unsigned char bConstAlpha;
	unsigned char bPixelAlpha;
	unsigned char bColFmt[COLORFMT_MAX];
	unsigned long u32MaxWidth;
	unsigned long u32MaxHeight;
} FB_GOP_SUPINF_CONFIG;

typedef struct {
	unsigned short u18HStart;
	unsigned short u18HEnd;
	unsigned short u18VStart;
	unsigned short u18VEnd;
} FB_GOP_GWIN_CONFIG;

typedef struct {
	unsigned char bEn;
	FB_GOP_ALPHA_TYPE enAlphaType;
	unsigned char u8Alpha;
} FB_GOP_ALPHA_CONFIG;

typedef struct {
	unsigned char bEn;
	unsigned char u8R;
	unsigned char u8G;
	unsigned char u8B;
} FB_GOP_COLORKEY_CONFIG;

typedef union {
	struct {
		unsigned char u8B;
		unsigned char u8G;
		unsigned char u8R;
		unsigned char u8A;
	} BGRA;
} FB_GOP_PaletteEntry;

typedef struct {
	unsigned long u32Width;
	unsigned long u32Height;
	unsigned long u32DisplayWidth;
	unsigned long u32DisplayHeight;
	FB_GOP_BUFFER_NUM enBufferNum;
	FB_GOP_STRETCH_H_RATIO enStretchH_Ratio;
} FB_GOP_RESOLUTION_STRETCH_H_CONFIG;

typedef struct {
	unsigned long u32AEBlkWidth;
	unsigned long u32AEBlkHeight;
	unsigned long u32AEDisplayWidth;
	unsigned long u32AEDisplayHeight;
} FB_GOP_INVCOLOR_AE_CONFIG;

typedef struct {
	unsigned char bCropEn;
	unsigned char bScalingEn;
	unsigned char bRotateEn;

	unsigned long u32ScalerWidth;
	unsigned long u32ScalerHeight;

	unsigned long u32CropXstart;
	unsigned long u32CropXend;
	unsigned long u32CropYstart;
	unsigned long u32CropYend;

	FB_GOP_INV_COLOR_ROTATE enRotateA;
} FB_GOP_INVCOLOR_SCALER_CONFIG;

typedef struct {
	unsigned char *invTable;
	int size;
} FB_GOP_SW_INV_TABLE;

#define GOP_PALETTE_ENTRY_NUM 256

#endif
