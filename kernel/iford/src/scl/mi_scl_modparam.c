#ifdef MI_SCL_IMPL_C

#define MI_SCL_MODPARAM_PATH_LEN  128
#define MI_SCL_MODPARAM_DBG_NUM   36
#define MI_SCL_MODPARAM_CHN_NUM   6

void MI_SCL_MODPARAM_ModuleDbgParamPrint(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_SCL_IMPL_DevDbgAttr_t *pMVar1;
    u32 uVar2;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar3;
    MI_U16 *pMVar4;
    int iVar5;

    iVar5 = 0;
    SCL_DBG_PRINT("\n\r--------------------- start dump scl ModuleDbgInstallAttr info -----------------------\n");
    SCL_DBG_PRINT("\n\r%9s%16s%14s%10s%15s\n", "ModuleId", "EnableMultiRing", "bDropFifoBuf", "MaxChnNum", "u32FClk1RateHz");
    SCL_DBG_PRINT("\r");
    SCL_DBG_PRINT("%9d", 0x22);
    SCL_DBG_PRINT("%16d", (u32)pstModuleDbgAttr->bEnableMultiRing);
    SCL_DBG_PRINT("%14d", (u32)pstModuleDbgAttr->bDefaultDropFifoBuffer);
    SCL_DBG_PRINT("%10d", pstModuleDbgAttr->u32MaxChnNum);
    SCL_DBG_PRINT("%15d", pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz);
    SCL_DBG_PRINT("\n");
    SCL_DBG_PRINT("\n\r%7s%11s%15s%15s%10s%9s%11s%17s%22s%13s\n", "devId", "UseHwReset", "CmdqTimeoutDbg", "threadPriority", "CMDQ_SIZE", "DevDbgLv", "Pat(W,H)", "bDoubleVsyncDrop", "u64PmTimeoutLatencyNS", "BaseFrameIdx");
    pMVar3 = pstModuleDbgAttr;
    while ( 1 )
    {
        SCL_DBG_PRINT("\r");
        SCL_DBG_PRINT("%7d", iVar5);
        SCL_DBG_PRINT("%11d", (u32)pMVar3->stDevDbgAttr[0].bUseHwReset);
        SCL_DBG_PRINT("%15d", (u32)pMVar3->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].bEnable);
        SCL_DBG_PRINT("%15d", pMVar3->stDevDbgAttr[0].u32threadPriority);
        SCL_DBG_PRINT("%10d", pMVar3->stDevDbgAttr[0].u32CMDQ_SIZE);
        SCL_DBG_PRINT("%9d", pMVar3->stDevDbgAttr[0].u32Dbglev);
        SCL_DBG_PRINT("%5d,%5d", (u32)pMVar3->stDevDbgAttr[0].stPatSize.u16Width, (u32)pMVar3->stDevDbgAttr[0].stPatSize.u16Height);
        uVar2 = (u32)pMVar3->stDevDbgAttr[0].bDoubleVsyncDrop;
        SCL_DBG_PRINT("%17d", uVar2);
        SCL_DBG_PRINT("%22llu", pMVar3->stDevDbgAttr[0].u64PmTimeoutLatencyNS);
        pMVar1 = pMVar3->stDevDbgAttr;
        pMVar3 = (MI_SCL_IMPL_ModuleDbglAttr_t *)&pMVar3->stDevDbgAttr[0].astDebugCmd[0xe].u16Data;
        SCL_DBG_PRINT("%13d", pMVar1->u32BaseFrameIdx);
        SCL_DBG_PRINT("\n");
        if (iVar5 != 0)
            break;
        iVar5 = 1;
    }
    iVar5 = 0;
    SCL_DBG_PRINT("\r");
    SCL_DBG_PRINT("  devId ChnDbgLv");
    SCL_DBG_PRINT("\n");
    while ( 1 )
    {
        pMVar4 = &pstModuleDbgAttr->stDevDbgAttr[iVar5 + -1].astDebugCmd[0xe].u16Data;
        for (uVar2 = 0; uVar2 < gp_stSclModDbgParams->pstModuleDbgAttr->u32MaxChnNum + 2; uVar2 = uVar2 + 1)
        {
            if (*(s8 *)((int)pMVar4 + 0x2d1) != 0)
            {
                SCL_DBG_PRINT("\r");
                SCL_DBG_PRINT("%7d", iVar5);
                SCL_DBG_PRINT("%5d", (u32)*(u8 *)(pMVar4 + 0x168));
                SCL_DBG_PRINT("%4d", (u32)*(u8 *)((int)pMVar4 + 0x2d1));
                SCL_DBG_PRINT("\n");
            }
            pMVar4 = pMVar4 + 1;
        }
        if (iVar5 != 0)
            break;
        iVar5 = 1;
    }
    iVar5 = 0;
    SCL_DBG_PRINT("\n\r%8s%10s%17s%15s%11s%12s\n", "HWsclId", "CrcEnable", "ByteWriteInstall", "EnableTileMode", "FilterType", "RingLineCnt");
    do
    {
        SCL_DBG_PRINT("\r");
        SCL_DBG_PRINT("%8d", iVar5);
        iVar5 = iVar5 + 1;
        SCL_DBG_PRINT("%10d", (u32)pstModuleDbgAttr->stHWSclDbgAttr[0].bCrcCheck);
        SCL_DBG_PRINT("(%7d,%7d)", (u32)pstModuleDbgAttr->stHWSclDbgAttr[0].stByteWriteInstall.u8Enable, (u32)pstModuleDbgAttr->stHWSclDbgAttr[0].stByteWriteInstall.u16PixelOffset);
        SCL_DBG_PRINT("%15d", (u32)pstModuleDbgAttr->stHWSclDbgAttr[0].bEnableTileMode);
        SCL_DBG_PRINT("%11d", pstModuleDbgAttr->stHWSclDbgAttr[0].eMhalFilterType);
        SCL_DBG_PRINT("%12d", (u32)pstModuleDbgAttr->stHWSclDbgAttr[0].u16RingLineCnt);
        SCL_DBG_PRINT("\n");
        pstModuleDbgAttr = (MI_SCL_IMPL_ModuleDbglAttr_t *)((u8 *)pstModuleDbgAttr + 0xc);
    } while (iVar5 != 3);
    SCL_DBG_PRINT("\n\r--------------------- End dump scl ModuleDbgInstallAttr info -----------------------\n");
}

