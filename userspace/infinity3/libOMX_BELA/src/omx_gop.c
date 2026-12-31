#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include "omxcore.h"
#include "queue.h"
#include "tsemaphore.h"
#include "omx_gop.h"

#define ARGB(v) {{(v) & 0xff, ((v) >> 8) & 0xff, ((v) >> 16) & 0xff, 0xff}}

static FB_GOP_PaletteEntry OMXPalette[GOP_PALETTE_ENTRY_NUM] = {
  ARGB(0x000000), ARGB(0x800000), ARGB(0x008000), ARGB(0x808000), ARGB(0x000080), ARGB(0x800080), ARGB(0x008080), ARGB(0xc0c0c0),
  ARGB(0xc0dcc0), ARGB(0xa6caf0), ARGB(0x402000), ARGB(0x602000), ARGB(0x802000), ARGB(0xa02000), ARGB(0xc02000), ARGB(0xe02000),
  ARGB(0x004000), ARGB(0x204000), ARGB(0x404000), ARGB(0x604000), ARGB(0x804000), ARGB(0xa04000), ARGB(0xc04000), ARGB(0xe04000),
  ARGB(0x006000), ARGB(0x206000), ARGB(0x406000), ARGB(0x606000), ARGB(0x806000), ARGB(0xa06000), ARGB(0xc06000), ARGB(0xe06000),
  ARGB(0x008000), ARGB(0x208000), ARGB(0x408000), ARGB(0x608000), ARGB(0x808000), ARGB(0xa08000), ARGB(0xc08000), ARGB(0xe08000),
  ARGB(0x00a000), ARGB(0x20a000), ARGB(0x40a000), ARGB(0x60a000), ARGB(0x80a000), ARGB(0xa0a000), ARGB(0xc0a000), ARGB(0xe0a000),
  ARGB(0x00c000), ARGB(0x20c000), ARGB(0x40c000), ARGB(0x60c000), ARGB(0x80c000), ARGB(0xa0c000), ARGB(0xc0c000), ARGB(0xe0c000),
  ARGB(0x00e000), ARGB(0x20e000), ARGB(0x40e000), ARGB(0x60e000), ARGB(0x80e000), ARGB(0xa0e000), ARGB(0xc0e000), ARGB(0xe0e000),
  ARGB(0x000040), ARGB(0x200040), ARGB(0x400040), ARGB(0x600040), ARGB(0x800040), ARGB(0xa00040), ARGB(0xc00040), ARGB(0xe00040),
  ARGB(0x002040), ARGB(0x202040), ARGB(0x402040), ARGB(0x602040), ARGB(0x802040), ARGB(0xa02040), ARGB(0xc02040), ARGB(0xe02040),
  ARGB(0x004040), ARGB(0x204040), ARGB(0x404040), ARGB(0x604040), ARGB(0x804040), ARGB(0xa04040), ARGB(0xc04040), ARGB(0xe04040),
  ARGB(0x006040), ARGB(0x206040), ARGB(0x406040), ARGB(0x606040), ARGB(0x806040), ARGB(0xa06040), ARGB(0xc06040), ARGB(0xe06040),
  ARGB(0x008040), ARGB(0x208040), ARGB(0x408040), ARGB(0x608040), ARGB(0x808040), ARGB(0xa08040), ARGB(0xc08040), ARGB(0xe08040),
  ARGB(0x00a040), ARGB(0x20a040), ARGB(0x40a040), ARGB(0x60a040), ARGB(0x80a040), ARGB(0xa0a040), ARGB(0xc0a040), ARGB(0xe0a040),
  ARGB(0x00c040), ARGB(0x20c040), ARGB(0x40c040), ARGB(0x60c040), ARGB(0x80c040), ARGB(0xa0c040), ARGB(0xc0c040), ARGB(0xe0c040),
  ARGB(0x00e040), ARGB(0x20e040), ARGB(0x40e040), ARGB(0x60e040), ARGB(0x80e040), ARGB(0xa0e040), ARGB(0xc0e040), ARGB(0xe0e040),
  ARGB(0x000080), ARGB(0x200080), ARGB(0x400080), ARGB(0x600080), ARGB(0x800080), ARGB(0xa00080), ARGB(0xc00080), ARGB(0xe00080),
  ARGB(0x002080), ARGB(0x202080), ARGB(0x402080), ARGB(0x602080), ARGB(0x802080), ARGB(0xa02080), ARGB(0xc02080), ARGB(0xe02080),
  ARGB(0x004080), ARGB(0x204080), ARGB(0x404080), ARGB(0x604080), ARGB(0x804080), ARGB(0xa04080), ARGB(0xc04080), ARGB(0xe04080),
  ARGB(0x006080), ARGB(0x206080), ARGB(0x406080), ARGB(0x606080), ARGB(0x806080), ARGB(0xa06080), ARGB(0xc06080), ARGB(0xe06080),
  ARGB(0x008080), ARGB(0x208080), ARGB(0x408080), ARGB(0x608080), ARGB(0x808080), ARGB(0xa08080), ARGB(0xc08080), ARGB(0xe08080),
  ARGB(0x00a080), ARGB(0x20a080), ARGB(0x40a080), ARGB(0x60a080), ARGB(0x80a080), ARGB(0xa0a080), ARGB(0xc0a080), ARGB(0xe0a080),
  ARGB(0x00c080), ARGB(0x20c080), ARGB(0x40c080), ARGB(0x60c080), ARGB(0x80c080), ARGB(0xa0c080), ARGB(0xc0c080), ARGB(0xe0c080),
  ARGB(0x00e080), ARGB(0x20e080), ARGB(0x40e080), ARGB(0x60e080), ARGB(0x80e080), ARGB(0xa0e080), ARGB(0xc0e080), ARGB(0xe0e080),
  ARGB(0x0000c0), ARGB(0x2000c0), ARGB(0x4000c0), ARGB(0x6000c0), ARGB(0x8000c0), ARGB(0xa000c0), ARGB(0xc000c0), ARGB(0xe000c0),
  ARGB(0x0020c0), ARGB(0x2020c0), ARGB(0x4020c0), ARGB(0x6020c0), ARGB(0x8020c0), ARGB(0xa020c0), ARGB(0xc020c0), ARGB(0xe020c0),
  ARGB(0x0040c0), ARGB(0x2040c0), ARGB(0x4040c0), ARGB(0x6040c0), ARGB(0x8040c0), ARGB(0xa040c0), ARGB(0xc040c0), ARGB(0xe040c0),
  ARGB(0x0060c0), ARGB(0x2060c0), ARGB(0x4060c0), ARGB(0x6060c0), ARGB(0x8060c0), ARGB(0xa060c0), ARGB(0xc060c0), ARGB(0xe060c0),
  ARGB(0x0080c0), ARGB(0x2080c0), ARGB(0x4080c0), ARGB(0x6080c0), ARGB(0x8080c0), ARGB(0xa080c0), ARGB(0xc080c0), ARGB(0xe080c0),
  ARGB(0x00a0c0), ARGB(0x20a0c0), ARGB(0x40a0c0), ARGB(0x60a0c0), ARGB(0x80a0c0), ARGB(0xa0a0c0), ARGB(0xc0a0c0), ARGB(0xe0a0c0),
  ARGB(0x00c0c0), ARGB(0x20c0c0), ARGB(0x40c0c0), ARGB(0x60c0c0), ARGB(0x80c0c0), ARGB(0xa0c0c0), ARGB(0xfffbf0), ARGB(0xa0a0a4),
  ARGB(0x808080), ARGB(0xff0000), ARGB(0x00ff00), ARGB(0xffff00), ARGB(0x0000ff), ARGB(0xff00ff), ARGB(0x00ffff), ARGB(0xffffff),
};

