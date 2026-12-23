#include "cam_os_wrapper.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../inc/drv_venc_module.h"
#include "../inc/drv_vcodec_common.h"
#include "../inc/drv_venc_clk.h"
#include "../inc/drv_venc_sys.h"
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "cam_fs_wrapper.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define MAX_CODEC_INST_NUM      64
#define SCL_FILTER_TABLE_SIZE   320
#define SCL_FILTER_TABLE_NUM    2
#define SCL_FILTER_PATH_LEN     128
#define SCDN_CUSTOM_TABLE_MASK  0x300
#define SCDN_CUSTOM_TABLE_VALUE 0x100
#define ENC_CHANGE_PARAM_RC     0x200

extern uint32 g_u32ScdnMode;

static inline ssize_t _DrvVcodecSysClockGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf,
                                            venc_clk_type_e eType, E_VCODEC_TYPE eCodecType);
static inline ssize_t _DrvVcodecSysClockSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                            const char *pu8Buf, size_t count, venc_clk_type_e eType,
                                            E_VCODEC_TYPE eCodecType);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_SYS;

static inline ssize_t _DrvVcodecSysClockGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf,
                                            venc_clk_type_e eType, E_VCODEC_TYPE eCodecType)
{
    int s32ClockIndexInClockDtsi;
    int s32VenpllIndexInClockDtsi;
    int s32Rate;
    ssize_t ret = 0;
    struct venc_device_node *pstVencDeviceNode = (struct venc_device_node *)pstDev->platform_data;
    struct venc_device *pstVencDev;
    struct clk *pstClock;
    struct clk *pstClk;
    struct clk_hw *pstClkHw;
    ssize_t byteW;
    int s32DevClkMax, s32DevClkRate;
    uint32 u32DevId;
    uint32 u32DevIdMax = (eCodecType == E_VCODEC_TYPE_ENC) ? E_VCODEC_VENC_DEVICE_ID_MAX : 0;

    for (u32DevId = 0; u32DevId < u32DevIdMax; u32DevId++)
    {
        uint32 u32InternalCodec3DevId = DrvVcodec40MhalDevId2CodecDevId(u32DevId, eCodecType == E_VCODEC_TYPE_DEC);

        if (u32InternalCodec3DevId >= E_VCODEC_DEVICE_ID_MAX)
        {
            VEN_ERR("%s:%d invalid u32Id=0x%x\n", __FUNCTION__, 258, u32InternalCodec3DevId);
            return 0;
        }

        pstVencDev = &pstVencDeviceNode->stVcodecDev[u32InternalCodec3DevId];
        pstClock = pstVencDev->clocks[eType];
        pstClkHw = __CamClkGetHw(pstClock);

        if (!pstVencDev || !pstClock || !pstClkHw)
        {
            VEN_ERR("venc_attr=%p pstVencDev=%p pstClock=%p pstClkHw=%p.\n", pstVencDev, pstClock, pstClkHw);
            return 0;
        }

        s32DevClkMax = pstVencDev->clkMax[eType];
        s32DevClkRate = pstVencDev->clkRate[eType] ? pstVencDev->clkRate[eType] : pstVencDev->clkDefault[eType];
        s32VenpllIndexInClockDtsi = DrvVencClkGetVenpllIndex(eType);

        byteW = sprintf(pu8Buf, "\n-------%s Device [%d]---------\n", (eCodecType == E_VCODEC_TYPE_ENC) ? "VENC" : "VDEC",
                        u32DevId);
        ret += byteW;
        pu8Buf += byteW;

        if (pstVencDev->venpllSupport)
        {
            struct clk_hw *parent = CamClkGetParentByIndex(pstClkHw, s32VenpllIndexInClockDtsi);
            int clkMax = 1024000000;
            int s32RoundedRate = 0;

            while (clkMax > 0)
            {
                char u8CurMark[8] = {0};
                char u8VenPllMark[8] = {0};

                s32Rate = CamClkRoundRate(parent->clk, clkMax);
                if (s32Rate <= 1 || DrvVcodecClockSpecialSourceDisable(s32Rate))
                {
                    clkMax -= 16000000;
                    continue;
                }

                if (s32Rate != s32RoundedRate && s32Rate <= s32DevClkMax)
                {
                    if (DrvVencClkVenPll(s32Rate))
                        strcpy(u8VenPllMark, " vpll");

                    if (s32Rate == s32DevClkRate)
                        strcpy(u8CurMark, " <--");

                    byteW = sprintf(pu8Buf, " %d%s%s\n", s32Rate, u8VenPllMark, u8CurMark);
                    ret += byteW;
                    pu8Buf += byteW;
                }

                s32RoundedRate = s32Rate;
                clkMax -= 16000000;
            }
        }

        s32ClockIndexInClockDtsi = 0;
        while (1)
        {
            char u8Cur1Mark[8] = {0};
            struct clk_hw *parent;

            if (pstVencDev->venpllSupport && s32ClockIndexInClockDtsi == s32VenpllIndexInClockDtsi)
                s32ClockIndexInClockDtsi++;

            parent = CamClkGetParentByIndex(pstClkHw, s32ClockIndexInClockDtsi++);
            if (parent == NULL)
                break;

            pstClk = parent->clk;
            if (pstClk == NULL)
                break;

            s32Rate = CamClkGetRate(pstClk);
            if (s32Rate > 1 && !DrvVcodecClockSpecialSourceDisable(s32Rate))
            {
                if (s32Rate <= s32DevClkMax)
                {
                    if (s32Rate == s32DevClkRate)
                        strcpy(u8Cur1Mark, " <--");

                    byteW = sprintf(pu8Buf, " %d%s\n", s32Rate, u8Cur1Mark);
                    ret += byteW;
                    pu8Buf += byteW;
                }
            }
        }
    }

    return ret;
}