MI_S32 MI_SCL_MODPARAM_HWSclDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U16 MVar1;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar2;
    u8 *puVar3;
    MI_U16 *pMVar4;
    u16 *puVar5;
    MI_BOOL *pMVar6;
    MI_BOOL *pMVar7;
    MI_U16 *pMVar8;
    MI_U32 u32ParamNum;
    MI_U16 u16ByteWriteArray[3];
    MI_U16 u16FilterTypeArray[3];
    MI_U16 u16RingLineCntArray[3];
    MI_BOOL bCrcEnableArray[3];
    MI_BOOL bEnableTileModeArray[3];

    bCrcEnableArray[0] = 0;
    bCrcEnableArray[1] = 0;
    bEnableTileModeArray[0] = 0;
    bEnableTileModeArray[1] = 0;
    u32ParamNum = 3;
    bCrcEnableArray[2] = 0;
    bEnableTileModeArray[2] = 0;
    u16FilterTypeArray[0] = 0;
    u16FilterTypeArray[1] = 0;
    u16FilterTypeArray[2] = 0;
    u16RingLineCntArray[0] = 0;
    u16RingLineCntArray[1] = 0;
    u16RingLineCntArray[2] = 0;
    CamOsMemset(bCrcEnableArray,0,3);
    CamOsMemset(bEnableTileModeArray,0,3);
    CamOsMemset(u16ByteWriteArray,0,6);
    CamOsMemset(u16FilterTypeArray,0,6);
    CamOsMemset(u16RingLineCntArray,0,6);
    u16ByteWriteArray[0] = 0xffff;
    u16ByteWriteArray[1] = 0xffff;
    u16RingLineCntArray[0] = 0xffff;
    u16RingLineCntArray[1] = 0xffff;
    u16ByteWriteArray[2] = 0xffff;
    u16RingLineCntArray[2] = 0xffff;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","bCrcEnableArray",8,3,bCrcEnableArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","bEnableTileModeArray",8,3,bEnableTileModeArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u16ByteWriteArray",1,6,u16ByteWriteArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u16FilterTypeArray",1,6,u16FilterTypeArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u16RingLineCntArray",1,6,u16RingLineCntArray,&u32ParamNum);
    pMVar2 = pstModuleDbgAttr;
    pMVar4 = u16RingLineCntArray;
    puVar5 = u16FilterTypeArray;
    pMVar6 = bEnableTileModeArray;
    pMVar7 = bCrcEnableArray;
    pMVar8 = u16ByteWriteArray;
    do
    {
        MVar1 = *pMVar8;
        if (MVar1 == 0xffff)
        {
            pMVar2->stHWSclDbgAttr[0].stByteWriteInstall.u8Enable = 0xff;
        }
        else if (MVar1 == 0)
        {
            pMVar2->stHWSclDbgAttr[0].stByteWriteInstall.u8Enable = 0;
        }
        else
        {
            pMVar2->stHWSclDbgAttr[0].stByteWriteInstall.u8Enable = 1;
            pMVar2->stHWSclDbgAttr[0].stByteWriteInstall.u16PixelOffset = MVar1;
        }
        puVar3 = ((u8 *)pMVar2 + 0xc);
        pMVar2->stHWSclDbgAttr[0].bCrcCheck = *pMVar7;
        pMVar2->stHWSclDbgAttr[0].bEnableTileMode = *pMVar6;
        pMVar2->stHWSclDbgAttr[0].eMhalFilterType = (u32)*puVar5;
        pMVar2->stHWSclDbgAttr[0].u16RingLineCnt = *pMVar4;
        pMVar2 = (MI_SCL_IMPL_ModuleDbglAttr_t *)puVar3;
        pMVar4 = pMVar4 + 1;
        puVar5 = puVar5 + 1;
        pMVar6 = pMVar6 + 1;
        pMVar7 = pMVar7 + 1;
        pMVar8 = pMVar8 + 1;
    } while (puVar3 != (u8 *)pstModuleDbgAttr->stDevDbgAttr[0].s8ProtectBuffName + 3);
    return 0;
}