OMX_ERRORTYPE OMX_GOP_GetFScreenInfo(OMX_GOP_INFO* hGopInfo, struct fb_fix_screeninfo* hFScreenInfo)
{
  if (ioctl(hGopInfo->fbfd, FBIOGET_FSCREENINFO, &hGopInfo->FScreenInfo)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Get FScreenInfo failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetVScreenInfo(OMX_GOP_INFO* hGopInfo, struct fb_var_screeninfo* hVScreenInfo)
{
  if (ioctl(hGopInfo->fbfd, FBIOGET_VSCREENINFO, hVScreenInfo)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Get VScreenInfo failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get VScreenInfo %dx%d, %d bpp\n",
    hVScreenInfo->xres, hVScreenInfo->yres, hVScreenInfo->bits_per_pixel);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetVScreenInfo(OMX_GOP_INFO* hGopInfo, struct fb_var_screeninfo* hVScreenInfo)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "Put VScreenInfo %dx%d, %d bpp\n",
    hVScreenInfo->xres, hVScreenInfo->yres, hVScreenInfo->bits_per_pixel);
  if (ioctl(hGopInfo->fbfd, FBIOPUT_VSCREENINFO, hVScreenInfo)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Put VScreenInfo failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetStretchConfig(OMX_GOP_INFO* hGopInfo, FB_GOP_RESOLUTION_STRETCH_H_CONFIG* hStretchConfig)
{
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_GETGENERALCONFIG, hStretchConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Get Stretch Config failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Stretch Config GOP = %ldx%ld, Display = %ldx%ld, BufferMode = %d, Ratio = %d\n",
    __func__, __LINE__, hStretchConfig->u32Width, hStretchConfig->u32Height,
    hStretchConfig->u32DisplayWidth, hStretchConfig->u32DisplayHeight,
    hStretchConfig->enBufferNum, hStretchConfig->enStretchH_Ratio);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetStretchConfig(OMX_GOP_INFO* hGopInfo, FB_GOP_RESOLUTION_STRETCH_H_CONFIG* hStretchConfig)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Stretch Config GOP = %ldx%ld, Display = %ldx%ld, BufferMode = %d, Ratio = %d\n",
    __func__, __LINE__, hStretchConfig->u32Width, hStretchConfig->u32Height,
    hStretchConfig->u32DisplayWidth, hStretchConfig->u32DisplayHeight,
    hStretchConfig->enBufferNum, hStretchConfig->enStretchH_Ratio);
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETGENERALCONFIG, hStretchConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Set Stretch Config failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetGWin(OMX_GOP_INFO* hGopInfo, FB_GOP_GWIN_CONFIG* hGWinConfig)
{
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Set GWin start = (%d,%d) , end = (%d,%d)\n",
    __func__, __LINE__, hGWinConfig->u18HStart, hGWinConfig->u18VStart, hGWinConfig->u18HEnd, hGWinConfig->u18VEnd);
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETGWININFO, hGWinConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Set GWin failed.\n", __func__);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetEnableGop(OMX_GOP_INFO* hGopInfo, OMX_BOOL* hEnable)
{
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_GETENABLEGOP, hEnable)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Error get ENABLE GOP information.\n", __func__);
    return OMX_ErrorUndefined;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get enableGOP = %d\n", *hEnable);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetEnableGop(OMX_GOP_INFO* hGopInfo, OMX_BOOL bEnable)
{
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Set enableGOP = %d\n", bEnable);
  if (hGopInfo->bEnableGOP == bEnable)
    return OMX_ErrorNone;

  hGopInfo->bEnableGOP = bEnable;
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETENABLEGOP, &hGopInfo->bEnableGOP)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Error set ENABLE GOP information.\n", __func__);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetAlpha(OMX_GOP_INFO* hGopInfo, FB_GOP_ALPHA_CONFIG* hAlphaConfig)
{
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_GETALPHA, hAlphaConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot get GOP Alpha info!\n");
    return OMX_ErrorUndefined;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get GOP Alpha: bEn = %d, alpha_type = %d, alpha_value = %d \n",
    hAlphaConfig->bEn, hAlphaConfig->enAlphaType, hAlphaConfig->u8Alpha);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetAlpha(OMX_GOP_INFO* hGopInfo, FB_GOP_ALPHA_CONFIG* hAlphaConfig)
{
  FB_GOP_ALPHA_CONFIG AlphaConfig = {0};

  if (hAlphaConfig == NULL)
    hAlphaConfig = &AlphaConfig;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Set GOP Alpha: bEn = %d, alpha_type = %d, alpha_value = %d \n",
    hAlphaConfig->bEn, hAlphaConfig->enAlphaType, hAlphaConfig->u8Alpha);
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETALPHA, hAlphaConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set GOP Alpha!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetColorKey(OMX_GOP_INFO* hGopInfo, FB_GOP_COLORKEY_CONFIG* hColorKeyConfig)
{
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_GETCOLORKEY, hColorKeyConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot get Colorkey!\n");
    return OMX_ErrorUndefined;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get Colorkey: bEn = %d, red = %d, green = %d, blue = %d\n",
    hColorKeyConfig->bEn, hColorKeyConfig->u8R, hColorKeyConfig->u8G, hColorKeyConfig->u8B);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_GetColorKeyIndex(OMX_GOP_INFO* hGopInfo, FB_GOP_COLORKEY_INDEX_CONFIG* hColorKeyIndexConfig)
{
  FB_GOP_COLORKEY_CONFIG ColorKeyConfig;
  OMX_U32 PaletteIndex;

  if (hColorKeyIndexConfig == NULL)
    return OMX_ErrorUndefined;

  OMX_GOP_GetColorKey(hGopInfo, &ColorKeyConfig);
  hColorKeyIndexConfig->bEn = ColorKeyConfig.bEn;
  for (PaletteIndex = 0; PaletteIndex < GOP_PALETTE_ENTRY_NUM; PaletteIndex++) {
    if (hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8R == ColorKeyConfig.u8R &&
        hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8G == ColorKeyConfig.u8G &&
        hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8B == ColorKeyConfig.u8B) {
      hColorKeyIndexConfig->ColorKeyIndex = PaletteIndex;
      break;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get ColorKey: bEn = %d, Index = %d\n",
    hColorKeyIndexConfig->bEn, hColorKeyIndexConfig->ColorKeyIndex);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetColorKey(OMX_GOP_INFO* hGopInfo, FB_GOP_COLORKEY_CONFIG* hColorKeyConfig)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "Set Colorkey: bEn = %d, red = %d, green = %d, blue = %d \n",
    hColorKeyConfig->bEn, hColorKeyConfig->u8R, hColorKeyConfig->u8G, hColorKeyConfig->u8B);
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETCOLORKEY, hColorKeyConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set ColorKey!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetColorKeyIndex(OMX_GOP_INFO* hGopInfo, FB_GOP_COLORKEY_INDEX_CONFIG* hColorKeyIndexConfig)
{
  FB_GOP_COLORKEY_CONFIG ColorKeyConfig = {0};
  FB_GOP_COLORKEY_INDEX_CONFIG ColorKeyIndexConfig = {0};

  if (hColorKeyIndexConfig == NULL)
    hColorKeyIndexConfig = &ColorKeyIndexConfig;
  ColorKeyConfig.bEn = hColorKeyIndexConfig->bEn;
  ColorKeyConfig.u8R = hGopInfo->PaletteEntry[hColorKeyIndexConfig->ColorKeyIndex].BGRA.u8R;
  ColorKeyConfig.u8G = hGopInfo->PaletteEntry[hColorKeyIndexConfig->ColorKeyIndex].BGRA.u8G;
  ColorKeyConfig.u8B = hGopInfo->PaletteEntry[hColorKeyIndexConfig->ColorKeyIndex].BGRA.u8B;
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "Set ColorKey: bEn = %d, Index = %d\n",
    hColorKeyIndexConfig->bEn, hColorKeyIndexConfig->ColorKeyIndex);
  return OMX_GOP_SetColorKey(hGopInfo, &ColorKeyConfig);
}

OMX_ERRORTYPE OMX_GOP_GetPaletteEntry(OMX_GOP_INFO* hGopInfo, FB_GOP_PaletteEntry** hPaletteEntry)
{
  *hPaletteEntry = hGopInfo->PaletteEntry;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Get PaletteEntry = %p\n", *hPaletteEntry);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetPaletteEntry(OMX_GOP_INFO* hGopInfo, FB_GOP_PaletteEntry* hPaletteEntry)
{
  OMX_U32 PaletteIndex;

  if (hPaletteEntry == NULL)
    hPaletteEntry = OMXPalette;
  memcpy(hGopInfo->PaletteEntry, hPaletteEntry, sizeof(hGopInfo->PaletteEntry));
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "Set PaletteEntry = %p\n", hGopInfo->PaletteEntry);
  for (PaletteIndex = 0; PaletteIndex < GOP_PALETTE_ENTRY_NUM; PaletteIndex++)
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Set GOP Colorkey: PaletteIndex = %3lu, red = %3d, green = %3d, blue = %3d, Alpha = %3d\n",
      PaletteIndex, hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8R, hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8G,
      hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8B, hGopInfo->PaletteEntry[PaletteIndex].BGRA.u8A);
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETPALETTE, hGopInfo->PaletteEntry)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set Palette!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetEnableInvColor(OMX_GOP_INFO* hGopInfo, OMX_BOOL bEnable)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: bEnable = %d, bEnableInvColor = %d\n",
    __func__, __LINE__, bEnable, hGopInfo->bEnableInvColor);
  hGopInfo->bEnableInvColor = bEnable;
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETENABLEINVCOLOR, &hGopInfo->bEnableInvColor)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set enable InvColor!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetInvColorLevel(OMX_GOP_INFO* hGopInfo, OMX_U32 Threshold)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Threshold = %lu, InvColorThreshold = %lu\n",
    __func__, __LINE__, Threshold, hGopInfo->InvColorThreshold);
  hGopInfo->InvColorThreshold = Threshold;
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETYTHRES, &hGopInfo->InvColorThreshold)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set Threshold!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_UpdateAEConfig(OMX_GOP_INFO* hGopInfo)
{
  FB_GOP_INVCOLOR_AE_CONFIG AEConfig;

  if (ioctl(hGopInfo->fbfd, IOCTL_FB_AUTOUPDATEAE, &AEConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Update AE Config!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetAEInfo(OMX_GOP_INFO* hGopInfo, FB_GOP_SW_INV_TABLE* hAEInfo, OMX_U32 nPortIndex)
{
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: nPortIndex = %lu, hAEInfo = %p, invTable = %p, size = %d\n",
    __func__, __LINE__, nPortIndex, hAEInfo, hAEInfo->invTable, hAEInfo->size);
  if (hGopInfo->bEnableInvColor == OMX_FALSE) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Inverse Color is disabled.\n", __func__, __LINE__);
    return OMX_ErrorUndefined;
  }
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SWINVTABLE, hAEInfo)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set SetAEInfo! errno = %d\n", errno);
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetSCLConfig(OMX_GOP_INFO* hGopInfo, FB_GOP_INVCOLOR_SCALER_CONFIG* hSCLConfig)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: SCLConfig bScalingEn = %d, WxH = %lux%lu, bCropEn = %d, start = (%lu,%lu) , end = (%lu,%lu)\n",
    __func__, __LINE__, hSCLConfig->bScalingEn, hSCLConfig->u32ScalerWidth, hSCLConfig->u32ScalerHeight,
    hSCLConfig->bCropEn, hSCLConfig->u32CropXstart, hSCLConfig->u32CropYstart,
    hSCLConfig->u32CropXend, hSCLConfig->u32CropYend);
  if (hGopInfo->bEnableInvColor == OMX_FALSE) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Inverse Color is disabled.\n", __func__, __LINE__);
    return OMX_ErrorUndefined;
  }
  if (ioctl(hGopInfo->fbfd, IOCTL_FB_SETSCALERCONFIG, hSCLConfig)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot Set SCLConfig!\n");
    return OMX_ErrorUndefined;
  }
  return OMX_ErrorNone;
}

