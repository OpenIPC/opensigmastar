#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_fs_wrapper.h"
#include "mi_ldc_datatype.h"
#include "../../mhal/include/ldc/mhal_ldc.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_debug.h"

#define LDC_DEV_MAGIC   0x56577724
#define LDC_CHN_MAGIC   0x56588888
#define LDC_MOD_MAGIC   0x56566666
#define LDC_MAX_CHN_NUM 16

extern MI_LDC_IMPL_ModRes_t g_stLdcModRes;

MI_LDC_IMPL_ModRes_t *MI_LDC_COMMON_GetLdcModRes(void)
{
    return &g_stLdcModRes;
}

MI_LDC_IMPL_ModParam_t *MI_LDC_COMMON_GetLdcModParam(void)
{
    return g_stLdcModRes.pstModParam;
}

MI_S32 MI_LDC_COMMON_GetLdcDevInfo(MI_U32 u32DevId, void *UserData, MI_LDC_IMPL_DevInfo_t **ppstDevInfo)
{
    MI_LDC_IMPL_ModRes_t * pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *p;
    MI_LDC_IMPL_DevInfo_t *n;

    if (pstModRes->u32MagicNumber != LDC_MOD_MAGIC)
    {
        return MI_ERR_LDC_FAIL;
    }

    if (UserData)
    {
        if (ppstDevInfo)
        {
            *ppstDevInfo = (MI_LDC_IMPL_DevInfo_t *)UserData;
        }
        return MI_SUCCESS;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstModRes->listDevHead, node)
    {
        if (p->u32DevId == u32DevId && p->u32MagicNumber == LDC_DEV_MAGIC && p->u32InitCnt)
        {
            if (ppstDevInfo)
            {
                *ppstDevInfo = p;
            }
            return MI_SUCCESS;
        }
    }

    return MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_COMMON_GetLdcChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId, MI_LDC_IMPL_ChnInfo_t **ppstChnInfo)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *p;
    MI_LDC_IMPL_ChnInfo_t *n;

    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        return MI_ERR_LDC_FAIL;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstDevInfo->listChnHead, node)
    {
        if (p->u32ChnId == u32ChnId && p->u32MagicNumber == LDC_CHN_MAGIC && p->bCreated == TRUE)
        {
            if (ppstChnInfo)
            {
                *ppstChnInfo = p;
            }
            return MI_SUCCESS;
        }
    }

    return MI_ERR_LDC_FAIL;
}

MI_S32 MI_LDC_COMMON_GetLdcAttachedChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_ChnPort_t *pstAttachedChnPort, MI_LDC_IMPL_ChnInfo_t **ppstChnInfo)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *p;
    MI_LDC_IMPL_ChnInfo_t *n;

    if (MI_LDC_COMMON_GetLdcDevInfo(u32DevId, NULL, &pstDevInfo) != MI_SUCCESS)
    {
        return MI_ERR_LDC_FAIL;
    }

    if (pstAttachedChnPort)
    {
        if (pstAttachedChnPort->u32DevId != u32DevId)
        {
            LDC_IMPL_ERR(111, "Invalid dev id: %d attach devId: %d.\n", u32ChnId, pstAttachedChnPort->u32DevId);
            return MI_ERR_LDC_FAIL;
        }

        if (pstAttachedChnPort->u32ChnId >= LDC_MAX_CHN_NUM)
        {
            LDC_IMPL_ERR(117, "Invalid dev id: %d attach chnId: %d.\n", u32ChnId, pstAttachedChnPort->u32ChnId);
            return MI_ERR_LDC_FAIL;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstDevInfo->listChnHead, node)
        {
            if (p->u32MagicNumber == LDC_CHN_MAGIC && p->bAttached == TRUE && !memcmp(&p->stAttachedChnPort, pstAttachedChnPort, sizeof(MI_SYS_ChnPort_t)))
            {
                if (ppstChnInfo)
                {
                    *ppstChnInfo = p;
                }
                return MI_SUCCESS;
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstDevInfo->listChnHead, node)
    {
        if (p->u32MagicNumber == LDC_CHN_MAGIC && p->u32ChnId == u32ChnId)
        {
            if (p->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
            {
                return MI_ERR_LDC_FAIL;
            }

            if (p->bAttached == TRUE)
            {
                if (ppstChnInfo)
                {
                    *ppstChnInfo = p;
                }
                return MI_ERR_LDC_BUSY;
            }
        }
    }

    return MI_ERR_LDC_FAIL;
}

void MI_LDC_COMMON_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd)
{
    LDC_IMPL_BUGON(172, pstTrace == NULL);

    if (bEnd)
    {
        if (CamOsTimeDiff(&pstTrace->stTraceStart, &pstTrace->stTraceTemp, CAM_OS_TIME_DIFF_US) != 0)
        {
            CamOsGetMonotonicTime(&pstTrace->stTraceEnd);
            pstTrace->stTraceStart = pstTrace->stTraceTemp;
        }
    }
    else
    {
        if (CamOsTimeDiff(&pstTrace->stTraceTemp, &pstTrace->stTraceEnd, CAM_OS_TIME_DIFF_US) >= 0)
        {
            CamOsGetMonotonicTime(&pstTrace->stTraceTemp);
        }
    }
}

MI_S64 MI_LDC_COMMON_TimeDiff(MI_LDC_IMPL_TimeTrace_t *pstTrace)
{
    LDC_IMPL_BUGON(193, pstTrace == NULL);

    return CamOsTimeDiff(&pstTrace->stTraceStart, &pstTrace->stTraceEnd, CAM_OS_TIME_DIFF_US);
}

MI_S32 MI_LDC_COMMON_GetFileSize(char *pName)
{
    CamFsFd tFd;
    MI_U32  filelen;

    if (CamFsOpen(&tFd, pName, O_RDONLY, 0644) != CAM_FS_OK)
    {
        return 0;
    }

    filelen = CamFsSeek(tFd, 0, SEEK_END);
    CamFsClose(tFd);

    return filelen;
}

MI_S32 MI_LDC_COMMON_ReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32  s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        LDC_IMPL_ERR(221, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsRead(tFd, pBuf, u32Len) < u32Len)
    {
        LDC_IMPL_ERR(229, "CamFsRead %s failed\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    CamFsClose(tFd);
    return s32Ret;
}

MI_S32 MI_LDC_COMMON_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32  s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        LDC_IMPL_ERR(251, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsWrite(tFd, pBuf, u32Len) != u32Len)
    {
        LDC_IMPL_ERR(259, "CamFsWrite %s failed\n\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
    }
    else
    {
        LDC_IMPL_WARN(265, "read file(%s) v1 ok ..............[len:%d]\n\n", pName, u32Len);
    }

    CamFsClose(tFd);
    return s32Ret;
}

MI_S32 MI_LDC_COMMON_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy)
{
    if (u32Length == 0)
    {
        return MI_ERR_LDC_FAIL;
    }

    if (CamOsMemIsUserSpace(psrc) == CAM_OS_OK)
    {
        if (CamOsCopyFromUpperLayer(pdst, psrc, u32Length))
        {
            return MI_ERR_LDC_FAIL;
        }
    }
    else
    {
        memcpy(pdst, psrc, u32Length);
    }

    return MI_SUCCESS;
}

MI_S32 MI_LDC_COMMON_MmaFree(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_SYS_DRV_HANDLE hMisysHandle;

    LDC_IMPL_BUGON(307, pstDevInfo == NULL);
    LDC_IMPL_BUGON(308, pstBuf->phyAddr == 0);

    hMisysHandle = pstDevInfo->hDevSysHandle;

    if (pstBuf->pVirAddr)
    {
        LDC_IMPL_BUGON(314, pstBuf->u32BufSize == 0);

        if (bCache)
        {
            s32Ret = mi_sys_VFlushInvCache(pstBuf->pVirAddr, pstBuf->u32BufSize);
            if (s32Ret != MI_SUCCESS)
            {
                LDC_IMPL_ERR(320, "failed to flushInvalid mem, ret: %d\n", s32Ret);
            }
        }

        mi_sys_UnVmap(pstBuf->pVirAddr);
    }

    if (pstBuf->phyAddr)
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(hMisysHandle, 0, pstBuf->phyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            LDC_IMPL_ERR(330, "failed to free mem: %llx %d\n", pstBuf->phyAddr, pstBuf->u32BufSize);
        }
    }

    return s32Ret;
}

