#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/string.h>
#include "../../../common/inc/drv_venc_sys.h"
#include "cam_os_wrapper.h"
#include "../../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../common/inc/drv_codec_module.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_module.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

extern unsigned int jpe_clock;
extern JpeDev_t *g_jpe_dev;

static ssize_t jpe_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t jpe_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t imi_priority_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t imi_priority_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t jpe_rc_attr_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t jpe_rc_attr_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
void jpe_sys_init(void *dev, const char *type);
void jpe_sys_deinit(void *dev, const char *type);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static CamOsMutex_t jpe_sys_mutex;
static unsigned char jpe_user_count;

static ssize_t jpe_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    void *p0;
    u32 uVar1;
    int iVar2;
    ssize_t sVar3;
    void *pvVar4;
    u32 *puVar5;
    u32 p1;
    char cur1_mark[8];

    puVar5 = *(u32 **)(kobj_attr[-1].store + 0x80);
    pvVar4 = (void *)*puVar5;
    p0 = __CamClkGetHw(pvVar4);
    sVar3 = 0;
    if (&kobj_attr[-1].store != NULL)
    {
        if (puVar5 == NULL)
            return 0;
        if (pvVar4 == NULL)
            return 0;
        if (p0 == NULL)
            return 0;
        p1 = 0;
        sVar3 = 0;
        CamOsMutexLock((CamOsMutex_t *)(puVar5 + 0x16));
        while ( true )
        {
            cur1_mark[0] = 0;
            cur1_mark[1] = 0;
            cur1_mark[2] = 0;
            cur1_mark[3] = 0;
            cur1_mark[4] = 0;
            cur1_mark[5] = 0;
            cur1_mark[6] = 0;
            cur1_mark[7] = 0;
            pvVar4 = CamClkGetParentByIndex(p0,p1);
            if ((pvVar4 == NULL) || (*(void **)((int)pvVar4 + 4) == NULL))
                break;
            uVar1 = CamClkGetRate(*(void **)((int)pvVar4 + 4));
            if (1 < (int)uVar1)
            {
                if ((puVar5[7] == uVar1) || ((puVar5[7] == 0 && (uVar1 == jpe_clock))))
                    CamOsSnprintf(cur1_mark, 8, " <--");
                iVar2 = sprintf(buf, " %d%s\n", uVar1, cur1_mark);
                sVar3 = sVar3 + iVar2;
                buf = buf + iVar2;
            }
            p1 = p1 + 1;
        }
        CamOsMutexUnlock((CamOsMutex_t *)(puVar5 + 0x16));
        return sVar3;
    }
    return sVar3;
}

static ssize_t jpe_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    u32 uVar1;
    void *pvVar2;
    u32 uVar3;
    u32 p1;
    u32 *puVar4;
    void *p0;
    u32 local_2c;

    puVar4 = *(u32 **)(kobj_attr[-1].store + 0x80);
    uVar1 = _kstrtol(buf,10,(long *)&local_2c);
    if (uVar1 == 0)
    {
        p0 = (void *)*puVar4;
        CamOsMutexLock((CamOsMutex_t *)(puVar4 + 0x16));
        uVar1 = 0;
        if ((int)local_2c < 1)
            local_2c = 1;
        for (p1 = 0; p1 < 6; p1++)
        {
            pvVar2 = __CamClkGetHw(p0);
            pvVar2 = CamClkGetParentByIndex(pvVar2,p1);
            if (*(void **)((int)pvVar2 + 4) == NULL)
                break;
            uVar3 = CamClkGetRate(*(void **)((int)pvVar2 + 4));
            if (3 < ven_log_filters[3].log_level)
                CamOsPrintf("[ven-d][%s] clksource[%d] rate: %d\n", ven_log_filters[3].tag_str, p1, uVar3);
            if (((int)uVar1 < (int)local_2c) && ((int)uVar1 < (int)uVar3))
                uVar1 = uVar3;
            if ((((int)local_2c < (int)uVar1) && ((int)local_2c <= (int)uVar3)) && ((int)uVar3 <= (int)uVar1))
                uVar1 = uVar3;
        }
        local_2c = uVar1;
        uVar1 = CamClkSetRate(p0,uVar1);
        if (uVar1 == 0)
            puVar4[7] = local_2c;
        CamOsMutexUnlock((CamOsMutex_t *)(puVar4 + 0x16));
        return count;
    }
    return count;
}

