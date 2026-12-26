#define MI_MODULE_NAME "dummy"

#include <fcntl.h>
#include <unistd.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_dummy_internal_datatype.h"
#include "dummy_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"


#define MI_ERR_DUMMY_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_DUMMY, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)
#define MI_ERR_DUMMY_NULL_PTR      MI_DEF_ERR(E_MI_MODULE_ID_DUMMY, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

#define MI_DUMMY_INIT_DEV                    _IOW('i', 0, MI_DUMMY_DevParams_t)
#define MI_DUMMY_DEINIT_DEV                  _IOW('i', 1, MI_DUMMY_DevParams_t)
#define MI_DUMMY_INIT_DEV_REL                _IOW('i', 2, MI_DUMMY_DevParams_t)
#define MI_DUMMY_CREATE_CHN                  _IOW('i', 3, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_DESTROY_CHN                 _IOW('i', 4, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_START_CHN                   _IOW('i', 5, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_STOP_CHN                    _IOW('i', 6, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_SET_CHN_PARAM               _IOW('i', 7, MI_DUMMY_IoctlChnParams_t)
#define MI_DUMMY_SET_MIU_PROTECT             _IOW('i', 8, MI_DUMMY_MiuProtect_t)
#define MI_DUMMY_PRIVATE_ALLOC_BUF           _IOWR('i', 9, MI_DUMMY_PrivateAllocBuf_t)
#define MI_DUMMY_PRIVATE_FREE_BUF            _IOW('i', 10, MI_DUMMY_PrivateFreeBuf_t)
#define MI_DUMMY_GET_PRIVATE_HEAP_NAME       _IOWR('i', 11, MI_DUMMY_GetModuleHeapName_t)
#define MI_DUMMY_SET_INPUTPORT_BUF_EXT_CONF  _IOW('i', 12, MI_DUMMY_SetBufExtConf_t)
#define MI_DUMMY_SET_OUTPUTPORT_BUF_EXT_CONF _IOW('i', 13, MI_DUMMY_SetBufExtConf_t)
#define MI_DUMMY_MSDELAY                     _IOW('i', 14, MI_DUMMY_IoctlMsDelayParams_t)
#define MI_DUMMY_SET_CMDQ_TIMEOUT_CONFIG     _IOW('i', 15, MI_DUMMY_IoctlSetCmdqTimeoutConfig_t)
#define MI_DUMMY_GET_POLLFILE                _IOWR('i', 18, MI_DUMMY_IoctlGetPollfile_t)
#define MI_DUMMY_GET_STREAM                  _IOR('i', 19, MI_DUMMY_IoctlGetStream_t)
#define MI_DUMMY_GET_INPUTPORT_FRAMERATE     _IOWR('i', 20, MI_DUMMY_IoctlPortFrameRate_t)
#define MI_DUMMY_GET_OUTPUTPORT_FRAMERATE    _IOWR('i', 21, MI_DUMMY_IoctlPortFrameRate_t)

MI_MODULE_DEFINE()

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
    MI_DUMMY_GetModuleHeapName_t stModuleHeapName = {0};

    if (u8MmaName == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }
    if (u32MmaSize == 0)
    {
        return MI_ERR_DUMMY_ILLEGAL_PARAM;
    }

    stModuleHeapName.eModuleId = eModuleId;
    stModuleHeapName.u32DevId = u32DevId;
    stModuleHeapName.u32Size = u32Size;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_GET_PRIVATE_HEAP_NAME, &stModuleHeapName);
    CamOsStrncpy((char *)u8MmaName, (char *)stModuleHeapName.szMMAHeapName, u32MmaSize - 1);
    u8MmaName[u32MmaSize - 1] = '\0';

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

MI_S32 MI_DUMMY_InitDevRel(MI_ModuleId_e eModuleId, MI_U32 u32DevId, MI_BOOL bNeedCmdq)
{
    MI_DUMMY_DevParams_t stDevParams = {0};

    stDevParams.eModuleId = eModuleId;
    stDevParams.u32DevId = u32DevId;
    stDevParams.bNeedCmdq = bNeedCmdq;

    return MI_SYSCALL(0, MI_DUMMY_INIT_DEV_REL, &stDevParams);
}

MI_S32 MI_DUMMY_Msdelay(MI_U32 u32Ms)
{
    MI_DUMMY_IoctlMsDelayParams_t msDelayParams;

    msDelayParams.u32Ms = u32Ms;

    return MI_SYSCALL(0, MI_DUMMY_MSDELAY, &msDelayParams);
}

