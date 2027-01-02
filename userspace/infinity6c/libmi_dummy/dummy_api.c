#define MI_MODULE_NAME "dummy"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_dummy_internal_datatype.h"
#include "dummy_ioctl.h"
#include "mi_syscall.h"

#define MI_DUMMY_INIT_DEV                    _IOW('i', 0, MI_DUMMY_DevParams_t)
#define MI_DUMMY_DEINIT_DEV                  _IOW('i', 1, MI_DUMMY_DevParams_t)
#define MI_DUMMY_CREATE_CHN                  _IOW('i', 2, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_DESTROY_CHN                 _IOW('i', 3, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_START_CHN                   _IOW('i', 4, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_STOP_CHN                    _IOW('i', 5, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_SET_CHN_PARAM               _IOW('i', 6, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_SET_MIU_PROTECT             _IOW('i', 7, MI_DUMMY_Miu_Protect_t)
#define MI_DUMMY_PRIVATE_ALLOC_BUF           _IOWR('i', 8, MI_DUMMY_PrivateAllocBuf_t)
#define MI_DUMMY_PRIVATE_FREE_BUF            _IOW('i', 9, MI_DUMMY_PrivateFreeBuf_t)
#define MI_DUMMY_GET_PRIVATE_HEAP_NAME       _IOWR('i', 10, MI_DUMMY_GetModuleHeapName_t)
#define MI_DUMMY_SET_INPUTPORT_BUF_EXT_CONF  _IOW('i', 11, MI_DUMMY_SetBufExtConf_t)
#define MI_DUMMY_SET_OUTPUTPORT_BUF_EXT_CONF _IOW('i', 12, MI_DUMMY_SetBufExtConf_t)
#define MI_DUMMY_MSDELAY                     _IOW('i', 13, MI_DUMMY_IoctlMsDelayParams_t)
#define MI_DUMMY_SET_CMDQ_TIMEOUT_CONFIG     _IOW('i', 14, MI_DUMMY_IoctlSetCmdqTimeoutConfig_t)
#define MI_DUMMY_SET_RAMBUF_CONFIG           _IOW('i', 15, MI_DUMMY_IoctlSetRambufConfig_t)
#define MI_DUMMY_GET_RAMBUF_STATUS           _IOWR('i', 16, MI_DUMMY_IoctlGetRambufStauts_t)

MI_MODULE_DEFINE()

#define _MI_WRAPPER_DEVICE_Open(bGetPid) _MI_WRAPPER_DEVICE_Open(TRUE)

MI_S32 MI_DUMMY_CreateChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IoctlChnParams_t chnParams = {0};

    chnParams.eModuleId = eModuleId;
    chnParams.u32DevId = u32DevId;
    chnParams.u32Chnid = u32Chnid;

    return MI_SYSCALL(0, MI_DUMMY_CREATE_CHN, &chnParams);
}

MI_S32 MI_DUMMY_DestroyChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IoctlChnParams_t chnParams = {0};

    chnParams.eModuleId = eModuleId;
    chnParams.u32DevId = u32DevId;
    chnParams.u32Chnid = u32Chnid;

    return MI_SYSCALL(0, MI_DUMMY_DESTROY_CHN, &chnParams);
}

MI_S32 MI_DUMMY_StartChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IoctlChnParams_t chnParams = {0};

    chnParams.eModuleId = eModuleId;
    chnParams.u32DevId = u32DevId;
    chnParams.u32Chnid = u32Chnid;

    return MI_SYSCALL(0, MI_DUMMY_START_CHN, &chnParams);
}

MI_S32 MI_DUMMY_StopChn(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid)
{
    MI_DUMMY_IoctlChnParams_t chnParams = {0};

    chnParams.eModuleId = eModuleId;
    chnParams.u32DevId = u32DevId;
    chnParams.u32Chnid = u32Chnid;

    return MI_SYSCALL(0, MI_DUMMY_STOP_CHN, &chnParams);
}

MI_S32 MI_DUMMY_SetChnParam(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, mi_dummy_ChnParams_t *pstChnParams)
{
    MI_DUMMY_IoctlChnParams_t chnParams = {0};

    if (pstChnParams == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    chnParams.eModuleId = eModuleId;
    chnParams.u32DevId = u32DevId;
    chnParams.u32Chnid = u32Chnid;
    chnParams.eBufType = pstChnParams->eBufType;
    chnParams.u16PipeMode = pstChnParams->ePipeMode;

    return MI_SYSCALL(0, MI_DUMMY_SET_CHN_PARAM, &chnParams);
}

#ifdef CHIP_IFORD
MI_S32 MI_DUMMY_SetMiuProtect(MI_U8 *szMMAHeapName, MI_U32 *pu32ClientId, MI_U32 u32ClientIdNum, MI_S32 flag)
{
    MI_DUMMY_Miu_Protect_t stMiuProtect = {{0}};
    MI_U32 u32Max = sizeof(stMiuProtect.au32ClientId) / sizeof(stMiuProtect.au32ClientId[0]) - 1;

    if (pu32ClientId == NULL && u32ClientIdNum != 0)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }
    /* Not an error code, but what SigmaStar's library returns */
    if (szMMAHeapName == NULL)
    {
        return 31;
    }

    stMiuProtect.u32ClientIdNum = u32ClientIdNum > u32Max ? u32Max : u32ClientIdNum;
    if (u32ClientIdNum != 0)
    {
        memcpy(stMiuProtect.au32ClientId, pu32ClientId, stMiuProtect.u32ClientIdNum * sizeof(MI_U32));
    }
    stMiuProtect.flag = flag;
    strncpy(stMiuProtect.szMMAHeapName, (const char *)szMMAHeapName, sizeof(stMiuProtect.szMMAHeapName) - 1);

    return MI_SYSCALL(0, MI_DUMMY_SET_MIU_PROTECT, &stMiuProtect);
}

