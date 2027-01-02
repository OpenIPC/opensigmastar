#ifndef _OMX_GOP_COMPONENT_H_
#define _OMX_GOP_COMPONENT_H_

#include <linux/fb.h>
#include <mdrv_fb_io.h>
#include <mdrv_fb_st.h>

#define OMX_VSPL_NULLPORT_INDEX (OMX_U32)0xFFFF
#define MAX_NUM_OF_FB 5
#define MAX_NUM_OF_PORT_SOCKET 8
#define DEFAULT_INV_COLOR_THRESHOLD 128
#define GOP_WIDTH_ALIGNMENT 16
#define ALIGN_BOTTOM(value, alignment) ((value)&~(alignment-1))

typedef enum {
	FB_IS_FREE,
	FB_IS_DRAWING,
	FB_IS_READY,
	FB_IN_DISPLAY,
} OMX_GOP_FB_STATE;

typedef struct OMX_GOP_FB_INFO {
	OMX_U32 Index;
	OMX_U32 PortIndex;
	OMX_PTR Addr;
	OMX_GOP_FB_STATE State;
	pthread_mutex_t mutex;
} OMX_GOP_FB_INFO;

typedef struct OMX_GOP_INFO {
	int fbfd;
	int nDevId;
	OMX_BOOL bInitGOP;
	OMX_BOOL bEnableGOP;
	OMX_BOOL bStretchMode;
	OMX_BOOL bEnableInvColor;
	OMX_U32 InvColorThreshold;
	struct fb_fix_screeninfo FScreenInfo;
	struct fb_var_screeninfo VScreenInfo;
	FB_GOP_RESOLUTION_STRETCH_H_CONFIG StretchConfig;
	FB_GOP_PaletteEntry PaletteEntry[GOP_PALETTE_ENTRY_NUM];
	FB_GOP_INVCOLOR_SCALER_CONFIG SCLConfig;
	FB_GOP_ALPHA_CONFIG AlphaConfig;
	OMX_GOP_FB_INFO *FrameBufferInfoList[MAX_NUM_OF_FB];

	OMX_GOP_FB_INFO *hDisplayingFrameBufferInfo;
	OMX_GOP_FB_INFO *hLatestFrameBufferInfoOfPort[MAX_NUM_OF_PORT_SOCKET];

	OMX_PTR FrameBufferBaseAddr;
	OMX_U32 FrameBufferSize;
	OMX_U32 FrameBufferCount;
	queue_t *FrameBufferQueue;
	tsem_t *FrameBufferSem;
	pthread_mutex_t mutex;
} OMX_GOP_INFO;

typedef struct {
	OMX_BOOL bEn;
	OMX_U8 ColorKeyIndex;
} FB_GOP_COLORKEY_INDEX_CONFIG;

typedef struct OMX_CONFIG_GOP {
	OMX_U32 nSize;
	OMX_VERSIONTYPE nVersion;
	OMX_U32 nPortIndex;
	OMX_BOOL bInitGOP;
	OMX_BOOL bStretchMode;
	OMX_BOOL bEnableInvColor;
	OMX_U32 InvColorThreshold;
	OMX_U32 nFrameBufferPitch;
	struct fb_var_screeninfo *hVScreenInfo;
	FB_GOP_RESOLUTION_STRETCH_H_CONFIG *hStretchConfig;
	FB_GOP_ALPHA_CONFIG *hAlphaConfig;
	FB_GOP_COLORKEY_INDEX_CONFIG *hColorKeyIndexConfig;
	FB_GOP_PaletteEntry *hPaletteEntry;
	FB_GOP_INVCOLOR_SCALER_CONFIG *hSCLConfig;
	OMX_GOP_FB_INFO *hFrameBufferInfo;
} OMX_CONFIG_GOP;