static inline ssize_t _DrvVcodecSysClockSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                            const char *pu8Buf, size_t count, venc_clk_type_e eType,
                                            E_VCODEC_TYPE eCodecType)
{
    uint32 u32ClkRate = 0;
    uint32 u32DevId = 0;
    MhalCodecDev *pstMhalCodecDev;
    struct venc_device *pstVencDev;
    uint32 u32DevIdMax = (eCodecType == E_VCODEC_TYPE_ENC) ? E_VCODEC_VENC_DEVICE_ID_MAX : 0;
    uint32 u32MaxClkRate = DrvVencGetMaxClk(eType);

    if (DrvVcodecClockStringParser(pu8Buf, count, &u32ClkRate, &u32DevId))
        return count;

    if (u32DevId >= u32DevIdMax)
    {
        VEN_ERR("u32DevId=%d is over max num(0x%x).\n", u32DevId, u32DevIdMax);
        return count;
    }

    pstMhalCodecDev = (eCodecType == E_VCODEC_TYPE_ENC) ? DrvVcodecGetVencDev(u32DevId) : DrvVcodecGetVdecDev(u32DevId);
    pstVencDev = pstMhalCodecDev->pstVencDev;

    if (u32ClkRate == 0)
        u32ClkRate = 1;
    else if (u32ClkRate > u32MaxClkRate)
        u32ClkRate = u32MaxClkRate;

    if (pstMhalCodecDev && pstMhalCodecDev->bVpuInit)
    {
        VEN_ERR("venc dev created, no support set clk, pls set before createdev\n");
        return count;
    }

    DrvVencClkInit(eType, pstVencDev, u32ClkRate);

    return count;
}

static ssize_t _DrvVcodecSysVencClockGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_HW, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClockSet(struct device *pstDev, struct device_attribute *pstDevAttr, const char *pu8Buf,
                                         size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_HW, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClock2ndpuGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_2NDPU, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClock2ndpuSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                              const char *pu8Buf, size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_2NDPU, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClockAxiGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_AXI, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClockAxiSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                            const char *pu8Buf, size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_AXI, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClockScdnGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_SCDN, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVencClockScdnSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                             const char *pu8Buf, size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_SCDN, E_VCODEC_TYPE_ENC);
}
static ssize_t _DrvVcodecSysVdecClockGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_HW, E_VCODEC_TYPE_DEC);
}
static ssize_t _DrvVcodecSysVdecClockSet(struct device *pstDev, struct device_attribute *pstDevAttr, const char *pu8Buf,
                                         size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_HW, E_VCODEC_TYPE_DEC);
}
static ssize_t _DrvVcodecSysVdecClock2ndpuGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_2NDPU, E_VCODEC_TYPE_DEC);
}
static ssize_t _DrvVcodecSysVdecClock2ndpuSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                              const char *pu8Buf, size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_2NDPU, E_VCODEC_TYPE_DEC);
}
static ssize_t _DrvVcodecSysVdecClockAxiGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    return _DrvVcodecSysClockGet(pstDev, pstDevAttr, pu8Buf, E_VENC_CLK_TYPE_AXI, E_VCODEC_TYPE_DEC);
}
static ssize_t _DrvVcodecSysVdecClockAxiSet(struct device *pstDev, struct device_attribute *pstDevAttr,
                                            const char *pu8Buf, size_t count)
{
    return _DrvVcodecSysClockSet(pstDev, pstDevAttr, pu8Buf, count, E_VENC_CLK_TYPE_AXI, E_VCODEC_TYPE_DEC);
}

