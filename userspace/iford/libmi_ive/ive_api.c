#include <fcntl.h>
#include <poll.h>

#include "ive_common.h"
#include "mi_sys.h"
#include "mi_syscall.h"

/* A termios constant of the C library */
#undef NCC

#define IVE_CMD(nr, type) _IOW('i', nr, type)

#define IVE_CMD_CREATE           _IOWR('i', 0x00, MI_IVE_CreateData_t)
#define IVE_CMD_DESTROY          IVE_CMD(0x01, MI_IVE_HANDLE)
#define IVE_CMD_GET_POLL_DATA    _IOWR('i', 0x02, MI_IVE_GetPollData_t)
#define IVE_CMD_RESET            IVE_CMD(0x03, MI_IVE_HANDLE)
#define IVE_CMD_FILTER           IVE_CMD(0x05, MI_IVE_Wp_Fiilter_t)
#define IVE_CMD_CSC              IVE_CMD(0x06, MI_IVE_Wp_Csc_t)
#define IVE_CMD_FILTER_AND_CSC   IVE_CMD(0x07, MI_IVE_Wp_FilterAndCsc_t)
#define IVE_CMD_SOBEL            IVE_CMD(0x08, MI_IVE_Wp_Sobel_t)
#define IVE_CMD_MAG_AND_ANG      IVE_CMD(0x09, MI_IVE_Wp_MagAndAng_t)
#define IVE_CMD_DILATE           IVE_CMD(0x0a, MI_IVE_Wp_Dilate_t)
#define IVE_CMD_ERODE            IVE_CMD(0x0b, MI_IVE_Wp_Erode_t)
#define IVE_CMD_THRESH           IVE_CMD(0x0c, MI_IVE_Wp_Thresh_t)
#define IVE_CMD_AND              IVE_CMD(0x0d, MI_IVE_Wp_And_t)
#define IVE_CMD_SUB              IVE_CMD(0x0e, MI_IVE_Wp_Sub_t)
#define IVE_CMD_OR               IVE_CMD(0x0f, MI_IVE_Wp_Or_t)
#define IVE_CMD_INTEGRAL         IVE_CMD(0x10, MI_IVE_Wp_Integ_t)
#define IVE_CMD_HISTOGRAM        IVE_CMD(0x11, MI_IVE_Wp_Hist_t)
#define IVE_CMD_THRESH_S16       IVE_CMD(0x12, MI_IVE_Wp_ThreshS16_t)
#define IVE_CMD_THRESH_U16       IVE_CMD(0x13, MI_IVE_Wp_ThreshU16_t)
#define IVE_CMD_16BIT_TO_8BIT    IVE_CMD(0x14, MI_IVE_Wp_16BitTo8Bit_t)
#define IVE_CMD_ORD_STA_FILTER   IVE_CMD(0x15, MI_IVE_Wp_OrdStatFilter_t)
#define IVE_CMD_MAP              IVE_CMD(0x16, MI_IVE_Wp_Map_t)
#define IVE_CMD_ADD              IVE_CMD(0x17, MI_IVE_Wp_Add_t)
#define IVE_CMD_XOR              IVE_CMD(0x18, MI_IVE_Wp_Xor_t)
#define IVE_CMD_NCC              IVE_CMD(0x19, MI_IVE_Wp_Ncc_t)
#define IVE_CMD_LBP              IVE_CMD(0x1c, MI_IVE_Wp_Lbp_t)
#define IVE_CMD_SAD              IVE_CMD(0x1d, MI_IVE_Wp_Sad_t)
#define IVE_CMD_BERNSEN          IVE_CMD(0x1f, MI_IVE_Wp_Bernsen_t)
#define IVE_CMD_ADP_THRESH       IVE_CMD(0x20, MI_IVE_Wp_AdpThresh_t)
#define IVE_CMD_BAT              IVE_CMD(0x21, MI_IVE_Wp_Bat_t)
#define IVE_CMD_MATRIX_TRANSFORM IVE_CMD(0x22, MI_IVE_Wp_MatrixTransform_t)
#define IVE_CMD_IMAGE_DOT        IVE_CMD(0x23, MI_IVE_Wp_ImageDot_t)
#define IVE_CMD_ALPHA_BLENDING   IVE_CMD(0x24, MI_IVE_Wp_AlphaBlending_t)
#define IVE_CMD_BGBLUR           IVE_CMD(0x25, MI_IVE_Wp_Bgblur_t)

#define MI_POLL_DEVICE  "/dev/mi_poll"
#define IVE_POLL_TIMEOUT 5000

MI_MODULE_DEFINE()

MI_IVE_WrapperData_t g_stWrapperData;
pthread_mutex_t      g_stHandleMutex = PTHREAD_MUTEX_INITIALIZER;