MI_S32 MI_SCL_MODPARAM_DevDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_BOOL MVar1;
    u8 bVar2;
    u8 bVar3;
    MI_U64 MVar4;
    MI_U32 MVar5;
    MI_U32 MVar6;
    u32 uVar7;
    MI_U8 *pMVar8;
    MI_U16 *pMVar9;
    MI_U16 *pMVar10;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar11;
    u8 *pbVar12;
    u8 *pbVar13;
    int iVar14;
    u32 uVar15;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar16;
    int v1;
    MI_U32 *p0;
    MI_U32 *p0_00;
    MI_U64 *pMVar17;
    u64 uVar18;
    MI_U32 u32ParamNum;
    MI_U16 u16CpuMaskAffinityArray[2];
    MI_U32 u32threadPriorityArray[2];
    MI_U32 u32CmdqSizeArray[2];
    MI_U32 u32BaseFrameIdxArray[2];
    MI_U64 u64PmTimeoutLatencyNS[2];
    MI_U32 u32PatMode[4];
    MI_BOOL bUseHwResetArray[2];
    MI_BOOL bCmdqTimeOutDbgArray[2];
    MI_BOOL bDoubleVsyncDropDbgArray[2];
    MI_U8 au8Param[36];

    u32ParamNum = 2;
    CamOsMemset(u16CpuMaskAffinityArray,0,4);
    CamOsMemset(u32threadPriorityArray,0,8);
    CamOsMemset(u32CmdqSizeArray,0,8);
    CamOsMemset(bUseHwResetArray,0,2);
    p0 = u32PatMode;
    CamOsMemset(bCmdqTimeOutDbgArray,0,2);
    CamOsMemset(au8Param,0,0x24);
    p0_00 = u32BaseFrameIdxArray;
    CamOsMemset(p0,0,0x10);
    CamOsMemset(bDoubleVsyncDropDbgArray,0,2);
    CamOsMemset(u64PmTimeoutLatencyNS,0,0x10);
    CamOsMemset(p0_00,0,8);
    u32threadPriorityArray[0] = 0x62;
    *(u32 *)&u64PmTimeoutLatencyNS[0] = 1000000000;
    *(u32 *)((char *)&u64PmTimeoutLatencyNS[0] + 4) = 0;
    *(u32 *)&u64PmTimeoutLatencyNS[1] = 1000000000;
    *(u32 *)((char *)&u64PmTimeoutLatencyNS[1] + 4) = 0;
    u32CmdqSizeArray[0] = 0x16400;
    u32threadPriorityArray[1] = 0x62;
    u32CmdqSizeArray[1] = 0x16400;
    bUseHwResetArray[0] = 1;
    bCmdqTimeOutDbgArray[0] = 1;
    bUseHwResetArray[1] = 1;
    bCmdqTimeOutDbgArray[1] = 1;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","bUseHwResetArray",8,2,bUseHwResetArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","bCmdqTimeOutDbgArray",8,2,bCmdqTimeOutDbgArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u16CpuMaskAffinityArray",1,4,u16CpuMaskAffinityArray,&u32ParamNum );
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u32threadPriorityArray",2,8,u32threadPriorityArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u32CmdqSizeArray",2,8,u32CmdqSizeArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u32PatMode",2,0x10,p0,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","bDoubleVsyncDropDbgArray",8,2,bDoubleVsyncDropDbgArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u64PmTimeoutLatencyNS",3,0x10,u64PmTimeoutLatencyNS,&u32ParamNum) ;
    v1 = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u32BaseFrameIdxArray",2,8,p0_00,&u32ParamNum);
    pMVar16 = pstModuleDbgAttr;
    pMVar17 = u64PmTimeoutLatencyNS;
    while ( 1 )
    {
        MVar1 = bCmdqTimeOutDbgArray[v1];
        pMVar16->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].bEnable = MVar1;
        if (MVar1 != 0)
        {
            CamOsSnprintf(pMVar16->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8KeyWord,0x80,"%s","cat");
            CamOsSnprintf(pMVar16->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8CmdLine,0x80,"%s%d", "/proc/mi_modules/mi_scl/mi_scl",v1);
            CamOsSnprintf(pMVar16->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8DumpInfoPath,0x80,"%s%d_%s", "/var/mi_sclDev",v1,"cmdqtimeoutDbgInfo");
        }
        MVar4 = *pMVar17;
        uVar7 = *(u32 *)((int)pMVar17 + 4);
        pMVar16->stDevDbgAttr[0].u32BaseFrameIdx = p0_00[v1];
        *(int *)&pMVar16->stDevDbgAttr[0].u64PmTimeoutLatencyNS = (int)MVar4;
        *(u32 *)((int)&pMVar16->stDevDbgAttr[0].u64PmTimeoutLatencyNS + 4) = uVar7;
        pMVar16->stDevDbgAttr[0].u16CpuMaskAffinity = u16CpuMaskAffinityArray[v1];
        pMVar16->stDevDbgAttr[0].u32threadPriority = u32threadPriorityArray[v1];
        pMVar16->stDevDbgAttr[0].u32CMDQ_SIZE = u32CmdqSizeArray[v1];
        pMVar16->stDevDbgAttr[0].bUseHwReset = bUseHwResetArray[v1];
        pMVar16->stDevDbgAttr[0].bDoubleVsyncDrop = bDoubleVsyncDropDbgArray[v1];
        pMVar16->stDevDbgAttr[0].bUseCmdq = 1;
        pMVar16->stDevDbgAttr[0].eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        iVar14 = 0;
        pMVar16->stDevDbgAttr[0].u32Dbglev = 0;
        pMVar16->stDevDbgAttr[0].u32IrqMode = 0;
        pMVar8 = pMVar16->stDevDbgAttr[0].au8ChnMaxEnqTasks;
        pMVar11 = pMVar16;
        do
        {
            iVar14 = iVar14 + 1;
            pMVar11->stDevDbgAttr[0].u8ChnDbgLv[0][0] = 0xff;
            pMVar11->stDevDbgAttr[0].u8ChnDbgLv[0][1] = 0;
            pMVar11 = (MI_SCL_IMPL_ModuleDbglAttr_t *)((u8 *)pMVar11 + 0x2);
            *pMVar8 = 2;
            pMVar8 = pMVar8 + 1;
        } while (iVar14 != 6);
        MVar5 = *p0;
        MVar6 = p0[1];
        pMVar16->stDevDbgAttr[0].stPatSize.u16Width = (MI_U16)MVar5;
        pMVar16->stDevDbgAttr[0].stPatSize.u16Height = (MI_U16)MVar6;
        if (((MI_U16)MVar5 != 0) && ((MI_U16)MVar6 != 0))
            pMVar16->stDevDbgAttr[0].u32PatternMode = 1;
        pMVar16 = (MI_SCL_IMPL_ModuleDbglAttr_t *)&pMVar16->stDevDbgAttr[0].astDebugCmd[0xe].u16Data;
        p0 = p0 + 2;
        if (v1 != 0)
            break;
        v1 = 1;
        pMVar17 = pMVar17 + 1;
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u32DevDbgLv",0,0x24,au8Param,&u32ParamNum);
    if ((u32ParamNum != 0) && ((u32ParamNum & 1) == 0))
    {
        uVar15 = 0;
        pbVar13 = au8Param;
        while (uVar15 != u32ParamNum >> 1)
        {
            pMVar9 = (MI_U16 *)(u32)*pbVar13;
            uVar15 = uVar15 + 1;
            pbVar12 = pbVar13 + 2;
            pMVar10 = pMVar9;
            if (pMVar9 < (MI_U16 *)0x2)
            {
                pMVar10 = &pstModuleDbgAttr->stDevDbgAttr[(int)((int)pMVar9 + -1)].astDebugCmd[0xe].u16Data;
                p0_00 = (MI_U32 *)(u32)pbVar13[1];
            }
            pbVar13 = pbVar12;
            if (pMVar9 < (MI_U16 *)0x2)
                *(MI_U32 **)(pMVar10 + 8) = p0_00;
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","u8ChnDbgLv",0,0x24,au8Param,&u32ParamNum);
    MVar5 = u32ParamNum;
    if ((u32ParamNum != 0) && (uVar18 = (((u64)((u32)(u32ParamNum) % (u32)(3)) << 32) | ((u32)(u32ParamNum) / (u32)(3))), (int)(uVar18 >> 0x20) == 0))
    {
        pbVar13 = au8Param;
        for (uVar15 = 0; uVar15 != MVar5 / 3; uVar15 = uVar15 + 1)
        {
            bVar2 = pbVar13[1];
            bVar3 = *pbVar13;
            pstModuleDbgAttr->stDevDbgAttr[bVar3].u8ChnDbgLv[bVar2][0] = bVar2;
            pstModuleDbgAttr->stDevDbgAttr[bVar3].u8ChnDbgLv[bVar2][1] = pbVar13[2];
            pbVar13 = pbVar13 + 3;
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL","au8ChnMaxEnqTasks",0,0x24,au8Param,&u32ParamNum) ;
    if ((u32ParamNum != 0) && (u32ParamNum % 3 == 0))
    {
        pbVar13 = au8Param;
        for (uVar15 = 0; uVar15 != u32ParamNum / 3; uVar15 = uVar15 + 1)
        {
            pstModuleDbgAttr->stDevDbgAttr[*pbVar13].au8ChnMaxEnqTasks[pbVar13[1]] = pbVar13[2];
            pbVar13 = pbVar13 + 3;
        }
    }
    return 0;
}

MI_S32 MI_SCL_MODPARAM_ModuleDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_BOOL MVar1;

    MVar1 = HAL_SCL_PLATFORM_SupportMultiRing();
    pstModuleDbgAttr->bDefaultDropFifoBuffer = 1;
    pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz = 0;
    pstModuleDbgAttr->u32MaxChnNum = 4;
    pstModuleDbgAttr->bEnableMultiRing = MVar1;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL","bEnableMultiRing",8,pstModuleDbgAttr);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL","bDefaultDropFifoBuffer",8, &pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL","u32MaxChnNum",2,&pstModuleDbgAttr->u32MaxChnNum) ;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL","u32FClk1RateHz",2,&pstModuleDbgAttr->stFclk1Cfg) ;
    MI_SCL_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    MI_SCL_MODPARAM_HWSclDbgParamInit(pstModuleDbgAttr);
    return 0;
}

MI_S32 MI_SCL_MODPARAM_UpdateModuleDbg(void)
{
    MI_S32 MVar1;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;

    pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    if (pstModuleDbgAttr == NULL)
    {
        DBG_ERR(421, "ModuleDbg is Null,alloc ModuleDbg is required first\n");
        MVar1 = MI_ERR_SCL_NULL_PTR;
    }
    else
    {
        HAL_SCL_CHIP_ModuResParamCfg();
        MI_SCL_MODPARAM_ModuleDbgParamInit(pstModuleDbgAttr);
        MI_SCL_MODPARAM_ModuleDbgParamPrint(pstModuleDbgAttr);
        MVar1 = 0;
    }
    return MVar1;
}

MI_S32 MI_SCL_MODPARAM_AllocModuleDbg(void)
{
    if (gp_stSclModDbgParams && !gp_stSclModDbgParams->pstModuleDbgAttr)
    {
        gp_stSclModDbgParams->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModuleDbglAttr_t));
        if (!gp_stSclModDbgParams->pstModuleDbgAttr)
        {
            DBG_ERR(0x1b4, "SCL alloc module Debug install fail \n");
            return MI_ERR_SCL_NOMEM;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_ReleaseModuleDbg(void)
{
    if ((gp_stSclModDbgParams != NULL) && (gp_stSclModDbgParams->pstModuleDbgAttr != NULL))
    {
        CamOsMemRelease(gp_stSclModDbgParams->pstModuleDbgAttr);
        gp_stSclModDbgParams->pstModuleDbgAttr = NULL;
    }
    return 0;
}

#endif