static ssize_t _DrvVcodecSysParamGet(struct device *pstDev, struct device_attribute *pstDevAttr, char *pu8Buf)
{
    uint32 u32DevId = 0;
    MhalCodecDev *pstMhalCodecDev;
    MhalVencCtx *pstCtx;
    EncOpenInfo *pstOpenPara;
    EncWaveParam *pstWaveParam;
    int i;
    ssize_t byteW, ret = 0;
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();

    pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId);
    if (pstMhalCodecDev == NULL)
    {
        VEN_ERR("_DrvVcodecSysParamGet with NULL u32DevId %d\n", u32DevId);
        return ret;
    }

    byteW = sprintf(pu8Buf, "\n/****dev param****/\n");
    ret += byteW;
    pu8Buf += byteW;
    byteW = sprintf(pu8Buf, "minqpscaling_[formhe]_[formfe]\nminqpscaling_%u_%u\n", g_u32MheMinqpScaling[u32DevId],
                    g_u32MfeMinqpScaling[u32DevId]);
    ret += byteW;
    pu8Buf += byteW;

    byteW = sprintf(pu8Buf, "\n/****per chn param****/\n");
    ret += byteW;
    pu8Buf += byteW;
    byteW = sprintf(pu8Buf, "hvsqp_[chnId]_[enable/disable]_[level]\n");
    ret += byteW;
    pu8Buf += byteW;
    for (i = 0; i < MAX_CODEC_INST_NUM; i++)
    {
        pstCtx = (MhalVencCtx *)pstMhalCodecDev->pCtx[i];
        if (pstCtx)
        {
            pstOpenPara = pstCtx->pOpenInfo;
            pstWaveParam = &pstOpenPara->EncStdParam.waveParam;
            byteW = sprintf(pu8Buf, "hvsqp_%d_%d_%d\n", i, pstWaveParam->hvsQPEnable, pstWaveParam->hvsQpScale);
            ret += byteW;
            pu8Buf += byteW;
        }
    }

    byteW = sprintf(pu8Buf, "\nmblv_[chnId]_[enable/disable]\n");
    ret += byteW;
    pu8Buf += byteW;
    for (i = 0; i < MAX_CODEC_INST_NUM; i++)
    {
        pstCtx = (MhalVencCtx *)pstMhalCodecDev->pCtx[i];
        if (pstCtx)
        {
            pstOpenPara = pstCtx->pOpenInfo;
            pstWaveParam = &pstOpenPara->EncStdParam.waveParam;
            byteW = sprintf(pu8Buf, "mblv_%d_%d\n", i,
                            (pstOpenPara->bitstreamFormat == STD_HEVC) ? pstWaveParam->cuLevelRCEnable
                                                                       : pstWaveParam->mbLevelRcEnable);
            ret += byteW;
            pu8Buf += byteW;
        }
    }

    byteW = sprintf(pu8Buf, "\nscltable [id] [file H] [file V] [in/out]   (in and out must <= 255)\n");
    ret += byteW;
    pu8Buf += byteW;
    for (i = 0; i < SCL_FILTER_TABLE_NUM; i++)
    {
        if (pstVcodecAttr->pau8VencHvsdFilterTable[i][0])
            byteW = sprintf(pu8Buf, "scltable [%d] [H OK] [V OK] [%u/%u]\n", i, pstVcodecAttr->au16Ratio[i] >> 8,
                            pstVcodecAttr->au16Ratio[i] & 0xFF);
        else
            byteW = sprintf(pu8Buf, "scltable [%d] empty\n", i);
        ret += byteW;
        pu8Buf += byteW;
    }

    byteW = sprintf(pu8Buf, "\n");
    ret += byteW;

    return ret;
}

