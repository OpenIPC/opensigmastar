#include "cam_os_wrapper.h"
#include "../../hal/common/inc/mhve_def.h"
#include "../../hal/i6c/fwVPU_if.h"
#include "../../hal/i6c/mhve_ios.h"
#include "../sstar_v2/inc/drv_codec40_common.h"
#include "inc/drv_venc_module.h"
#include "inc/drv_vcodec_common.h"
#include "inc/drv_venc_clk.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_ALLOC(ptr, size)     \
    do                               \
    {                                \
        g_s32VenMemAllcReleaseCnt++; \
        ptr = CamOsMemAlloc(size);   \
        if (ptr)                     \
            memset(ptr, 0, size);    \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define VCODEC_DEV_MAGIC_NUM 0x55AAAA55

MhalCodecDev *DrvVcodecGetVencDev(uint32 u32DevId);
MhalCodecDev *DrvVcodecAllocVencDev(uint32 u32DevId);
void DrvVcodecReleaseVencDev(uint32 u32DevId);
MhalCodecDev *DrvVcodecGetVdecDev(uint32 u32DevId);
MhalCodecDev *DrvVcodecAllocVdecDev(uint32 u32DevId);
void DrvVcodecReleaseVdecDev(uint32 u32DevId);
int DrvVcodecInitDev(void *pstDev, uint32 u32InternalCodec3DevId);
int DrvVcodecClockSpecialSourceDisable(uint32 u32ClkRate);
int DrvVcodecClockStringParser(const char *ps8Buf, size_t u32Count, u32 *pu32Rate, u32 *pu32DevId);
uint64 DrvVcodecTimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop);
void DrvVcodecCommonFuncReserve(void);

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

unsigned char g_bClkSpecialSourceDisable = 1;

ushort g_u16VenMiuPChn = 4;
ushort g_u16VdeMiuPChn = 0;

#undef MODULE_PARAM_PREFIX
#define MODULE_PARAM_PREFIX
module_param_named(VenMiuPChn, g_u16VenMiuPChn, ushort, 0644);
module_param_named(VdeMiuPChn, g_u16VdeMiuPChn, ushort, 0644);

MhalCodecDev *g_stMhalVencDev[E_VCODEC_VENC_DEVICE_ID_MAX] = {NULL};

MhalCodecDev *DrvVcodecGetVencDev(uint32 u32DevId)
{
    if (u32DevId >= E_VCODEC_VENC_DEVICE_ID_MAX)
    {
        VEN_ERR("[%s %d] u32DevId:%d OverFlow\n", __FUNCTION__, 70, u32DevId);
        return NULL;
    }

    return g_stMhalVencDev[u32DevId];
}

MhalCodecDev *DrvVcodecAllocVencDev(uint32 u32DevId)
{
    if (u32DevId >= E_VCODEC_VENC_DEVICE_ID_MAX)
    {
        VEN_ERR("[%s %d] u32DevId:%d OverFlow\n", __FUNCTION__, 80);
        return NULL;
    }

    if (g_stMhalVencDev[u32DevId] == NULL)
    {
        VEN_MEM_ALLOC(g_stMhalVencDev[u32DevId], sizeof(MhalCodecDev));
        if (g_stMhalVencDev[u32DevId] == NULL)
        {
            VEN_ERR("mem allocate fail [%s %d]\n", __FUNCTION__, 88);
            return NULL;
        }

        memset(g_stMhalVencDev[u32DevId], 0, sizeof(MhalCodecDev));
        g_stMhalVencDev[u32DevId]->s32MagicNum = VCODEC_DEV_MAGIC_NUM;
    }

    return g_stMhalVencDev[u32DevId];
}