MI_S32 MI_LDC_COMMON_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache)
{
    return MI_LDC_COMMON_MmaFree(pstChnInfo->private_data, pstBuf, bCache);
}

MI_S32 MI_LDC_COMMON_MmaAlloc(MI_LDC_IMPL_DevInfo_t *pstDevInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_SYS_DRV_HANDLE hMisysHandle;

    LDC_IMPL_BUGON(348, pstDevInfo == NULL);
    LDC_IMPL_BUGON(349, pstBuf == NULL);
    LDC_IMPL_BUGON(350, u32BufSize == 0);

    hMisysHandle    = pstDevInfo->hDevSysHandle;
    pstBuf->phyAddr = 0;

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(hMisysHandle, 0, NULL, (MI_U8 *)pu8Name, u32BufSize, &pstBuf->phyAddr, bTail);
    if (s32Ret != MI_SUCCESS)
    {
        LDC_IMPL_ERR(358, "failed to alloc buf:%d \n", u32BufSize);
        goto EXIT;
    }

    pstBuf->u32BufSize = u32BufSize;
    pstBuf->pVirAddr   = mi_sys_Vmap(pstBuf->phyAddr, u32BufSize, bCache);
    if (pstBuf->pVirAddr == NULL)
    {
        LDC_IMPL_ERR(367, "failed to map buf, phy:0x%llx size:%d \n", pstBuf->phyAddr, pstBuf->u32BufSize);
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }

    return MI_SUCCESS;

EXIT:
    if (pstBuf->phyAddr)
    {
        MI_LDC_COMMON_MmaFree(pstDevInfo, pstBuf, bCache);
    }
    memset(pstBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    return s32Ret;
}

MI_S32 MI_LDC_COMMON_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail)
{
    return MI_LDC_COMMON_MmaAlloc(pstChnInfo->private_data, pu8Name, pstBuf, u32BufSize, bCache, bTail);
}

MI_S32 MI_LDC_COMMON_FlushCache(void *pVirtAddr, MI_U32 u32Size)
{
    LDC_IMPL_BUGON(391, pVirtAddr == NULL);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

void *MI_LDC_COMMON_Vmap(MI_PHY PhyAddr, MI_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(PhyAddr, u32Size, bCache);
}

void MI_LDC_COMMON_UnVmap(void *pVirtAddr, MI_U32 u32Size)
{
    LDC_IMPL_BUGON(403, pVirtAddr == NULL);
    LDC_IMPL_BUGON(404, u32Size == 0);

    mi_sys_VFlushInvCache(pVirtAddr, u32Size);
    mi_sys_UnVmap(pVirtAddr);
}