static char *_DrvVcodecSysSplitString(char **pu8Str, char *pu8Split)
{
    char *pu8Curr = *pu8Str;
    char *pu8Find = NULL;

    while (*pu8Curr)
    {
        if (*pu8Split == *pu8Curr)
        {
            if (pu8Find)
            {
                *pu8Curr = '\0';
                *pu8Str = pu8Curr + 1;
                return pu8Find;
            }
        }
        else if (pu8Find == NULL)
        {
            pu8Find = pu8Curr;
        }
        pu8Curr++;
    }

    *pu8Str = NULL;

    return pu8Find;
}

static int _DrvVcodecSysReadFilterTable(CamFsFd stFsTable, char *pu8Table)
{
    char *pu8TableBuf = NULL, *pu8TableBufCurr = NULL, *pu8TableValue = NULL;
    char *pu8TableWrite = pu8Table;
    uint16 u16FileSize, u16WriteOffset = 0;
    int s32Ret = 0;
    uint32 u32TableValue;

    CamFsSeek(stFsTable, 0, SEEK_SET);
    u16FileSize = CamFsSeek(stFsTable, 0, SEEK_END);

    VEN_MEM_CALLOC(pu8TableBuf, u16FileSize + 1);

    CamFsSeek(stFsTable, 0, SEEK_SET);
    CamFsRead(stFsTable, pu8TableBuf, u16FileSize);
    pu8TableBuf[u16FileSize] = '\0';

    pu8TableBufCurr = pu8TableBuf;
    do
    {
        pu8TableValue = _DrvVcodecSysSplitString(&pu8TableBufCurr, " ");
        if (pu8TableValue)
        {
            u32TableValue = CamOsStrtoul(pu8TableValue, NULL, 16);
            if (u32TableValue > 255)
            {
                VEN_ERR("table(%d) value(%d) > 255\n", u16WriteOffset, u32TableValue);
                s32Ret = -1;
                break;
            }
            pu8TableWrite[u16WriteOffset++] = u32TableValue;
        }
    } while (pu8TableBufCurr && u16WriteOffset < SCL_FILTER_TABLE_SIZE);

    if (u16WriteOffset != SCL_FILTER_TABLE_SIZE)
    {
        VEN_ERR("table num(%d) is not enough\n", u16WriteOffset);
        s32Ret = -1;
    }

    VEN_MEM_FREE(pu8TableBuf);

    return s32Ret;
}

static inline int _DrvVcodecSysSetCustomSclFilter(char *pu8PathH, char *pu8PathV, uint32 u32TableId, uint32 u32Ratio)
{
    MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
    CamFsFd stFsTableH = NULL, stFsTableV = NULL;
    int i, s32Ret = 0;

    CamFsOpen(&stFsTableH, pu8PathH, 0, 0);
    if (stFsTableH == NULL)
    {
        VEN_ERR("open scltable file error\n");
        return -1;
    }

    CamFsOpen(&stFsTableV, pu8PathV, 0, 0);
    if (stFsTableV == NULL)
    {
        CamFsClose(stFsTableH);
        VEN_ERR("open scltable file error\n");
        return -1;
    }

    if (pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][0] == NULL)
    {
        VEN_MEM_CALLOC(pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][0], SCL_FILTER_TABLE_SIZE * 2);
        pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][1] =
            pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][0] + SCL_FILTER_TABLE_SIZE;
    }

    s32Ret |= _DrvVcodecSysReadFilterTable(stFsTableH, pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][0]);
    s32Ret |= _DrvVcodecSysReadFilterTable(stFsTableV, pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][1]);

    if (s32Ret)
    {
        VEN_MEM_FREE(pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][0]);
        for (i = 0; i < 2; i++)
            pstVcodecAttr->pau8VencHvsdFilterTable[u32TableId][i] = NULL;
    }
    else
    {
        pstVcodecAttr->au16Ratio[u32TableId] = u32Ratio;
        g_u32ScdnMode = (g_u32ScdnMode & ~SCDN_CUSTOM_TABLE_MASK) | SCDN_CUSTOM_TABLE_VALUE;
    }

    CamFsClose(stFsTableH);
    CamFsClose(stFsTableV);

    return s32Ret;
}

