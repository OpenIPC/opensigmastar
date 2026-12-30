#ifndef _MHAL_CHIP_COMMON_RGN_DRV_INC_LINUX_RGN_DEBUG_H_
#define _MHAL_CHIP_COMMON_RGN_DRV_INC_LINUX_RGN_DEBUG_H_

#define HALRGNDBGLV 0x1
#define DRVRGNDBGLV 0x2
#define HLRGNDBGLV 0x4
#define DRV_RGN_DEBUG   (gbrgndbglv & DRVRGNDBGLV)
#define DRV_RGN_HLDEBUG (gbrgndbglv & HLRGNDBGLV)
#define DRVRGNERR(fmt, arg...)    CamOsPrintf(KERN_WARNING fmt, ##arg)
#define DRVRGNDBG(fmt, arg...)    (DRV_RGN_DEBUG ? CamOsPrintf(KERN_DEBUG fmt, ##arg) : DRV_RGN_DEBUG)
#define DRVRGNHLDBG(fmt, arg...)  (DRV_RGN_HLDEBUG ? CamOsPrintf(KERN_DEBUG fmt, ##arg) : DRV_RGN_HLDEBUG)
#define DRVRGNDBGERR(fmt, arg...) CamOsPrintf(KERN_DEBUG fmt, ##arg)


extern unsigned char gbrgndbglv;

#endif
