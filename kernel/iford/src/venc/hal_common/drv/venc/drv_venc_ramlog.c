#include "inc/drv_venc_ramlog.h"

#define VENC_RAMLOG_ENTRY_SIZE  64
#define VENC_RAMLOG_IDX_CHECK   62
#define VENC_RAMLOG_PARAM_NUM   8
#define VENC_RAMLOG_RETRY       3
#define VENC_RAMLOG_FILE_NAME   "ramlogbuffer.txt"

#define VENC_RAMLOG_PARAM(idx)                                                                             \
    (eParamSize[idx] == E_DRV_RAMLOG_PARAM_SIZE_NONE ? 1 : eParamSize[idx] == E_DRV_RAMLOG_PARAM_SIZE_STRING \
                                                           ? (uint32)pu8ParamPos[idx]                      \
                                                           : *(uint32 *)pu8ParamPos[idx])

ST_DrvVencRamlog stDrvVencRamlog;

static CamOsMutex_t g_stRamlogCtrlMutex;

static void _DrvVencRamlogThread(void *pArg)
{
    void *pvVar1;
    E_DRV_RAMLOG_PARAM_SIZE *pEVar2;
    u32 p2;
    uint8 *puVar3;
    E_DRV_RAMLOG_PARAM_SIZE EVar4;
    uint8 *puVar5;
    uint8 *puVar6;
    uint8 *puVar7;
    u16 uVar8;
    int32 (*p_Var9)(void *, uint32);
    u16 *puVar10;
    ST_DrvVencRamlog *pSVar11;
    u16 *puVar12;
    uint8 *puVar13;
    int iVar14;
    int iVar15;
    uint8 *puVar16;
    uint8 *puVar17;
    uint8 *puVar18;
    char *p0;
    uint8 *pu8ParamPos[8];
    E_DRV_RAMLOG_PARAM_SIZE eParamSize[8];
    char pu8Tempbuffer[64];

    iVar15 = 0;
    do
    {
        do
        {
            CamOsMsSleep(0x19);
        } while (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_INIT);
        if (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_JOIN)
        {
            stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_DEINIT;
            return;
        }
        pSVar11 = &stDrvVencRamlog;
        CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
        for (iVar14 = 0; iVar14 < (int)(u32)stDrvVencRamlog.u8RamlogUserCnt; iVar14 = iVar14 + 1)
        {
            if (pSVar11->stDrvVencRamlogUser[0].pStartAddr != NULL)
            {
                do
                {
                    while ( 1 )
                    {
                        pvVar1 = pSVar11->stDrvVencRamlogUser[0].pCurAddr;
                        p_Var9 = (pSVar11->stDrvVencRamlogUser[0].pstMmaCb)->Flush;
                        if (p_Var9 == NULL)
                        {
                            CamOsMemFlush(pvVar1,0x40);
                        }
                        else
                            (*p_Var9)(pvVar1,0x40);
                        puVar12 = pSVar11->stDrvVencRamlogUser[0].pCurAddr;
                        if (((*puVar12 == 0) || (uVar8 = puVar12[0x1f], uVar8 != *puVar12)) || (uVar8 <= pSVar11->stDrvVencRamlogUser[0].u16LastLogCnt))
                            break;
                        if (uVar8 == 0xffff)
                            uVar8 = 0;
                        pSVar11->stDrvVencRamlogUser[0].u16LastLogCnt = uVar8;
                        puVar12 = puVar12 + 1;
                        CamOsMemset(pu8ParamPos,0,0x20);
                        CamOsMemset(eParamSize,0,0x20);
                        iVar15 = 0;
                        while ( 1 )
                        {
                            puVar10 = (u16 *)((int)puVar12 + 1);
                            if ((s8)*puVar12 == 0)
                                break;
                            if ((s8)*puVar12 == '%')
                            {
                                if (*(s8 *)((int)puVar12 + 1) == 's')
                                {
                                    eParamSize[iVar15] = E_DRV_RAMLOG_PARAM_SIZE_STRING;
                                    iVar15 = iVar15 + 1;
                                    puVar12 = puVar10;
                                }
                                else
                                {
                                    eParamSize[iVar15] = E_DRV_RAMLOG_PARAM_SIZE_4BYTE;
                                    iVar15 = iVar15 + 1;
                                    puVar12 = puVar10;
                                }
                            }
                            puVar12 = (u16 *)((int)puVar12 + 1);
                        }
                        iVar15 = 0;
                        pEVar2 = eParamSize;
                        do
                        {
                            EVar4 = *pEVar2;
                            if (EVar4 == E_DRV_RAMLOG_PARAM_SIZE_STRING)
                            {
                                pu8ParamPos[iVar15] = (uint8 *)puVar10;
                                puVar12 = puVar10;
                                do
                                {
                                    puVar10 = (u16 *)((int)puVar12 + 1);
                                    uVar8 = *puVar12;
                                    puVar12 = puVar10;
                                } while ((s8)uVar8 != 0);
                            }
                            else if (EVar4 == E_DRV_RAMLOG_PARAM_SIZE_8BYTE)
                            {
                                pu8ParamPos[iVar15] = (uint8 *)puVar10;
                                puVar10 = puVar10 + 4;
                            }
                            else
                            {
                                if (EVar4 != E_DRV_RAMLOG_PARAM_SIZE_4BYTE)
                                    break;
                                pu8ParamPos[iVar15] = (uint8 *)puVar10;
                                puVar10 = puVar10 + 2;
                            }
                            iVar15 = iVar15 + 1;
                            pEVar2 = pEVar2 + 1;
                        } while (iVar15 != 8);
                        p0 = (char *)((int)pSVar11->stDrvVencRamlogUser[0].pCurAddr + 2);
                        if (stDrvVencRamlog.u8DumpRamlog == 0)
                        {
                            if (eParamSize[0] == 0)
                            {
                                puVar6 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar6 = pu8ParamPos[0];
                                if (eParamSize[0] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar6 = *(uint8 **)pu8ParamPos[0];
                            }
                            if (eParamSize[1] == 0)
                            {
                                puVar7 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar7 = pu8ParamPos[1];
                                if (eParamSize[1] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar7 = *(uint8 **)pu8ParamPos[1];
                            }
                            if (eParamSize[2] == 0)
                            {
                                puVar5 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar5 = pu8ParamPos[2];
                                if (eParamSize[2] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar5 = *(uint8 **)pu8ParamPos[2];
                            }
                            if (eParamSize[3] == 0)
                            {
                                puVar13 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar13 = pu8ParamPos[3];
                                if (eParamSize[3] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar13 = *(uint8 **)pu8ParamPos[3];
                            }
                            if (eParamSize[4] == 0)
                            {
                                puVar3 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar3 = pu8ParamPos[4];
                                if (eParamSize[4] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar3 = *(uint8 **)pu8ParamPos[4];
                            }
                            if (eParamSize[5] == 0)
                            {
                                puVar18 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar18 = pu8ParamPos[5];
                                if (eParamSize[5] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar18 = *(uint8 **)pu8ParamPos[5];
                            }
                            if (eParamSize[6] == 0)
                            {
                                puVar16 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar16 = pu8ParamPos[6];
                                if (eParamSize[6] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar16 = *(uint8 **)pu8ParamPos[6];
                            }
                            if (eParamSize[7] == 0)
                            {
                                puVar17 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar17 = pu8ParamPos[7];
                                if (eParamSize[7] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar17 = *(uint8 **)pu8ParamPos[7];
                            }
                            CamOsPrintf(p0,puVar6,puVar7,puVar5,puVar13,puVar3,puVar18,puVar16,puVar17);
                            pvVar1 = (void *)((int)pSVar11->stDrvVencRamlogUser[0].pCurAddr + 0x40);
                            pSVar11->stDrvVencRamlogUser[0].pCurAddr = pvVar1;
                            if (pSVar11->stDrvVencRamlogUser[0].pEndAddr <= pvVar1)
                                pSVar11->stDrvVencRamlogUser[0].pCurAddr = (void *)((int)pvVar1 - pSVar11->stDrvVencRamlogUser[0].u32Size);
                        }
                        else
                        {
                            if (eParamSize[0] == 0)
                            {
                                puVar6 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar6 = pu8ParamPos[0];
                                if (eParamSize[0] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar6 = *(uint8 **)pu8ParamPos[0];
                            }
                            if (eParamSize[1] == 0)
                            {
                                puVar7 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar7 = pu8ParamPos[1];
                                if (eParamSize[1] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar7 = *(uint8 **)pu8ParamPos[1];
                            }
                            if (eParamSize[2] == 0)
                            {
                                puVar5 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar5 = pu8ParamPos[2];
                                if (eParamSize[2] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar5 = *(uint8 **)pu8ParamPos[2];
                            }
                            if (eParamSize[3] == 0)
                            {
                                puVar13 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar13 = pu8ParamPos[3];
                                if (eParamSize[3] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar13 = *(uint8 **)pu8ParamPos[3];
                            }
                            if (eParamSize[4] == 0)
                            {
                                puVar3 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar3 = pu8ParamPos[4];
                                if (eParamSize[4] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar3 = *(uint8 **)pu8ParamPos[4];
                            }
                            if (eParamSize[5] == 0)
                            {
                                puVar18 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar18 = pu8ParamPos[5];
                                if (eParamSize[5] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar18 = *(uint8 **)pu8ParamPos[5];
                            }
                            if (eParamSize[6] == 0)
                            {
                                puVar16 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar16 = pu8ParamPos[6];
                                if (eParamSize[6] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar16 = *(uint8 **)pu8ParamPos[6];
                            }
                            if (eParamSize[7] == 0)
                            {
                                puVar17 = (uint8 *)0x1;
                            }
                            else
                            {
                                puVar17 = pu8ParamPos[7];
                                if (eParamSize[7] != E_DRV_RAMLOG_PARAM_SIZE_STRING)
                                    puVar17 = *(uint8 **)pu8ParamPos[7];
                            }
                            p2 = CamOsSnprintf(pu8Tempbuffer,0x40,p0,puVar6,puVar7,puVar5,puVar13,puVar3,puVar18, puVar16,puVar17);
                            pvVar1 = (void *)((int)pSVar11->stDrvVencRamlogUser[0].pCurAddr + 0x40);
                            pSVar11->stDrvVencRamlogUser[0].pCurAddr = pvVar1;
                            if (pSVar11->stDrvVencRamlogUser[0].pEndAddr <= pvVar1)
                                pSVar11->stDrvVencRamlogUser[0].pCurAddr = (void *)((int)pvVar1 - pSVar11->stDrvVencRamlogUser[0].u32Size);
                            iVar15 = CamFsWrite(stDrvVencRamlog.pu8Fd,pu8Tempbuffer,p2);
                            if (iVar15 < 1)
                                VenLogE("write ramlog failed: s32WriteLen= %d,pVirtAddr=%px\n",iVar15,pu8Tempbuffer) ;
                        }
                        iVar15 = 0;
                    }
                    iVar15 = iVar15 + 1;
                } while (iVar15 < 4);
            }
            pSVar11 = (ST_DrvVencRamlog *)&pSVar11->stDrvVencRamlogUser[0].pEndAddr;
        }
        CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    } while ( 1 );
}

E_CODEC_RET DrvVencRamlogRegist(ST_DrvVencDev *pstDrvVencDev)
{
    void *pvVar1;
    uint32 uVar2;
    u32 uVar3;

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    uVar3 = (u32)stDrvVencRamlog.u8RamlogUserCnt;
    stDrvVencRamlog.u8RamlogUserCnt = stDrvVencRamlog.u8RamlogUserCnt + 1;
    pvVar1 = pstDrvVencDev->stRamLogBuf.pVirtAddr;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].u8DevId = (uint8)pstDrvVencDev->u32DevId;
    uVar2 = pstDrvVencDev->stRamLogBuf.u32Size;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].pStartAddr = pvVar1;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].pCurAddr = pvVar1;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].u32Size = uVar2;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].u16LastLogCnt = 0;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].pstMmaCb = &pstDrvVencDev->stVencMmaCb;
    stDrvVencRamlog.stDrvVencRamlogUser[uVar3].pEndAddr = (void *)(uVar2 + (int)pvVar1);
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogUnRegist(ST_DrvVencDev *pstDrvVencDev)
{
    uint8                 u8UserIdx;
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    for (u8UserIdx = 0; u8UserIdx < DRV_VENC_RAMLOG_USER_MAX; u8UserIdx++)
    {
        pstDrvVencRamlogUser = &stDrvVencRamlog.stDrvVencRamlogUser[u8UserIdx];
        if (pstDrvVencRamlogUser->u8DevId == pstDrvVencDev->u32DevId)
        {
            CamOsMemset(pstDrvVencRamlogUser, 0, sizeof(ST_DrvVencRamlogUser));
            stDrvVencRamlog.u8RamlogUserCnt--;
            break;
        }
    }
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogInit(void)
{
    CamOsMutexInit(&stDrvVencRamlog.stRamlogMutex);
    stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_INIT;
    stDrvVencRamlog.pu8Fd      = NULL;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencStarRamlogthread(uint8 *u8Path)
{
    int                   s32DevIdx;
    ST_DrvVencRamlogUser *pstDrvVencRamlogUser;
    char                  u8RamlogPth[128];

    CamOsMutexLock(&stDrvVencRamlog.stRamlogMutex);
    for (s32DevIdx = 0; s32DevIdx < DRV_VENC_RAMLOG_USER_MAX && s32DevIdx < stDrvVencRamlog.u8RamlogUserCnt; s32DevIdx++)
    {
        pstDrvVencRamlogUser           = &stDrvVencRamlog.stDrvVencRamlogUser[s32DevIdx];
        pstDrvVencRamlogUser->pCurAddr = pstDrvVencRamlogUser->pStartAddr;
    }
    if (u8Path != NULL)
    {
        CamOsSnprintf(u8RamlogPth, sizeof(u8RamlogPth), "%s%s", u8Path, VENC_RAMLOG_FILE_NAME);
        stDrvVencRamlog.u8DumpRamlog = 1;
        if (u8RamlogPth[0] == 0)
        {
            VenLogE("File path NULL\n");
            CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
        if (CamFsOpen(&stDrvVencRamlog.pu8Fd, u8RamlogPth, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_APPEND, 0644) != CAM_FS_OK)
        {
            VenLogE("Open %s FAILED\n", u8RamlogPth);
            CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
            return E_CODEC_RET_FAIL;
        }
    }
    else
    {
        stDrvVencRamlog.u8DumpRamlog = 0;
    }
    if (CamOsThreadCreate(&stDrvVencRamlog.stCheckStatusThread, NULL, (void *)_DrvVencRamlogThread, NULL) != CAM_OS_OK)
    {
        VenLogE("Creat Ramlog Thread Fail\n");
        return E_CODEC_RET_FAIL;
    }
    stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_RUNING;
    CamOsMutexUnlock(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencRamlogDeInit(void)
{
    if (stDrvVencRamlog.u8RamlogUserCnt)
    {
        VenLogW("DrvVencRamlogDeInit with user:%d\n", stDrvVencRamlog.u8RamlogUserCnt);
    }
    if (stDrvVencRamlog.eRamlogRun == E_DRV_RAMLOG_STATUS_RUNING)
    {
        stDrvVencRamlog.eRamlogRun = E_DRV_RAMLOG_STATUS_JOIN;
        do
        {
            CamOsMsSleep(20);
        } while (stDrvVencRamlog.eRamlogRun != E_DRV_RAMLOG_STATUS_DEINIT);
        VenLogOut("Deinit Ramlog Thread Done\n");
    }
    if (stDrvVencRamlog.u8DumpRamlog == 1)
    {
        if (stDrvVencRamlog.pu8Fd)
        {
            CamFsClose(stDrvVencRamlog.pu8Fd);
            stDrvVencRamlog.pu8Fd = NULL;
        }
        stDrvVencRamlog.u8DumpRamlog = 0;
    }
    CamOsMutexDestroy(&stDrvVencRamlog.stRamlogMutex);
    return E_CODEC_RET_SUCCESS;
}