static ssize_t _DrvVcodecSysParamSet(struct device *pstDev, struct device_attribute *pstDevAttr, const char *pu8Buf,
                                     size_t count)
{
    uint32 u32DevId = 0;
    MhalCodecDev *pstMhalCodecDev;
    MhalVencCtx *pstCtx;
    EncOpenInfo *pstOpenPara;
    EncWaveParam *pstWaveParam;
    char u8Type[128] = {0};
    int s32Param1 = 0, s32Param2 = 0, s32Param3 = 0;

    sscanf(pu8Buf, "%s", u8Type);
    if (strcmp(u8Type, "scltable") == 0)
    {
        char *pu8PathH, *pu8PathV, *pu8RatioNum, *pu8RatioDen, *pu8Ratio = NULL;
        uint32 u32Ratio, u32TableId = 0;
        char au8Ratio[16] = {0};

        VEN_MEM_CALLOC(pu8PathH, SCL_FILTER_PATH_LEN);
        VEN_MEM_CALLOC(pu8PathV, SCL_FILTER_PATH_LEN);

        if (sscanf(pu8Buf + 9, "%u %s %s %s", &u32TableId, pu8PathH, pu8PathV, au8Ratio) == 4)
        {
            pu8Ratio = au8Ratio;
            pu8RatioNum = _DrvVcodecSysSplitString(&pu8Ratio, "/");
            pu8RatioDen = _DrvVcodecSysSplitString(&pu8Ratio, "/");
            if (pu8RatioNum == NULL || pu8RatioDen == NULL)
            {
                VEN_ERR("ratio invalid %s\n", au8Ratio);
                goto _free_path;
            }

            u32Ratio = (CamOsStrtoul(pu8RatioNum, NULL, 10) & 0xFF) << 8;
            u32Ratio |= CamOsStrtoul(pu8RatioDen, NULL, 10) & 0xFF;
            if (u32TableId >= SCL_FILTER_TABLE_NUM || (u32Ratio >> 8) <= (u32Ratio & 0xFF) || (u32Ratio & 0xFF) == 0)
            {
                VEN_ERR("ratio:%d, table:%d invalid\n", u32Ratio, u32TableId);
                goto _free_path;
            }

            _DrvVcodecSysSetCustomSclFilter(pu8PathH, pu8PathV, u32TableId, u32Ratio);
        }
        else if (sscanf(pu8Buf + 9, "%s", u8Type) == 1)
        {
            if (strcmp(u8Type, "disable") == 0)
            {
                MhalVcodecAttr *pstVcodecAttr = DrvVcodec40GetMhalVcodecAttr();
                int i, j;

                for (i = 0; i < SCL_FILTER_TABLE_NUM; i++)
                {
                    if (pstVcodecAttr->pau8VencHvsdFilterTable[i][0])
                    {
                        VEN_MEM_FREE(pstVcodecAttr->pau8VencHvsdFilterTable[i][0]);
                        for (j = 0; j < 2; j++)
                            pstVcodecAttr->pau8VencHvsdFilterTable[i][j] = NULL;
                    }
                }
                g_u32ScdnMode &= ~SCDN_CUSTOM_TABLE_MASK;
            }
        }
        else
        {
            VEN_ERR("scltable param error\n");
        }

    _free_path:
        VEN_MEM_FREE(pu8PathH);
        VEN_MEM_FREE(pu8PathV);

        return count;
    }

    memset(u8Type, 0, sizeof(u8Type));
    if (sscanf(pu8Buf, "%d_", &u32DevId) != 1 || (pstMhalCodecDev = DrvVcodecGetVencDev(u32DevId)) == NULL)
    {
        VEN_ERR("plz input valid format DevId_type_param1_param2... \n");
        return count;
    }

    if (sscanf(pu8Buf + 2, "%s_", u8Type) == 1)
    {
        if (strstr(u8Type, "hvsqp"))
        {
            if (sscanf(pu8Buf + 8, "%d_%d_%d", &s32Param1, &s32Param2, &s32Param3) != 3)
                goto _param_err;

            pstCtx = (MhalVencCtx *)pstMhalCodecDev->pCtx[s32Param1];
            if (pstCtx == NULL)
                goto _param_err;

            pstOpenPara = pstCtx->pOpenInfo;
            pstWaveParam = &pstOpenPara->EncStdParam.waveParam;
            if (pstWaveParam->hvsQPEnable != s32Param2 || pstWaveParam->hvsQpScale != s32Param3)
            {
                if (pstCtx->state > ENCODER_STATE_INIT_SEQ)
                    pstOpenPara->u32EnableOption |= ENC_CHANGE_PARAM_RC;
                pstWaveParam->hvsQPEnable = s32Param2 ? 1 : 0;
                pstWaveParam->hvsQpScale = s32Param3;
            }
        }
        else if (strstr(u8Type, "mblv"))
        {
            if (sscanf(pu8Buf + 7, "%d_%d", &s32Param1, &s32Param2) != 2)
                goto _param_err;

            pstCtx = (MhalVencCtx *)pstMhalCodecDev->pCtx[s32Param1];
            if (pstCtx == NULL)
                goto _param_err;

            pstOpenPara = pstCtx->pOpenInfo;
            pstWaveParam = &pstOpenPara->EncStdParam.waveParam;
            if (pstOpenPara->bitstreamFormat == STD_HEVC)
            {
                if (pstWaveParam->cuLevelRCEnable != s32Param2)
                {
                    if (pstCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->u32EnableOption |= ENC_CHANGE_PARAM_RC;
                    pstWaveParam->cuLevelRCEnable = s32Param2 ? 1 : 0;
                }
            }
            else if (pstOpenPara->bitstreamFormat == STD_AVC)
            {
                if (pstWaveParam->cuLevelRCEnable != s32Param2)
                {
                    if (pstCtx->state > ENCODER_STATE_INIT_SEQ)
                        pstOpenPara->u32EnableOption |= ENC_CHANGE_PARAM_RC;
                    pstWaveParam->mbLevelRcEnable = s32Param2 ? 1 : 0;
                }
            }
        }
        else if (strstr(u8Type, "minqpscaling"))
        {
            if (sscanf(pu8Buf + 15, "%d_%d", &s32Param1, &s32Param2) != 2)
                goto _param_err;

            g_u32MheMinqpScaling[u32DevId] = s32Param1;
            g_u32MfeMinqpScaling[u32DevId] = s32Param2;
        }
    }

    return count;

_param_err:
    VEN_ERR("plz input valid format DevId_type_param1_param2...\n");

    return count;
}

DEVICE_ATTR(venc_param_ctrl, 0600, _DrvVcodecSysParamGet, _DrvVcodecSysParamSet);
DEVICE_ATTR(ven_clock, 0600, _DrvVcodecSysVencClockGet, _DrvVcodecSysVencClockSet);
DEVICE_ATTR(ven_clock_2nd, 0600, _DrvVcodecSysVencClock2ndpuGet, _DrvVcodecSysVencClock2ndpuSet);
DEVICE_ATTR(ven_clock_axi, 0600, _DrvVcodecSysVencClockAxiGet, _DrvVcodecSysVencClockAxiSet);
DEVICE_ATTR(ven_clock_scdn, 0600, _DrvVcodecSysVencClockScdnGet, _DrvVcodecSysVencClockScdnSet);
DEVICE_ATTR(vdec_clock, 0600, _DrvVcodecSysVdecClockGet, _DrvVcodecSysVdecClockSet);
DEVICE_ATTR(vdec_clock_2nd, 0600, _DrvVcodecSysVdecClock2ndpuGet, _DrvVcodecSysVdecClock2ndpuSet);
DEVICE_ATTR(vdec_clock_axi, 0600, _DrvVcodecSysVdecClockAxiGet, _DrvVcodecSysVdecClockAxiSet);

void DrvVcodecSysInit(void *pDev, const char *pu8Type)
{
    struct venc_device_node *pstVencDevNode = (struct venc_device_node *)pDev;

    if (pstVencDevNode->dev)
    {
        if (CamSysfsCreateLink(&pstVencDevNode->pstPlatformDevice->dev.parent->kobj, &pstVencDevNode->dev->kobj, "venc"))
        {
            VEN_ERR("venc CamSysfsCreateLink fail\n");
            return;
        }

        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_venc_param_ctrl);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_ven_clock);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_ven_clock_2nd);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_ven_clock_axi);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_ven_clock_scdn);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_vdec_clock);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_vdec_clock_2nd);
        CamDeviceCreateFile(pstVencDevNode->dev, &dev_attr_vdec_clock_axi);
    }
}

void DrvVcodecSysDeinit(void *pDev, const char *pu8Type)
{
    struct venc_device_node *pstVencDevNode = (struct venc_device_node *)pDev;

    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_venc_param_ctrl);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_ven_clock);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_ven_clock_2nd);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_ven_clock_axi);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_ven_clock_scdn);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_vdec_clock);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_vdec_clock_2nd);
    CamDeviceRemoveFile(pstVencDevNode->dev, &dev_attr_vdec_clock_axi);
    CamSysfsDeleteLink(&pstVencDevNode->pstPlatformDevice->dev.parent->kobj, &pstVencDevNode->dev->kobj, "venc");
}
