#include <linux/string.h>
#include <linux/moduleparam.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "../../common/inc/drv_codec_module.h"
#include "inc/drv_jpe_dev.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/i6e/common/inc/hal_math.h"
#include "../common/inc/drv_jpe_proc.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/jpe_rc_util.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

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

#define VEN_CHECK_VERSION(ptr, type, ver)                                                                 \
    ({                                                                                                    \
        MS_U32 _rval = 0;                                                                                 \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != (ver))               \
        {                                                                                                 \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",                  \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, (ver));            \
            _rval = 1;                                                                                    \
        }                                                                                                 \
        _rval;                                                                                            \
    })

#define MEM_ALLC(s)                   \
    ({                                \
        ven_mem_allc_release_cnt++;   \
        CamOsMemAlloc(s);             \
    })

#define MEM_FREE(p)                   \
    do                                \
    {                                 \
        CamOsMemRelease(p);           \
        ven_mem_allc_release_cnt--;   \
    } while (0)

#define JPE_ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))

#define JPE_MIU1_ADDR_MASK 0x80000000

struct _performance_stati
{
    u64 total_time[2];
    u32 total_frame[2];
    u32 av_time[2];
    CamOsTimespec_t start[2];
};

typedef struct _performance_stati performance_stati;


u64 _JpeTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_ENC;

static performance_stati JpeDoneStart;
JpeDev_t *g_jpe_dev;
static JpeMMACB_t g_jpeMMACB;
bool g_parallel_chn_inq = 1;
int g_perctx_fire_num = 2;

module_param(g_perctx_fire_num, int, 0644);
module_param(g_parallel_chn_inq, bool, 0644);

u64 _JpeTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (u64)(stop->nSec - start->nSec) * 1000000000 + ((u64)stop->nNanoSec - start->nNanoSec);
}

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev)
{
    MS_S32 MVar1;
    JpeDev_t *pJVar2;
    JpeIosCB_t *pJVar3;

    MVar1 = 0;
    *pDev = (MHAL_VENC_DEV_HANDLE)0x0;
    pJVar2 = g_jpe_dev;
    if (g_jpe_dev != NULL)
    {
        *pDev = g_jpe_dev;
        pJVar2->iDevUsers = pJVar2->iDevUsers + 1;
        return MVar1;
    }
    ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
    pJVar2 = CamOsMemAlloc(0x100);
    if (pJVar2 == NULL)
    {
        if (-1 < ven_log_filters[9].log_level)
            CamOsPrintf("[ven-e][%s] MEM_ALLOC g_jpe_dev fail\n", ven_log_filters[9].tag_str);
    }
    else
    {
        memset(pJVar2,0,0x100);
        pJVar3 = JpeIosAcquire("jpe");
        pJVar2->pJpeIosCB = pJVar3;
        if (pJVar3 != NULL)
        {
            CamOsMutexInit(&pJVar2->m_mutex);
            CamOsMutexInit(&pJVar2->m_stream);
            jpe_dev_init(pJVar2);
            JpeProcInit(pJVar2);
            CamOsGetMonotonicTime(JpeDoneStart.start);
            CamOsGetMonotonicTime(JpeDoneStart.start + 1);
            g_jpe_dev = pJVar2;
            *pDev = pJVar2;
            pJVar2->iDevUsers = pJVar2->iDevUsers + 1;
            return 0;
        }
        CamOsMemRelease(pJVar2);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    return 3;
}

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    MHAL_ErrCode_e eError = 0;
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    JpeIosCB_t *pJpeIosCB;

    if (pJpeDev)
    {
        if (--pJpeDev->iDevUsers == 0)
        {
            CamOsMutexDestroy(&pJpeDev->m_mutex);
            CamOsMutexDestroy(&pJpeDev->m_stream);
            JpeProcDeInit(pJpeDev);
            jpe_dev_deinit(pJpeDev);
            pJpeIosCB = pJpeDev->pJpeIosCB;
            if (pJpeIosCB)
            {
                pJpeIosCB->release(pJpeIosCB);
                pJpeDev->pJpeIosCB = NULL;
            }
            MEM_FREE(pJpeDev);
            g_jpe_dev = NULL;
        }
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    MHAL_VENC_MMA_CB_t *pVEncMMACB;

    switch (eType)
    {
        case E_MHAL_VENC_MMA_CB:
            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }

            pVEncMMACB = (MHAL_VENC_MMA_CB_t *)pstParam;

            if (g_jpeMMACB.Alloc && g_jpeMMACB.Free && g_jpeMMACB.Map && g_jpeMMACB.Unmap && g_jpeMMACB.Flush)
            {
                VEN_WRN("venc MMA callback function duplicate registration Force OverWrite!!\n");
            }

            if (!pVEncMMACB->Map || !pVEncMMACB->Unmap || !pVEncMMACB->AllocMma || !pVEncMMACB->FreeMma || !pVEncMMACB->Flush)
            {
                VEN_ERR("venc MMA callback function is NULL!\n");
                return E_MHAL_ERR_NULL_PTR;
            }

            g_jpeMMACB.Alloc = (int32(*)(void *, uchar *, uchar *, uint32, uint64 *))pVEncMMACB->AllocMma;
            g_jpeMMACB.Free = (int32(*)(void *, uint64))pVEncMMACB->FreeMma;
            g_jpeMMACB.Map = (void *(*)(uint64, uint32, uchar))pVEncMMACB->Map;
            g_jpeMMACB.Unmap = pVEncMMACB->Unmap;
            g_jpeMMACB.Flush = (int32(*)(void *, uint32))pVEncMMACB->Flush;
            break;

        case E_MHAL_VENC_CLK:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    bool bVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;

    if (eType == 0x8003000e)
    {
        if (pstParam == NULL)
            return 6;
        iVar2 = *(int *)pstParam;
        if ((iVar2 == 0x18) && (*(int *)((int)pstParam + 4) == 1))
        {
            memset(pstParam,0,0x18);
            *(u32 *)((int)pstParam + 8) = 0x10;
            *(u32 *)((int)pstParam + 0xc) = 0x10;
            *(u32 *)((int)pstParam + 0x10) = 0xf00;
            *(u32 *)((int)pstParam + 0x14) = 0x7f8000;
            return 0;
        }
        if (ven_log_filters[9].log_level < 0)
            return 3;
        uVar3 = 1;
    }
    else
    {
        if (eType < 0x8003000f)
        {
            if (eType == 0x80030002)
            {
                if (pstParam == NULL)
                    return 6;
                iVar2 = *(int *)pstParam;
                if ((iVar2 == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    uVar3 = 0x4000;
                    *(u32 *)((int)pstParam + 8) = uVar3;
                    return 0;
                }
            }
            else
            {
                if (eType == 0x80030003)
                {
                    if (pstParam == NULL)
                        return 6;
                    iVar2 = *(int *)pstParam;
                    if (iVar2 != 100 || *(int *)((int)pstParam + 4) != 2)
                    {
                        if (ven_log_filters[9].log_level >= 0)
                        {
                            uVar3 = 2;
                            uVar4 = *(u32 *)((int)pstParam + 4);
                            uVar5 = 100;
                            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar2, uVar5, uVar4, uVar3);
                            return 3;
                        }
                        return 3;
                    }
                    memset(pstParam,0,100);
                    *(u32 *)((int)pstParam + 8) = 8;
                    *(u32 *)((int)pstParam + 0xc) = 2;
                    *(u32 *)((int)pstParam + 0x10) = 0x100;
                    *(u32 *)((int)pstParam + 0x14) = 0x10;
                    *(u32 *)((int)pstParam + 0x18) = 8;
                    *(u32 *)((int)pstParam + 0x1c) = 2;
                    *(u32 *)((int)pstParam + 0x20) = 0x10;
                    *(u32 *)((int)pstParam + 0x24) = 0x10;
                    *(u32 *)((int)pstParam + 0x28) = 0x10;
                    *(u32 *)((int)pstParam + 0x2c) = 0x10;
                    *(u32 *)((int)pstParam + 0x34) = 0x10;
                    *(u32 *)((int)pstParam + 0x38) = 0x10;
                    *(u32 *)((int)pstParam + 0x3c) = 0x10;
                    *(u32 *)((int)pstParam + 0x4c) = 0x10;
                    *(u32 *)((int)pstParam + 0x50) = 8;
                    *(u32 *)((int)pstParam + 0x54) = 8;
                    *(u32 *)((int)pstParam + 0x40) = 0x10;
                    *(u32 *)((int)pstParam + 0x44) = 0x10;
                    *(u32 *)((int)pstParam + 0x48) = 0x10;
                    *(u32 *)((int)pstParam + 0x58) = 0x10;
                    *(u32 *)((int)pstParam + 0x5c) = 8;
                    *(u32 *)((int)pstParam + 0x60) = 8;
                    return 0;
                }
                if (eType != 0x80030001)
                {
                    if (ven_log_filters[9].log_level >= 0)
                    {
                        CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
                        return 3;
                    }
                    return 3;
                }
                if (pstParam == NULL)
                    return 6;
                if (hDev == (MHAL_VENC_DEV_HANDLE)0x0)
                    return 6;
                iVar2 = *(int *)pstParam;
                if ((iVar2 == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    uVar3 = *(u32 *)((int)hDev + 0x24);
                    *(u32 *)((int)pstParam + 8) = uVar3;
                    return 0;
                }
            }
            if (ven_log_filters[9].log_level < 0)
                return 3;
            uVar3 = 1;
            uVar4 = *(u32 *)((int)pstParam + 4);
            uVar5 = 0xc;
            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar2, uVar5, uVar4, uVar3);
            return 3;
        }
        if (eType == 0x80030013)
        {
            if (ven_log_filters[9].log_level >= 0)
            {
                CamOsPrintf("[ven-e][%s] In %s E_MHAL_VENC_CLK is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__);
                return 0;
            }
            return 0;
        }
        if (eType == E_MHAL_VENC_DEV_SUPPORT)
        {
            if (pstParam == NULL)
                return 6;
            iVar2 = *(int *)pstParam;
            if (iVar2 == 0xc && *(int *)((int)pstParam + 4) == 1)
            {
                *(u8 *)((int)pstParam + 8) = 1;
                return 0;
            }
            if (ven_log_filters[9].log_level < 0)
                return 3;
            uVar3 = 1;
            uVar4 = *(u32 *)((int)pstParam + 4);
            uVar5 = 0xc;
            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar2, uVar5, uVar4, uVar3);
            return 3;
        }
        if (eType != 0x8003001a)
        {
            if (ven_log_filters[9].log_level < 0)
                return 3;
            CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
            return 3;
        }
        if (pstParam == NULL)
            return 6;
        iVar2 = *(int *)pstParam;
        if ((iVar2 == 0x18) && (*(int *)((int)pstParam + 4) == 2))
        {
            memset(pstParam,0,0x18);
            *(u8 *)((int)pstParam + 8) = 1;
            *(u8 *)((int)pstParam + 10) = 1;
            *(u32 *)((int)pstParam + 0xc) = 0x780;
            *(u32 *)((int)pstParam + 0x10) = 0xf00;
            bVar1 = g_parallel_chn_inq;
            *(s8 *)((int)pstParam + 0x14) = (s8)g_perctx_fire_num;
            *(bool *)((int)pstParam + 0x15) = bVar1;
            return 0;
        }
        if (ven_log_filters[9].log_level < 0)
            return 3;
        uVar3 = 2;
    }
    uVar4 = *(u32 *)((int)pstParam + 4);
    uVar5 = 0x18;
    CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar2, uVar5, uVar4, uVar3);
    return 3;
}

MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    JpeCtx_t *pJVar2;

    if (hDev == (MHAL_VENC_DEV_HANDLE)0x0)
        return 6;
    if (u8ForceOneChannel != 0 && *(int *)((int)hDev + 0x20) >= 1)
    {
        if (-1 < ven_log_filters[9].log_level)
        {
            CamOsPrintf("[ven-e][%s] Channel Num %d Over\n", ven_log_filters[9].tag_str, __FUNCTION__);
            return 8;
        }
        return 8;
    }
    pJVar2 = JpeCtxAcquire(hDev);
    if (pJVar2 == NULL)
    {
        if (-1 < ven_log_filters[9].log_level && (CamOsPrintf("[ven-e][%s] %s:%d JpeCtxAcquire Fail\n",ven_log_filters[9].tag_str, __FUNCTION__,0x202), -1 < ven_log_filters[9].log_level))
        {
            CamOsPrintf("[ven-e][%s] %s:%d\n", ven_log_filters[9].tag_str, __FUNCTION__, 0x20f);
            return 0x12;
        }
        return 0x12;
    }
    *(int *)((int)hDev + 0x20) = *(int *)((int)hDev + 0x20) + 1;
    *phInst = pJVar2;
    return 0;
}

MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    MHAL_ErrCode_e eError = 0;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;

    if (pJpeCtx)
    {
        pJpeDev = pJpeCtx->pJpeDev;
        pJpeDev->nRefCount--;
        pJpeCtx->pRelease(pJpeCtx);
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    char *pcVar1;
    int iVar2;
    u8 *puVar3;
    uint16 *puVar4;
    u32 uVar5;
    uint32 uVar6;
    MS_U32 MVar7;
    u32 uVar8;
    MS_S32 MVar9;
    u8 *pbVar10;
    u8 *pbVar11;
    input_mode_e iVar12;
    input_mode_e iVar13;
    u32 uVar14;
    MHAL_VENC_InternalBuf_t VEncBuf;
    JpeCfg tJpeCfg;

    if (hInst == (MHAL_VENC_INST_HANDLE)0x0)
    {
        if (-1 < ven_log_filters[9].log_level)
        {
            CamOsPrintf("[ven-e][%s] In %s parameter pJpeCtx is null! err = %x\n", ven_log_filters[9].tag_str, __FUNCTION__, 6);
            return 6;
        }
        return 6;
    }
    memset(&tJpeCfg,0,0x128);
    if (0x80020006 < eType)
    {
        switch (eType)
        {
            case 0x80030004:
                if (pstParam != NULL)
                {
                    if (*(int *)((int)hInst + 0xc) != 0)
                    {
                        CamOsCopyFromUpperLayer(&VEncBuf,pstParam,0xd8);
                        pstParam = &VEncBuf;
                    }
                    uVar5 = (((MHAL_VENC_InternalBuf_t *)pstParam)->stVerCtl).u32Size;
                    if ((uVar5 != 0xd8) || ((((MHAL_VENC_InternalBuf_t *)pstParam)->stVerCtl).u32Version != 1))
                    {
                        if (ven_log_filters[9].log_level >= 0)
                        {
                            uVar14 = 1;
                            MVar7 = (((MHAL_VENC_InternalBuf_t *)pstParam)->stVerCtl).u32Version;
                            uVar8 = 0xd8;
                            break;
                        }
                        return 3;
                    }
                    if (((MHAL_VENC_InternalBuf_t *)pstParam)->pu8IntrAlVirBuf == NULL)
                    {
                        if (3 < ven_log_filters[9].log_level)
                            CamOsPrintf("[ven-d][%s] %s, stream on without AlBuf\n", ven_log_filters[9].tag_str, __FUNCTION__);
                    }
                    else
                    {
                        tJpeCfg.args.tInBufCfg.eInBufMode = (input_mode_e)((MHAL_VENC_InternalBuf_t *)pstParam)->pu8IntrAlVirBuf;
                        tJpeCfg.args.tInBufCfg.uMiuIdx = (uint32)((MHAL_VENC_InternalBuf_t *)pstParam)->phyIntrAlPhyBuf;
                        tJpeCfg.args.tInBufCfg.uPitchWidth = ((MHAL_VENC_InternalBuf_t *)pstParam)->u32IntrAlBufSize;
                    }
                    tJpeCfg.type = JPE_CFG_INTERNALBUF;
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                }
                iVar2 = 1;
                *(u8 *)((int)hInst + 0x29c) = 1;
                JpeCtxStreamOn(hInst,iVar2);
                return 0;
            case 0x80030005:
                memset(&tJpeCfg,0,0x128);
                tJpeCfg.type = JPE_CFG_CMDQ;
                JpeCtxSetCfg(hInst,&tJpeCfg);
                iVar2 = CamOsChipRevision();
                if (iVar2 == 1)
                    imi_commom_addr_used = imi_commom_addr_used & 0x7fffffff;
                CamOsUsSleep(4000);
                iVar2 = 0;
                JpeCtxStreamOn(hInst,iVar2);
                return 0;
            case 0x80030006:
                if (ven_log_filters[9].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] not support E_MHAL_VENC_PARTIAL_NOTIFY\n", ven_log_filters[9].tag_str) ;
                return 0;
            case 0x8003000c:
                uVar5 = *(u32 *)pstParam;
                if ((uVar5 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_FRAME;
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    tJpeCfg.args.tInBufCfg.eInBufMode = (input_mode_e)*(s8 *)((int)pstParam + 8);
                    tJpeCfg.args.tInBufCfg.uMiuIdx = *(u32 *)((int)pstParam + 0xc);
                    if (((tJpeCfg.args.tInBufCfg.uMiuIdx & 0xf) != 0) && (tJpeCfg.args.tInBufCfg.uMiuIdx = 0, -1 < ven_log_filters[9].log_level))
                        CamOsPrintf("[ven-e][%s] Buff size threshold need 16-byte unit", ven_log_filters[9].tag_str);
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
            LAB_00060ac0:
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 1;
                MVar7 = *(MS_U32 *)((int)pstParam + 4);
                uVar8 = 0x14;
                break;
            case 0x8003000d:
                uVar5 = *(u32 *)pstParam;
                if ((uVar5 == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_FLUSH_CACHE;
                    tJpeCfg.args.tInBufCfg.eInBufMode = *(input_mode_e *)((int)pstParam + 8);
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
            LAB_00060e70:
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 1;
            LAB_00060e0c:
                MVar7 = *(MS_U32 *)((int)pstParam + 4);
                uVar8 = 0xc;
                break;
            default:
                if (eType + 0x7ffcffff >= 0x21)
                {
                    if (-1 >= ven_log_filters[9].log_level)
                        return 8;
                    CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
                    return 8;
                }
                return 0;
        }
        pcVar1 = "[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n";
        CamOsPrintf(pcVar1,ven_log_filters[9].tag_str,uVar5,uVar8,MVar7,uVar14);
        return 3;
    }
    if (eType >= 0x80020001)
    {
        uVar5 = *(u32 *)pstParam;
        switch (eType)
        {
            case 0x80020002:
                if ((uVar5 == 0x1c) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_RAWDATA;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    uVar8 = *(u32 *)((int)pstParam + 0x14);
                    if (((u8 *)uVar8 == NULL) || ((((uVar14 = *(u32 *)((int)pstParam + 0x18), uVar14 == 0 || (uVar5 = *(u32 *)((int)pstParam + 0xc), tJpeCfg.args.tInBufCfg.uMiuIdx < (u8 *)(uVar8 + uVar5))) || (puVar3 = *(u8 **)((int)pstParam + 0x10), tJpeCfg.args.tInBufCfg.uPitchWidth < puVar3 + uVar14)) || ((((uVar8 & 7) != 0 || (uVar14 & 1) != 0) || (uVar5 & 0xff) != 0) || ((u32)puVar3 & 0xf) != 0))))
                    {
                        if (ven_log_filters[9].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] Crop(w:%d,h:%d,x:%d,y:%d) not support, need w:%dx,h:%dx,x:%dx,y:%dx \n", ven_log_filters[9].tag_str, uVar8, *(u32 *)((int)pstParam + 0x18), *(u32 *)((int)pstParam + 0xc), *(u32 *)((int)pstParam + 0x10), 8, 2, 0x100, 0x10);
                        return 3;
                    }
                    if ((((u8 *)(uVar8 + -0x10) < (u8 *)0xef1) && (0xf < (u32)uVar14)) && ((u32)(uVar14 * uVar8) < 0x7f8001))
                    {
                        MVar9 = 0;
                        tJpeCfg.args.tCmdqCfg.uCount = uVar8;
                        tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr = uVar14;
                        tJpeCfg.args.tInBufCfg.tInBufY.uBufSize = uVar5;
                        tJpeCfg.args.tInBufCfg.tInBufC.pVirAddr = puVar3;
                        JpeCtxSetCfg(hInst,&tJpeCfg);
                        return MVar9;
                    }
                    if (ven_log_filters[9].log_level < 0)
                        return 3;
                    pcVar1 = "[ven-e][%s] Crop(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n";
                    CamOsPrintf(pcVar1,ven_log_filters[9].tag_str,uVar8,uVar14,0x10,0x10,0xf00,0x7f8000);
                    return 3;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 1;
                MVar7 = *(MS_U32 *)((int)pstParam + 4);
                uVar8 = 0x1c;
                break;
            case 0x80020003:
                if ((uVar5 == 0xb0) && (iVar12 = *(input_mode_e *)((int)pstParam + 4), iVar12 == VENC_INPUT_NORMAL))
                {
                    tJpeCfg.type = JPE_CFG_RC;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    if (*(int *)((int)pstParam + 8) == 9)
                    {
                        if ((0x5a < *(u32 *)((int)pstParam + 0xc)) && (-1 < ven_log_filters[9].log_level))
                            CamOsPrintf("[ven-e][%s] Qf need [20,90], set user qtable with qf=0\n", ven_log_filters[9].tag_str);
                        tJpeCfg.args.tInBufCfg.eInBufMode = 0;
                        tJpeCfg.args.tRCCfg.uQFactor = *(uint32 *)((int)pstParam + 0xc);
                        puVar4 = tJpeCfg.args.tRCCfg.uYQTable;
                        pbVar11 = (u8 *)((int)pstParam + 0x10);
                        do
                        {
                            pbVar10 = pbVar11 + 1;
                            *puVar4 = (u16)*pbVar11;
                            puVar4 = puVar4 + 1;
                            pbVar11 = pbVar10;
                        } while (pbVar10 != (u8 *)((int)pstParam + 0x50));
                        puVar4 = tJpeCfg.args.tRCCfg.uCQTable;
                        do
                        {
                            pbVar11 = pbVar10 + 1;
                            *puVar4 = (u16)*pbVar10;
                            puVar4 = puVar4 + 1;
                            pbVar10 = pbVar11;
                        } while ((u8 *)((int)pstParam + 0x90) != pbVar11);
                    }
                    else if (*(int *)((int)pstParam + 8) == 10)
                    {
                        tJpeCfg.args.tRCCfg.uMaxQFactor = *(uint32 *)((int)pstParam + 0x98);
                        tJpeCfg.args.tInBufCfg.eInBufMode = iVar12;
                        if (0x59 < tJpeCfg.args.tRCCfg.uMaxQFactor - 1)
                        {
                            if (0 < ven_log_filters[9].log_level)
                                CamOsPrintf("[ven-w][%s] maxqp %d is invalid, set %d instead\n", ven_log_filters[9].tag_str, tJpeCfg.args.tRCCfg.uMaxQFactor, 0x5a);
                            tJpeCfg.args.tRCCfg.uMaxQFactor = 0x5a;
                        }
                        tJpeCfg.args.tRCCfg.uMinQFactor = *(uint32 *)((int)pstParam + 0x9c);
                        if (0x59 < tJpeCfg.args.tRCCfg.uMinQFactor - 1)
                        {
                            if (0 < ven_log_filters[9].log_level)
                                CamOsPrintf("[ven-w][%s] minqp %d is invalid, set %d instead\n", ven_log_filters[9].tag_str, tJpeCfg.args.tRCCfg.uMinQFactor, 1);
                            tJpeCfg.args.tRCCfg.uMinQFactor = 1;
                        }
                        tJpeCfg.args.tRCCfg.uFrmRateNum = *(uint32 *)((int)pstParam + 0x90);
                        tJpeCfg.args.tRCCfg.uFrmRateDen = *(uint32 *)((int)pstParam + 0x94);
                        tJpeCfg.args.tRCCfg.uBitRate = *(uint32 *)((int)pstParam + 0xc);
                        puVar4 = tJpeCfg.args.tRCCfg.uYQTable;
                        pbVar11 = (u8 *)((int)pstParam + 0x10);
                        do
                        {
                            pbVar10 = pbVar11 + 1;
                            *puVar4 = (u16)*pbVar11;
                            puVar4 = puVar4 + 1;
                            pbVar11 = pbVar10;
                        } while ((u8 *)((int)pstParam + 0x50) != pbVar10);
                        puVar4 = tJpeCfg.args.tRCCfg.uCQTable;
                        pbVar11 = (u8 *)((int)pstParam + 0x50);
                        do
                        {
                            pbVar10 = pbVar11 + 1;
                            *puVar4 = (u16)*pbVar11;
                            puVar4 = puVar4 + 1;
                            pbVar11 = pbVar10;
                        } while ((u8 *)((int)pstParam + 0x90) != pbVar10);
                    }
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 1;
                MVar7 = *(MS_U32 *)((int)pstParam + 4);
                uVar8 = 0xb0;
                break;
            case 0x80020004:
                if ((uVar5 == 0xc) && (*(int *)((int)pstParam + 4) == 2))
                {
                    tJpeCfg.type = JPE_CFG_RAWDATA;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    uVar5 = tJpeCfg.args.tCmdqCfg.uCount + 0xf >> 4;
                    iVar13 = uVar5 * *(u16 *)((int)pstParam + 8);
                    iVar12 = (tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr + 0xf >> 4) * uVar5;
                    if (iVar12 < iVar13 || iVar12 - iVar13 == 0)
                    {
                        if (-1 < ven_log_filters[9].log_level)
                            CamOsPrintf("[ven-e][%s] Restart Interval out of range! encode without restart.\n", ven_log_filters[9].tag_str);
                        iVar13 = 0;
                    }
                    tJpeCfg.type = JPE_CFG_RST;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    tJpeCfg.args.tRstCfg.bRstIrqEnable = *(s8 *)((int)pstParam + 10) != 0;
                    tJpeCfg.args.tInBufCfg.eInBufMode = iVar13;
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 2;
                goto LAB_00060e0c;
            case 0x80020005:
                if ((uVar5 == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_HEAD;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    tJpeCfg.args.tCmdqCfg.bCmdqEnable = *(s8 *)((int)pstParam + 8) != 0;
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
                goto LAB_00060e70;
            case 0x80020006:
                if ((uVar5 == 0x10) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.args.tInBufCfg.uMiuIdx = *(uint32 *)((int)pstParam + 0xc);
                    if ((0x3ff < tJpeCfg.args.tInBufCfg.uMiuIdx - 1) || (*(input_mode_e *)((int)pstParam + 8) == 0))
                    {
                        if (ven_log_filters[9].log_level < 0)
                            return 3;
                        CamOsPrintf("[ven-e][%s] invalid input buffer:%p len:%d Range[1, 1024]\n", ven_log_filters[9].tag_str, *(u32 *)((int)pstParam + 8), tJpeCfg.args.tInBufCfg.uMiuIdx);
                        return 3;
                    }
                    tJpeCfg.type = JPE_CFG_USER_DATA;
                    tJpeCfg.args.tInBufCfg.eInBufMode = *(input_mode_e *)((int)pstParam + 8);
                    JpeCtxSetCfg(hInst,&tJpeCfg);
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar14 = 1;
                MVar7 = *(MS_U32 *)((int)pstParam + 4);
                uVar8 = 0x10;
                break;
            default:
                if ((uVar5 != 0x14) || (*(int *)((int)pstParam + 4) != 1))
                    goto LAB_00060ac0;
                uVar5 = *(u32 *)((int)pstParam + 8);
                if (((uVar5 & 7) != 0) || ((*(u32 *)((int)pstParam + 0xc) & 1) != 0))
                {
                    if (ven_log_filters[9].log_level < 0)
                        return 3;
                    pcVar1 = "[ven-e][%s] width(%d) need %dx and height(%d) need %dx\n";
                    uVar14 = 2;
                    MVar7 = *(MS_U32 *)((int)pstParam + 0xc);
                    uVar8 = 8;
                    CamOsPrintf(pcVar1,ven_log_filters[9].tag_str,uVar5,uVar8,MVar7,uVar14);
                    return 3;
                }
                tJpeCfg.type = JPE_CFG_RAWDATA;
                JpeCtxGetCfg(hInst,&tJpeCfg);
                puVar3 = *(u8 **)((int)pstParam + 8);
                uVar6 = *(uint32 *)((int)pstParam + 0xc);
                if ((((u8 *)tJpeCfg.args.tInBufCfg.uMiuIdx != puVar3) || (tJpeCfg.args.tInBufCfg.uPitchWidth != uVar6)) || (((tJpeCfg.args.tInBufCfg.tInBufY.pVirAddr == NULL && tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr == 0) && tJpeCfg.args.tInBufCfg.tInBufY.uBufSize == 0) && tJpeCfg.args.tInBufCfg.tInBufC.pVirAddr == NULL))
                {
                    tJpeCfg.args.tInBufCfg.tInBufY.uBufSize = 0;
                    tJpeCfg.args.tInBufCfg.tInBufC.pVirAddr = NULL;
                    tJpeCfg.args.tInBufCfg.tInBufY.pVirAddr = puVar3;
                    tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr = uVar6;
                }
                tJpeCfg.args.tInBufCfg.uMiuIdx = (uint32)puVar3;
                tJpeCfg.args.tInBufCfg.uPitchWidth = uVar6;
                if (((0xef0 < tJpeCfg.args.tCmdqCfg.uCount - 0x10) || (tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr < 0x10)) || (0x7f8000 < tJpeCfg.args.tCmdqCfg.uCount * tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr))
                {
                    if (ven_log_filters[9].log_level < 0)
                        return 3;
                    pcVar1 = "[ven-e][%s] Res(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n";
                    uVar8 = tJpeCfg.args.tInBufCfg.tInBufY.pVirAddr;
                    uVar14 = tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr;
                    CamOsPrintf(pcVar1,ven_log_filters[9].tag_str,uVar8,uVar14,0x10,0x10,0xf00,0x7f8000);
                    return 3;
                }
                MVar9 = *(MS_S32 *)((int)pstParam + 0x10);
                switch (MVar9)
                {
                    case 0:
                        tJpeCfg.args.tInBufCfg.eInBufMode = VENC_INPUT_HANDSHAKE|VENC_INPUT_NORMAL;
                        JpeCtxSetCfg(hInst,&tJpeCfg);
                        return MVar9;
                    case 1:
                        tJpeCfg.args.tInBufCfg.eInBufMode = VENC_INPUT_RING;
                        break;
                    case 2:
                        tJpeCfg.args.tInBufCfg.eInBufMode = 0;
                        break;
                    case 3:
                        tJpeCfg.args.tInBufCfg.eInBufMode = VENC_INPUT_NORMAL;
                        break;
                    default:
                        MVar9 = 3;
                        JpeCtxSetCfg(hInst,&tJpeCfg);
                        return MVar9;
                }
                MVar9 = 0;
                JpeCtxSetCfg(hInst,&tJpeCfg);
                return MVar9;
        }
        pcVar1 = "[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n";
        CamOsPrintf(pcVar1,ven_log_filters[9].tag_str,uVar5,uVar8,MVar7,uVar14);
        return 3;
    }
    if (eType + 0x7ffcffff < 0x21)
        return 0;
    if (-1 < ven_log_filters[9].log_level)
        CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
    return 8;
}

MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    u16 uVar1;
    uint16 *puVar2;
    int iVar3;
    u8 *puVar4;
    u8 *puVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 u32RstInterval;
    JpeCfg tJpeCfg;

    if (hInst != (MHAL_VENC_INST_HANDLE)0x0 && pstParam != NULL)
    {
        memset(&tJpeCfg,0,0x128);
        if (0x80020005 < eType)
        {
            if (eType == 0x80030006)
            {
                if (ven_log_filters[9].log_level < 1)
                    return 0;
                CamOsPrintf("[ven-w][%s] not support E_MHAL_VENC_PARTIAL_NOTIFY\n", ven_log_filters[9].tag_str) ;
                return 0;
            }
            if (eType != 0x8003000c)
            {
                if (eType + 0x7ffcffff < 0x21)
                    return 0;
                if (-1 < ven_log_filters[9].log_level)
                    CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
                return 8;
            }
            iVar3 = *(int *)pstParam;
            if ((iVar3 == 0x14) && (*(int *)((int)pstParam + 4) == 1))
            {
                tJpeCfg.type = JPE_CFG_FRAME;
                JpeCtxGetCfg(hInst,&tJpeCfg);
                *(s8 *)((int)pstParam + 8) = (s8)tJpeCfg.args.tInBufCfg.eInBufMode;
                *(uint32 *)((int)pstParam + 0xc) = tJpeCfg.args.tInBufCfg.uMiuIdx;
                *(u32 *)((int)pstParam + 0x10) = 0;
                return 0;
            }
        LAB_000610ee:
            if (ven_log_filters[9].log_level < 0)
                return 3;
            uVar8 = 1;
            uVar6 = *(u32 *)((int)pstParam + 4);
            uVar7 = 0x14;
            CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar3, uVar7, uVar6, uVar8);
            return 3;
        }
        if (eType < 0x80020001)
        {
            if (eType + 0x7ffcffff >= 0x21)
            {
                if (-1 < ven_log_filters[9].log_level)
                    CamOsPrintf("[ven-e][%s] In %s command 0x%x is not support!\n", ven_log_filters[9].tag_str, __FUNCTION__, eType);
                return 8;
            }
            return 0;
        }
        iVar3 = *(int *)pstParam;
        switch (eType)
        {
            case 0x80020002:
                if ((iVar3 == 0x1c) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_RAWDATA;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    *(uint32 *)((int)pstParam + 0xc) = tJpeCfg.args.tInBufCfg.tInBufY.uBufSize;
                    *(u8 **)((int)pstParam + 0x10) = tJpeCfg.args.tInBufCfg.tInBufC.pVirAddr;
                    *(u8 **)((int)pstParam + 0x14) = tJpeCfg.args.tInBufCfg.tInBufY.pVirAddr;
                    *(uint32 *)((int)pstParam + 0x18) = tJpeCfg.args.tInBufCfg.tInBufY.uMiuAddr;
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar8 = 1;
                uVar6 = *(u32 *)((int)pstParam + 4);
                uVar7 = 0x1c;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar3, uVar7, uVar6, uVar8);
                return 3;
            case 0x80020003:
                if ((iVar3 == 0xb0) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_RC;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    if (tJpeCfg.args.tInBufCfg.eInBufMode == 0)
                    {
                        *(u32 *)((int)pstParam + 8) = 9;
                        *(uint32 *)((int)pstParam + 0xc) = tJpeCfg.args.tRCCfg.uQFactor;
                        puVar2 = tJpeCfg.args.tRCCfg.uYQTable;
                        puVar5 = (u8 *)((int)pstParam + 0x10);
                        do
                        {
                            puVar4 = puVar5 + 1;
                            *puVar5 = (s8)*puVar2;
                            puVar2 = puVar2 + 1;
                            puVar5 = puVar4;
                        } while ((u8 *)((int)pstParam + 0x50) != puVar4);
                        puVar2 = tJpeCfg.args.tRCCfg.uCQTable;
                        puVar5 = (u8 *)((int)pstParam + 0x50);
                        do
                        {
                            puVar4 = puVar5 + 1;
                            *puVar5 = (s8)*puVar2;
                            puVar2 = puVar2 + 1;
                            puVar5 = puVar4;
                        } while ((u8 *)((int)pstParam + 0x90) != puVar4);
                        return 0;
                    }
                    if (tJpeCfg.args.tInBufCfg.eInBufMode != VENC_INPUT_NORMAL)
                        return 0;
                    *(u32 *)((int)pstParam + 8) = 10;
                    *(uint32 *)((int)pstParam + 0x98) = tJpeCfg.args.tRCCfg.uMaxQFactor;
                    *(uint32 *)((int)pstParam + 0x9c) = tJpeCfg.args.tRCCfg.uMinQFactor;
                    *(uint32 *)((int)pstParam + 0x90) = tJpeCfg.args.tRCCfg.uFrmRateNum;
                    *(uint32 *)((int)pstParam + 0x94) = tJpeCfg.args.tRCCfg.uFrmRateDen;
                    *(uint32 *)((int)pstParam + 0xc) = tJpeCfg.args.tRCCfg.uBitRate;
                    puVar2 = tJpeCfg.args.tRCCfg.uYQTable;
                    puVar5 = (u8 *)((int)pstParam + 0x10);
                    do
                    {
                        puVar4 = puVar5 + 1;
                        *puVar5 = (s8)*puVar2;
                        puVar2 = puVar2 + 1;
                        puVar5 = puVar4;
                    } while (puVar4 != (u8 *)((int)pstParam + 0x50));
                    puVar2 = tJpeCfg.args.tRCCfg.uCQTable;
                    do
                    {
                        puVar5 = puVar4 + 1;
                        *puVar4 = (s8)*puVar2;
                        puVar2 = puVar2 + 1;
                        puVar4 = puVar5;
                    } while (puVar5 != (u8 *)((int)pstParam + 0x90));
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar8 = 1;
                uVar6 = *(u32 *)((int)pstParam + 4);
                uVar7 = 0xb0;
                CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar3, uVar7, uVar6, uVar8);
                return 3;
            case 0x80020004:
                if ((iVar3 == 0xc) && (*(int *)((int)pstParam + 4) == 2))
                {
                    tJpeCfg.type = JPE_CFG_RST;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    u32RstInterval = tJpeCfg.args.tRstCfg.uRestartInterval;
                    tJpeCfg.type = JPE_CFG_RAWDATA;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    uVar1 = u32RstInterval / (tJpeCfg.args.tInBufCfg.uMiuIdx + 7 >> 3);
                    *(u16 *)((int)pstParam + 8) = uVar1;
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar8 = 2;
                break;
            case 0x80020005:
                if ((iVar3 == 0xc) && (*(int *)((int)pstParam + 4) == 1))
                {
                    tJpeCfg.type = JPE_CFG_HEAD;
                    JpeCtxGetCfg(hInst,&tJpeCfg);
                    *(bool *)((int)pstParam + 8) = tJpeCfg.args.tCmdqCfg.bCmdqEnable;
                    return 0;
                }
                if (ven_log_filters[9].log_level < 0)
                    return 3;
                uVar8 = 1;
                break;
            default:
                if (iVar3 != 0x14 || *(int *)((int)pstParam + 4) != 1)
                    goto LAB_000610ee;
                tJpeCfg.type = JPE_CFG_RAWDATA;
                JpeCtxGetCfg(hInst,&tJpeCfg);
                *(uint32 *)((int)pstParam + 8) = tJpeCfg.args.tInBufCfg.uMiuIdx;
                *(uint32 *)((int)pstParam + 0xc) = tJpeCfg.args.tInBufCfg.uPitchWidth;
                switch (tJpeCfg.args.tInBufCfg.eInBufMode)
                {
                    case 0:
                        *(u32 *)((int)pstParam + 0x10) = 2;
                        return tJpeCfg.args.tInBufCfg.eInBufMode;
                    case VENC_INPUT_NORMAL:
                        uVar7 = 3;
                        break;
                    case VENC_INPUT_HANDSHAKE|VENC_INPUT_NORMAL:
                        *(u32 *)((int)pstParam + 0x10) = 0;
                        return 0;
                    case VENC_INPUT_RING:
                        uVar7 = 1;
                        break;
                    default:
                        return 3;
                }
                *(u32 *)((int)pstParam + 0x10) = uVar7;
                return 0;
        }
        uVar6 = *(u32 *)((int)pstParam + 4);
        uVar7 = 0xc;
        CamOsPrintf("[ven-e][%s] The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", ven_log_filters[9].tag_str, iVar3, uVar7, uVar6, uVar8);
        return 3;
    }
    return 6;
}

MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;
    int nRet;
    input_mode_e eTempInBufMode;
    uint32 uTempMiuIdx = 0;
    JpeCfg tJpeCfg;
    JpeBuffer_t *pJpeCfgOutBuf = &tJpeCfg.args.tOutBufCfg.tOutBuf;
    JpeInBufCfg_t *pJpeCfgInBufCfg = &tJpeCfg.args.tInBufCfg;
    JpeRawData_t *pJpeCfgRawData = &tJpeCfg.args.tRawDataCfg;
    JpeInternalBuf *pJpeCfgInternalBuf = &tJpeCfg.args.tInternalBufCfg;
    JpeBuffer_t *pJpeInternalTotalBuf = &pJpeCfgInternalBuf->tTotalBuf;
    CamOsTimespec_t timer;

    if (!pJpeCtx || !pstInOutBuf)
    {
        VEN_ERR("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    pJpeDev = pJpeCtx->pJpeDev;

    CamOsGetMonotonicTime(&pJpeDev->encode_start_time);
    JpeDoneStart.total_time[0] += _JpeTimespecDiffNs(&pJpeDev->utilization_calc_end, &pJpeDev->encode_start_time);
    JpeDoneStart.total_time[1] += _JpeTimespecDiffNs(&pJpeDev->utilization_calc_end, &pJpeDev->encode_start_time);

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    tJpeCfg.type = JPE_CFG_RAWDATA;
    JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

    switch (pstInOutBuf->eInputMode)
    {
        case E_MHAL_VENC_INPUT_NORMAL:
            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE normal mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }
            eTempInBufMode = VENC_INPUT_NORMAL;
            break;

        case E_MHAL_VENC_INPUT_HANDSHAKE:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE RING mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_HANDSHAKE);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_HANDSHAKE;
            break;

        case E_MHAL_VENC_INPUT_RING:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE RING mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_RING);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_RING;
            break;

        case E_MHAL_VENC_INPUT_IMI:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (pJpeCfgRawData->uWidth > 1920 && (pJpeCfgRawData->eRawFormat == JPE_RAW_NV12 || pJpeCfgRawData->eRawFormat == JPE_RAW_NV21))
            {
                VEN_ERR("JPE IMI mode max_width is %d when 420, input width: %d\n", 1920, pJpeCfgRawData->uWidth);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (CamOsChipRevision() == 1 && pJpeCfgRawData->uWidth > 3248 && pJpeCtx->imi_commom_buf_check)
            {
                pJpeCtx->imi_commom_buf_check = 0;
                if (imi_commom_addr_priority == 1 || (imi_commom_addr_used & 0x7FFFFFFF))
                {
                    VEN_ERR("IMI commom buf is uesd by ven, width %d, priority %d\n", pJpeCfgRawData->uWidth, imi_commom_addr_priority);
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }
                imi_commom_addr_used = 0x80000000;
                VEN_WRN("jpeg use IMI commom buf first\n");
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_IMI;
            break;

        case E_MHAL_VENC_INPUT_EMI:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE EMI mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_EMI);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_EMI;
            break;

        default:
            VEN_ERR("invaild inputmod %x\n", pstInOutBuf->eInputMode);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!(eTempInBufMode & (VENC_INPUT_NORMAL | VENC_INPUT_RING | VENC_INPUT_IMI | VENC_INPUT_EMI)))
    {
        VEN_ERR("input mode %x not support!\n", eTempInBufMode);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!pstInOutBuf->phyOutputBuf || !pstInOutBuf->u32OutputBufSize)
    {
        VEN_ERR("Output buffer is not assigned\n");
        return E_MHAL_ERR_BADADDR;
    }

    if ((pstInOutBuf->phyOutputBuf & 0xF) || (pstInOutBuf->u32OutputBufSize & 0xF))
    {
        VEN_ERR("Jpe Output Addr:%llx Size:%d Need 16 Align\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
        return E_MHAL_ERR_BADADDR;
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    tJpeCfg.type = JPE_CFG_INTERNALBUF;
    JpeCtxGetCfg(pJpeCtx, &tJpeCfg);
    if (pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_IMI)
    {
        if (pstInOutBuf->phyOutputBuf)
        {
            uTempMiuIdx = (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK) ? 1 : 0;
        }

        if ((pJpeInternalTotalBuf->uMiuAddr && (pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK) && uTempMiuIdx == 0)
            || (pJpeInternalTotalBuf->uMiuAddr && !(pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK) && uTempMiuIdx == 1))
        {
            VEN_ERR("Jpe internalTotalBuf(0x%x) mismatch miu%d ref\n", pJpeInternalTotalBuf->uMiuAddr, uTempMiuIdx);
            return E_MHAL_ERR_BADADDR;
        }
    }
    else
    {
        if (pstInOutBuf->phyInputYUVBuf1 && !(pstInOutBuf->phyInputYUVBuf1 & JPE_MIU1_ADDR_MASK))
        {
            if ((pstInOutBuf->phyInputYUVBuf2 && (pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyInputYUVBuf3 && (pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyOutputBuf && (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                || (pJpeInternalTotalBuf->uMiuAddr && (pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK)))
            {
                VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu0 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                        pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                return E_MHAL_ERR_BADADDR;
            }
            uTempMiuIdx = 0;
        }
        else if (pstInOutBuf->phyInputYUVBuf1 && (pstInOutBuf->phyInputYUVBuf1 & JPE_MIU1_ADDR_MASK))
        {
            if ((pstInOutBuf->phyInputYUVBuf2 && !(pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyInputYUVBuf3 && !(pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyOutputBuf && !(pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                || (pJpeInternalTotalBuf->uMiuAddr && !(pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK)))
            {
                VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu1 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                        pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                return E_MHAL_ERR_BADADDR;
            }
            uTempMiuIdx = 1;
        }
        else
        {
            VEN_ERR("Jpe phyInputYUVBuf1(0x%x) is invalid address\n", pstInOutBuf->phyInputYUVBuf1);
            return E_MHAL_ERR_BADADDR;
        }
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    pJpeCfgInBufCfg->eInBufMode = eTempInBufMode;
    pJpeCfgInBufCfg->uMiuIdx = uTempMiuIdx;
    if (pstInOutBuf->u32InputYUVBuf1Stride & 0xF)
    {
        VEN_ERR("JPE input buf pitch need 16 aligned! YUVBufStride:%d\n", pstInOutBuf->u32InputYUVBuf1Stride);
    }
    pJpeCfgInBufCfg->uPitchWidth = pstInOutBuf->u32InputYUVBuf1Stride;

    pJpeCfgInBufCfg->tInBufY.pVirAddr = NULL;
    pJpeCfgInBufCfg->tInBufY.uMiuAddr = (uint32)pstInOutBuf->phyInputYUVBuf1;
    pJpeCfgInBufCfg->tInBufY.uBufSize = pstInOutBuf->u32InputYUVBuf1Size;

    pJpeCfgInBufCfg->tInBufC.pVirAddr = NULL;
    pJpeCfgInBufCfg->tInBufC.uMiuAddr = (uint32)pstInOutBuf->phyInputYUVBuf2;
    pJpeCfgInBufCfg->tInBufC.uBufSize = pstInOutBuf->u32InputYUVBuf2Size;

    pJpeCfgInBufCfg->uFrameIdx = uClip3(0, 15, pstInOutBuf->u16FrameIdx);
    if ((pstInOutBuf->u16RingBufStartline & 0xF) || (pstInOutBuf->u16RingBufHeight & 0xF))
    {
        VEN_ERR("JPE input buf height need 16 aligned! u16RingBufStartline:%d, u16RingBufHeight: %d. \n", pstInOutBuf->u16RingBufStartline,
                pstInOutBuf->u16RingBufHeight);
    }
    pJpeCfgInBufCfg->uRingBufStartline = pstInOutBuf->u16RingBufStartline;
    pJpeCfgInBufCfg->uRingBufHeight = pstInOutBuf->u16RingBufHeight;

    tJpeCfg.type = JPE_CFG_INBUF;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    pJpeCfgOutBuf->pVirAddr = (uchar *)(uint32)pstInOutBuf->virtOutputBuf;
    pJpeCfgOutBuf->uMiuAddr = (uint32)pstInOutBuf->phyOutputBuf;
    pJpeCfgOutBuf->uBufSize = pstInOutBuf->u32OutputBufSize;
    tJpeCfg.type = JPE_CFG_OUTBUF;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    if (pstInOutBuf->pCmdQ)
    {
        tJpeCfg.args.tCmdqCfg.pCmdqHandle = pstInOutBuf->pCmdQ;
        tJpeCfg.args.tCmdqCfg.bCmdqEnable = 1;
    }
    tJpeCfg.type = JPE_CFG_CMDQ;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

    if (pstInOutBuf->pFlushCacheCb)
    {
        memset(&tJpeCfg, 0, sizeof(JpeCfg));
        tJpeCfg.type = JPE_CFG_FLUSH_CACHE;
        tJpeCfg.args.tFlushCfg.pJpeFlushFunc = pstInOutBuf->pFlushCacheCb;
        JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
    }

    nRet = JpeCtxEncFireAndReturn(pJpeCtx);

    if (nRet)
    {
        VEN_ERR("JpeCtxEncFireAndReturn Fail , err %d\n", nRet);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstInOutBuf->pCmdQ)
    {
        uint32 i, u32RegAddr;
        int nRetry;
        uint16 u16RegValue, u16PollMask;
        uint8 bPollEq;
        MHAL_CMDQ_CmdqInterface_t *pstCmdq = pstInOutBuf->pCmdQ;
        uint32 nCmdqRet, u32RegCmdLen;
        uint32 u32RegMultiCmdLen, u32RegOneCmdLen;
        uint64 *u64CmdqBuf;

        memset(&tJpeCfg, 0, sizeof(JpeCfg));
        tJpeCfg.type = JPE_CFG_CMDQ;
        JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

        u32RegCmdLen = tJpeCfg.args.tCmdqCfg.uCount;
        u32RegMultiCmdLen = tJpeCfg.args.tCmdqCfg.uMutiCount;
        u32RegOneCmdLen = u32RegCmdLen - u32RegMultiCmdLen;
        u64CmdqBuf = tJpeCfg.args.tCmdqCfg.pCmdq;
        VEN_DBG("u32RegCmdLen %d, u32RegMultiCmdLen %d\n", u32RegCmdLen, u32RegMultiCmdLen);

        nRetry = 100;
        do
        {
            nCmdqRet = pstCmdq->MHAL_CMDQ_CheckBufAvailable(pstCmdq, u32RegCmdLen);
            if (nCmdqRet)
                break;
        } while (nRetry--);

        if (nRetry == 0)
        {
            VEN_ERR("MHAL_CMDQ_CheckBufAvailable fail\n");
            return E_MHAL_ERR_NOBUF;
        }

        for (i = 0; i < u32RegOneCmdLen; i++)
        {
            u32RegAddr = (uint32)(u64CmdqBuf[i] & 0xFFFFFFFF);
            u16RegValue = (uint16)((u64CmdqBuf[i] >> 32) & 0xFFFF);
            u16PollMask = (uint16)((u64CmdqBuf[i] >> 48) & 0xFFFF);
            VEN_DBG("WriteReg(no.%d)    0x%08X  0x%04X  0x%04X\n", i, u32RegAddr, u16RegValue, u16PollMask);

            if (!u16PollMask)
            {
                pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, (u32RegAddr & 0xFFFFFF) >> 1, u16RegValue);
            }
            else
            {
                bPollEq = TRUE;
                pstCmdq->MHAL_CMDQ_CmdqPollRegBits(pstCmdq, (u32RegAddr & 0xFFFFFF) >> 1, u16RegValue, u16PollMask, bPollEq);
            }
        }

        pstCmdq->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdq, (MHAL_CMDQ_MultiCmdBuf_t *)&u64CmdqBuf[u32RegOneCmdLen], u32RegMultiCmdLen);
    }

    CamOsGetMonotonicTime(&timer);
    pJpeCtx->tRCStates[0].total_fire_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
    pJpeCtx->tRCStates[1].total_fire_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);

    return nRet;
}

MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE hInst)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    JpeCfg tJpeGetCfg;
    uint32 u32Addr;
    int i;

    memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
    tJpeGetCfg.type = JPE_CFG_CMDQ;
    JpeCtxGetCfg(pJpeCtx, &tJpeGetCfg);

    pstCmdq = tJpeGetCfg.args.tCmdqCfg.pCmdqHandle;
    if (!pstCmdq)
    {
        return 0;
    }

    i = 100;
    do
    {
        if (pstCmdq->MHAL_CMDQ_CheckBufAvailable(pstCmdq, 15))
            break;
    } while (i--);

    if (i <= 0)
    {
        VEN_ERR("MHAL_CMDQ_CheckBufAvailable fail\n");
        return E_MHAL_ERR_NOBUF;
    }

    pstCmdq->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdq, E_MHAL_CMDQEVE_JPE_TRIG);
    pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x162040, 0x1);
    pstCmdq->MHAL_CMDQ_WriteRegCmdqMask(pstCmdq, 0x162000, 0xF0, 0xF0);

    memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
    tJpeGetCfg.type = JPE_CFG_INBUF;
    JpeCtxGetCfg(pJpeCtx, &tJpeGetCfg);
    if (tJpeGetCfg.args.tInBufCfg.eInBufMode != VENC_INPUT_IMI)
    {
        u32Addr = tJpeGetCfg.args.tInternalBufCfg.tInputStaticBuf.tBuffer.uMiuAddr;

        memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
        tJpeGetCfg.type = JPE_CFG_INTERNALBUF;
        JpeCtxGetCfg(pJpeCtx, &tJpeGetCfg);

        pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x16200C, (u32Addr >> 8) ? 1 : 0);
        pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x16200E, (u32Addr >> 24) ? 1 : 0);
        pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x162014, (u32Addr >> 8) ? 1 : 0);
        pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x162016, (u32Addr >> 24) ? 1 : 0);

        for (i = 0; i < 6; i++)
        {
            pstCmdq->MHAL_CMDQ_WriteRegCmdqMask(pstCmdq, 0x162000, 0x0, 0x8002);
        }
        pstCmdq->MHAL_CMDQ_WriteRegCmdqMask(pstCmdq, 0x162000, 0x2, 0x8002);
    }

    pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x16204C, 0x0);
    pstCmdq->MHAL_CMDQ_WriteRegCmdq(pstCmdq, 0x162046, 0x7FF);

    return 0;
}

MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev = pJpeCtx->pJpeDev;
    JpeBitstreamInfo_t tStreamInfo;
    MS_S32 nRet;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    u64 timer_ns_diff;
    performance_stati *pDoneStart = &JpeDoneStart;

    CamOsGetMonotonicTime(&timer_start);
    if (pJpeCtx && pstEncRet)
    {
        nRet = JpeCtxEncPostProc(pJpeCtx, &tStreamInfo);
        memset(&pstEncRet->stFrameInfo, 0, sizeof(pstEncRet->stFrameInfo));
        if (nRet == 0)
        {
            pstEncRet->u32OutputBufUsed = tStreamInfo.uOutputSize;
            pstEncRet->stFrameInfo.u32HeaderSize = tStreamInfo.uHeaderLen;
        }
        else if (nRet == CODEC_STATE_DROP_FRAME)
        {
            pstEncRet->u32OutputBufUsed = 0;
            pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
            nRet = 0;
        }
        else
        {
            pstEncRet->u32OutputBufUsed = 0;
            VEN_WRN("JpeCtxEncPostProc Fail , %d\n", nRet);
            nRet = E_MHAL_ERR_ILLEGAL_PARAM;
        }
        CamOsGetMonotonicTime(&timer);
        pJpeCtx->tRCStates[0].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[0].total_frame++;
        pJpeCtx->tRCStates[1].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[1].total_frame++;
        pJpeCtx->tRCStates[2].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[2].total_frame++;
        pJpeCtx->tRCStates[3].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[3].total_frame++;
        pJpeCtx->tRCStates[4].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[4].total_frame++;
        pJpeCtx->tRCStates[0].total_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
        pJpeCtx->tRCStates[1].total_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
        pJpeCtx->tRCStates[0].total_isr_time += pJpeDev->encode_total_ns;
        pJpeCtx->tRCStates[1].total_isr_time += pJpeDev->encode_total_ns;
        pJpeCtx->tRCStates[0].total_isr_done_time += _JpeTimespecDiffNs(&pJpeDev->isr_end_time, &timer);
        pJpeCtx->tRCStates[1].total_isr_done_time += _JpeTimespecDiffNs(&pJpeDev->isr_end_time, &timer);
        pJpeCtx->tRCStates[0].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);
        pJpeCtx->tRCStates[1].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);
        pDoneStart->total_frame[0]++;
        pDoneStart->total_frame[1]++;
        pJpeDev->encode_total_ns = 0;
        CamOsGetMonotonicTime(&timer);
        if (_JpeTimespecDiffNs(&pDoneStart->start[0], &timer) > 1000000000 && pDoneStart->total_frame[0])
        {
            pDoneStart->start[0] = timer;
            pDoneStart->av_time[0] = CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000, &g_uiremainder);
            pDoneStart->total_time[0] = 0;
            pDoneStart->total_frame[0] = 0;
        }
        if (_JpeTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
        {
            pDoneStart->start[1] = timer;
            pDoneStart->av_time[1] = CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000, &g_uiremainder);
            pDoneStart->total_time[1] = 0;
            pDoneStart->total_frame[1] = 0;
        }
        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[0].rc_calc_start, &timer);
        if (timer_ns_diff > 1000000000 && pJpeCtx->tRCStates[0].total_frame)
        {
            u64 temp = pJpeCtx->tRCStates[0].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[0].rc_calc_start = timer;
            pJpeCtx->tRCStates[0].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[0].total_byte = 0;
            temp = pJpeCtx->tRCStates[0].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[0].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_fire_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_fire_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_isr_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_isr_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_done_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_isr_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_isr_done_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_done_start_time_ms = pDoneStart->av_time[0];
            pJpeCtx->tRCStates[0].total_frame = 0;
            pJpeCtx->tRCStates[0].total_time = 0;
            pJpeCtx->tRCStates[0].total_fire_time = 0;
            pJpeCtx->tRCStates[0].total_isr_time = 0;
            pJpeCtx->tRCStates[0].total_done_time = 0;
            pJpeCtx->tRCStates[0].total_isr_done_time = 0;
        }
        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[1].rc_calc_start, &timer);
        if (timer_ns_diff > 3000000000ULL && pJpeCtx->tRCStates[1].total_frame)
        {
            u64 temp = pJpeCtx->tRCStates[1].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[1].rc_calc_start = timer;
            pJpeCtx->tRCStates[1].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[1].total_byte = 0;
            temp = pJpeCtx->tRCStates[1].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[1].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_fire_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_fire_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_isr_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_isr_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_done_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_isr_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_isr_done_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_done_start_time_ms = pDoneStart->av_time[1];
            pJpeCtx->tRCStates[1].total_frame = 0;
            pJpeCtx->tRCStates[1].total_time = 0;
            pJpeCtx->tRCStates[1].total_fire_time = 0;
            pJpeCtx->tRCStates[1].total_isr_time = 0;
            pJpeCtx->tRCStates[1].total_done_time = 0;
            pJpeCtx->tRCStates[1].total_isr_done_time = 0;
        }
        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[2].rc_calc_start, &timer);
        if (timer_ns_diff > 5000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[2].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[2].rc_calc_start = timer;
            pJpeCtx->tRCStates[2].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[2].total_byte = 0;
            temp = pJpeCtx->tRCStates[2].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[2].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[2].total_frame = 0;
        }
        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[3].rc_calc_start, &timer);
        if (timer_ns_diff > 10000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[3].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[3].rc_calc_start = timer;
            pJpeCtx->tRCStates[3].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[3].total_byte = 0;
            temp = pJpeCtx->tRCStates[3].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[3].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[3].total_frame = 0;
        }
        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[4].rc_calc_start, &timer);
        if (timer_ns_diff > 60000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[4].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[4].rc_calc_start = timer;
            pJpeCtx->tRCStates[4].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[4].total_byte = 0;
            temp = pJpeCtx->tRCStates[4].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[4].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[4].total_frame = 0;
        }
    }
    else
        nRet = E_MHAL_ERR_NULL_PTR;
    CamOsGetMonotonicTime(&pJpeDev->utilization_calc_end);
    return nRet;
}

MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    JpeCfg tJpeCfg;

    memset(&tJpeCfg,0,0x128);
    if (pstParam == NULL)
        return 0;
    pstParam->u32IntrAlBufSize = 0;
    tJpeCfg.type = JPE_CFG_QUERY_INTERNALBUF;
    JpeCtxGetCfg(hInst,&tJpeCfg);
    pstParam->u32IntrRefBufSize = 0;
    (pstParam->stMfcodec).u32Size = 0;
    pstParam->u32RefBufNum = 0;
    pstParam->u32IntrAlBufSize = pstParam->u32IntrAlBufSize + (int)tJpeCfg.args.tCmdqCfg.pCmdq;
    pstParam->stRefBuf[0].u32Size = 0;
    pstParam->stRefBuf[1].u32Size = 0;
    pstParam->stRefBuf[2].u32Size = 0;
    pstParam->stRefBuf[3].u32Size = 0;
    pstParam->stRefBuf[4].u32Size = 0;
    pstParam->stRefBuf[5].u32Size = 0;
    return 0;
}

MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    VEN_ERR("not support MHAL_JPE_IsrProc\n");

    return 0;
}

MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    int iVar1;
    MHAL_VENC_IrqStatus_e MVar2;
    codec_status_e local_20;
    u32 local_1c;
    u32 uStack_18;
    u32 local_14;

    local_1c = 0;
    uStack_18 = 0;
    local_14 = 0;
    iVar1 = CamOsInInterrupt();
    if (iVar1 != 0)
    {
        if (-1 >= ven_log_filters[9].log_level)
            return 9;
        CamOsPrintf("[ven-e][%s] MHAL_JPE_GetEngStatus can\'t run in thread context \n", ven_log_filters[9].tag_str);
        return 9;
    }
    pstParam->phInst = (MHAL_VENC_INST_HANDLE)0x0;
    *(u32 *)&pstParam->phyCurrInBuf = 0;
    *(u32 *)((int)&pstParam->phyCurrInBuf + 4) = 0;
    *(u32 *)&pstParam->phyCurrOutBuf = 0;
    *(u32 *)((int)&pstParam->phyCurrOutBuf + 4) = 0;
    pstParam->u32CurrOutBufSize = 0;
    if (hDev != (MHAL_VENC_DEV_HANDLE)0x0)
    {
        iVar1 = JpeDevGetEngStatus(hDev,&local_20,&local_1c,&uStack_18,&local_14);
        *(int *)((int)hDev + 0xd0) = *(int *)((int)hDev + 0xd0) + 1;
        switch (local_20)
        {
            case CODEC_STATE_BUSY:
                MVar2 = E_MHAL_VENC_BUF_RDY;
                goto LAB_00062156;
            case CODEC_STATE_DONE:
                pstParam->eEncSts = E_MHAL_VENC_FRM_DONE;
                CamOsGetMonotonicTime((CamOsTimespec_t *)((int)hDev + 0xf0));
                *(u64 *)((int)hDev + 0xf8) = _JpeTimespecDiffNs((CamOsTimespec_t *)((int)hDev + 0xe8), (CamOsTimespec_t *)((int)hDev + 0xf0));
                *(int *)((int)hDev + 0xd4) = *(int *)((int)hDev + 0xd4) + 1;
                break;
            case CODEC_STATE_OUTBUF_FULL:
                pstParam->eEncSts = E_MHAL_VENC_BUF_RDY_UNDER_RUN;
                *(u32 *)&pstParam->phyCurrInBuf = local_1c;
                *(u32 *)((int)&pstParam->phyCurrInBuf + 4) = 0;
                *(u32 *)&pstParam->phyCurrOutBuf = uStack_18;
                *(u32 *)((int)&pstParam->phyCurrOutBuf + 4) = 0;
                pstParam->u32CurrOutBufSize = local_14;
                *(int *)((int)hDev + 0xd8) = *(int *)((int)hDev + 0xd8) + 1;
                break;
            case CODEC_STATE_RING_FULL:
                pstParam->eEncSts = E_MHAL_VENC_RING_FULL;
                *(int *)((int)hDev + 0xdc) = *(int *)((int)hDev + 0xdc) + 1;
                break;
            case CODEC_STATE_SLICE_DONE:
                pstParam->eEncSts = E_MHAL_VENC_SLICE_DONE;
                *(u32 *)&pstParam->phyCurrInBuf = local_1c;
                *(u32 *)((int)&pstParam->phyCurrInBuf + 4) = 0;
                *(u32 *)&pstParam->phyCurrOutBuf = uStack_18;
                *(u32 *)((int)&pstParam->phyCurrOutBuf + 4) = 0;
                pstParam->u32CurrOutBufSize = local_14;
                break;
            default:
                MVar2 = E_MHAL_VENC_OTHERS;
            LAB_00062156:
                pstParam->eEncSts = MVar2;
                break;
        }
        return iVar1;
    }
    return 6;
}

MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    int err;

    if (pJpeDev)
    {
        if ((pstAddOutBuf->phyOutBuff & 0xF) || (pstAddOutBuf->u32OutBuffSize & 0xF))
        {
            VEN_ERR("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
            return E_MHAL_ERR_BADADDR;
        }

        err = JpeDevAddOutBuff(pJpeDev, (u32)pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
        if (!err)
        {
            return 0;
        }
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev = pJpeCtx->pJpeDev;
    int err;

    pJpeCtx->tInfoCnt.uCancelIn++;
    if (pJpeDev)
    {
        err = JpeDevEncodeCancel(pJpeDev);
        pJpeCtx->tInfoCnt.uCancelOut++;
        if (err)
        {
            return E_MHAL_ERR_UNEXIST;
        }
        return 0;
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    codec_status_e status;

    status = JpeCtxCheckInstanceStatus(pJpeCtx);
    switch (status)
    {
        default:
        case CODEC_STATE_IDLE:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
        case CODEC_STATE_BUSY:
            *penStatus = E_MHAL_VENC_TASK_BUSY;
            break;
        case CODEC_STATE_DONE:
            *penStatus = E_MHAL_VENC_TASK_DONE;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            *penStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            break;
        case CODEC_STATE_DROP_FRAME:
            *penStatus = E_MHAL_VENC_TASK_DROP;
            break;
    }

    return 0;
}