/* Every operation starts with ENTER: a failed check still leaves through MI_IVE_API_EXIT */
#define ENTER(op, image, check)                                                                          \
    do                                                                                                   \
    {                                                                                                    \
        s32Ret = check;                                                                                  \
        if (s32Ret)                                                                                      \
            goto EXIT;                                                                                   \
        s32Ret = MI_IVE_API_ENTER(hHandle, MI_IVE_DEBUG_OP_##op, (image)->u16Width, (image)->u16Height); \
        if (s32Ret)                                                                                      \
            return s32Ret;                                                                               \
    } while (0)

#define LEAVE(op)                                   \
    EXIT:                                           \
    MI_IVE_API_EXIT(hHandle, MI_IVE_DEBUG_OP_##op); \
    return s32Ret

/* An output that the mode does not use may be NULL */
#define SET(member, source)                                                \
    do                                                                     \
    {                                                                      \
        const void *pSource = (source);                                    \
        if (pSource)                                                       \
            CamOsMemcpy(&stWrapper.member, pSource, sizeof(stWrapper.member)); \
    } while (0)

#define FIRE(op)                                                                                  \
    do                                                                                            \
    {                                                                                             \
        stWrapper.hHandle = hHandle;                                                              \
        IVE_COUNT(hHandle, op, u32HwCallTimes);                                                   \
        FLUSH(1);                                                                                 \
        s32Ret = _MI_IVE_FireHwAndWaitDone(IVE_CMD_##op, hHandle, &stWrapper, sizeof(stWrapper)); \
    } while (0)

#define RUN(op, counter, function, args...)                                                              \
    do                                                                                                   \
    {                                                                                                    \
        IVE_COUNT(hHandle, op, counter);                                                                 \
        FLUSH(0);                                                                                        \
        s32Ret = MI_IVE_ConvertMveReturn(function(g_stWrapperData.pstMveHandle[hHandle], ##args, TRUE)); \
    } while (0)

static MI_S32 _MI_IVE_WaitHwDone(MI_IVE_HANDLE hHandle)
{
    struct pollfd stPollFd = {.fd = g_stWrapperData.s32MiPollFd[hHandle], .events = POLLIN};
    MI_S32        s32Ret;
    MI_S32        s32Reset;

    s32Ret = poll(&stPollFd, 1, IVE_POLL_TIMEOUT);
    if (s32Ret == -1 || errno == EINTR)
    {
        DBG_ERR("user poll failed, ret=%d\n", s32Ret);
        return s32Ret;
    }
    if (s32Ret == 0)
    {
        DBG_ERR("user poll timeout\n");
        s32Reset = MI_SYSCALL(0, IVE_CMD_RESET, &hHandle);
        if (s32Reset)
            DBG_ERR("user reset failed, ret=%x\n", s32Reset);
        return s32Reset;
    }
    if (stPollFd.events & POLLIN)
        return MI_SUCCESS;

    DBG_ERR("unexpected, ret=%d\n", s32Ret);
    return s32Ret;
}

static MI_S32 _MI_IVE_FireHwAndWaitDone(MI_U32 u32SysCallCmd, MI_IVE_HANDLE hHandle, void *pWrapper, int s32Len)
{
    struct
    {
        MI_U16 __soc;
        int    __len;
        MI_U64 __ptr;
    } __tr = {.__len = s32Len, .__ptr = (unsigned long)pWrapper};
    MI_S32 s32Ret;

    s32Ret = _MI_SYSCALL(u32SysCallCmd, &__tr);
    if (s32Ret)
    {
        DBG_ERR("sys call cmd=%x failed, ret=%x\n", u32SysCallCmd, s32Ret);
        return s32Ret;
    }

    s32Ret = _MI_IVE_WaitHwDone(hHandle);
    if (s32Ret)
        DBG_ERR("wait done failed, ret=%x\n", s32Ret);
    return s32Ret;
}

static MI_S32 _MI_IVE_ClosePollFd(MI_IVE_HANDLE hHandle)
{
    if (g_stWrapperData.s32MiPollFd[hHandle] < 0)
    {
        DBG_ERR("err fd=%d\n", g_stWrapperData.s32MiPollFd[hHandle]);
        return MI_SUCCESS;
    }
    if (close(g_stWrapperData.s32MiPollFd[hHandle]))
    {
        DBG_ERR("user close failed\n");
        return MI_IVE_ERR_FAILED;
    }
    g_stWrapperData.s32MiPollFd[hHandle] = -1;
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_OpenPollFd(MI_IVE_HANDLE hHandle)
{
    MI_IVE_GetPollData_t stGetPollData = {0};
    MI_S32               s32Ret;

    g_stWrapperData.s32MiPollFd[hHandle] = open(MI_POLL_DEVICE, O_RDWR);
    if (g_stWrapperData.s32MiPollFd[hHandle] < 0)
    {
        DBG_ERR("user open failed, fd=%d\n", g_stWrapperData.s32MiPollFd[hHandle]);
        return MI_IVE_ERR_FAILED;
    }

    stGetPollData.hHandle = hHandle;
    stGetPollData.s32Fd   = g_stWrapperData.s32MiPollFd[hHandle];
    s32Ret                = MI_SYSCALL(0, IVE_CMD_GET_POLL_DATA, &stGetPollData);
    if (s32Ret)
    {
        DBG_ERR("user get poll data failed, ret=%x\n", s32Ret);
        _MI_IVE_ClosePollFd(hHandle);
        return s32Ret;
    }

    if (ioctl(g_stWrapperData.s32MiPollFd[hHandle], 0, stGetPollData.pPrivateData))
    {
        DBG_ERR("user ioctl failed\n");
        _MI_IVE_ClosePollFd(hHandle);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_AllocMem(char *pName, MI_U32 u32Size, MI_PHY *pphyAddr)
{
    char   u8HeapName[32] = "mma_heap_name0#";
    MI_S32 s32Ret;

    strncat(u8HeapName, pName, sizeof(u8HeapName) - 1 - strlen(u8HeapName));
    s32Ret = MI_SYS_MMA_Alloc(0, (MI_U8 *)u8HeapName, u32Size, pphyAddr);
    if (s32Ret)
        DBG_ERR("allocate %s buf failed.\n", pName);
    return s32Ret;
}

static MI_S32 _MI_IVE_FreeMem(MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_SYS_MMA_Free(0, phyAddr);

    if (s32Ret)
        DBG_ERR("free buf:%llx failed.\n", phyAddr);
    return s32Ret;
}

MI_S32 _MI_IVE_CreateInit(MI_IVE_HANDLE hHandle)
{
    MI_IVE_CreateData_t stCreateData = {.hHandle = hHandle};
    MI_S32              s32Ret;

    if (strcmp(IVE_VERSION_TEXT, MI_MVE_GetMveVersion()))
    {
        DBG_ERR("lib ver mismatch, lib version is %s, used mve header version is %s\n", MI_MVE_GetMveVersion(),
                IVE_VERSION_TEXT);
        return MI_IVE_ERR_FAILED;
    }

    s32Ret = MI_SYSCALL(0, IVE_CMD_CREATE, &stCreateData);
    if (s32Ret)
    {
        DBG_ERR("create failed, ret=%x\n", s32Ret);
        return s32Ret;
    }
    MI_IVE_DEBUG_InitUsrDbgInfo(hHandle, stCreateData.pDebugMemUsrVa);

    s32Ret = _MI_IVE_OpenPollFd(hHandle);
    if (s32Ret)
    {
        DBG_ERR("open poll fd failed, ret=%x\n", s32Ret);
        goto DESTROY;
    }

    g_stWrapperData.pstMveHandle[hHandle] = MI_MVE_Init();
    if (!g_stWrapperData.pstMveHandle[hHandle])
    {
        DBG_ERR("create MVE handle failed\n");
        if (_MI_IVE_ClosePollFd(hHandle))
            DBG_ERR("close poll fd failed\n");
        s32Ret = MI_IVE_ERR_FAILED;
        goto DESTROY;
    }
    CamOsAtomicSet(&g_stWrapperData.stHandleStatus[hHandle], 0);
    return MI_SUCCESS;

DESTROY:
    if (MI_SYSCALL(0, IVE_CMD_DESTROY, &hHandle))
        DBG_ERR("destroy failed\n");
    return s32Ret;
}

MI_IVE_HANDLE MI_IVE_Create_Handle(void)
{
    MI_IVE_HANDLE hHandle;
    MI_S32        s32Ret;

    pthread_mutex_lock(&g_stHandleMutex);
    for (hHandle = 0; hHandle < MI_IVE_HANDLE_MAX; hHandle++)
    {
        if (!g_stWrapperData.pstMveHandle[hHandle])
            break;
    }
    if (hHandle == MI_IVE_HANDLE_MAX)
    {
        DBG_ERR("no idle handle\n");
    }
    else
    {
        s32Ret = _MI_IVE_CreateInit(hHandle);
        if (s32Ret)
        {
            DBG_ERR("create init failed, ret=%x\n", s32Ret);
            hHandle = MI_IVE_HANDLE_MAX;
        }
    }
    pthread_mutex_unlock(&g_stHandleMutex);
    return hHandle;
}

MI_S32 MI_IVE_Create(MI_IVE_HANDLE hHandle)
{
    MI_S32 s32Ret = MI_IVE_ERR_INVALID_CHNID;

    pthread_mutex_lock(&g_stHandleMutex);
    if ((MI_U32)hHandle >= MI_IVE_HANDLE_MAX)
    {
        DBG_ERR("err handle=%d.\n", hHandle);
    }
    else if (g_stWrapperData.pstMveHandle[hHandle])
    {
        DBG_ERR("handle(%d) had beed created.\n", hHandle);
    }
    else
    {
        s32Ret = _MI_IVE_CreateInit(hHandle);
        if (s32Ret)
            DBG_ERR("create init failed, ret=%x\n", s32Ret);
    }
    pthread_mutex_unlock(&g_stHandleMutex);
    return s32Ret;
}

MI_S32 MI_IVE_Destroy(MI_IVE_HANDLE hHandle)
{
    MI_PHY *pphyMid;
    MI_S32  s32Ret;

    pthread_mutex_lock(&g_stHandleMutex);
    s32Ret = MI_IVE_CheckHandle(hHandle);
    if (s32Ret)
        goto EXIT;

    if (!g_stWrapperData.pstMveHandle[hHandle])
    {
        DBG_ERR("handle(%d) had not beed created.\n", hHandle);
        s32Ret = MI_IVE_ERR_INVALID_CHNID;
        goto EXIT;
    }
    if (MI_MVE_Uninit(g_stWrapperData.pstMveHandle[hHandle]))
    {
        DBG_ERR("destroy MVE handle failed\n");
        s32Ret = MI_IVE_ERR_FAILED;
        goto EXIT;
    }
    g_stWrapperData.pstMveHandle[hHandle] = NULL;

    s32Ret = _MI_IVE_ClosePollFd(hHandle);
    if (s32Ret)
    {
        DBG_ERR("close poll fd failed, ret=%x\n", s32Ret);
        goto EXIT;
    }

    pphyMid = &g_stWrapperData.u64BbglurMidPhy[hHandle];
    if (*pphyMid)
    {
        s32Ret = _MI_IVE_FreeMem(*pphyMid);
        if (s32Ret)
        {
            DBG_ERR("free %llx failed, ret=%x\n", *pphyMid, s32Ret);
            goto EXIT;
        }
        *pphyMid = 0;
    }
    *pphyMid                                 = 0;
    g_stWrapperData.u32BbglurMemSize[hHandle] = 0;
    MI_IVE_DEBUG_DeinitUsrDbgInfo(hHandle);

    s32Ret = MI_SYSCALL(0, IVE_CMD_DESTROY, &hHandle);
    if (s32Ret)
    {
        DBG_ERR("destroy failed, ret=%x\n", s32Ret);
        goto EXIT;
    }
    CamOsAtomicSet(&g_stWrapperData.stHandleStatus[hHandle], 0);

EXIT:
    pthread_mutex_unlock(&g_stHandleMutex);
    return s32Ret;
}

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_FilterCtrl_t *pstFltCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Fiilter_t stWrapper;
    MI_IVE_Image_t      stSrc = {0}, stDst = {0};
    MI_IVE_FilterCtrl_t stCtrl;
    MI_S32              s32Ret;

    ENTER(FILTER, pstSrc, MI_IVE_CheckFilter(hHandle, pstSrc, pstDst, pstFltCtrl));
    if (!MI_IVE_CheckHwFilter(pstSrc, pstDst, pstFltCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stFltCtrl, pstFltCtrl);
        FIRE(FILTER);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstFltCtrl;
        RUN(FILTER, u32HwSwitchSwTimes, MI_MVE_Filter, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(FILTER);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Csc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                  MI_IVE_CscCtrl_t *pstCscCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Csc_t  stWrapper;
    MI_IVE_Image_t   stSrc = {0}, stDst = {0};
    MI_IVE_CscCtrl_t stCtrl;
    MI_S32           s32Ret;

    ENTER(CSC, pstSrc, MI_IVE_CheckCSC(hHandle, pstSrc, pstDst, pstCscCtrl));
    if (!MI_IVE_CheckHwCSC(pstSrc, pstDst, pstCscCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stCscCtrl, pstCscCtrl);
        FIRE(CSC);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstCscCtrl;
        RUN(CSC, u32HwSwitchSwTimes, MI_MVE_CSC, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

EXIT:
    MI_IVE_API_EXIT(hHandle, MI_IVE_DEBUG_OP_CSC);
    /* SigmaStar's library hides every error of this operation */
    return MI_SUCCESS;
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_FilterAndCsc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_FilterAndCscCtrl_t *pstFltCscCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_FilterAndCsc_t  stWrapper;
    MI_IVE_Image_t            stSrc = {0}, stDst = {0};
    MI_IVE_FilterAndCscCtrl_t stCtrl;
    MI_S32                    s32Ret;

    ENTER(FILTER_AND_CSC, pstSrc, MI_IVE_CheckFilterAndCSC(hHandle, pstSrc, pstDst, pstFltCscCtrl));
    if (!MI_IVE_CheckHwFilterAndCSC(pstSrc, pstDst, pstFltCscCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stFltCscCtrl, pstFltCscCtrl);
        FIRE(FILTER_AND_CSC);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstFltCscCtrl;
        RUN(FILTER_AND_CSC, u32HwSwitchSwTimes, MI_MVE_FilterAndCSC, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(FILTER_AND_CSC);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                    MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstSobelCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Sobel_t  stWrapper;
    MI_IVE_Image_t     stSrc = {0}, stDstH = {0}, stDstV = {0};
    MI_IVE_SobelCtrl_t stCtrl;
    MI_S32             s32Ret;

    ENTER(SOBEL, pstSrc, MI_IVE_CheckSobel(hHandle, pstSrc, pstDstH, pstDstV, pstSobelCtrl));
    if (!MI_IVE_CheckHwSobel(pstSrc, pstDstH, pstDstV, pstSobelCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDstH, pstDstH);
        SET(stDstV, pstDstV);
        SET(stSobelCtrl, pstSobelCtrl);
        FIRE(SOBEL);
        if (!s32Ret)
        {
            if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_VER)
                MI_IVE_FlushSetOutput(pstDstV, NULL, NULL, 1);
            else if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_HOR)
                MI_IVE_FlushSetOutput(pstDstH, NULL, NULL, 1);
            else
                MI_IVE_FlushSetOutput(pstDstH, pstDstV, NULL, 1);
        }
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        if (pstSobelCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER)
            MI_IVE_AssginMveImage(&stDstH, pstDstH);
        if (pstSobelCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR)
            MI_IVE_AssginMveImage(&stDstV, pstDstV);
        stCtrl = *pstSobelCtrl;
        RUN(SOBEL, u32HwSwitchSwTimes, MI_MVE_Sobel, &stSrc, &stDstH, &stDstV, &stCtrl);
        if (!s32Ret)
        {
            if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_VER)
                MI_IVE_FlushSetOutput(pstDstV, NULL, NULL, 0);
            else if (pstSobelCtrl->eOutCtrl == E_MI_IVE_SOBEL_OUT_CTRL_HOR)
                MI_IVE_FlushSetOutput(pstDstH, NULL, NULL, 0);
            else
                MI_IVE_FlushSetOutput(pstDstH, pstDstV, NULL, 0);
        }
    }

    LEAVE(SOBEL);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                        MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstMagAndAngCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_MagAndAng_t  stWrapper;
    MI_IVE_Image_t         stSrc = {0}, stDstMag = {0}, stDstAng = {0};
    MI_IVE_MagAndAngCtrl_t stCtrl;
    MI_S32                 s32Ret;

    ENTER(MAG_AND_ANG, pstSrc, MI_IVE_CheckMagAndAng(hHandle, pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl));
    if (!MI_IVE_CheckHwMagAndAng(pstSrc, pstDstMag, pstDstAng, pstMagAndAngCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDstMag, pstDstMag);
        SET(stDstAng, pstDstAng);
        SET(stMagAndAngCtrl, pstMagAndAngCtrl);
        FIRE(MAG_AND_ANG);
        if (!s32Ret)
        {
            if (pstMagAndAngCtrl->eOutCtrl != E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
                pstDstAng = NULL;
            MI_IVE_FlushSetOutput(pstDstMag, pstDstAng, NULL, 1);
        }
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDstMag, pstDstMag);
        if (pstMagAndAngCtrl->eOutCtrl == E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
            MI_IVE_AssginMveImage(&stDstAng, pstDstAng);
        stCtrl = *pstMagAndAngCtrl;
        RUN(MAG_AND_ANG, u32HwSwitchSwTimes, MI_MVE_MagAndAng, &stSrc, &stDstMag, &stDstAng, &stCtrl);
        if (!s32Ret)
        {
            if (pstMagAndAngCtrl->eOutCtrl != E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
                pstDstAng = NULL;
            MI_IVE_FlushSetOutput(pstDstMag, pstDstAng, NULL, 0);
        }
    }

    LEAVE(MAG_AND_ANG);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_DilateCtrl_t *pstDilateCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Dilate_t  stWrapper;
    MI_IVE_Image_t      stSrc = {0}, stDst = {0};
    MI_IVE_DilateCtrl_t stCtrl;
    MI_S32              s32Ret;

    ENTER(DILATE, pstSrc, MI_IVE_CheckDilate(hHandle, pstSrc, pstDst, pstDilateCtrl));
    if (!MI_IVE_CheckHwDilate(pstSrc, pstDst, pstDilateCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stDilateCtrl, pstDilateCtrl);
        FIRE(DILATE);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstDilateCtrl;
        RUN(DILATE, u32HwSwitchSwTimes, MI_MVE_Dilate, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(DILATE);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_ErodeCtrl_t *pstErodeCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Erode_t  stWrapper;
    MI_IVE_Image_t     stSrc = {0}, stDst = {0};
    MI_IVE_ErodeCtrl_t stCtrl;
    MI_S32             s32Ret;

    ENTER(ERODE, pstSrc, MI_IVE_CheckErode(hHandle, pstSrc, pstDst, pstErodeCtrl));
    if (!MI_IVE_CheckHwErode(pstSrc, pstDst, pstErodeCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stErodeCtrl, pstErodeCtrl);
        FIRE(ERODE);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstErodeCtrl;
        RUN(ERODE, u32HwSwitchSwTimes, MI_MVE_Erode, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(ERODE);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_ThreshCtrl_t *pstThrCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Thresh_t  stWrapper;
    MI_IVE_Image_t      stSrc = {0}, stDst = {0};
    MI_IVE_ThreshCtrl_t stCtrl;
    MI_S32              s32Ret;

    ENTER(THRESH, pstSrc, MI_IVE_CheckThresh(hHandle, pstSrc, pstDst, pstThrCtrl));
    if (!MI_IVE_CheckHwThresh(pstSrc, pstDst, pstThrCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stThrCtrl, pstThrCtrl);
        FIRE(THRESH);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstThrCtrl;
        RUN(THRESH, u32HwSwitchSwTimes, MI_MVE_Thresh, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(THRESH);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_And_t stWrapper;
    MI_IVE_Image_t  stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_S32          s32Ret;

    ENTER(AND, pstSrc1, MI_IVE_CheckAnd(hHandle, pstSrc1, pstSrc2, pstDst));
    if (!MI_IVE_CheckHwAnd(pstSrc1, pstSrc2, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        FIRE(AND);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        RUN(AND, u32HwSwitchSwTimes, MI_MVE_And, &stSrc1, &stSrc2, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(AND);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstSubCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Sub_t  stWrapper;
    MI_IVE_Image_t   stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_IVE_SubCtrl_t stCtrl;
    MI_S32           s32Ret;

    ENTER(SUB, pstSrc1, MI_IVE_CheckSub(hHandle, pstSrc1, pstSrc2, pstDst, pstSubCtrl));
    if (!MI_IVE_CheckHwSub(pstSrc1, pstSrc2, pstDst, pstSubCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        SET(stSubCtrl, pstSubCtrl);
        FIRE(SUB);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstSubCtrl;
        RUN(SUB, u32HwSwitchSwTimes, MI_MVE_Sub, &stSrc1, &stSrc2, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(SUB);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                 MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_Or_t stWrapper;
    MI_IVE_Image_t stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_S32         s32Ret;

    ENTER(OR, pstSrc1, MI_IVE_CheckOr(hHandle, pstSrc1, pstSrc2, pstDst));
    if (!MI_IVE_CheckHwOr(pstSrc1, pstSrc2, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        FIRE(OR);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        RUN(OR, u32HwSwitchSwTimes, MI_MVE_Or, &stSrc1, &stSrc2, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(OR);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                    MI_IVE_IntegCtrl_t *pstIntegCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Integ_t  stWrapper;
    MI_IVE_Image_t     stSrc = {0}, stDst = {0};
    MI_IVE_IntegCtrl_t stCtrl;
    MI_S32             s32Ret;

    ENTER(INTEGRAL, pstSrc, MI_IVE_CheckInteg(hHandle, pstSrc, pstDst, pstIntegCtrl));
    if (!MI_IVE_CheckHwInteg(pstSrc, pstDst, pstIntegCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stIntegCtrl, pstIntegCtrl);
        FIRE(INTEGRAL);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstIntegCtrl;
        RUN(INTEGRAL, u32HwSwitchSwTimes, MI_MVE_Integ, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(INTEGRAL);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_Hist_t stWrapper;
    MI_IVE_Image_t   stSrc = {0};
    MI_IVE_MemInfo_t stDst;
    MI_S32           s32Ret;

    ENTER(HISTOGRAM, pstSrc, MI_IVE_CheckHist(hHandle, pstSrc, pstDst));
    if (!MI_IVE_CheckHwHist(pstSrc, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        FIRE(HISTOGRAM);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveBuffer(&stDst, pstDst);
        RUN(HISTOGRAM, u32HwSwitchSwTimes, MI_MVE_Hist, &stSrc, &stDst);
    }

    LEAVE(HISTOGRAM);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshS16Ctrl_t *pstThrS16Ctrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_ThreshS16_t  stWrapper;
    MI_IVE_Image_t         stSrc = {0}, stDst = {0};
    MI_IVE_ThreshS16Ctrl_t stCtrl;
    MI_S32                 s32Ret;

    ENTER(THRESH_S16, pstSrc, MI_IVE_CheckThreshS16(hHandle, pstSrc, pstDst, pstThrS16Ctrl));
    if (!MI_IVE_CheckHwThreshS16(pstSrc, pstDst, pstThrS16Ctrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stThrS16Ctrl, pstThrS16Ctrl);
        FIRE(THRESH_S16);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstThrS16Ctrl;
        RUN(THRESH_S16, u32HwSwitchSwTimes, MI_MVE_Thresh_S16, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(THRESH_S16);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                        MI_IVE_ThreshU16Ctrl_t *pstThrU16Ctrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_ThreshU16_t  stWrapper;
    MI_IVE_Image_t         stSrc = {0}, stDst = {0};
    MI_IVE_ThreshU16Ctrl_t stCtrl;
    MI_S32                 s32Ret;

    ENTER(THRESH_U16, pstSrc, MI_IVE_CheckThreshU16(hHandle, pstSrc, pstDst, pstThrU16Ctrl));
    if (!MI_IVE_CheckHwThreshU16(pstSrc, pstDst, pstThrU16Ctrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stThrU16Ctrl, pstThrU16Ctrl);
        FIRE(THRESH_U16);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstThrU16Ctrl;
        RUN(THRESH_U16, u32HwSwitchSwTimes, MI_MVE_Thresh_U16, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(THRESH_U16);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_16BitTo8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_16bitTo8BitCtrl_t *pst16BitTo8BitCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_16BitTo8Bit_t  stWrapper;
    MI_IVE_Image_t           stSrc = {0}, stDst = {0};
    MI_IVE_16bitTo8BitCtrl_t stCtrl;
    MI_S32                   s32Ret;

    ENTER(16BIT_TO_8BIT, pstSrc, MI_IVE_Check16To8Bit(hHandle, pstSrc, pstDst, pst16BitTo8BitCtrl));
    if (!MI_IVE_CheckHw16To8Bit(pstSrc, pstDst, pst16BitTo8BitCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(st16BitTo8BitCtrl, pst16BitTo8BitCtrl);
        FIRE(16BIT_TO_8BIT);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pst16BitTo8BitCtrl;
        RUN(16BIT_TO_8BIT, u32HwSwitchSwTimes, MI_MVE_16BitTo8Bit, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(16BIT_TO_8BIT);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_OrdStatFilter_t *pstOrdStatFltCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_OrdStatFilter_t stWrapper;
    MI_IVE_Image_t            stSrc = {0}, stDst = {0};
    MI_IVE_OrdStatFilter_t    stCtrl;
    MI_S32                    s32Ret;

    ENTER(ORD_STA_FILTER, pstSrc, MI_IVE_CheckOrdStatFilter(hHandle, pstSrc, pstDst, pstOrdStatFltCtrl));
    if (!MI_IVE_CheckHwOrdStatFilter(pstSrc, pstDst, pstOrdStatFltCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stOrdStatFltCtrl, pstOrdStatFltCtrl);
        FIRE(ORD_STA_FILTER);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstOrdStatFltCtrl;
        RUN(ORD_STA_FILTER, u32HwSwitchSwTimes, MI_MVE_OrdStatFilter, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(ORD_STA_FILTER);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_Map_t stWrapper;
    MI_IVE_Image_t  stSrc = {0}, stDst = {0};
    MI_U8           au8Map[MI_IVE_MAP_NUM];
    MI_S32          s32Ret;

    ENTER(MAP, pstSrc, MI_IVE_CheckMap(hHandle, pstSrc, pstMap, pstDst));
    if (!MI_IVE_CheckHwMap(pstSrc, pstMap, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stMap, pstMap);
        SET(stDst, pstDst);
        FIRE(MAP);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        CamOsMemcpy(au8Map, pstMap->pu8VirAddr, sizeof(au8Map));
        RUN(MAP, u32HwSwitchSwTimes, MI_MVE_Map, &stSrc, au8Map, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(MAP);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_EqualizeHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MI_IVE_EqualizeHistCtrl_t *pstEqualizeHistCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t            stSrc = {0}, stDst = {0};
    MI_IVE_EqualizeHistCtrl_t stCtrl;
    MI_S32                    s32Ret;

    ENTER(EQUALIZE_HIST, pstSrc, MI_IVE_CheckEqualizeHist(hHandle, pstSrc, pstDst, pstEqualizeHistCtrl));

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    MI_IVE_AssginMveImage(&stDst, pstDst);
    MI_IVE_AssginMveBuffer(&stCtrl.stMem, &pstEqualizeHistCtrl->stMem);
    RUN(EQUALIZE_HIST, u32SwCallTimes, MI_MVE_EqualizeHist, &stSrc, &stDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);

    LEAVE(EQUALIZE_HIST);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstAddCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Add_t  stWrapper;
    MI_IVE_Image_t   stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_IVE_AddCtrl_t stCtrl;
    MI_S32           s32Ret;

    ENTER(ADD, pstSrc1, MI_IVE_CheckAdd(hHandle, pstSrc1, pstSrc2, pstDst, pstAddCtrl));
    if (!MI_IVE_CheckHwAdd(pstSrc1, pstSrc2, pstDst, pstAddCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        SET(stAddCtrl, pstAddCtrl);
        FIRE(ADD);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstAddCtrl;
        RUN(ADD, u32HwSwitchSwTimes, MI_MVE_Add, &stSrc1, &stSrc2, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(ADD);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_Xor_t stWrapper;
    MI_IVE_Image_t  stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_S32          s32Ret;

    ENTER(XOR, pstSrc1, MI_IVE_CheckXor(hHandle, pstSrc1, pstSrc2, pstDst));
    if (!MI_IVE_CheckHwXor(pstSrc1, pstSrc2, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        FIRE(XOR);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        RUN(XOR, u32HwSwitchSwTimes, MI_MVE_Xor, &stSrc1, &stSrc2, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(XOR);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstMemInfo_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_Ncc_t stWrapper;
    MI_IVE_Image_t  stSrc1 = {0}, stSrc2 = {0};
    MI_S32          s32Ret;

    ENTER(NCC, pstSrc1, MI_IVE_CheckNcc(hHandle, pstSrc1, pstSrc2, pstDst));
    if (!MI_IVE_CheckHwNcc(pstSrc1, pstSrc2, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        FIRE(NCC);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        RUN(NCC, u32HwSwitchSwTimes, MI_MVE_NCC, &stSrc1, &stSrc2, (MI_IVE_NccDstMem_t *)pstDst->pu8VirAddr);
    }

EXIT:
    CamOsAtomicCompareAndSwap(&g_stWrapperData.stHandleStatus[hHandle], 1, 0);
    return s32Ret;
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrcDst, bUseHw)
MI_S32 MI_IVE_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_DstMemInfo_t *pstBlob,
                  MI_IVE_CclCtrl_t *pstCclCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t   stSrcDst = {0};
    MI_IVE_CclCtrl_t stCtrl = {0};
    MI_S32           s32Ret;

    ENTER(CCL, pstSrcDst, MI_IVE_CheckCcl(hHandle, pstSrcDst, pstBlob, pstCclCtrl));

    MI_IVE_AssginMveImage(&stSrcDst, pstSrcDst);
    /* As in SigmaStar's library eCclMode does not reach the function */
    stCtrl.u16InitAreaThr = pstCclCtrl->u16InitAreaThr;
    stCtrl.u16Step        = pstCclCtrl->u16Step;
    RUN(CCL, u32SwCallTimes, MI_MVE_CCL, &stSrcDst, (MI_IVE_CcBlob_t *)pstBlob->pu8VirAddr, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstSrcDst, NULL, NULL, 0);

    LEAVE(CCL);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg,
                  MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t   stSrc = {0}, stFg = {0}, stBg = {0};
    MI_IVE_MemInfo_t stModel;
    MI_IVE_GmmCtrl_t stCtrl;
    MI_S32           s32Ret;

    ENTER(GMM, pstSrc, MI_IVE_CheckGmm(hHandle, pstSrc, pstFg, pstBg, pstModel, pstGmmCtrl));

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    MI_IVE_AssginMveImage(&stFg, pstFg);
    MI_IVE_AssginMveImage(&stBg, pstBg);
    MI_IVE_AssginMveBuffer(&stModel, pstModel);
    stCtrl = *pstGmmCtrl;
    RUN(GMM, u32SwCallTimes, MI_MVE_GMM, &stSrc, &stFg, &stBg, &stModel, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstFg, pstBg, NULL, 0);

    LEAVE(GMM);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_CannyHysEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                           MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                           MI_BOOL bInstant)
{
    MI_IVE_Image_t            stSrc = {0}, stEdge = {0};
    MI_IVE_MemInfo_t          stStack;
    MI_IVE_CannyHysEdgeCtrl_t stCtrl;
    MI_S32                    s32Ret;

    ENTER(CANNY_HYS_EDGE, pstSrc, MI_IVE_CheckCannyHysEdge(hHandle, pstSrc, pstEdge, pstStack, pstCannyHysEdgeCtrl));

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    MI_IVE_AssginMveImage(&stEdge, pstEdge);
    MI_IVE_AssginMveBuffer(&stStack, pstStack);
    stCtrl = *pstCannyHysEdgeCtrl;
    RUN(CANNY_HYS_EDGE, u32SwCallTimes, MI_MVE_CannyHysEdge, &stSrc, &stEdge, &stStack, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstEdge, NULL, NULL, 0);

    LEAVE(CANNY_HYS_EDGE);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstEdge, bUseHw)
MI_S32 MI_IVE_CannyEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack, MI_BOOL bInstant)
{
    MI_IVE_Image_t   stEdge = {0};
    MI_IVE_MemInfo_t stStack;
    MI_S32           s32Ret;

    ENTER(CANNY_EDGE, pstEdge, MI_IVE_CheckCannyEdge(hHandle, pstEdge, pstStack));

    MI_IVE_AssginMveImage(&stEdge, pstEdge);
    MI_IVE_AssginMveBuffer(&stStack, pstStack);
    RUN(CANNY_EDGE, u32SwCallTimes, MI_MVE_CannyEdge, &stEdge, &stStack);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstEdge, NULL, NULL, 0);

    LEAVE(CANNY_EDGE);
}
#undef FLUSH

#define FLUSH(bUseHw)                                          \
    do                                                         \
    {                                                          \
        MI_IVE_FlushInput(pstSrc1, bUseHw);                    \
        if (pstLbpCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2) \
            MI_IVE_FlushInput(pstSrc2, bUseHw);                \
    } while (0)
MI_S32 MI_IVE_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstLbpCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Lbp_t   stWrapper;
    MI_IVE_Image_t    stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_IVE_LbpCtrrl_t stCtrl;
    MI_S32            s32Ret;

    ENTER(LBP, pstSrc1, MI_IVE_CheckLbp(hHandle, pstSrc1, pstSrc2, pstDst, pstLbpCtrl));
    if (!MI_IVE_CheckHwLbp(pstSrc1, pstSrc2, pstDst, pstLbpCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        SET(stLbpCtrl, pstLbpCtrl);
        FIRE(LBP);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        if (pstLbpCtrl->chMode == E_MI_IVE_LBP_CHAL_MODE_U8C2)
            MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        stCtrl = *pstLbpCtrl;
        RUN(LBP, u32HwSwitchSwTimes, MI_MVE_LBP, &stSrc1, &stSrc2, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(LBP);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_NormGrad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                       MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV, MI_IVE_NormGradCtrl_t *pstNormGradCtrl,
                       MI_BOOL bInstant)
{
    MI_IVE_Image_t        stSrc = {0}, stDstH = {0}, stDstV = {0}, stDstHV = {0};
    MI_IVE_NormGradCtrl_t stCtrl;
    MI_S32                s32Ret;

    ENTER(NORMGRAD, pstSrc, MI_IVE_CheckNormGrad(hHandle, pstSrc, pstDstH, pstDstV, pstDstHV, pstNormGradCtrl));

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    if (pstNormGradCtrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
        MI_IVE_AssginMveImage(&stDstH, pstDstH);
    if (pstNormGradCtrl->eOutCtrl != E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
        MI_IVE_AssginMveImage(&stDstV, pstDstV);
    if (pstNormGradCtrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_COMBINE)
        MI_IVE_AssginMveImage(&stDstHV, pstDstHV);
    stCtrl = *pstNormGradCtrl;
    RUN(NORMGRAD, u32SwCallTimes, MI_MVE_NormGrad, &stSrc, &stDstH, &stDstV, &stDstHV, &stCtrl);
    if (!s32Ret)
    {
        if (pstNormGradCtrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR)
            MI_IVE_FlushSetOutput(pstDstH, NULL, NULL, 0);
        else if (pstNormGradCtrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_VER)
            MI_IVE_FlushSetOutput(pstDstV, NULL, NULL, 0);
        else if (pstNormGradCtrl->eOutCtrl == E_MI_IVE_NORM_GRAD_OUT_CTRL_HOR_AND_VER)
            MI_IVE_FlushSetOutput(pstDstH, pstDstV, NULL, 0);
        else
            MI_IVE_FlushSetOutput(pstDstH, pstDstV, pstDstHV, 0);
    }

    LEAVE(NORMGRAD);
}
#undef FLUSH

#define FLUSH(bUseHw)                         \
    do                                        \
    {                                         \
        MI_IVE_FlushInput(pstSrcPre, bUseHw); \
        MI_IVE_FlushInput(pstSrcCur, bUseHw); \
    } while (0)
MI_S32 MI_IVE_LkOpticalFlow(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                            MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                            MI_IVE_LkOpticalFlowCtrl_t *pstLkOptiFlowCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t             stSrcPre = {0}, stSrcCur = {0};
    MI_IVE_MemInfo_t           stPoint;
    MI_IVE_MemInfo_t           stMv;
    MI_IVE_LkOpticalFlowCtrl_t stCtrl;
    MI_S32                     s32Ret;

    ENTER(LK_OPTICAL_FLOW, pstSrcPre, MI_IVE_CheckLkOpticalFlow(hHandle, pstSrcPre, pstSrcCur, pstPoint, pstMv,
          pstLkOptiFlowCtrl));

    MI_IVE_AssginMveImage(&stSrcPre, pstSrcPre);
    MI_IVE_AssginMveImage(&stSrcCur, pstSrcCur);
    MI_IVE_AssginMveBuffer(&stPoint, pstPoint);
    MI_IVE_AssginMveBuffer(&stMv, pstMv);
    stCtrl = *pstLkOptiFlowCtrl;
    RUN(LK_OPTICAL_FLOW, u32SwCallTimes, MI_MVE_LKOpticalFlow, &stSrcPre, &stSrcCur, &stPoint, &stMv, &stCtrl);

    LEAVE(LK_OPTICAL_FLOW);
}
#undef FLUSH

#define SAD_WITHOUT_THRESH(ctrl) \
    ((ctrl)->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD || (ctrl)->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                  MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstSadCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Sad_t  stWrapper;
    MI_IVE_Image_t   stSrc1 = {0}, stSrc2 = {0}, stSad = {0}, stThr = {0};
    MI_IVE_SadCtrl_t stCtrl;
    MI_S32           s32Ret;

    ENTER(SAD, pstSrc1, MI_IVE_CheckSad(hHandle, pstSrc1, pstSrc2, pstSad, pstThr, pstSadCtrl));
    if (!MI_IVE_CheckHwSad(pstSrc1, pstSrc2, pstSad, pstThr, pstSadCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stSad, pstSad);
        SET(stThr, pstThr);
        SET(stSadCtrl, pstSadCtrl);
        FIRE(SAD);
        if (!s32Ret)
        {
            if (pstSadCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
                MI_IVE_FlushSetOutput(pstThr, NULL, NULL, 1);
            else if (SAD_WITHOUT_THRESH(pstSadCtrl))
                MI_IVE_FlushSetOutput(pstSad, NULL, NULL, 1);
            else
                MI_IVE_FlushSetOutput(pstSad, pstThr, NULL, 1);
        }
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        if (pstSadCtrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_THRESH)
            MI_IVE_AssginMveImage(&stSad, pstSad);
        if (!SAD_WITHOUT_THRESH(pstSadCtrl))
            MI_IVE_AssginMveImage(&stThr, pstThr);
        stCtrl = *pstSadCtrl;
        RUN(SAD, u32HwSwitchSwTimes, MI_MVE_SAD, &stSrc1, &stSrc2, &stSad, &stThr, &stCtrl);
        if (!s32Ret)
        {
            if (pstSadCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
                MI_IVE_FlushSetOutput(pstThr, NULL, NULL, 0);
            else if (SAD_WITHOUT_THRESH(pstSadCtrl))
                MI_IVE_FlushSetOutput(pstSad, NULL, NULL, 0);
            else
                MI_IVE_FlushSetOutput(pstSad, pstThr, NULL, 0);
        }
    }

    LEAVE(SAD);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                     MVE_IVE_ResizeCtrl_t *pstResizeCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t       stSrc = {0}, stDst = {0};
    MVE_IVE_ResizeCtrl_t stCtrl = {0};
    MI_S32               s32Ret;

    ENTER(RESIZE, pstSrc, MI_IVE_CheckResize(hHandle, pstSrc, pstDst, pstResizeCtrl));

    MI_IVE_AssginMveImage(&stSrc, pstSrc);
    MI_IVE_AssginMveImage(&stDst, pstDst);
    /* As in SigmaStar's library eResizeMethod does not reach the function */
    stCtrl.eMode = pstResizeCtrl->eMode;
    RUN(RESIZE, u32SwCallTimes, MI_MVE_Resize, &stSrc, &stDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);

    LEAVE(RESIZE);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                      MVE_IVE_BernsenCtrl_t *pstBernsenCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Bernsen_t   stWrapper;
    MI_IVE_Image_t        stSrc = {0}, stDst = {0};
    MVE_IVE_BernsenCtrl_t stCtrl;
    MI_S32                s32Ret;

    ENTER(BERNSEN, pstSrc, MI_IVE_CheckBernsen(hHandle, pstSrc, pstDst, pstBernsenCtrl));
    if (!MI_IVE_CheckHwBernsen(pstSrc, pstDst, pstBernsenCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDst, pstDst);
        SET(stBernsenCtrl, pstBernsenCtrl);
        FIRE(BERNSEN);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstBernsenCtrl;
        RUN(BERNSEN, u32HwSwitchSwTimes, MI_MVE_Bernsen, &stSrc, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(BERNSEN);
}
#undef FLUSH

#define FLUSH(bUseHw)                        \
    do                                       \
    {                                        \
        MI_IVE_FlushInput(pstSrc, bUseHw);   \
        MI_IVE_FlushInput(pstInteg, bUseHw); \
    } while (0)
MI_S32 MI_IVE_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg,
                        MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstAdpThrCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_AdpThresh_t   stWrapper;
    MI_IVE_Image_t          stSrc = {0}, stInteg = {0}, stDst = {0};
    MVE_IVE_AdpThreshCtrl_t stCtrl;
    MI_S32                  s32Ret;

    ENTER(ADP_THRESH, pstSrc, MI_IVE_CheckAdpThresh(hHandle, pstSrc, pstInteg, pstDst, pstAdpThrCtrl));
    if (!MI_IVE_CheckHwAdpThresh(pstSrc, pstInteg, pstDst, pstAdpThrCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stInteg, pstInteg);
        SET(stDst, pstDst);
        SET(stAdpThrCtrl, pstAdpThrCtrl);
        FIRE(ADP_THRESH);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        MI_IVE_AssginMveImage(&stInteg, pstInteg);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        stCtrl = *pstAdpThrCtrl;
        RUN(ADP_THRESH, u32HwSwitchSwTimes, MI_MVE_AdpThresh, &stSrc, &stInteg, &stDst, &stCtrl);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(ADP_THRESH);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrcDst, bUseHw)
MI_S32 MI_IVE_LineFilterHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t              stSrcDst = {0};
    MVE_IVE_LineFilterHorCtrl_t stCtrl;
    MI_S32                      s32Ret;

    ENTER(LINE_FILTER_HOR, pstSrcDst, MI_IVE_CheckLineFilterHor(hHandle, pstSrcDst, pstLineFilterHorCtrl));

    MI_IVE_AssginMveImage(&stSrcDst, pstSrcDst);
    stCtrl = *pstLineFilterHorCtrl;
    RUN(LINE_FILTER_HOR, u32SwCallTimes, MI_MVE_LineFilterHor, &stSrcDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstSrcDst, NULL, NULL, 0);

    LEAVE(LINE_FILTER_HOR);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrcDst, bUseHw)
MI_S32 MI_IVE_LineFilterVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t              stSrcDst = {0};
    MVE_IVE_LineFilterVerCtrl_t stCtrl;
    MI_S32                      s32Ret;

    ENTER(LINE_FILTER_VER, pstSrcDst, MI_IVE_CheckLineFilterVer(hHandle, pstSrcDst, pstLineFilterVerCtrl));

    MI_IVE_AssginMveImage(&stSrcDst, pstSrcDst);
    stCtrl = *pstLineFilterVerCtrl;
    RUN(LINE_FILTER_VER, u32SwCallTimes, MI_MVE_LineFilterVer, &stSrcDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstSrcDst, NULL, NULL, 0);

    LEAVE(LINE_FILTER_VER);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrcDst, bUseHw)
MI_S32 MI_IVE_NoiseRemoveHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveHorCtrl_t *pstNoiseRemoveHorCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t               stSrcDst = {0};
    MVE_IVE_NoiseRemoveHorCtrl_t stCtrl;
    MI_S32                       s32Ret;

    ENTER(NOISE_REMOVE_HOR, pstSrcDst, MI_IVE_CheckNoiseRemoveHor(hHandle, pstSrcDst, pstNoiseRemoveHorCtrl));

    MI_IVE_AssginMveImage(&stSrcDst, pstSrcDst);
    stCtrl = *pstNoiseRemoveHorCtrl;
    RUN(NOISE_REMOVE_HOR, u32SwCallTimes, MI_MVE_NoiseRemoveHor, &stSrcDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstSrcDst, NULL, NULL, 0);

    LEAVE(NOISE_REMOVE_HOR);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrcDst, bUseHw)
MI_S32 MI_IVE_NoiseRemoveVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                             MVE_IVE_NoiseRemoveVerCtrl_t *pstNoiseRemoveVerCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t               stSrcDst = {0};
    MVE_IVE_NoiseRemoveVerCtrl_t stCtrl;
    MI_S32                       s32Ret;

    ENTER(NOISE_REMOVE_VER, pstSrcDst, MI_IVE_CheckNoiseRemoveVer(hHandle, pstSrcDst, pstNoiseRemoveVerCtrl));

    MI_IVE_AssginMveImage(&stSrcDst, pstSrcDst);
    stCtrl = *pstNoiseRemoveVerCtrl;
    RUN(NOISE_REMOVE_VER, u32SwCallTimes, MI_MVE_NoiseRemoveVer, &stSrcDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstSrcDst, NULL, NULL, 0);

    LEAVE(NOISE_REMOVE_VER);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc0, bUseHw); \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Acc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                  MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstAccCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t    stSrc0 = {0}, stSrc1 = {0}, stDst = {0};
    MVE_IVE_AccCtrl_t stCtrl;
    MI_S32            s32Ret;

    ENTER(ACC, pstSrc0, MI_IVE_CheckAcc(hHandle, pstSrc0, pstSrc1, pstDst, pstAccCtrl));

    MI_IVE_AssginMveImage(&stSrc0, pstSrc0);
    MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
    MI_IVE_AssginMveImage(&stDst, pstDst);
    stCtrl = *pstAccCtrl;
    RUN(ACC, u32SwCallTimes, MI_MVE_Acc, &stSrc0, &stSrc1, &stDst, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);

    LEAVE(ACC);
}
#undef FLUSH

#define FLUSH(bUseHw) MI_IVE_FlushInput(pstSrc, bUseHw)
MI_S32 MI_IVE_BAT(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH,
                  MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_Bat_t   stWrapper;
    MI_IVE_Image_t    stSrc = {0};
    MI_IVE_MemInfo_t  stDstH = {0};
    MI_IVE_MemInfo_t  stDstV = {0};
    MVE_IVE_BatCtrl_t stCtrl;
    MI_S32            s32Ret;

    ENTER(BAT, pstSrc, MI_IVE_CheckBat(hHandle, pstSrc, pstDstH, pstDstV, pstCtrl));
    if (!MI_IVE_CheckHwBat(pstSrc, pstDstH, pstDstV, pstCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc, pstSrc);
        SET(stDstH, pstDstH);
        SET(stDstV, pstDstV);
        SET(stCtrl, pstCtrl);
        FIRE(BAT);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc, pstSrc);
        if (pstCtrl->enMode != E_MI_IVE_BAT_OUT_CTRL_VER)
            MI_IVE_AssginMveBuffer(&stDstH, pstDstH);
        if (pstCtrl->enMode != E_MI_IVE_BAT_OUT_CTRL_HOR)
            MI_IVE_AssginMveBuffer(&stDstV, pstDstV);
        stCtrl = *pstCtrl;
        RUN(BAT, u32HwSwitchSwTimes, MI_MVE_BAT, &stSrc, &stDstH, &stDstV, &stCtrl);
    }

    LEAVE(BAT);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
        MI_IVE_FlushInput(pstSrc3, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Matrix_Transform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                               MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2,
                               MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstMatrTranfCtrl, MI_BOOL bInstant)
{
    MI_IVE_Wp_MatrixTransform_t stWrapper;
    MI_IVE_Image_t              stSrc1 = {0}, stSrc2 = {0}, stSrc3 = {0}, stDst1 = {0}, stDst2 = {0}, stDst3 = {0};
    MI_IVE_MatrTranfCtrl_t      stCtrl;
    MI_S32                      s32Ret;

    ENTER(MATRIX_TRANSFORM, pstSrc1, MI_IVE_CheckMatrixTransform(hHandle, pstSrc1, pstSrc2, pstSrc3, pstDst1, pstDst2,
          pstDst3, pstMatrTranfCtrl));
    if (!MI_IVE_CheckHwMatrixTransform(pstSrc1, pstSrc2, pstSrc3, pstDst1, pstDst2, pstDst3, pstMatrTranfCtrl))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stSrc3, pstSrc3);
        SET(stDst1, pstDst1);
        SET(stDst2, pstDst2);
        SET(stDst3, pstDst3);
        SET(stMatrTranfCtrl, pstMatrTranfCtrl);
        FIRE(MATRIX_TRANSFORM);
        if (!s32Ret)
        {
            if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1)
                MI_IVE_FlushSetOutput(pstDst1, NULL, NULL, 1);
            else if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C2)
                MI_IVE_FlushSetOutput(pstDst1, pstDst2, NULL, 1);
            else if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3)
                MI_IVE_FlushSetOutput(pstDst1, pstDst2, pstDst3, 1);
        }
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stSrc3, pstSrc3);
        MI_IVE_AssginMveImage(&stDst1, pstDst1);
        MI_IVE_AssginMveImage(&stDst2, pstDst2);
        MI_IVE_AssginMveImage(&stDst3, pstDst3);
        stCtrl = *pstMatrTranfCtrl;
        RUN(MATRIX_TRANSFORM, u32HwSwitchSwTimes, MI_MVE_Matrix_Transform, &stSrc1, &stSrc2, &stSrc3, &stDst1, &stDst2,
            &stDst3, &stCtrl);
        if (!s32Ret)
        {
            if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C1)
                MI_IVE_FlushSetOutput(pstDst1, NULL, NULL, 0);
            else if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C2)
                MI_IVE_FlushSetOutput(pstDst1, pstDst2, NULL, 0);
            else if (pstMatrTranfCtrl->enMode == E_MI_IVE_MATRIX_TRANSFORM_TYPE_C3)
                MI_IVE_FlushSetOutput(pstDst1, pstDst2, pstDst3, 0);
        }
    }

    LEAVE(MATRIX_TRANSFORM);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Image_Dot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                        MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_ImageDot_t stWrapper;
    MI_IVE_Image_t       stSrc1 = {0}, stSrc2 = {0}, stDst = {0};
    MI_S32               s32Ret;

    ENTER(IMAGE_DOT, pstSrc1, MI_IVE_CheckImageDot(hHandle, pstSrc1, pstSrc2, pstDst));
    if (!MI_IVE_CheckHwImageDot(pstSrc1, pstSrc2, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stDst, pstDst);
        FIRE(IMAGE_DOT);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        RUN(IMAGE_DOT, u32HwSwitchSwTimes, MI_MVE_Image_Dot, &stSrc1, &stSrc2, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(IMAGE_DOT);
}
#undef FLUSH

#define FLUSH(bUseHw)                        \
    do                                       \
    {                                        \
        MI_IVE_FlushInput(pstSrc1, bUseHw);  \
        MI_IVE_FlushInput(pstSrc2, bUseHw);  \
        MI_IVE_FlushInput(pstAlpha, bUseHw); \
    } while (0)
MI_S32 MI_IVE_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                            MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_BOOL bInstant)
{
    MI_IVE_Wp_AlphaBlending_t stWrapper;
    MI_IVE_Image_t            stSrc1 = {0}, stSrc2 = {0}, stAlpha = {0}, stDst = {0};
    MI_S32                    s32Ret;

    ENTER(ALPHA_BLENDING, pstSrc1, MI_IVE_CheckAlphaBlending(hHandle, pstSrc1, pstSrc2, pstAlpha, pstDst));
    if (!MI_IVE_CheckHwAlphaBlending(pstSrc1, pstSrc2, pstAlpha, pstDst))
    {
        memset(&stWrapper, 0, sizeof(stWrapper));
        SET(stSrc1, pstSrc1);
        SET(stSrc2, pstSrc2);
        SET(stAlpha, pstAlpha);
        SET(stDst, pstDst);
        FIRE(ALPHA_BLENDING);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);
    }
    else
    {
        MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
        MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
        MI_IVE_AssginMveImage(&stAlpha, pstAlpha);
        MI_IVE_AssginMveImage(&stDst, pstDst);
        RUN(ALPHA_BLENDING, u32HwSwitchSwTimes, MI_MVE_AlphaBlending, &stSrc1, &stSrc2, &stAlpha, &stDst);
        if (!s32Ret)
            MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 0);
    }

    LEAVE(ALPHA_BLENDING);
}
#undef FLUSH

#define FLUSH(bUseHw)                       \
    do                                      \
    {                                       \
        MI_IVE_FlushInput(pstSrc1, bUseHw); \
        MI_IVE_FlushInput(pstSrc2, bUseHw); \
    } while (0)
MI_S32 MI_IVE_Shift_Detector(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                             MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                             MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t             stSrc1 = {0}, stSrc2 = {0}, stDstX = {0}, stDstY = {0};
    MI_IVE_SHIFT_DETECT_CTRL_t stCtrl;
    MI_S32                     s32Ret;

    ENTER(SHIFT_DETECTOR, pstSrc1, MI_IVE_CheckShiftDetector(hHandle, pstSrc1, pstSrc2, pstDstX, pstDstY, pstCtrl));

    MI_IVE_AssginMveImage(&stSrc1, pstSrc1);
    MI_IVE_AssginMveImage(&stSrc2, pstSrc2);
    MI_IVE_AssginMveImage(&stDstX, pstDstX);
    MI_IVE_AssginMveImage(&stDstY, pstDstY);
    stCtrl = *pstCtrl;
    RUN(SHIFT_DETECTOR, u32SwCallTimes, MI_MVE_Shift_Detector, &stSrc1, &stSrc2, &stDstX, &stDstY, &stCtrl);
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDstX, pstDstY, NULL, 0);

    LEAVE(SHIFT_DETECTOR);
}
#undef FLUSH

static const MI_U8 s_u8Mask[25] = {
    0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0xff, 0xff, 0xff, 0x00,
    0x00, 0xff, 0xff, 0xff, 0x00,
    0x00, 0xff, 0xff, 0xff, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00,
};

static MI_S32 _MI_IVE_BGBlurFire(MI_IVE_HANDLE hHandle, MI_U32 u32Cmd, void *pWrapper, int s32Len)
{
    struct
    {
        MI_U16 __soc;
        int    __len;
        MI_U64 __ptr;
    } __tr = {.__len = s32Len, .__ptr = (unsigned long)pWrapper};
    MI_S32 s32Ret;

    s32Ret = _MI_SYSCALL(u32Cmd, &__tr);
    if (s32Ret)
    {
        DBG_ERR("hw failed, ret=%d\n", s32Ret);
        return s32Ret;
    }
    s32Ret = _MI_IVE_WaitHwDone(hHandle);
    if (s32Ret)
        DBG_ERR("wait done failed, ret=%d\n", s32Ret);
    return s32Ret;
}

#define BGBLUR_MASK(OP, op, ctrl)                                                           \
    static MI_S32 _MI_IVE_BGBlur##op(MI_IVE_HANDLE hHandle, MI_IVE_Image_t *pstSrcYMask,    \
                                     MI_IVE_Image_t *pstSrcUvMask, MI_IVE_Image_t *pstDstY, \
                                     MI_IVE_Image_t *pstDstUv)                              \
    {                                                                                       \
        MI_IVE_Wp_##op##_t stWrapper;                                                       \
        MI_S32             s32Ret;                                                          \
                                                                                            \
        memset(&stWrapper, 0, sizeof(stWrapper));                                           \
        stWrapper.hHandle   = hHandle;                                                      \
        stWrapper.ePriority = E_MI_IVE_TASK_PRIORITY_ONE;                                   \
        SET(stSrc, pstSrcYMask);                                                            \
        SET(stDst, pstDstY);                                                                \
        CamOsMemcpy(stWrapper.ctrl.au8Mask, (void *)s_u8Mask, sizeof(s_u8Mask));            \
        IVE_COUNT(hHandle, OP, u32HwCallTimes);                                             \
        s32Ret = _MI_IVE_BGBlurFire(hHandle, IVE_CMD_##OP, &stWrapper, sizeof(stWrapper));  \
        if (s32Ret)                                                                         \
            return s32Ret;                                                                  \
                                                                                            \
        SET(stSrc, pstSrcUvMask);                                                           \
        SET(stDst, pstDstUv);                                                               \
        IVE_COUNT(hHandle, OP, u32HwCallTimes);                                             \
        return _MI_IVE_BGBlurFire(hHandle, IVE_CMD_##OP, &stWrapper, sizeof(stWrapper));    \
    }

BGBLUR_MASK(DILATE, Dilate, stDilateCtrl)
BGBLUR_MASK(ERODE, Erode, stErodeCtrl)

MI_S32 MI_IVE_BGBlur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                     MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_BgBlurCtrl_t *pstCtrl)
{
    MI_IVE_Wp_Bgblur_t stWrapper;
    MI_IVE_Image_t     stPreMaskY = {0}, stPreMaskUv = {0};
    MI_U32             u32MaskSize = 0;
    MI_U32             u32Size;
    MI_PHY            *pphyMid;
    MI_S32             s32Ret;

    ENTER(BGBLUR, pstSrcOri,
          MI_IVE_CheckBGBlur(hHandle, pstSrcYMask, pstSrcUvMask, pstSrcOri, pstSrcRepBg, pstDst, pstCtrl));
    s32Ret = MI_IVE_CheckHwBGBlur(pstSrcYMask, pstSrcUvMask, pstSrcOri, pstSrcRepBg, pstDst, pstCtrl);
    if (s32Ret)
    {
        DBG_ERR("err alignment checked.\n");
        goto EXIT;
    }

    memset(&stWrapper, 0, sizeof(stWrapper));
    pphyMid = &g_stWrapperData.u64BbglurMidPhy[hHandle];
    u32Size = (pstSrcRepBg->u16Width + 15) / 16 * 24 * pstSrcRepBg->u16Height;
    if (pstCtrl->eBgBlurMaskOp != E_MI_IVE_BGBLUR_MASK_OP_NONE)
    {
        u32MaskSize = (pstSrcYMask->u16Width * pstSrcYMask->u16Height * 1.25 + CamOsGetCacheLineSize() - 1)
                      / CamOsGetCacheLineSize() * CamOsGetCacheLineSize();
        u32Size += u32MaskSize;
    }

    if (g_stWrapperData.u32BbglurMemSize[hHandle] < u32Size)
    {
        if (g_stWrapperData.u32BbglurMemSize[hHandle] && *pphyMid)
        {
            _MI_IVE_FreeMem(*pphyMid);
            *pphyMid                                  = 0;
            g_stWrapperData.u32BbglurMemSize[hHandle] = 0;
        }
        /* As in SigmaStar's library the caller does not learn of this failure */
        if (_MI_IVE_AllocMem("IveBgbTemp", u32Size, pphyMid))
        {
            DBG_ERR("allocate IveBgbTemp buf failed.\n");
            goto EXIT;
        }
        g_stWrapperData.u32BbglurMemSize[hHandle] = u32Size;
    }

    if (pstCtrl->eBgBlurMaskOp == E_MI_IVE_BGBLUR_MASK_OP_NONE)
    {
        CamOsMemcpy(&stPreMaskY, pstSrcYMask, sizeof(stPreMaskY));
        CamOsMemcpy(&stPreMaskUv, pstSrcUvMask, sizeof(stPreMaskUv));
    }
    else
    {
        stPreMaskY.eType           = pstSrcYMask->eType;
        stPreMaskY.u16Width        = pstSrcYMask->u16Width;
        stPreMaskY.u16Height       = pstSrcYMask->u16Height;
        stPreMaskY.azu16Stride[0]  = pstSrcYMask->azu16Stride[0];
        stPreMaskY.aphyPhyAddr[0]  = *pphyMid;
        stPreMaskUv.eType          = pstSrcUvMask->eType;
        stPreMaskUv.u16Width       = pstSrcUvMask->u16Width;
        stPreMaskUv.u16Height      = pstSrcUvMask->u16Height;
        stPreMaskUv.azu16Stride[0] = pstSrcUvMask->azu16Stride[0];
        stPreMaskUv.aphyPhyAddr[0] = *pphyMid + pstSrcYMask->u16Width * pstSrcYMask->u16Height;
        /* As in SigmaStar's library a failure here does not stop the operation */
        if (pstCtrl->eBgBlurMaskOp == E_MI_IVE_BGBLUR_MASK_OP_DILATE)
            _MI_IVE_BGBlurDilate(hHandle, pstSrcYMask, pstSrcUvMask, &stPreMaskY, &stPreMaskUv);
        else
            _MI_IVE_BGBlurErode(hHandle, pstSrcYMask, pstSrcUvMask, &stPreMaskY, &stPreMaskUv);
    }

    stWrapper.hHandle      = hHandle;
    stWrapper.ePriority    = E_MI_IVE_TASK_PRIORITY_ONE;
    stWrapper.u64PhyMidMem = *pphyMid + u32MaskSize;
    SET(stSrcYMask, &stPreMaskY);
    SET(stSrcUvMask, &stPreMaskUv);
    SET(stSrcOri, pstSrcOri);
    SET(stSrcRepBg, pstSrcRepBg);
    SET(stDst, pstDst);
    SET(stCtrl, pstCtrl);
    IVE_COUNT(hHandle, BGBLUR, u32HwCallTimes);
    s32Ret = _MI_IVE_FireHwAndWaitDone(IVE_CMD_BGBLUR, hHandle, &stWrapper, sizeof(stWrapper));
    if (!s32Ret)
        MI_IVE_FlushSetOutput(pstDst, NULL, NULL, 1);

    LEAVE(BGBLUR);
}