/** Take a free frame buffer to draw into; its mutex stays locked until OMX_GOP_SetFBforPort
 */
OMX_ERRORTYPE OMX_GOP_GetFBforPort(OMX_GOP_INFO* hGopInfo, OMX_GOP_FB_INFO** hFrameBufferInfo, OMX_U32 nPortIndex)
{
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, hFrameBufferInfo = %p, PortIndex = %lu\n",
    __func__, __LINE__, hGopInfo, *hFrameBufferInfo, nPortIndex);
  pthread_mutex_lock(&hGopInfo->mutex);
  tsem_down(hGopInfo->FrameBufferSem);
  *hFrameBufferInfo = dequeue(hGopInfo->FrameBufferQueue);
  pthread_mutex_unlock(&hGopInfo->mutex);

  pthread_mutex_lock(&(*hFrameBufferInfo)->mutex);
  (*hFrameBufferInfo)->State = FB_IS_DRAWING;
  (*hFrameBufferInfo)->PortIndex = nPortIndex;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "<GOP%d> Free -> Drawing FB<%p>, Index<%d>, Port<%d>, Addr<%p>\n",
    hGopInfo->nDevId, *hFrameBufferInfo, (int)(*hFrameBufferInfo)->Index, (int)(*hFrameBufferInfo)->PortIndex,
    (*hFrameBufferInfo)->Addr);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_SetFBforPort(OMX_GOP_INFO* hGopInfo, OMX_GOP_FB_INFO* hFrameBufferInfo, OMX_U32 nSocketIndex)
{
  OMX_GOP_FB_INFO* hLatestFrameBufferInfo;

  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, hFrameBufferInfo = %p, nSocketIndex = %lu\n",
    __func__, __LINE__, hGopInfo, hFrameBufferInfo, nSocketIndex);

  if (hGopInfo->FrameBufferCount == 1) {
    hFrameBufferInfo->State = FB_IS_FREE;
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, Drawing -> Free FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hFrameBufferInfo, hFrameBufferInfo->Index, hFrameBufferInfo->PortIndex,
      hFrameBufferInfo->Addr, hFrameBufferInfo->State);
    pthread_mutex_unlock(&hFrameBufferInfo->mutex);
    queue(hGopInfo->FrameBufferQueue, hFrameBufferInfo);
    tsem_up(hGopInfo->FrameBufferSem);
    return OMX_ErrorNone;
  }

  hFrameBufferInfo->State = FB_IS_READY;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "<GOP%d> Drawing -> Ready FB<%p>, Index<%d>, Port<%d>, Addr<%p>\n",
    hGopInfo->nDevId, hFrameBufferInfo, (int)hFrameBufferInfo->Index, (int)hFrameBufferInfo->PortIndex, hFrameBufferInfo->Addr);
  pthread_mutex_unlock(&hFrameBufferInfo->mutex);

  pthread_mutex_lock(&hGopInfo->mutex);
  hLatestFrameBufferInfo = hGopInfo->hLatestFrameBufferInfoOfPort[nSocketIndex];
  if (hLatestFrameBufferInfo != NULL) {
    pthread_mutex_lock(&hLatestFrameBufferInfo->mutex);
    hLatestFrameBufferInfo->State = FB_IS_FREE;
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, Ready -> Free FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hLatestFrameBufferInfo, hLatestFrameBufferInfo->Index, hLatestFrameBufferInfo->PortIndex,
      hLatestFrameBufferInfo->Addr, hLatestFrameBufferInfo->State);
    pthread_mutex_unlock(&hLatestFrameBufferInfo->mutex);
    queue(hGopInfo->FrameBufferQueue, hLatestFrameBufferInfo);
    tsem_up(hGopInfo->FrameBufferSem);
  }
  hGopInfo->hLatestFrameBufferInfoOfPort[nSocketIndex] = hFrameBufferInfo;
  pthread_mutex_unlock(&hGopInfo->mutex);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_PanDisplay(OMX_GOP_INFO* hGopInfo, OMX_GOP_FB_INFO* hFrameBufferInfo)
{
  OMX_GOP_FB_INFO* hDisplayingFrameBufferInfo = hGopInfo->hDisplayingFrameBufferInfo;

  if (hGopInfo->FrameBufferCount == 1)
    return OMX_ErrorNone;
  if (hFrameBufferInfo == hDisplayingFrameBufferInfo)
    return OMX_ErrorNone;
  if (hFrameBufferInfo == NULL || hFrameBufferInfo->State != FB_IS_READY) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s LINE %d: hGopInfo = %p Invalid Display FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hFrameBufferInfo, hFrameBufferInfo->Index, hFrameBufferInfo->PortIndex,
      hFrameBufferInfo->Addr, hFrameBufferInfo->State);
    return OMX_ErrorUndefined;
  }

  pthread_mutex_lock(&hFrameBufferInfo->mutex);
  hFrameBufferInfo->State = FB_IN_DISPLAY;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, Ready -> Display FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
    __func__, __LINE__, hGopInfo, hFrameBufferInfo, hFrameBufferInfo->Index, hFrameBufferInfo->PortIndex,
    hFrameBufferInfo->Addr, hFrameBufferInfo->State);
  pthread_mutex_unlock(&hFrameBufferInfo->mutex);

  hGopInfo->VScreenInfo.yoffset = hGopInfo->VScreenInfo.yres * hFrameBufferInfo->Index;
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "<GOP%d>[%d] yoffset<%d>\n",
    hGopInfo->nDevId, (int)hFrameBufferInfo->Index, hGopInfo->VScreenInfo.yoffset);
  if (ioctl(hGopInfo->fbfd, FBIOPAN_DISPLAY, &hGopInfo->VScreenInfo)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] Error FBIOPAN_DISPLAY failed.\n", __func__);
    return OMX_ErrorUndefined;
  }

  if (hDisplayingFrameBufferInfo != NULL) {
    pthread_mutex_lock(&hDisplayingFrameBufferInfo->mutex);
    hDisplayingFrameBufferInfo->State = FB_IS_READY;
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: hGopInfo = %p, Display -> Ready FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hDisplayingFrameBufferInfo, hDisplayingFrameBufferInfo->Index, hDisplayingFrameBufferInfo->PortIndex,
      hDisplayingFrameBufferInfo->Addr, hDisplayingFrameBufferInfo->State);
    pthread_mutex_unlock(&hDisplayingFrameBufferInfo->mutex);
  }
  hGopInfo->hDisplayingFrameBufferInfo = hFrameBufferInfo;
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_Reset(OMX_GOP_INFO* hGopInfo, OMX_STRING GopDriverPath, OMX_U32 GopFrameBufferCount)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: DriverPath = %s\n", __func__, __LINE__, GopDriverPath);
  OMX_GOP_Init(hGopInfo, GopDriverPath, GopFrameBufferCount, 32, 32);
  OMX_GOP_Deinit(hGopInfo);
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP> hGopInfo %p reset done.\n", hGopInfo);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_InitInvColor(OMX_GOP_INFO* hGopInfo, OMX_CONFIG_GOP* hGopConfig)
{
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: bEnableInvColor = %d, InvColorThreshold = %lu\n",
    __func__, __LINE__, hGopInfo->bEnableInvColor, hGopConfig->InvColorThreshold);
  OMX_GOP_UpdateAEConfig(hGopInfo);
  OMX_GOP_SetInvColorLevel(hGopInfo, hGopConfig->InvColorThreshold);
  OMX_GOP_SetEnableInvColor(hGopInfo, hGopConfig->bEnableInvColor);
  hGopInfo->SCLConfig.bScalingEn = OMX_TRUE;
  hGopInfo->SCLConfig.u32ScalerWidth = hGopInfo->VScreenInfo.xres;
  hGopInfo->SCLConfig.u32ScalerHeight = hGopInfo->VScreenInfo.yres;
  hGopInfo->SCLConfig.bCropEn = OMX_FALSE;
  OMX_GOP_SetSCLConfig(hGopInfo, &hGopInfo->SCLConfig);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_Init(OMX_GOP_INFO* hGopInfo, OMX_STRING sGopDriverPath, OMX_U32 nGopFrameBufferCount, OMX_U32 nFBWidth, OMX_U32 nFBHeight)
{
  OMX_U32 nIndex;
  OMX_ERRORTYPE err = OMX_ErrorNone;
  OMX_CONFIG_GOP GopConfig;
  char Key[32] = "mstar.omx.gop.disable";
  char Value[32] = "";
  FB_GOP_ALPHA_CONFIG AlphaConfig;

  _OMX_PropertyGet(Key, Value, "0");
  if (!strcmp(Value, "1")) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP> Skip since [%s] = %s.\n", Key, Value);
    err = OMX_ErrorUndefined;
    goto ERROR;
  }
  if (hGopInfo->bInitGOP == OMX_TRUE) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP> hGopInfo %p already be inited.\n", hGopInfo);
    err = OMX_ErrorUndefined;
    goto ERROR;
  }

  memset(hGopInfo, 0, sizeof(OMX_GOP_INFO));
  hGopInfo->fbfd = open(sGopDriverPath, O_RDWR);
  if (hGopInfo->fbfd <= 0) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP_ERR> can't open framebuffer dev. fd<%d>\n", hGopInfo->fbfd);
    err = OMX_ErrorUndefined;
    goto ERROR;
  }

  hGopInfo->nDevId = -1;
  if (!strcmp(rindex(sGopDriverPath, '/') + 1, "fb0"))
    hGopInfo->nDevId = 0;
  else if (!strcmp(rindex(sGopDriverPath, '/') + 1, "fb1"))
    hGopInfo->nDevId = 1;
  else if (!strcmp(rindex(sGopDriverPath, '/') + 1, "fb2"))
    hGopInfo->nDevId = 2;

  OMX_GOP_GetFScreenInfo(hGopInfo, &hGopInfo->FScreenInfo);
  OMX_GOP_GetVScreenInfo(hGopInfo, &hGopInfo->VScreenInfo);
  hGopInfo->VScreenInfo.xres = nFBWidth;
  hGopInfo->VScreenInfo.yres = nFBHeight;
  OMX_GOP_SetVScreenInfo(hGopInfo, &hGopInfo->VScreenInfo);

  hGopInfo->FrameBufferCount = nGopFrameBufferCount;
  hGopInfo->hDisplayingFrameBufferInfo = NULL;

  memset(&GopConfig, 0, sizeof(GopConfig));
  GopConfig.InvColorThreshold = DEFAULT_INV_COLOR_THRESHOLD;
  AlphaConfig.bEn = OMX_TRUE;
  AlphaConfig.enAlphaType = CONST_ALPHA;
  AlphaConfig.u8Alpha = 0;
  GopConfig.hAlphaConfig = &AlphaConfig;
  err = OMX_GOP_SetConfig(hGopInfo, &GopConfig);
  if (err != OMX_ErrorNone)
    goto ERROR;

  hGopInfo->FrameBufferSize = nFBWidth * nFBHeight * hGopInfo->VScreenInfo.bits_per_pixel / 8;
  hGopInfo->FrameBufferBaseAddr = mmap(0, hGopInfo->FrameBufferSize * nGopFrameBufferCount, PROT_READ | PROT_WRITE, MAP_SHARED, hGopInfo->fbfd, 0);
  if (hGopInfo->FrameBufferBaseAddr == MAP_FAILED) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP%d_ERR> failed to map framebuffer device to memory\n", hGopInfo->nDevId);
    err = OMX_ErrorInsufficientResources;
    goto ERROR;
  }
  memset(hGopInfo->FrameBufferBaseAddr, 0, hGopInfo->FrameBufferSize * hGopInfo->FrameBufferCount);

  hGopInfo->FrameBufferQueue = _OMX_Calloc(1, sizeof(queue_t));
  if (hGopInfo->FrameBufferQueue == NULL) {
    err = OMX_ErrorInsufficientResources;
    goto ERROR;
  }
  queue_init(hGopInfo->FrameBufferQueue);
  hGopInfo->FrameBufferSem = _OMX_Calloc(1, sizeof(tsem_t));
  if (hGopInfo->FrameBufferSem == NULL) {
    err = OMX_ErrorInsufficientResources;
    goto ERROR;
  }
  tsem_init(hGopInfo->FrameBufferSem, 0);

  for (nIndex = 0; nIndex < hGopInfo->FrameBufferCount; nIndex++) {
    hGopInfo->FrameBufferInfoList[nIndex] = _OMX_Calloc(1, sizeof(OMX_GOP_FB_INFO));
    if (hGopInfo->FrameBufferInfoList[nIndex] == NULL)
      break;
    hGopInfo->FrameBufferInfoList[nIndex]->Index = nIndex;
    hGopInfo->FrameBufferInfoList[nIndex]->PortIndex = OMX_VSPL_NULLPORT_INDEX;
    hGopInfo->FrameBufferInfoList[nIndex]->Addr = hGopInfo->FrameBufferBaseAddr + nIndex * hGopInfo->FrameBufferSize;
    hGopInfo->FrameBufferInfoList[nIndex]->State = FB_IS_FREE;
    pthread_mutex_init(&hGopInfo->FrameBufferInfoList[nIndex]->mutex, NULL);
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: hGopInfo = %p Alloc FB = %p, Index = %lu, Port = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hGopInfo->FrameBufferInfoList[nIndex], hGopInfo->FrameBufferInfoList[nIndex]->Index,
      hGopInfo->FrameBufferInfoList[nIndex]->PortIndex, hGopInfo->FrameBufferInfoList[nIndex]->Addr,
      hGopInfo->FrameBufferInfoList[nIndex]->State);
    queue(hGopInfo->FrameBufferQueue, hGopInfo->FrameBufferInfoList[nIndex]);
    tsem_up(hGopInfo->FrameBufferSem);
  }
  if (nIndex != hGopInfo->FrameBufferCount) {
    err = OMX_ErrorInsufficientResources;
    goto ERROR;
  }

  pthread_mutex_init(&hGopInfo->mutex, NULL);
  hGopInfo->bInitGOP = OMX_TRUE;
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP%d> hGopInfo %p has been inited with FrameBuffer<%d x %d>\n",
    hGopInfo->nDevId, hGopInfo, hGopInfo->VScreenInfo.xres, hGopInfo->VScreenInfo.yres);
  return OMX_ErrorNone;