OMX_ERRORTYPE OMX_GOP_GetFScreenInfo(OMX_GOP_INFO *hGopInfo, struct fb_fix_screeninfo *hFScreenInfo);
OMX_ERRORTYPE OMX_GOP_GetVScreenInfo(OMX_GOP_INFO *hGopInfo, struct fb_var_screeninfo *hVScreenInfo);
OMX_ERRORTYPE OMX_GOP_SetVScreenInfo(OMX_GOP_INFO *hGopInfo, struct fb_var_screeninfo *hVScreenInfo);
OMX_ERRORTYPE OMX_GOP_GetStretchConfig(OMX_GOP_INFO *hGopInfo, FB_GOP_RESOLUTION_STRETCH_H_CONFIG *hStretchConfig);
OMX_ERRORTYPE OMX_GOP_SetStretchConfig(OMX_GOP_INFO *hGopInfo, FB_GOP_RESOLUTION_STRETCH_H_CONFIG *hStretchConfig);
OMX_ERRORTYPE OMX_GOP_SetGWin(OMX_GOP_INFO *hGopInfo, FB_GOP_GWIN_CONFIG *hGWinConfig);
OMX_ERRORTYPE OMX_GOP_GetEnableGop(OMX_GOP_INFO *hGopInfo, OMX_BOOL *hEnable);
OMX_ERRORTYPE OMX_GOP_SetEnableGop(OMX_GOP_INFO *hGopInfo, OMX_BOOL bEnable);
OMX_ERRORTYPE OMX_GOP_GetAlpha(OMX_GOP_INFO *hGopInfo, FB_GOP_ALPHA_CONFIG *hAlphaConfig);
OMX_ERRORTYPE OMX_GOP_SetAlpha(OMX_GOP_INFO *hGopInfo, FB_GOP_ALPHA_CONFIG *hAlphaConfig);
OMX_ERRORTYPE OMX_GOP_GetColorKey(OMX_GOP_INFO *hGopInfo, FB_GOP_COLORKEY_CONFIG *hColorKeyConfig);
OMX_ERRORTYPE OMX_GOP_GetColorKeyIndex(OMX_GOP_INFO *hGopInfo, FB_GOP_COLORKEY_INDEX_CONFIG *hColorKeyIndexConfig);
OMX_ERRORTYPE OMX_GOP_SetColorKey(OMX_GOP_INFO *hGopInfo, FB_GOP_COLORKEY_CONFIG *hColorKeyConfig);
OMX_ERRORTYPE OMX_GOP_SetColorKeyIndex(OMX_GOP_INFO *hGopInfo, FB_GOP_COLORKEY_INDEX_CONFIG *hColorKeyIndexConfig);
OMX_ERRORTYPE OMX_GOP_GetPaletteEntry(OMX_GOP_INFO *hGopInfo, FB_GOP_PaletteEntry **PaletteEntry);
OMX_ERRORTYPE OMX_GOP_SetPaletteEntry(OMX_GOP_INFO *hGopInfo, FB_GOP_PaletteEntry *PaletteEntry);
OMX_ERRORTYPE OMX_GOP_SetEnableInvColor(OMX_GOP_INFO *hGopInfo, OMX_BOOL bEnable);
OMX_ERRORTYPE OMX_GOP_SetInvColorLevel(OMX_GOP_INFO *hGopInfo, OMX_U32 InvThreshold);
OMX_ERRORTYPE OMX_GOP_SetAEConfig(OMX_GOP_INFO *hGopInfo, FB_GOP_INVCOLOR_AE_CONFIG *hAEConfig);
OMX_ERRORTYPE OMX_GOP_UpdateAEConfig(OMX_GOP_INFO *hGopInfo);
OMX_ERRORTYPE OMX_GOP_SetAEInfo(OMX_GOP_INFO *hGopInfo, FB_GOP_SW_INV_TABLE *hAEInfo, OMX_U32 nPortIndex);
OMX_ERRORTYPE OMX_GOP_SetSCLConfig(OMX_GOP_INFO *hGopInfo, FB_GOP_INVCOLOR_SCALER_CONFIG *hSCLConfig);
OMX_ERRORTYPE OMX_GOP_GetFBforPort(OMX_GOP_INFO *hGopInfo, OMX_GOP_FB_INFO **hFrameBufferInfo, OMX_U32 nPortIndex);
OMX_ERRORTYPE OMX_GOP_SetFBforPort(OMX_GOP_INFO *hGopInfo, OMX_GOP_FB_INFO *hFrameBufferInfo, OMX_U32 nSocketIndex);
OMX_ERRORTYPE OMX_GOP_PanDisplay(OMX_GOP_INFO *hGopInfo, OMX_GOP_FB_INFO *hFrameBufferInfo);
OMX_ERRORTYPE OMX_GOP_Reset(OMX_GOP_INFO *hGopInfo, OMX_STRING GopDriverPath, OMX_U32 GopFrameBufferCount);
OMX_ERRORTYPE OMX_GOP_InitInvColor(OMX_GOP_INFO *hGopInfo, OMX_CONFIG_GOP *hGopConfig);

OMX_ERRORTYPE OMX_GOP_SetConfig(OMX_GOP_INFO *hGopInfo, OMX_CONFIG_GOP *hGopConfig);
OMX_ERRORTYPE OMX_GOP_Init(OMX_GOP_INFO *hGopInfo, OMX_STRING GopDriverPath, OMX_U32 GopFrameBufferCount, OMX_U32 nFBWidth, OMX_U32 nFBHeight);
OMX_ERRORTYPE OMX_GOP_Deinit(OMX_GOP_INFO *hGopInfo);

#endif