MI_S32 MI_DUMMY_Msdelay(MI_U32 u32Ms)
{
    MI_DUMMY_IoctlMsDelayParams_t msDelayParams;

    msDelayParams.u32Ms = u32Ms;

    return MI_SYSCALL(0, MI_DUMMY_MSDELAY, &msDelayParams);
}

MI_S32 MI_DUMMY_SetCmdqTimeoutConfig(MI_S32 s32CmdqTimeoutTag, MI_S32 s32EventCmd)
{
    MI_DUMMY_IoctlSetCmdqTimeoutConfig_t stConfigCmdqTimeoutTag;

    stConfigCmdqTimeoutTag.s32CmdqTimeoutTagConfig = s32CmdqTimeoutTag;
    stConfigCmdqTimeoutTag.s32EventCmdConfig = s32EventCmd;

    return MI_SYSCALL(0, MI_DUMMY_SET_CMDQ_TIMEOUT_CONFIG, &stConfigCmdqTimeoutTag);
}

MI_S32 MI_DUMMY_SetRambufConfig(MI_S32 s32RamSize, MI_S32 s32RamType)
{
    MI_DUMMY_IoctlSetRambufConfig_t stSetRambufConfig;

    stSetRambufConfig.s32RamSizeConfig = s32RamSize;
    stSetRambufConfig.s32RamTypeCfg = s32RamType;

    return MI_SYSCALL(0, MI_DUMMY_SET_RAMBUF_CONFIG, &stSetRambufConfig);
}

MI_S32 MI_DUMMY_GetRambufStatus(MI_U8 u8DevId, MI_S32 *ps32RamSize, MI_S32 *ps32RamTypeInDev)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DUMMY_IoctlGetRambufStauts_t stGetRambufStatus = {0};

    if (ps32RamSize == NULL || ps32RamTypeInDev == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    stGetRambufStatus.u8DevId = u8DevId;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_GET_RAMBUF_STATUS, &stGetRambufStatus);
    if (s32Ret == MI_SUCCESS)
    {
        *ps32RamSize = stGetRambufStatus.s32RamSize;
        *ps32RamTypeInDev = stGetRambufStatus.s32RamTypeInDev;
    }

    return s32Ret;
}
#else
MI_S32 MI_DUMMY_SetMiuProtect(MI_U8 *szMMAHeapName, MI_U32 u32ClientId, MI_S32 flag)
{
    MI_DUMMY_Miu_Protect_t stMiuProtect = {{0}};

    stMiuProtect.u32ClientId = u32ClientId;
    stMiuProtect.flag = flag;
    if (szMMAHeapName != NULL)
    {
        strncpy(stMiuProtect.szMMAHeapName, (const char *)szMMAHeapName, sizeof(stMiuProtect.szMMAHeapName) - 1);
    }

    return MI_SYSCALL(0, MI_DUMMY_SET_MIU_PROTECT, &stMiuProtect);
}
#endif

MI_S32 MI_DUMMY_PrivateAllocBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 u32Chnid, MI_U8 *u8MmaName,
                                MI_U8 *u8BufName, MI_U32 u32blkSize, MI_PHY *phyAddr, MI_BOOL bTail, MI_U32 u32Align)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CopySize = 0;
    MI_DUMMY_PrivateAllocBuf_t stPrivateAllocBuf;

    if (phyAddr == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    memset(&stPrivateAllocBuf, 0, sizeof(stPrivateAllocBuf));
    stPrivateAllocBuf.eModuleId = eModuleId;
    stPrivateAllocBuf.u32DevId = u32DevId;
    stPrivateAllocBuf.s32Chnid = u32Chnid;
    if (u8MmaName != NULL && strlen((const char *)u8MmaName) > 0)
    {
        u32CopySize = strlen((const char *)u8MmaName);
        if (u32CopySize >= sizeof(stPrivateAllocBuf.szMMAHeapName))
        {
            u32CopySize = sizeof(stPrivateAllocBuf.szMMAHeapName) - 1;
        }
        memcpy((char *)stPrivateAllocBuf.szMMAHeapName, (const char *)u8MmaName, u32CopySize);
    }
    if (u8BufName != NULL && strlen((const char *)u8BufName) > 0)
    {
        u32CopySize = strlen((const char *)u8BufName);
        if (u32CopySize >= sizeof(stPrivateAllocBuf.u8BufName))
        {
            u32CopySize = sizeof(stPrivateAllocBuf.u8BufName) - 1;
        }
        memcpy((char *)stPrivateAllocBuf.u8BufName, (const char *)u8BufName, u32CopySize);
    }
    stPrivateAllocBuf.u32blkSize = u32blkSize;
    stPrivateAllocBuf.bTail = bTail;
    stPrivateAllocBuf.u32Align = u32Align;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_PRIVATE_ALLOC_BUF, &stPrivateAllocBuf);
    *phyAddr = stPrivateAllocBuf.phyAddr;

    return s32Ret;
}

