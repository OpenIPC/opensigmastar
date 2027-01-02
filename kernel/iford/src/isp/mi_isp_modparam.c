
#define ISP_PROC_PRINT(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, "\001c" "\0017", NULL, fmt, IS_PRINT_MATCH_isp, "", "", "", ##args)
#ifdef MI_ISP_IMPL_C

char g_IspRoot[128];

void MI_ISP_MODPARAM_ModuleDbgParamPrint(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 pad2;
    int v2;
    int iVar1;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar2;
    MI_S32 *pMVar3;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar4;

    ISP_DBG_PRINT("\n\r--------------------- start dump isp ModuleDbgAttr info -----------------------\n");
    ISP_DBG_PRINT("\n\r%9s%11s%15s%13s%13s%11s%15s%10s%18s\n", "ModuleId", "Seg1Hdrout", "DefaultDropNum", "ForceOverlap", "RotExtraBuf", "BufLayout", "bDropFifoBuff", "FlushBuff", "ModuleTotalPlanenum");
    ISP_DBG_PRINT("\r");
    ISP_DBG_PRINT("%9d", 0x21);
    ISP_DBG_PRINT("%11d", (u32)pstModuleDbgAttr->bSeg1Hdrout);
    ISP_DBG_PRINT("%15d", pstModuleDbgAttr->u32DefaultDropNum);
    ISP_DBG_PRINT("%13d", pstModuleDbgAttr->s32ForceOverlap);
    ISP_DBG_PRINT("%13d", pstModuleDbgAttr->s32RotExtraBuf);
    ISP_DBG_PRINT("%11d", pstModuleDbgAttr->s32BufLayout);
    ISP_DBG_PRINT("%15d", (u32)pstModuleDbgAttr->bDefaultDropFifoBuffer);
    ISP_DBG_PRINT("%10d", (u32)pstModuleDbgAttr->bFlushBuffer);
    ISP_DBG_PRINT("%18d", pstModuleDbgAttr->s32ModuleTotalPlanenum);
    ISP_DBG_PRINT("%11d", (u32)pstModuleDbgAttr->bEnableSuspendWaitDone);
    ISP_DBG_PRINT("\n");
    ISP_DBG_PRINT("\n\r%7s%11s%15s%16s%15s%10s%9s%22s%11s\n", "devId", "UseHwReset", "CmdqTimeoutDbg", "CpuMaskAffinity", "threadPriority", "ChnMaxNum", "DevDbglv", "u64PmTimeoutLatencyNS", "maxenqcnt");
    ISP_DBG_PRINT("\r");
    ISP_DBG_PRINT("%7d", 0);
    ISP_DBG_PRINT("%11d", (u32)pstModuleDbgAttr->stDevDbgAttr[0].bUseHwReset);
    ISP_DBG_PRINT("%15d", (u32)pstModuleDbgAttr->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].bEnable);
    ISP_DBG_PRINT("%16d", (u32)pstModuleDbgAttr->stDevDbgAttr[0].u16CpuMaskAffinity);
    ISP_DBG_PRINT("%15d", pstModuleDbgAttr->stDevDbgAttr[0].u32threadPriority);
    ISP_DBG_PRINT("%10d", pstModuleDbgAttr->stDevDbgAttr[0].u32ChnMaxNumber);
    pad2 = pstModuleDbgAttr->stDevDbgAttr[0].u32Dbglev;
    ISP_DBG_PRINT("%9d", pad2);
    ISP_DBG_PRINT("%22llu", pstModuleDbgAttr->stDevDbgAttr[0].u64PmTimeoutLatencyNS);
    ISP_DBG_PRINT("%11d", (u32)pstModuleDbgAttr->stDevDbgAttr[0].au8ChnMaxEnqTasks[0]);
    ISP_DBG_PRINT("\n");
    ISP_DBG_PRINT("\r");
    ISP_DBG_PRINT("  devId ChnDbgLv   SensorSort");
    ISP_DBG_PRINT("\n");
    pMVar2 = pstModuleDbgAttr;
    pMVar4 = pstModuleDbgAttr;
    do
    {
        pMVar3 = &pMVar2->s32ForceOverlap;
        ISP_DBG_PRINT("\r");
        ISP_DBG_PRINT("%7d", 0);
        ISP_DBG_PRINT("%3d%3d%3d", pMVar4->stDevDbgAttr[0].u32ChnDbgLv[0][0], pMVar4->stDevDbgAttr[0].u32ChnDbgLv[0][1], pMVar4->stDevDbgAttr[0].u32ChnDbgLv[0][2]);
        ISP_DBG_PRINT("%5d%3d%3d%3d%3d%3d%3d%3d", (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][0], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][1], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][2], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][3], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][4], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][5], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][6], (u32)pMVar2->stDevDbgAttr[0].au8SensorPadMap[0][7]);
        ISP_DBG_PRINT("\n");
        pMVar2 = (MI_ISP_IMPL_ModuleDbglAttr_t *)pMVar3;
        pMVar4 = (MI_ISP_IMPL_ModuleDbglAttr_t *)&pMVar4->s32RotExtraBuf;
    } while ((MI_ISP_IMPL_DevDbgAttr_t *)pMVar3 != pstModuleDbgAttr->stDevDbgAttr);
    ISP_DBG_PRINT("\n\r %12s%10s%12s\n", "HwOutPortId", "CrcEnable", "BaseFrameIdx");
    v2 = 0;
    do
    {
        ISP_DBG_PRINT("\r");
        iVar1 = v2 + 1;
        ISP_DBG_PRINT("%12d", v2);
        ISP_DBG_PRINT("%10d", (u32)pstModuleDbgAttr->stHWOutPortDbgAttr[0].bCrcCheck);
        ISP_DBG_PRINT("%12d", pstModuleDbgAttr->stHWOutPortDbgAttr[0].u32BaseFrameIdx);
        ISP_DBG_PRINT("\n");
        v2 = iVar1;
        pstModuleDbgAttr = (MI_ISP_IMPL_ModuleDbglAttr_t *)&pstModuleDbgAttr->s32ForceOverlap;
    } while (iVar1 != 3);
    ISP_DBG_PRINT("\n\r--------------------- End dump isp ModuleDbgAttr info -----------------------\n");
}

