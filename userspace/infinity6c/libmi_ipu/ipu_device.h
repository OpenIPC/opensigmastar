#ifndef _IPU_DEVICE_H_
#define _IPU_DEVICE_H_

#define MI_IPU_GET_CHANNEL_ID      _IOWR('i', 0, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID      _IOWR('i', 1, MI_IPU_CHN)
#define MI_IPU_DEVICE_LOCK         _IO('i', 2)
#define MI_IPU_DEVICE_UNLOCK       _IO('i', 3)
#define MI_IPU_DEVICE_ALIVE_STATUS _IOWR('i', 4, MI_U32)
#define MI_IPU_CREATE_DEV          _IOWR('i', 10, MI_IPU_DevParam_t)
#define MI_IPU_DESTROY_DEV         _IOWR('i', 11, MI_IPU_DestroyParam_t)
#define MI_IPU_RESET_DEV           _IOWR('i', 12, MI_U32)
#define MI_IPU_CREATE_CHN          _IOWR('i', 13, MI_IPU_Model_Info_t)
#define MI_IPU_DESTROY_CHN         _IOWR('i', 14, MI_IPU_CHN)
#define MI_IPU_INVOKE              _IOWR('i', 15, MI_IPU_InOutTensorVector_t)
#define MI_IPU_SET_LIB_VER         _IOWR('i', 16, MI_IPU_LibVer_t)
#define MI_IPU_SET_FW_INFO         _IOWR('i', 17, MI_IPU_Fw_Info_t)
#define MI_IPU_GET_FW_INFO         _IOWR('i', 18, MI_IPU_Fw_Info_t)
#define MI_IPU_RECOVER_DEV_STAT    _IOWR('i', 21, MI_U32)

static MI_S32 _MI_IPU_SendVer2Drv(char *lib_ver);

static inline void _MI_IPU_InitDeviceLock(void)
{
}

static inline MI_S32 _MI_IPU_DeviceLock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_LOCK);
}

static inline MI_S32 _MI_IPU_DeviceUnlock(void)
{
    return MI_SYSCALL_VOID(MI_IPU_DEVICE_UNLOCK);
}

static inline MI_S32 _MI_IPU_DeviceAliveStatus(MI_U32 *pu32IpuAliveStat)
{
    return MI_SYSCALL(0, MI_IPU_DEVICE_ALIVE_STATUS, pu32IpuAliveStat);
}

static inline MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    return MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);
}

static inline MI_S32 _MI_IPU_GetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(0, MI_IPU_GET_FW_INFO, pstFwInfo);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("fail to get ipu firmware info, err=%d\n", s32Ret);

    return s32Ret;
}

static inline MI_S32 _MI_IPU_SetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(0, MI_IPU_SET_FW_INFO, pstFwInfo);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("fail to set ipu firmware info, err=%d\n", s32Ret);

    return s32Ret;
}

static inline MI_S32 _MI_IPU_Load_Ipu_Lfw(MI_PHY *pu64PhyAddr, MI_U32 *pu32FwSize)
{
    MI_IPU_Fw_Info_t stFwInfo;

    *pu64PhyAddr = 0;
    *pu32FwSize = 0;
    stFwInfo.u32FwSize = *pu32FwSize;
    stFwInfo.u64IpuLfwPhyAddr = *pu64PhyAddr;

    return _MI_IPU_SetFwInfo(&stFwInfo);
}

static inline MI_S32 _MI_IPU_PrepareDevice(MI_U32 u32UserBootArg)
{
    MI_S32 s32Ret;
    MI_U32 u32IpuAliveStatus = 0;
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;

    s32Ret = _MI_IPU_DeviceAliveStatus(&u32IpuAliveStatus);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to get ipu device status\n");
        return s32Ret;
    }

    if (u32IpuAliveStatus == 0)
    {
        s32Ret = _MI_IPU_Load_Ipu_Lfw(&u64IpuLfwPhyAddr, &u32FwSize);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsPrintf("fail to create ipu device, boot args = %x\n", u32UserBootArg);
            return s32Ret;
        }
    }

    return MI_SUCCESS;
}

static inline void _MI_IPU_DeviceCreated(MI_IPU_Fw_Info_t *pstFwInfo)
{
    _MI_IPU_SendVer2Drv(IPU_LIB_VERSION);
    _MI_IPU_GetFwInfo(pstFwInfo);
}

static inline MI_S32 _MI_IPU_UseExtHeader(MI_IPU_Model_Info_t *pstModelInfo, const SGS_ImgHdrExt_t *pstExtHead)
{
    return MI_SUCCESS;
}

#endif
