#include "cam_os_wrapper.h"
#include "inc/drv_venc_sys.h"
#include "../../hal/m6/common/inc/mhve_def.h"
#include "../../hal/m6/fwVPU_if.h"
#include "../../hal/m6/mhve_ios.h"
#include "../sstar_v2/inc/drv_codec40_common.h"
#include "inc/drv_venc_module.h"
#include "inc/drv_vcodec_common.h"
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_MEM_ALLOC(ptr, size)          \
    do                                    \
    {                                     \
        ven_mem_allc_release_cnt++;       \
        ptr = CamOsMemAlloc(size);        \
        if (ptr)                          \
            memset(ptr, 0, size);         \
    } while (0)

#define VEN_MEM_FREE(ptr)                 \
    do                                    \
    {                                     \
        CamOsMemRelease(ptr);             \
        ven_mem_allc_release_cnt--;       \
    } while (0)

int vcodec_clock_special_source_disable(unsigned int clk_rate);
uint64 CodecTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
void vcodec_common_func_reserve(void);
MhalCodecDev *MHAL_VENC_Get_GDev(void);
MhalCodecDev *MHAL_VENC_Alloc_GDev(void);
void MHAL_VENC_Release_GDev(void);
MhalCodecDev *MHAL_VDEC_Get_GDev(void);
MhalCodecDev *MHAL_VDEC_Alloc_GDev(void);
void MHAL_VDEC_Release_GDev(void);
int vcodec_init_device(void *pDev);

unsigned char g_clk_special_source_disable = 0;

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

ushort g_u16VenMiuPChn = 8;
ushort g_u16VdeMiuPChn = 8;

module_param_named(VenMiuPChn, g_u16VenMiuPChn, ushort, 0644);
module_param_named(VdeMiuPChn, g_u16VdeMiuPChn, ushort, 0644);

int vcodec_clock_special_source_disable(unsigned int clk_rate)
{
    return 0;
}

uint64 CodecTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (uint64)(stop->nSec - start->nSec) * 1000000000 + ((uint64)stop->nNanoSec - start->nNanoSec);
}

void vcodec_common_func_reserve(void)
{
    VEN_WRN("reserve function for build\n");
}

MhalCodecDev *g_sstar_v2_venc_dev = NULL;
MhalCodecDev *g_sstar_v2_vdec_dev = NULL;

MhalCodecDev *MHAL_VENC_Get_GDev(void)
{
    return g_sstar_v2_venc_dev;
}

MhalCodecDev *MHAL_VENC_Alloc_GDev(void)
{
    if (g_sstar_v2_venc_dev == NULL)
    {
        VEN_MEM_ALLOC(g_sstar_v2_venc_dev, sizeof(MhalCodecDev));
        if (g_sstar_v2_venc_dev == NULL)
        {
            VEN_ERR("mem allocate fail [%s %d]\n", __FUNCTION__, 91);
            return NULL;
        }

        memset(g_sstar_v2_venc_dev, 0, sizeof(MhalCodecDev));
    }

    return g_sstar_v2_venc_dev;
}

void MHAL_VENC_Release_GDev(void)
{
    MhalCodecDev *venc_dev = g_sstar_v2_venc_dev;

    if (venc_dev)
    {
        memset(venc_dev, 0, sizeof(MhalCodecDev));
        VEN_MEM_FREE(venc_dev);
        g_sstar_v2_venc_dev = NULL;
    }
}

MhalCodecDev *MHAL_VDEC_Get_GDev(void)
{
    return g_sstar_v2_vdec_dev;
}

MhalCodecDev *MHAL_VDEC_Alloc_GDev(void)
{
    if (g_sstar_v2_vdec_dev == NULL)
    {
        VEN_MEM_ALLOC(g_sstar_v2_vdec_dev, sizeof(MhalCodecDev));
        if (g_sstar_v2_vdec_dev == NULL)
        {
            VEN_ERR("mem allocate fail [%s %d]\n", __FUNCTION__, 120);
            return NULL;
        }

        memset(g_sstar_v2_vdec_dev, 0, sizeof(MhalCodecDev));
    }

    return g_sstar_v2_vdec_dev;
}

void MHAL_VDEC_Release_GDev(void)
{
    MhalCodecDev *venc_dev = g_sstar_v2_vdec_dev;

    if (venc_dev)
    {
        memset(venc_dev, 0, sizeof(MhalCodecDev));
        VEN_MEM_FREE(venc_dev);
        g_sstar_v2_vdec_dev = NULL;
    }
}

int vcodec_init_device(void *pDev)
{
    struct venc_device *venc_dev = (struct venc_device *)pDev;

    venc_dev->clk_rate = 0;
    venc_dev->clk_max = CODEC_CLKGEN_480MHZ;
    venc_dev->clk_2ndpu_max = CODEC_CLKGEN_480MHZ;
    venc_dev->clk_axi_max = CODEC_CLKGEN_480MHZ;
    venc_dev->venpll_support = 1;

    return 0;
}