MI_S32 MI_ISP_MODPARAM_HWOutPortDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 u32ParamNum;
    MI_U32 u32BaseFrameIdxArray[3];
    MS_BOOL bCrcEnableArray[3];

    bCrcEnableArray[0] = 0;
    bCrcEnableArray[1] = 0;
    u32ParamNum = 3;
    bCrcEnableArray[2] = 0;
    u32BaseFrameIdxArray[0] = 0;
    u32BaseFrameIdxArray[1] = 0;
    u32BaseFrameIdxArray[2] = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","bCrcEnableArray",8,3,bCrcEnableArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u32BaseFrameIdxArray",2,0xc,u32BaseFrameIdxArray,&u32ParamNum);
    pstModuleDbgAttr->stHWOutPortDbgAttr[0].bCrcCheck = bCrcEnableArray[0];
    pstModuleDbgAttr->stHWOutPortDbgAttr[0].u32BaseFrameIdx = u32BaseFrameIdxArray[0];
    pstModuleDbgAttr->stHWOutPortDbgAttr[1].bCrcCheck = bCrcEnableArray[1];
    pstModuleDbgAttr->stHWOutPortDbgAttr[1].u32BaseFrameIdx = u32BaseFrameIdxArray[1];
    pstModuleDbgAttr->stHWOutPortDbgAttr[2].bCrcCheck = bCrcEnableArray[2];
    pstModuleDbgAttr->stHWOutPortDbgAttr[2].u32BaseFrameIdx = u32BaseFrameIdxArray[2];
    return 0;
}

