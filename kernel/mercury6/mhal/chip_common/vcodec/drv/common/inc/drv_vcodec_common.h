#ifndef _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VCODEC_COMMON_H_
#define _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VCODEC_COMMON_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

extern unsigned char g_clk_special_source_disable;

extern ushort g_u16VenMiuPChn;

extern ushort g_u16VdeMiuPChn;

enum codec_clk
{
    CODEC_CLKGEN_27MHZ = 27000000,
    CODEC_CLKGEN_108MHZ = 108000000,
    CODEC_CLKGEN_123MHZ = 123000000,
    CODEC_CLKGEN_123P4MHZ = 123400000,
    CODEC_CLKGEN_144MHZ = 144000000,
    CODEC_CLKGEN_160MHZ = 160000000,
    CODEC_CLKGEN_172MHZ = 172000000,
    CODEC_CLKGEN_172P8MHZ = 172800000,
    CODEC_CLKGEN_216MHZ = 216000000,
    CODEC_CLKGEN_192MHZ = 192000000,
    CODEC_CLKGEN_240MHZ = 240000000,
    CODEC_CLKGEN_288MHZ = 288000000,
    CODEC_CLKGEN_300MHZ = 300000000,
    CODEC_CLKGEN_312MHZ = 312000000,
    CODEC_CLKGEN_320MHZ = 320000000,
    CODEC_CLKGEN_324MHZ = 324000000,
    CODEC_CLKGEN_336MHZ = 336000000,
    CODEC_CLKGEN_345MHZ = 345000000,
    CODEC_CLKGEN_348MHZ = 348000000,
    CODEC_CLKGEN_380MHZ = 380000000,
    CODEC_CLKGEN_384MHZ = 384000000,
    CODEC_CLKGEN_420MHZ = 420000000,
    CODEC_CLKGEN_432MHZ = 432000000,
    CODEC_CLKGEN_468MHZ = 468000000,
    CODEC_CLKGEN_480MHZ = 480000000,
    CODEC_CLKGEN_504MHZ = 504000000,
    CODEC_CLKGEN_576MHZ = 576000000,
    CODEC_CLKGEN_600MHZ = 600000000,
    CODEC_CLKGEN_INVALID = -1,
};

int vcodec_clock_special_source_disable(unsigned int clk_rate);

uint64 CodecTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);

MhalCodecDev *MHAL_VENC_Get_GDev(void);

MhalCodecDev *MHAL_VENC_Alloc_GDev(void);

void MHAL_VENC_Release_GDev(void);

MhalCodecDev *MHAL_VDEC_Get_GDev(void);

MhalCodecDev *MHAL_VDEC_Alloc_GDev(void);

void MHAL_VDEC_Release_GDev(void);

int vcodec_init_device(void *pDev);

#endif
