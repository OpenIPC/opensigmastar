#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "include/mi_ldc_dbgbin.h"
#include "include/iford/mi_eptz_linux.h"
#include "include/mi_ldc_share_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "hal/dis/hal_common/drv_dis_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"
#include "mi_ldc_log.h"



void MI_LDC_DEBUG_PassWriteInTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_PHY MVar1;
    void *pvVar2;
    char *pcVar4;
    u8 bVar5;
    MI_SYS_BufInfo_t *pMVar6;
    u32 v3;
    u32 v4;
    MI_U32 MVar7;
    char as8FileName[256];

    as8FileName[0] = 0;
    as8FileName[1] = 0;
    as8FileName[2] = 0;
    as8FileName[3] = 0;
    memset(as8FileName + 4,0,0xfc);
    bVar5 = 0;
    do
    {
        if ((u32)pstInputTask->u16MaxValidInputPortNum <= (u32)bVar5)
        {
            for (bVar5 = 0; v3 = (u32)bVar5, v3 < pstInputTask->u16MaxValidInputPortNum; bVar5 = bVar5 + 1)
            {
                if (pstInputTask->pastInputPortBufInfo[v3]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    for (v4 = 0; pMVar6 = pstInputTask->pastInputPortBufInfo[v3], (v4 & 0xffff) < (u32)pMVar6->stFrameDataMultiPlane.u8SubPlaneNum; v4 = v4 + 1)
                    {
                        MVar1 = *(MI_PHY *)((int)&pMVar6->stFrameData + v4 * 0x48 + 0x30);
                        MVar7 = *(MI_U32 *)((int)&pMVar6->stFrameData + v4 * 0x48 + 0x44);
                        pcVar4 = as8FileName;
                        CamOsSprintf(pcVar4,"%s/ldc_chn%d_pass%d_iport%d_frame%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpInStrmPath,(u32)pstChnInfo->u16ChnId, (u32)pstInputTask->u8PassId,v3,v4, (u32)*(u16 *)((int)&pMVar6->stFrameData + v4 * 0x48 + 0x40), (u32)*(u16 *)((int)&pMVar6->stFrameData + v4 * 0x48 + 0x1a), (int)*(char **)((int)&pMVar6->stFrameData + v4 * 0x48 + 8),pMVar6->u64Pts);
                        pvVar2 = MI_LDC_COMMON_Vmap(MVar1,MVar7,0);
                        if (pvVar2 == NULL)
                        {
                            DBG_WRN(70, "frame buff is invalid, cant create %s\n", pcVar4);
                        }
                        else
                        {
                            MI_LDC_COMMON_WriteFile(pcVar4,pvVar2,MVar7,0);
                            MI_LDC_COMMON_UnVmap(pvVar2,MVar7);
                        }
                    }
                }
                pMVar6 = pstInputTask->pastInputPortBufInfo[v3];
                if (pMVar6->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    pcVar4 = as8FileName;
                    MVar1 = pMVar6->stFrameData.phyAddr[0];
                    MVar7 = pMVar6->stFrameData.u32BufSize;
                    CamOsSprintf(pcVar4, "%s/ldc_chn%d_pass%d_iport%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpInStrmPath, (u32)pstChnInfo->u16ChnId, (u32)pstInputTask->u8PassId, v3, pMVar6->stFrameData.u32Stride[0], (u32)pMVar6->stFrameData.u16Height, pMVar6->stFrameData.ePixelFormat, pMVar6->u64Pts);
                    pvVar2 = MI_LDC_COMMON_Vmap(MVar1,MVar7,0);
                    if (pvVar2 == NULL)
                    {
                        DBG_WRN(91, "frame buff is invalid, cant create %s\n", pcVar4);
                    }
                    else
                    {
                        MI_LDC_COMMON_WriteFile(pcVar4,pvVar2,MVar7,0);
                        MI_LDC_COMMON_UnVmap(pvVar2,MVar7);
                    }
                }
            }
            return;
        }
    } while ((pstInputTask->pastInputPortBufInfo[bVar5] != NULL) && (bVar5 = bVar5 + 1, pstChnInfo != NULL));
    DBG_WRN(34, "DumpTask Failed: chn 0x%px inTask 0x%px\n", pstChnInfo, pstInputTask);
}

void MI_LDC_DEBUG_PassWriteOutTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    u16 uVar1;
    u16 uVar2;
    void *pvVar3;
    char *pcVar5;
    u8 bVar6;
    MI_SYS_BufInfo_t *pMVar7;
    u32 v3;
    MI_U32 MVar8;
    MI_SYS_PixelFormat_e v6;
    u32 v4;
    MI_U32 u32Size;
    char as8FileName[256];

    as8FileName[0] = 0;
    as8FileName[1] = 0;
    as8FileName[2] = 0;
    as8FileName[3] = 0;
    memset(as8FileName + 4,0,0xfc);
    bVar6 = 0;
    do
    {
        if ((u32)pstOutputTask->u16MaxValidOutputPortNum <= (u32)bVar6)
        {
            for (bVar6 = 0; v3 = (u32)bVar6, v3 < pstOutputTask->u16MaxValidOutputPortNum; bVar6 = bVar6 + 1)
            {
                if (pstOutputTask->pastOutputPortBufInfo[v3]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    for (v4 = 0; pMVar7 = pstOutputTask->pastOutputPortBufInfo[v3], (v4 & 0xffff) < (u32)pMVar7->stFrameDataMultiPlane.u8SubPlaneNum; v4 = v4 + 1)
                    {
                        pcVar5 = as8FileName;
                        uVar2 = *(u16 *)((int)&pMVar7->stFrameData + v4 * 0x48 + 0x40);
                        MVar8 = *(MI_U32 *)((int)&pMVar7->stFrameData + v4 * 0x48 + 0x44);
                        uVar1 = *(u16 *)((int)&pMVar7->stFrameData + v4 * 0x48 + 0x1a);
                        pvVar3 = MI_LDC_COMMON_Vmap(*(MI_PHY *)((int)&pMVar7->stFrameData + v4 * 0x48 + 0x30),MVar8 ,0);
                        CamOsSprintf(pcVar5,"%s/ldc_chn%d_pass%d_oport%d_frame%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpOutStrmPath,(u32)pstChnInfo->u16ChnId, (u32)pstOutputTask->u8PassId,v3,v4,(u32)uVar2,(u32)uVar1, (int)*(char **)((int)&pMVar7->stFrameData + v4 * 0x48 + 8),pstOutputTask->pastOutputPortBufInfo[v3]->u64Pts);
                        if (pvVar3 == NULL)
                        {
                            DBG_WRN(152, "buff cant vmap, dump %s fail\n", pcVar5);
                        }
                        else
                        {
                            MI_LDC_COMMON_WriteFile(pcVar5,pvVar3,MVar8,0);
                            MI_LDC_COMMON_UnVmap(pvVar3,MVar8);
                        }
                    }
                }
                pMVar7 = pstOutputTask->pastOutputPortBufInfo[v3];
                if (pMVar7->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    MVar8 = pMVar7->stFrameData.u32Stride[0];
                    pcVar5 = as8FileName;
                    u32Size = pMVar7->stFrameData.u32BufSize;
                    uVar1 = pMVar7->stFrameData.u16Height;
                    v6 = pMVar7->stFrameData.ePixelFormat;
                    pvVar3 = MI_LDC_COMMON_Vmap(pMVar7->stFrameData.phyAddr[0],u32Size,0);
                    CamOsSprintf(pcVar5, "%s/ldc_chn%d_pass%d_oport%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpOutStrmPath, (u32)pstChnInfo->u16ChnId, (u32)pstOutputTask->u8PassId, v3, MVar8, (u32)uVar1, v6, pstOutputTask->pastOutputPortBufInfo[v3]->u64Pts);
                    if (pvVar3 == NULL)
                    {
                        DBG_WRN(174, "buff cant vmap, dump %s fail\n", pcVar5);
                    }
                    else
                    {
                        MI_LDC_COMMON_WriteFile(pcVar5,pvVar3,u32Size,0);
                        MI_LDC_COMMON_UnVmap(pvVar3,u32Size);
                    }
                }
            }
            return;
        }
    } while ((pstOutputTask->pastOutputPortBufInfo[bVar6] != NULL) && (bVar6 = bVar6 + 1, pstChnInfo != NULL));
    DBG_WRN(115, "DumpTask Failed: chn 0x%px outTask 0x%px\n", pstChnInfo, pstOutputTask);
}

void MI_LDC_DEBUG_PassGetBufCnt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    s64 lVar1;
    u32 uVar2;
    int iVar3;
    MI_BOOL bVar4;
    u64 uVar5;

    if (pstOutputTask->pastOutputPortBufInfo[0] != NULL)
    {
        uVar2 = (u32)pstChnInfo->stOutPortInfo[0].u64FinishOutputBufferCnt;
        iVar3 = *(int *)((int)&pstChnInfo->stOutPortInfo[0].u64FinishOutputBufferCnt + 4);
        *(u32 *)&pstChnInfo->stOutPortInfo[0].u64FinishOutputBufferCnt = uVar2 + 1;
        *(u32 *)((int)&pstChnInfo->stOutPortInfo[0].u64FinishOutputBufferCnt + 4) = iVar3 + (u32)(0xfffffffe < uVar2);
        pstChnInfo->stOutPortInfo[0].u32FrameCntpers = pstChnInfo->stOutPortInfo[0].u32FrameCntpers + 1;
        uVar5 = CamOsGetJiffies();
        lVar1 = uVar5 - pstChnInfo->stOutPortInfo[0].u64FrameCntJiffies;
        iVar3 = (int)((u64)lVar1 >> 0x20);
        uVar2 = CamOsGetHz();
        bVar4 = iVar3 == 0;
        if (iVar3 == 0)
            bVar4 = (u32)lVar1 <= uVar2;
        if (!bVar4)
        {
            pstChnInfo->stOutPortInfo[0].u16PortFps = (MI_U16)pstChnInfo->stOutPortInfo[0].u32FrameCntpers ;
            pstChnInfo->stOutPortInfo[0].u32FrameCntpers = 0;
            uVar5 = CamOsGetJiffies();
            pstChnInfo->stOutPortInfo[0].u64FrameCntJiffies = uVar5;
        }
    }
}