MI_S32 MI_ISP_MODPARAM_DevDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 *pMVar1;
    u32 uVar2;
    int iVar3;
    MI_U32 MVar4;
    MI_U32 MVar5;
    u64 uVar6;
    MI_U32 u32ParamNum;
    MI_U32 u32SensorPadNum;
    MI_U16 u16CpuMaskAffinityArray[1];
    MI_U32 u32threadPriorityArray[1];
    MI_U32 u32ChnMaxNumArray[1];
    MI_U64 u64PmTimeoutLatencyNS[1];
    MI_U32 au32Param[16];
    MS_BOOL bUseHwResetArray[1];
    MS_BOOL bCmdqTimeOutDbgArray[1];
    MI_U8 u8MaxEnqCnt[1];
    MI_U8 u32SensorPadMap[40];

    u32ParamNum = 1;
    u32SensorPadNum = 0;
    u32threadPriorityArray[0] = 0x62;
    u32ChnMaxNumArray[0] = 4;
    bCmdqTimeOutDbgArray[0] = 0;
    u16CpuMaskAffinityArray[0] = 0;
    memset(au32Param,0,0x40);
    u32SensorPadMap[0] = 0;
    u32SensorPadMap[1] = 0;
    u32SensorPadMap[2] = 0;
    u32SensorPadMap[3] = 0;
    *(u32 *)&u64PmTimeoutLatencyNS[0] = 1000000000;
    *(u32 *)((char *)&u64PmTimeoutLatencyNS[0] + 4) = 0;
    memset(u32SensorPadMap + 4,0,0x24);
    u8MaxEnqCnt[0] = 2;
    bUseHwResetArray[0] = 1;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","bUseHwResetArray",8,1,bUseHwResetArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","bCmdqTimeOutDbgArray",8,1,bCmdqTimeOutDbgArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u16CpuMaskAffinityArray",1,2,u16CpuMaskAffinityArray,&u32ParamNum );
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u32threadPriorityArray",2,4,u32threadPriorityArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u32ChnMaxNumArray",2,4,u32ChnMaxNumArray,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u64PmTimeoutLatencyNS",3,8,u64PmTimeoutLatencyNS,&u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u8MaxEnqCnt",0,1,u8MaxEnqCnt,&u32ParamNum);
    pstModuleDbgAttr->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].bEnable = bCmdqTimeOutDbgArray[0];
    if (bCmdqTimeOutDbgArray[0] != 0)
    {
        CamOsSnprintf(pstModuleDbgAttr->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8KeyWord,0x80,"%s","cat" );
        CamOsSnprintf(pstModuleDbgAttr->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8CmdLine,0x80,"%s%d", "/proc/mi_modules/mi_isp/mi_isp",0);
        CamOsSnprintf(pstModuleDbgAttr->stDevDbgAttr[0].stCmdqTimeoutDbgCfg[0].s8DumpInfoPath,0x80, "%s%d_%s","/var/mi_ispDev",0,"cmdqtimeoutDbgInfo");
    }
    pstModuleDbgAttr->stDevDbgAttr[0].au8ChnMaxEnqTasks[0] = u8MaxEnqCnt[0];
    pstModuleDbgAttr->stDevDbgAttr[0].au8ChnMaxEnqTasks[1] = u8MaxEnqCnt[0];
    pstModuleDbgAttr->stDevDbgAttr[0].au8ChnMaxEnqTasks[2] = u8MaxEnqCnt[0];
    pstModuleDbgAttr->stDevDbgAttr[0].au8ChnMaxEnqTasks[3] = u8MaxEnqCnt[0];
    pstModuleDbgAttr->stDevDbgAttr[0].bUseHwReset = bUseHwResetArray[0];
    pstModuleDbgAttr->stDevDbgAttr[0].bPassUseCmdq[0] = 1;
    pstModuleDbgAttr->stDevDbgAttr[0].u16CpuMaskAffinity = u16CpuMaskAffinityArray[0];
    pstModuleDbgAttr->stDevDbgAttr[0].u32threadPriority = u32threadPriorityArray[0];
    pstModuleDbgAttr->stDevDbgAttr[0].u32ChnMaxNumber = u32ChnMaxNumArray[0];
    pstModuleDbgAttr->stDevDbgAttr[0].u64PmTimeoutLatencyNS = u64PmTimeoutLatencyNS[0];
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u32DevDbgLv",2,0x10,au32Param,&u32ParamNum);
    if (u32ParamNum == 2)
        pstModuleDbgAttr->stDevDbgAttr[au32Param[0]].u32Dbglev = au32Param[1];
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","u32ChnDbgLv",2,0x10,au32Param,&u32ParamNum);
    if ((u32ParamNum != 0) && ((u32ParamNum & 3) == 0))
    {
        pMVar1 = au32Param;
        for (uVar2 = 0; uVar2 != u32ParamNum >> 2; uVar2 = uVar2 + 1)
        {
            MVar4 = *pMVar1;
            MVar5 = pMVar1[1];
            pstModuleDbgAttr->stDevDbgAttr[MVar4].u32ChnDbgLv[MVar5][0] = MVar5;
            pstModuleDbgAttr->stDevDbgAttr[MVar4].u32ChnDbgLv[MVar5][1] = pMVar1[2];
            pstModuleDbgAttr->stDevDbgAttr[MVar4].u32ChnDbgLv[MVar5][2] = pMVar1[3];
            pMVar1 = pMVar1 + 4;
        }
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","setsnrpadsort",0,10,u32SensorPadMap,&u32SensorPadNum);
    MVar4 = u32SensorPadNum;
    if ((9 < u32SensorPadNum) && (uVar6 = (((u64)((u32)(u32SensorPadNum) % (u32)(10)) << 32) | ((u32)(u32SensorPadNum) / (u32)(10))), (int)(uVar6 >> 0x20) == 0))
    {
        iVar3 = (*(u32 *)&u32SensorPadMap & 0xff) * 0x62 + au32Param[1];
        pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].bCrcCheck = u32SensorPadMap[2];
        *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x1) = u32SensorPadMap[3];
        *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x2) = u32SensorPadMap[4];
        *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x3) = u32SensorPadMap[5];
        *(MI_U8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx = u32SensorPadMap[6];
        *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 1) = u32SensorPadMap[7];
        *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 2) = u32SensorPadMap[8];
        *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 3) = u32SensorPadMap[9];
        if (0x13 < MVar4)
        {
            iVar3 = (u32)u32SensorPadMap[10] * 0x62 + au32Param[0xb];
            pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].bCrcCheck = u32SensorPadMap[0xc];
            *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x1) = u32SensorPadMap[0xd];
            *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x2) = u32SensorPadMap[0xe];
            *((u8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb] + 0x3) = u32SensorPadMap[0xf];
            *(MI_U8 *)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx = u32SensorPadMap[0x10];
            *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 1) = u32SensorPadMap[0x11];
            *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 2) = u32SensorPadMap[0x12];
            *(MI_U8 *)((int)&pstModuleDbgAttr->stHWOutPortDbgAttr[iVar3 + -0xb].u32BaseFrameIdx + 3) = u32SensorPadMap[0x13];
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP","au8ChnMaxEnqTasks",2,0x10,au32Param,&u32ParamNum);
    MVar4 = u32ParamNum;
    if ((u32ParamNum != 0) && (uVar6 = (((u64)((u32)(u32ParamNum) % (u32)(3)) << 32) | ((u32)(u32ParamNum) / (u32)(3))), (int)(uVar6 >> 0x20) == 0))
    {
        pMVar1 = au32Param;
        for (uVar2 = 0; uVar2 != MVar4 / 3; uVar2 = uVar2 + 1)
        {
            pstModuleDbgAttr->stDevDbgAttr[*pMVar1].au8ChnMaxEnqTasks[pMVar1[1]] = (MI_U8)pMVar1[2];
            pMVar1 = pMVar1 + 3;
        }
    }
    return 0;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    pstModuleDbgAttr->s32RotExtraBuf = -1;
    pstModuleDbgAttr->s32BufLayout = -1;
    pstModuleDbgAttr->bSeg1Hdrout = 0;
    pstModuleDbgAttr->s32ModuleTotalPlanenum = -1;
    pstModuleDbgAttr->u32DefaultDropNum = 10;
    pstModuleDbgAttr->s32ForceOverlap = -1;
    pstModuleDbgAttr->bDefaultDropFifoBuffer = 1;
    pstModuleDbgAttr->bFlushBuffer = 1;
    pstModuleDbgAttr->bEnableSuspendWaitDone = 1;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","bSeg1Hdrout",8,pstModuleDbgAttr);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","u32DefaultDropNum",2,&pstModuleDbgAttr->u32DefaultDropNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","s32ForceOverlap",6,&pstModuleDbgAttr->s32ForceOverlap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","s32RotExtraBuf",6,&pstModuleDbgAttr->s32RotExtraBuf);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","s32BufLayout",6,&pstModuleDbgAttr->s32BufLayout) ;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","bDefaultDropFifoBuffer",8, &pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","bFlushBuffer",8,&pstModuleDbgAttr->bFlushBuffer) ;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","s32ModuleTotalPlanenum",6, &pstModuleDbgAttr->s32ModuleTotalPlanenum);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_ISP","rootPath",0x80,g_IspRoot);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP","bEnableSuspendWaitDone",8, &pstModuleDbgAttr->bEnableSuspendWaitDone);
    MI_ISP_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    MI_ISP_MODPARAM_HWOutPortDbgParamInit(pstModuleDbgAttr);
    return 0;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgInit(void)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    pstModuAttr->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ModuleDbglAttr_t));
    if (pstModuAttr->pstModuleDbgAttr == NULL)
    {
        DBG_ERR(0x1a1, "ISP alloc module Debug install fail \n");
        return MI_ERR_ISP_NOMEM;
    }
    MI_ISP_MODPARAM_ModuleDbgParamInit(pstModuAttr->pstModuleDbgAttr);
    MI_ISP_MODPARAM_ModuleDbgParamPrint(pstModuAttr->pstModuleDbgAttr);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    if (pstModuAttr->pstModuleDbgAttr)
    {
        CamOsMemRelease(pstModuAttr->pstModuleDbgAttr);
        pstModuAttr->pstModuleDbgAttr = NULL;
    }

    return s32Ret;
}

#endif