MI_S32 MI_DUMMY_SetMiuProtect(MI_U8 *szMMAHeapName, MI_U32 *pu32ClientId, MI_U32 u32ClientIdNum, MI_S32 flag)
{
    MI_DUMMY_MiuProtect_t stMiuProtect = {{0}};
    MI_U32 u32Max = sizeof(stMiuProtect.au32ClientId) / sizeof(stMiuProtect.au32ClientId[0]) - 1;

    if (szMMAHeapName == NULL || (pu32ClientId == NULL && u32ClientIdNum != 0))
    {
        return MI_ERR_DUMMY_NULL_PTR;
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

MI_S32 MI_DUMMY_SetCmdqTimeoutConfig(MI_S32 s32CmdqTimeoutTag, MI_S32 s32EventCmd)
{
    MI_DUMMY_IoctlSetCmdqTimeoutConfig_t stConfigCmdqTimeoutTag;

    stConfigCmdqTimeoutTag.s32CmdqTimeoutTagConfig = s32CmdqTimeoutTag;
    stConfigCmdqTimeoutTag.s32EventCmdConfig = s32EventCmd;

    return MI_SYSCALL(0, MI_DUMMY_SET_CMDQ_TIMEOUT_CONFIG, &stConfigCmdqTimeoutTag);
}

MI_S32 MI_DUMMY_GetFd(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Fd;
    MI_DUMMY_IoctlGetPollfile_t stGetPollFileParams = {0};

    if (pstChnPort == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    s32Fd = open("/dev/mi_poll", O_RDWR);
    if (s32Fd < 0)
    {
        return -1;
    }

    stGetPollFileParams.u32ModId = pstChnPort->eModId;
    stGetPollFileParams.u32DevId = pstChnPort->u32DevId;
    stGetPollFileParams.u32ChnId = pstChnPort->u32ChnId;
    stGetPollFileParams.s32Fd = s32Fd;
    if (MI_SYSCALL(0, MI_DUMMY_GET_POLLFILE, &stGetPollFileParams) != MI_SUCCESS
        || ioctl(s32Fd, 0, stGetPollFileParams.pPrivateData) != 0)
    {
        DBG_ERR("dev%u chn%u ioctl err\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
        close(s32Fd);
        return -1;
    }

    return s32Fd;
}

MI_S32 MI_DUMMY_GetStream(MI_SYS_ChnPort_t *pstChnPort)
{
    MI_DUMMY_IoctlGetStream_t stGetStream;

    if (pstChnPort == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    stGetStream.u32ModId = pstChnPort->eModId;
    stGetStream.u32DevId = pstChnPort->u32DevId;
    stGetStream.u32ChnId = pstChnPort->u32ChnId;

    return MI_SYSCALL(0, MI_DUMMY_GET_STREAM, &stGetStream);
}

MI_S32 MI_DUMMY_GetChnInputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChannelId, MI_U32 u32PortId,
                                     mi_dummy_FrameRate_t *pstFrameRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DUMMY_IoctlPortFrameRate_t stPortFrameRate = {0};

    if (pstFrameRate == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    stPortFrameRate.eModuleId = eModuleId;
    stPortFrameRate.u8DevId = u8DevId;
    stPortFrameRate.u16ChnId = u16ChannelId;
    stPortFrameRate.u32PortId = u32PortId;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_GET_INPUTPORT_FRAMERATE, &stPortFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        pstFrameRate->u32Num = stPortFrameRate.u32Num;
        pstFrameRate->u32Den = stPortFrameRate.u32Den;
    }

    return s32Ret;
}

MI_S32 MI_DUMMY_GetChnOutputPortFrameRate(MI_ModuleId_e eModuleId, MI_U8 u8DevId, MI_U16 u16ChannelId, MI_U32 u32PortId,
                                     mi_dummy_FrameRate_t *pstFrameRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DUMMY_IoctlPortFrameRate_t stPortFrameRate = {0};

    if (pstFrameRate == NULL)
    {
        return MI_ERR_DUMMY_NULL_PTR;
    }

    stPortFrameRate.eModuleId = eModuleId;
    stPortFrameRate.u8DevId = u8DevId;
    stPortFrameRate.u16ChnId = u16ChannelId;
    stPortFrameRate.u32PortId = u32PortId;
    s32Ret = MI_SYSCALL(0, MI_DUMMY_GET_OUTPUTPORT_FRAMERATE, &stPortFrameRate);
    if (s32Ret == MI_SUCCESS)
    {
        pstFrameRate->u32Num = stPortFrameRate.u32Num;
        pstFrameRate->u32Den = stPortFrameRate.u32Den;
    }

    return s32Ret;
}