MI_S32 MI_DUMMY_PrivateFreeBuf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_S32 s32Chnid, MI_PHY phyAddr)
{
    MI_DUMMY_PrivateFreeBuf_t stPrivateFreeBuf = {0};

    stPrivateFreeBuf.eModuleId = eModuleId;
    stPrivateFreeBuf.u32DevId = u32DevId;
    stPrivateFreeBuf.s32Chnid = s32Chnid;
    stPrivateFreeBuf.phyAddr = phyAddr;

    return MI_SYSCALL(0, MI_DUMMY_PRIVATE_FREE_BUF, &stPrivateFreeBuf);
}

MI_S32 MI_DUMMY_GetPrivateHeapName(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U8 *u8MmaName, MI_U32 u32MmaSize,
                                   MI_U32 u32Size)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32CopySize = 0;
    MI_DUMMY_GetModuleHeapName_t stModuleHeapName = {0};

    if (u8MmaName == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    stModuleHeapName.eModuleId = eModuleId;
    stModuleHeapName.u32DevId = u32DevId;
    stModuleHeapName.u32Size = u32Size;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_GET_PRIVATE_HEAP_NAME, &stModuleHeapName);
    u32CopySize = strlen((const char *)stModuleHeapName.szMMAHeapName);
    if (u32MmaSize > 0)
    {
        if (u32CopySize >= u32MmaSize)
        {
            u32CopySize = u32MmaSize - 1;
        }
        memcpy(u8MmaName, stModuleHeapName.szMMAHeapName, u32CopySize);
        u8MmaName[u32CopySize] = '\0';
    }

    return s32Ret;
}

MI_S32 MI_DUMMY_SetInputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                      MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_SetBufExtConf_t stSetBufExtConf = {0};

    stSetBufExtConf.eModuleId = eModuleId;
    stSetBufExtConf.u32DevId = u32DevId;
    stSetBufExtConf.u32ChnId = u32ChnId;
    stSetBufExtConf.u32PortId = u32PortId;
    stSetBufExtConf.bClearWholeBuf = bClearWholeBuf;
    if (pstBufExtraConf != NULL)
    {
        stSetBufExtConf.stBufExtraConf = *pstBufExtraConf;
    }

    return MI_SYSCALL(0, MI_DUMMY_SET_INPUTPORT_BUF_EXT_CONF, &stSetBufExtConf);
}

MI_S32 MI_DUMMY_SetOutputPortBufExtConf(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U32 u32PortId,
                                       MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_BOOL bClearWholeBuf)
{
    MI_DUMMY_SetBufExtConf_t stSetBufExtConf = {0};

    stSetBufExtConf.eModuleId = eModuleId;
    stSetBufExtConf.u32DevId = u32DevId;
    stSetBufExtConf.u32ChnId = u32ChnId;
    stSetBufExtConf.u32PortId = u32PortId;
    stSetBufExtConf.bClearWholeBuf = bClearWholeBuf;
    if (pstBufExtraConf != NULL)
    {
        stSetBufExtConf.stBufExtraConf = *pstBufExtraConf;
    }

    return MI_SYSCALL(0, MI_DUMMY_SET_OUTPUTPORT_BUF_EXT_CONF, &stSetBufExtConf);
}

MI_S32 MI_DUMMY_InitDev(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_BOOL bNeedCmdq)
{
    MI_DUMMY_DevParams_t stDevParams = {0};

    stDevParams.eModuleId = eModuleId;
    stDevParams.u32DevId = u32DevId;
    stDevParams.bNeedCmdq = bNeedCmdq;

    return MI_SYSCALL(0, MI_DUMMY_INIT_DEV, &stDevParams);
}

MI_S32 MI_DUMMY_DeInitDev(MI_ModuleId_e eModuleId, MI_U32 u32DevId)
{
    MI_DUMMY_DevParams_t stDevParams = {0};

    stDevParams.eModuleId = eModuleId;
    stDevParams.u32DevId = u32DevId;

    return MI_SYSCALL(0, MI_DUMMY_DEINIT_DEV, &stDevParams);
}