static ssize_t imi_priority_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    int iVar2;
    char *p0;

    if (CamOsChipRevision() == 1)
    {
        strcpy(buf,"0: up on trigger time; 1:venc first, 2: jpeg first\n");
        p0 = buf + 0x33;
        if (imi_commom_addr_priority == 0)
        {
            p0 = strcpy(p0,"cur mode is 0: up on trigger time\n");
            iVar2 = 0x22;
        }
        else
            iVar2 = 0x33;
        if (imi_commom_addr_priority != 1)
        {
            if (imi_commom_addr_priority == 2)
            {
                strcpy(p0,"cur mode is 2: jpeg first\n");
                iVar2 = 0x1a;
            }
            return iVar2 + 0x33;
        }
        p0 = strcpy(p0,"cur mode is 1:venc first\n");
        iVar2 = 0x19;
        if (imi_commom_addr_priority == 2)
        {
            strcpy(p0,"cur mode is 2: jpeg first\n");
            iVar2 = 0x1a;
        }
        return iVar2 + 0x33;
    }
    return 0;
}

static ssize_t imi_priority_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    u32 local_14;

    if ((CamOsChipRevision() == 1) && _kstrtol(buf,10,(long *)&local_14) == 0)
    {
        if (local_14 < 3)
        {
            imi_commom_addr_priority = local_14;
        }
        else
            imi_commom_addr_priority = 0;
    }
    return count;
}

static ssize_t jpe_rc_attr_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    JpeDev_t *pDev = g_jpe_dev;
    JpeOps_t *pJpeOps;
    int i;

    ssize_t byte_w, ret = 0;
    if (!pDev)
    {
        VEN_ERR("jpe rc with NULL device\n");
        return ret;
    }
    byte_w = sprintf(buf, "\n/****dev rc param****/\n");
    ret += byte_w;
    buf += byte_w;
    for (i = 0; i < 16; i++)
    {
        if (pDev->pJpeCtx[i])
        {
            pJpeOps = (JpeOps_t *)pDev->pJpeCtx[i]->pJpeOpsCB;
            if ((&pJpeOps->tRCCfg)->eRCMod != JPE_RCMOD_CBR)
            {
                byte_w = sprintf(buf, "ctx %d rc mod isn't cbr\n", i);
            }
            else
            {
                byte_w = sprintf(buf, "\n[ctx]_[bitrate]_[initial_delay]_[init_qfactor]_[min_qfactor]_[max_qfactor]_[buf_level]\n");
                ret += byte_w;
                buf += byte_w;
                byte_w = sprintf(buf, "%d_%u_%d_%d_%d_%d_%d\n", i, (&pJpeOps->tRCEncParam)->tSeq.target_rate, (&pJpeOps->tRCEncParam)->tSeq.initial_delay, (&pJpeOps->tRCEncParam)->tSeq.rc_init_qp, (&pJpeOps->tRCEncParam)->tSeq.min_qp, (&pJpeOps->tRCEncParam)->tSeq.max_qp, (&pJpeOps->tRCCfg)->nBufLevel);
            }
            ret += byte_w;
            buf += byte_w;
        }
    }
    return ret;
}