void DrvVcodecReleaseVencDev(uint32 u32DevId)
{
    MhalCodecDev *pstMhalCodecDev;

    if (u32DevId >= E_VCODEC_VENC_DEVICE_ID_MAX)
    {
        VEN_ERR("[%s %d] u32DevId:%d OverFlow\n", __FUNCTION__, 102);
        return;
    }

    pstMhalCodecDev = g_stMhalVencDev[u32DevId];
    if (pstMhalCodecDev)
    {
        memset(pstMhalCodecDev, 0, sizeof(MhalCodecDev));
        VEN_MEM_FREE(pstMhalCodecDev);
        g_stMhalVencDev[u32DevId] = NULL;
    }
}

MhalCodecDev *DrvVcodecGetVdecDev(uint32 u32DevId)
{
    VEN_ERR("[%s %d] not support\n", __FUNCTION__, 124);
    return NULL;
}

MhalCodecDev *DrvVcodecAllocVdecDev(uint32 u32DevId)
{
    VEN_ERR("[%s %d] not support\n", __FUNCTION__, 150);
    return NULL;
}

void DrvVcodecReleaseVdecDev(uint32 u32DevId) {}

int DrvVcodecInitDev(void *pstDev, uint32 u32InternalCodec3DevId)
{
    struct venc_device *pstVencDev = (struct venc_device *)pstDev;

    pstVencDev->clkRate[E_VENC_CLK_TYPE_HW] = 0;
    pstVencDev->clkRate[E_VENC_CLK_TYPE_2NDPU] = 0;
    pstVencDev->clkRate[E_VENC_CLK_TYPE_AXI] = 0;
    pstVencDev->clkRate[E_VENC_CLK_TYPE_SCDN] = 0;
    pstVencDev->clkDefault[E_VENC_CLK_TYPE_HW] = CODEC_CLKGEN_384MHZ;
    pstVencDev->clkDefault[E_VENC_CLK_TYPE_2NDPU] = CODEC_CLKGEN_320MHZ;
    pstVencDev->clkDefault[E_VENC_CLK_TYPE_AXI] = CODEC_CLKGEN_320MHZ;
    pstVencDev->clkDefault[E_VENC_CLK_TYPE_SCDN] = CODEC_CLKGEN_480MHZ;
    pstVencDev->clkMax[E_VENC_CLK_TYPE_HW] = DrvVencGetMaxClk(E_VENC_CLK_TYPE_HW);
    pstVencDev->clkMax[E_VENC_CLK_TYPE_2NDPU] = DrvVencGetMaxClk(E_VENC_CLK_TYPE_2NDPU);
    pstVencDev->clkMax[E_VENC_CLK_TYPE_AXI] = DrvVencGetMaxClk(E_VENC_CLK_TYPE_AXI);
    pstVencDev->clkMax[E_VENC_CLK_TYPE_SCDN] = DrvVencGetMaxClk(E_VENC_CLK_TYPE_SCDN);
    pstVencDev->venpllSupport = 0;

    return 0;
}

int DrvVcodecClockSpecialSourceDisable(uint32 u32ClkRate)
{
    return 0;
}

int DrvVcodecClockStringParser(const char *ps8Buf, size_t u32Count, u32 *pu32Rate, u32 *pu32DevId)
{
    unsigned int u32Rate = 0;
    unsigned int u32DevId = 0;

    if (ps8Buf == NULL || u32Count == 0 || pu32Rate == NULL || pu32DevId == NULL)
    {
        VEN_ERR("ParseClockString error with NULL params\n");
        return -1;
    }

    if (u32Count > 256)
    {
        VEN_ERR("%s is too long, less than 256\n", ps8Buf);
        return -1;
    }

    sscanf(ps8Buf, "%u %u", &u32Rate, &u32DevId);
    *pu32Rate = u32Rate;
    *pu32DevId = u32DevId;

    return 0;
}

uint64 DrvVcodecTimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop)
{
    return (uint64)(pstStop->nSec - pstStart->nSec) * 1000000000 + ((uint64)pstStop->nNanoSec - pstStart->nNanoSec);
}

void DrvVcodecCommonFuncReserve(void) {}