ERROR:
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<GOP_ERR> %s faild with err<0x%x>\n", __func__, err);
  return err;
}

OMX_ERRORTYPE OMX_GOP_SetConfig(OMX_GOP_INFO* hGopInfo, OMX_CONFIG_GOP* hGopConfig)
{
  hGopInfo->bStretchMode = hGopConfig->bStretchMode;
  OMX_GOP_GetVScreenInfo(hGopInfo, &hGopInfo->VScreenInfo);
  OMX_GOP_SetPaletteEntry(hGopInfo, hGopConfig->hPaletteEntry);
  OMX_GOP_SetAlpha(hGopInfo, hGopConfig->hAlphaConfig);
  OMX_GOP_GetAlpha(hGopInfo, &hGopInfo->AlphaConfig);
  OMX_GOP_SetColorKeyIndex(hGopInfo, hGopConfig->hColorKeyIndexConfig);
  OMX_GOP_SetEnableGop(hGopInfo, OMX_TRUE);
  OMX_GOP_InitInvColor(hGopInfo, hGopConfig);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_Deinit(OMX_GOP_INFO* hGopInfo)
{
  int index;
  int err;

  if (hGopInfo == NULL || hGopInfo->bInitGOP == OMX_FALSE) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: Skip since hGopInfo %p already deinit.\n", __func__, hGopInfo);
    return OMX_ErrorUndefined;
  }

  pthread_mutex_lock(&hGopInfo->mutex);
  hGopInfo->bInitGOP = OMX_FALSE;
  OMX_GOP_SetEnableGop(hGopInfo, OMX_FALSE);
  OMX_GOP_SetEnableInvColor(hGopInfo, OMX_FALSE);

  for (index = 0; index < hGopInfo->FrameBufferCount; index++) {
    pthread_mutex_lock(&hGopInfo->FrameBufferInfoList[index]->mutex);
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: hGopInfo = %p Lock FB = %p, Index = %lu, PortIndex = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hGopInfo->FrameBufferInfoList[index], hGopInfo->FrameBufferInfoList[index]->Index,
      hGopInfo->FrameBufferInfoList[index]->PortIndex, hGopInfo->FrameBufferInfoList[index]->Addr,
      hGopInfo->FrameBufferInfoList[index]->State);
  }

  while (getquenelem(hGopInfo->FrameBufferQueue) > 0) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Clean FrameBuffer Queue since it isn't empty.\n", __func__, __LINE__);
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Dequeue FrameBuffer Queue, semval = %d, nelem = %d\n",
      __func__, __LINE__, hGopInfo->FrameBufferSem->semval, getquenelem(hGopInfo->FrameBufferQueue));
    tsem_down(hGopInfo->FrameBufferSem);
    dequeue(hGopInfo->FrameBufferQueue);
  }

  for (index = 0; index < hGopInfo->FrameBufferCount; index++) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: hGopInfo = %p Free FB = %p, Index = %lu, PortIndex = %lu, Addr = %p, State = %d\n",
      __func__, __LINE__, hGopInfo, hGopInfo->FrameBufferInfoList[index], hGopInfo->FrameBufferInfoList[index]->Index,
      hGopInfo->FrameBufferInfoList[index]->PortIndex, hGopInfo->FrameBufferInfoList[index]->Addr,
      hGopInfo->FrameBufferInfoList[index]->State);
    pthread_mutex_unlock(&hGopInfo->FrameBufferInfoList[index]->mutex);
    pthread_mutex_destroy(&hGopInfo->FrameBufferInfoList[index]->mutex);
    if (hGopInfo->FrameBufferInfoList[index]) {
      _OMX_Free(hGopInfo->FrameBufferInfoList[index]);
      hGopInfo->FrameBufferInfoList[index] = NULL;
    }
  }

  if (hGopInfo->FrameBufferQueue) {
    queue_deinit(hGopInfo->FrameBufferQueue);
    _OMX_Free(hGopInfo->FrameBufferQueue);
    hGopInfo->FrameBufferQueue = NULL;
  }
  if (hGopInfo->FrameBufferSem) {
    tsem_deinit(hGopInfo->FrameBufferSem);
    _OMX_Free(hGopInfo->FrameBufferSem);
    hGopInfo->FrameBufferSem = NULL;
  }

  err = munmap(hGopInfo->FrameBufferBaseAddr, hGopInfo->FrameBufferSize * hGopInfo->FrameBufferCount);
  if (err)
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s]Error: failed to mumap framebuffer device to memory\n", __func__);
  close(hGopInfo->fbfd);
  pthread_mutex_unlock(&hGopInfo->mutex);
  pthread_mutex_destroy(&hGopInfo->mutex);
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: hGopInfo %p deinit done.\n", __func__, hGopInfo);
  return OMX_ErrorNone;
}