static ssize_t jpe_rc_attr_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    JpeDev_t *pDev = g_jpe_dev;
    JpeCtx_t *pCtx;
    JpeOps_t *pJpeOps;
    int32 ctx = 0;
    uint32 bitrate = 0;
    int32 initial_delay = 0;
    int32 init_qp = 0;
    int32 minqp = 0;
    int32 maxqp = 0;
    int32 buf_level = 0;

    if (!pDev)
    {
        VEN_ERR("jpe rc with NULL device\n");
        return 0;
    }
    if (0 == sscanf(buf, "%d_%u_%d_%d_%d_%d_%d", &ctx, &bitrate, &initial_delay, &init_qp, &minqp, &maxqp, &buf_level))
    {
        VEN_ERR("rc params format error\n");
        VEN_ERR("rc set fromat : [ctx]_[bitrate]_[initial_delay]_[init_qfactor]_[min_qfactor]_[max_qfactor]_[buf_level]\n");
        VEN_ERR("Eg: %d_%u_%d_%d_%d_%d_%d\n", 0, 20000000, 1000, 30, 1, 99, 8);
        return 0;
    }
    pCtx = pDev->pJpeCtx[ctx];
    if (pCtx)
    {
        CamOsMutexLock(&pCtx->m_mutex);
        pJpeOps = (JpeOps_t *)pCtx->pJpeOpsCB;
        if ((&pJpeOps->tRCCfg)->eRCMod != JPE_RCMOD_CBR)
        {
            VEN_ERR("ctx %d rc mod isn't cbr\n", ctx);
            return count;
        }
        (&pJpeOps->tRCCfg)->nInitialDelay = initial_delay;
        (&pJpeOps->tRCCfg)->nBufLevel = buf_level;
        (&pJpeOps->tRCCfg)->uBitRate = bitrate;
        if (init_qp > 0 && init_qp < 100)
            (&pJpeOps->tRCCfg)->uQFactor = init_qp;
        if (maxqp > 0 && maxqp < 100)
            (&pJpeOps->tRCCfg)->uMaxQFactor = maxqp;
        if (minqp > 0 && minqp < 100)
            (&pJpeOps->tRCCfg)->uMinQFactor = minqp;
        (&pJpeOps->tRCEncParam)->nChangeRcParams = 1;
        CamOsMutexUnlock(&pCtx->m_mutex);
        return count;
    }
    return count;
}

venc_attribute jpeclk_attr = {
    .attr = __ATTR(jpe_clock, 0600, jpe_clock_get, jpe_clock_set),
};

venc_attribute imi_priority_attr = {NULL, {{"imi_buf_priority", 384}, imi_priority_get, imi_priority_set}};

venc_attribute jpe_rc_attr = {
    .attr = __ATTR(jpe_rc, 0600, jpe_rc_attr_get, jpe_rc_attr_set),
};

static const struct attribute *jpeg_attrs[4] = {(void *)((char *)&jpeclk_attr + 4), (void *)((char *)&imi_priority_attr + 4), (void *)((char *)&jpe_rc_attr + 4)};

static struct kobject *jpeg_sys;

void jpe_sys_init(void *dev, const char *type)
{
    u32 uVar1;

    CamOsMutexLock(&jpe_sys_mutex);
    if (jpeg_sys == NULL)
    {
        jpeg_sys = CamKobjectCreateAndAdd("jpeg",NULL);
    }
    uVar1 = strcmp(type,"jpe");
    if (uVar1 == 0)
    {
        jpeclk_attr.dev = dev;
        imi_priority_attr.dev = dev;
        jpe_rc_attr.dev = dev;
        if (((jpeg_sys != NULL) && (uVar1 = CamSysfsCreateFiles(jpeg_sys,jpeg_attrs), uVar1 != 0)) && (-1 < ven_log_filters[3].log_level))
        {
            CamOsPrintf("[ven-e][%s] sysfs_create_files jpe fail\n",ven_log_filters[3].tag_str);
        }
    }
    jpe_user_count = jpe_user_count + 1;
    CamOsMutexUnlock(&jpe_sys_mutex);
}

void jpe_sys_deinit(void *dev, const char *type)
{
    CamOsMutexLock(&jpe_sys_mutex);
    jpe_user_count--;

    if (!strcmp(type, "jpe") && jpeg_sys)
    {
        CamSysfsRemoveFiles(jpeg_sys, jpeg_attrs);
    }

    if (!jpe_user_count && jpeg_sys)
    {
        kobject_put(jpeg_sys);
        jpeg_sys = NULL;
    }

    CamOsMutexUnlock(&jpe_sys_mutex);
}
