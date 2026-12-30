#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/namei.h>
#include <linux/stat.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/uaccess.h>
#include <linux/platform_device.h>
#include "cam_os_wrapper.h"
#include "../../inc/linux/drv_disp_os_header.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../../imi_heap/drv/pub/imi_heap.h"
#include "../../../../hal/pub/disp_debug.h"
#include "cam_clkgen.h"
#include "mdrv_padmux.h"
#include "../../../../../../include/disp/mhal_disp.h"
#include "../../inc/drv_disp_os.h"
#include "../../../../../../include/common/mhal_common.h"

inline void *DrvDispOsMemAlloc(unsigned int u32Size);
void DrvDispOsMemRelease(void *pPtr);
void DrvDispOsMsSleep(unsigned int u32Msec);
void DrvDispOsUsSleep(unsigned int u32Usec);
void DrvDispOsMsDelay(unsigned int u32Msec);
void DrvDispOsUsDelay(unsigned int u32Usec);
int DrvDispOsImiHeapAlloc(unsigned int u32Size, void **ppAddr);
void DrvDispOsImiHeapFree(void *pAddr);
bool DrvDispOsPadMuxActive(void);
inline bool DrvDispOsCreateTask(DrvDispOsTaskConfig_t *pstTaskCfg, TaskEntryCb pTaskEntry, void *pDataPtr, unsigned char *pTaskName, bool bAuotStart);
inline bool DrvDispOsDestroyTask(DrvDispOsTaskConfig_t *pstTaskCfg);
bool DrvDispOsSetDeviceNode(void *pPlatFormDev);
bool DrvDispOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize);
bool DrvDispOsSetClkOff(void);
unsigned int DrvDispOsGetSystemTime(void);
long long unsigned int DrvDispOsGetSystemTimeStamp(void);
int DrvDispOsSplit(unsigned char **arr, unsigned char *str, unsigned char *del);
unsigned int DrvDispOsGetFileSize(unsigned char *path);
bool DrvDispOsOpenFile(unsigned char *path, int flag, int mode, DrvDispOsFileConfig_t *pstFileCfg);
int DrvDispOsWriteFile(DrvDispOsFileConfig_t *pFileCfg, unsigned char *buf, int writelen);
int DrvDispOsReadFile(DrvDispOsFileConfig_t *pFileCfg, unsigned char *buf, int readlen);
int DrvDispOsCloseFile(DrvDispOsFileConfig_t *pFileCfg);
void DrvDispOsSplitByToken(DrvDispOsStrConfig_t *pstStrCfg, unsigned char *pBuf, unsigned char *token);
void DrvDispOsParsingTxt(unsigned char *pFileName, DrvDispOsTextConfig_t *pstTxtCfg);
void DrvDispOsStrToL(unsigned char *pStr, short unsigned int u16Base, short unsigned int *pu16Val);
bool DrvDispOsStrCmp(unsigned char *pu8Str, unsigned char *pu8Pat);
bool DrvDispOsCreateMutex(DrvDispOsMutexConfig_t *pstMutexCfg);
bool DrvDispOsDestroyMutex(DrvDispOsMutexConfig_t *pstMutexCfg);
bool DrvDispOsObtainMutex(DrvDispOsMutexConfig_t *pstMutexCfg);
bool DrvDispOsReleaseMutex(DrvDispOsMutexConfig_t *pstMutexCfg);
#define _DRV_DISP_OS_C_

MS_BOOL MHAL_DISP_ClearDevInterrupt(void *pDevCtx, void *pData);
MS_BOOL MHAL_DISP_ClearDmaInterrupt(void *pDmaCtx, void *pData);
MS_BOOL MHAL_DISP_DeviceAddOutInterface(void *pDevCtx, const MS_U32 u32Interface);
MS_BOOL MHAL_DISP_DeviceAttach(const void *pSrcDevCtx, const void *pDstDevCtx);
MS_BOOL MHAL_DISP_DeviceCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32DeviceId, void **pDevCtx);
MS_BOOL MHAL_DISP_DeviceDestroyInstance(void *pDevCtx);
MS_BOOL MHAL_DISP_DeviceDetach(const void *pSrcDevCtx, const void *pDstDevCtx);
MS_BOOL MHAL_DISP_DeviceEnable(void *pDevCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);
MS_BOOL MHAL_DISP_DeviceGetHdmiParam(void *pDevCtx, const MHAL_DISP_HdmiParam_t *pstHdmiInfo);
MS_BOOL MHAL_DISP_DeviceGetHwCount(MS_U32 *pu32Count);
MS_BOOL MHAL_DISP_DeviceGetLcdParam(void *pDevCtx, const MHAL_DISP_LcdParam_t *pstLcdInfo);
MS_BOOL MHAL_DISP_DeviceGetTimeZone(void *pDevCtx, MHAL_DISP_TimeZone_t *pstTimeZone);
MS_BOOL MHAL_DISP_DeviceGetVgaParam(void *pDevCtx, const MHAL_DISP_VgaParam_t *pstVgaInfo);
MS_BOOL MHAL_DISP_DeviceSetBackGroundColor(void *pDevCtx, const MS_U32 u32BgColor);
MS_BOOL MHAL_DISP_DeviceSetColorTempeture(void *pDevCtx, const MHAL_DISP_ColorTempeture_t *pstColorTempInfo);
MS_BOOL MHAL_DISP_DeviceSetCvbsParam(void *pDevCtx, const MHAL_DISP_CvbsParam_t *pstCvbsInfo);
MS_BOOL MHAL_DISP_DeviceSetGammaParam(void *pDevCtx, const MHAL_DISP_GammaParam_t *pstGammaInfo);
MS_BOOL MHAL_DISP_DeviceSetHdmiParam(void *pDevCtx, const MHAL_DISP_HdmiParam_t *pstHdmiInfo);
MS_BOOL MHAL_DISP_DeviceSetLcdParam(void *pDevCtx, const MHAL_DISP_LcdParam_t *pstLcdInfo);
MS_BOOL MHAL_DISP_DeviceSetOutputTiming(void *pDevCtx, const MS_U32 u32Interface, const MHAL_DISP_DeviceTimingInfo_t *pstTimingInfo);
MS_BOOL MHAL_DISP_DeviceSetPqConfig(void *pDevCtx, MHAL_DISP_PqConfig_t *pstPqCfg);
MS_BOOL MHAL_DISP_DeviceSetTimeZoneConfig(void *pDevCtx, MHAL_DISP_TimeZoneConfig_t *pstTimeZoneCfg);
MS_BOOL MHAL_DISP_DeviceSetVgaParam(void *pDevCtx, const MHAL_DISP_VgaParam_t *pstVgaInfo);
MS_BOOL MHAL_DISP_DmaBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
MS_BOOL MHAL_DISP_DmaCreateInstance(MHAL_DISP_AllocPhyMem_t *pstAlloc, MS_U32 u32DmaId, void **pDmaCtx);
MS_BOOL MHAL_DISP_DmaDestoryInstance(void *pDmaCtx);
MS_BOOL MHAL_DISP_DmaSetAttr(void *pDmaCtx, MHAL_DISP_DmaAttrConfig_t *pstDmaAttrCfg);
MS_BOOL MHAL_DISP_DmaSetBufferAttr(void *pDmaCtx, MHAL_DISP_DmaBufferAttrConfig_t *pstDmaBufferAttrCfg);
MS_BOOL MHAL_DISP_DmaUnBind(void *pDmaCtx, MHAL_DISP_DmaBindConfig_t *pstDmaBindCfg);
MS_BOOL MHAL_DISP_EnableDevIrq(void *pDevCtx, MS_U32 u32DevIrq, MS_BOOL bEnable);
MS_BOOL MHAL_DISP_EnableDmaIrq(void *pDmaCtx, MS_U32 u32DevIrq, MS_BOOL bEnable);
MS_BOOL MHAL_DISP_GetDevIrq(void *pDevCtx, MS_U32 *pu32DevIrq);
MS_BOOL MHAL_DISP_GetDevIrqById(MS_U32 u32DevId, MS_U32 *pu32DevIrq);
MS_BOOL MHAL_DISP_GetDevIrqFlag(void *pDevCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
MS_BOOL MHAL_DISP_GetDmaIrq(void *pDmaCtx, MS_U32 *pu32DevIrq);
MS_BOOL MHAL_DISP_GetDmaIrqFlag(void *pDmaCtx, MHAL_DISP_IRQFlag_t *pstIrqFlag);
MS_BOOL MHAL_DISP_InitMmapConfig(MHAL_DISP_MmapType_e eMmType, MHAL_DISP_MmapInfo_t *pstMmapInfo);
MS_BOOL MHAL_DISP_InitPanelConfig(MHAL_DISP_PanelConfig_t *pstPanelConfig, MS_U8 u8Size);
MS_BOOL MHAL_DISP_InputPortAttrBegin(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_InputPortAttrEnd(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_InputPortCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, void *pVidLayerCtx, const MS_U32 u32PortId, void **pCtx);
MS_BOOL MHAL_DISP_InputPortDestroyInstance(const void *pInputPortCtx);
MS_BOOL MHAL_DISP_InputPortEnable(void *pInputPortCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_InputPortFlip(void *pInputPortCtx, MHAL_DISP_VideoFrameData_t *pstVideoFrameBuffer);
MS_BOOL MHAL_DISP_InputPortGetHwCount(MS_U32 u32VidLayerId, MS_U32 *pu32Count);
MS_BOOL MHAL_DISP_InputPortHide(void *pInputPortCtx);
MS_BOOL MHAL_DISP_InputPortRotate(void *pInputPortCtx, MHAL_DISP_RotateConfig_t *pstRotateCfg);
MS_BOOL MHAL_DISP_InputPortSetAttr(void *pInputPortCtx, const MHAL_DISP_InputPortAttr_t *pstAttr);
MS_BOOL MHAL_DISP_InputPortSetCropAttr(void *pInputPortCtx, MHAL_DISP_VidWinRect_t *pstWinRect);
MS_BOOL MHAL_DISP_InputPortSetImiAddr(void *pInputPortCtx, const MS_U32 u32ImiAddr);
MS_BOOL MHAL_DISP_InputPortSetRingBuffAttr(void *pInputPortCtx, MHAL_DISP_RingBufferAttr_t *pstRingBufAttr);
MS_BOOL MHAL_DISP_InputPortShow(void *pInputPortCtx);
MS_BOOL MHAL_DISP_SetRegAccessConfig(void *pDevCtx, MHAL_DISP_RegAccessConfig_t *pstRegAccessCfg);
MS_BOOL MHAL_DISP_SetRegFlipConfig(void *pDevCtx, MHAL_DISP_RegFlipConfig_t *pstRegAccessCfg);
MS_BOOL MHAL_DISP_SetRegWaitDoneConfig(void *pDevCtx, MHAL_DISP_RegWaitDoneConfig_t *pstRegWaitDoneCfg);
MS_BOOL MHAL_DISP_VideoLayerBind(void *pVidLayerCtx, void *pDevCtx);
MS_BOOL MHAL_DISP_VideoLayerCheckBufferFired(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerCreateInstance(const MHAL_DISP_AllocPhyMem_t *pstAlloc, const MS_U32 u32LayerId, void **pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerDestoryInstance(void *pVidLayerCtx);
MS_BOOL MHAL_DISP_VideoLayerEnable(void *pVidLayerCtx, const MS_BOOL bEnable);
MS_BOOL MHAL_DISP_VideoLayerGetHwCount(MS_U32 *pu32Count);
MS_BOOL MHAL_DISP_VideoLayerSetAttr(void *pVidLayerCtx, const MHAL_DISP_VideoLayerAttr_t *pstAttr);
MS_BOOL MHAL_DISP_VideoLayerUnBind(void *pVidLayerCtx, void *pDevCtx);

#define HAL_DISP_CLK_NUM 1

#define HAL_DISP_CLK_GET_MUX_ATTR(idx) \
    (idx == 0 ? 0 : idx == 1 ? 0 : idx == 2 ? 0 : 0)

#define DISP_OS_STRING_MAX 256

struct device_node *gpDispDeviceNode;

inline void *DrvDispOsMemAlloc(unsigned int u32Size)
{
    return CamOsMemAlloc(u32Size);
}

void DrvDispOsMemRelease(void *pPtr)
{
    CamOsMemRelease(pPtr);
}

void DrvDispOsMsSleep(unsigned int u32Msec)
{
    CamOsMsSleep(u32Msec);
}

void DrvDispOsUsSleep(unsigned int u32Usec)
{
    CamOsUsSleep(u32Usec);
}

void DrvDispOsMsDelay(unsigned int u32Msec)
{
    CamOsMsDelay(u32Msec);
}

void DrvDispOsUsDelay(unsigned int u32Usec)
{
    CamOsUsDelay(u32Usec);
}

int DrvDispOsImiHeapAlloc(unsigned int u32Size, void **ppAddr)
{
    s32 s32Ret;

    s32Ret = ImiHeapMalloc(0, u32Size, ppAddr);
    return s32Ret;
}

void DrvDispOsImiHeapFree(void *pAddr)
{
    ImiHeapFree(0, pAddr);
}

bool DrvDispOsPadMuxActive(void)
{
    bool bRet = mdrv_padmux_active() ? 1 : 0;

    return bRet;
}

inline bool DrvDispOsCreateTask(DrvDispOsTaskConfig_t *pstTaskCfg, TaskEntryCb pTaskEntry, void *pDataPtr, unsigned char *pTaskName, bool bAuotStart)
{
    CamOsThreadAttrb_t stThreadAttrCfg = {0};
    bool bRet = 1;

    stThreadAttrCfg.nPriority = 50;
    stThreadAttrCfg.nStackSize = 0;
    stThreadAttrCfg.szName = (char *)pTaskName;

    if (CamOsThreadCreate(&pstTaskCfg->stThreadCfg, &stThreadAttrCfg, pTaskEntry, pDataPtr) == CAM_OS_OK)
    {
        if (bAuotStart)
        {
            if (CamOsThreadWakeUp(pstTaskCfg->stThreadCfg) == CAM_OS_OK)
            {
                bRet = 1;
                pstTaskCfg->s32Id = 1;
            }
            else
            {
                bRet = 0;
                pstTaskCfg->s32Id = -1;
                DISP_ERR("%s %d, CamOsThreadWakeUp Fail\n", __FUNCTION__, 125);
            }
        }
    }
    else
    {
        pstTaskCfg->s32Id = -1;
        bRet = 0;
        DISP_ERR("%s %d, CamOsThreadCreate Fail\n", __FUNCTION__, 133);
    }
    return bRet;
}

inline bool DrvDispOsDestroyTask(DrvDispOsTaskConfig_t *pstTaskCfg)
{
    if (CamOsThreadStop(pstTaskCfg->stThreadCfg) == CAM_OS_OK)
    {
        pstTaskCfg->s32Id = -1;
    }
    else
    {
        DISP_ERR("%s %d, CamOsThreadStop Fail\n", __FUNCTION__, 147);
        return 0;
    }
    return 1;
}

bool DrvDispOsSetDeviceNode(void *pPlatFormDev)
{
    gpDispDeviceNode = ((struct platform_device *)pPlatFormDev)->dev.of_node;

    if (!gpDispDeviceNode)
    {
        return 0;
    }
    return 1;
}

bool DrvDispOsSetClkOn(void *pClkRate, unsigned int u32ClkRateSize)
{
    bool bRet = 1;
    unsigned long clk_rate;
    unsigned long *clk_rate_buf = (unsigned long *)pClkRate;
    u32 num_parents, idx;
    struct clk **disp_clks;

    if (gpDispDeviceNode && pClkRate && u32ClkRateSize == HAL_DISP_CLK_NUM)
    {
        num_parents = CamOfClkGetParentCount(gpDispDeviceNode);

        DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d num_parents:%d \n", __FUNCTION__, 272, num_parents);
        for (idx = 0; idx < u32ClkRateSize; idx++)
        {
            DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d, CLK_%d = %ld\n", __FUNCTION__, 275, idx, clk_rate_buf[idx]);
        }

        if (num_parents == HAL_DISP_CLK_NUM)
        {
            disp_clks = CamOsMemAlloc((sizeof(struct clk *) * num_parents));

            if (disp_clks == NULL)
            {
                DISP_ERR("%s %d Alloc disp_clks is NULL\n", __FUNCTION__, 284);
                return 0;
            }

            for (idx = 0; idx < num_parents; idx++)
            {
                disp_clks[idx] = of_clk_get(gpDispDeviceNode, idx);
                if (IS_ERR(disp_clks[idx]))
                {
                    DISP_ERR("%s %d, Fail to get [Disp] %s\n", __FUNCTION__, 294,
                             CamOfClkGetParentName(gpDispDeviceNode, idx));
                    CamOsMemRelease(disp_clks);
                    return 0;
                }

                clk_rate = CamClkRoundRate(disp_clks[idx], clk_rate_buf[idx]);
                CamClkSetRate(disp_clks[idx], clk_rate + 1000000);

                DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d, [Disp] %d-%d %15s %ld\n", __FUNCTION__, 315,
                         num_parents, idx + 1, CamOfClkGetParentName(gpDispDeviceNode, idx), clk_rate);

                CamClkPrepareEnable(disp_clks[idx]);
                clk_put(disp_clks[idx]);
            }

            CamOsMemRelease(disp_clks);
        }
        else
        {
            bRet = 0;
            DISP_ERR("%s %d, num_parents %d != %d\n", __FUNCTION__, 326, num_parents, HAL_DISP_CLK_NUM);
        }
    }
    else
    {
        bRet = 0;
        DISP_ERR("%s %d, Param Null, DeviceNode:%x, ClkRate:%x, ClkSize:%ld\n", __FUNCTION__, 333,
                 gpDispDeviceNode, pClkRate, u32ClkRateSize);
    }
    return bRet;
}

bool DrvDispOsSetClkOff(void)
{
    u32 uVar1;
    u32 *p0;
    void *pvVar2;

    if (gpDispDeviceNode != NULL)
    {
        uVar1 = CamOfClkGetParentCount(gpDispDeviceNode);
        if ((_gu32DispDbgLevel & 0x100) != 0)
            CamOsPrintf("%s %d num_parents:%d\n", __FUNCTION__, 0x167, uVar1);
        if (uVar1 == 1)
        {
            p0 = CamOsMemAlloc(4);
            if (p0 == NULL)
            {
                CamOsPrintf("\x1b[1;31m%s %d Alloc disp_clks is NULL\n\x1b[m", __FUNCTION__, 0x16e);
            }
            else
            {
                pvVar2 = of_clk_get(gpDispDeviceNode,0);
                *p0 = pvVar2;
                if (pvVar2 < (void *)0xfffff001)
                {
                    if ((int)(_gu32DispDbgLevel << 0x17) < 0)
                    {
                        pvVar2 = CamOfClkGetParentName(gpDispDeviceNode,0);
                        CamOsPrintf("%s %d, [Disp] %d-%d, %15s Off\n", __FUNCTION__, 0x181, 1, 1, pvVar2);
                    }
                    pvVar2 = (void *)*p0;
                    CamClkDisable(pvVar2);
                    CamClkUnprepare(pvVar2);
                    clk_put((void *)*p0);
                    CamOsMemRelease(p0);
                    return true;
                }
                pvVar2 = CamOfClkGetParentName(gpDispDeviceNode,0);
                CamOsPrintf("\x1b[1;31m%s %d, Fail to get [Disp] %s\n\x1b[m", __FUNCTION__, 0x179, pvVar2);
                CamOsMemRelease(p0);
            }
            return false;
        }
        return false;
    }
    return false;
}

unsigned int DrvDispOsGetSystemTime(void)
{
    CamOsTimespec_t ts;

    CamOsGetTimeOfDay(&ts);
    return ts.nSec * 1000 + ts.nNanoSec / 1000000;
}

long long unsigned int DrvDispOsGetSystemTimeStamp(void)
{
    u64 u64TimeStamp;
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (u64)stRes.nSec * 1000000ULL + (u64)(stRes.nNanoSec / 1000);
    return u64TimeStamp;
}

int DrvDispOsSplit(unsigned char **arr, unsigned char *str, unsigned char *del)
{
    char *cur = (char *)str;
    char *token = NULL;
    int cnt = 0;

    token = strsep(&cur, (char *)del);
    while (token)
    {
        if (cnt >= DISP_OS_STRING_MAX)
        {
            DISP_ERR("%s %d, Out of Size\n", __FUNCTION__, 432);
            break;
        }
        arr[cnt] = (u8 *)token;
        token = strsep(&cur, (char *)del);
        cnt++;
    }
    return cnt;
}

unsigned int DrvDispOsGetFileSize(unsigned char *path)
{
    struct path p;
    struct kstat ks;
    int filesize;

    kern_path((char *)path, 0, &p);
    vfs_getattr(&p, &ks);
    path_put(&p);
    filesize = ks.size;
    return filesize;
}

bool DrvDispOsOpenFile(unsigned char *path, int flag, int mode, DrvDispOsFileConfig_t *pstFileCfg)
{
    bool bRet = 1;
    mm_segment_t oldfs;
    int err;

    pstFileCfg->pFile = NULL;
    oldfs = get_fs();
    set_fs(KERNEL_DS);
    pstFileCfg->pFile = filp_open((char *)path, flag, mode);
    set_fs(oldfs);
    if (!IS_ERR(pstFileCfg->pFile))
        return bRet;
    err = PTR_ERR(pstFileCfg->pFile);
    DISP_ERR("%s %d, Open File Fail\n", __FUNCTION__, 468);
    pstFileCfg->pFile = NULL;
    return 0;
}

int DrvDispOsWriteFile(DrvDispOsFileConfig_t *pFileCfg, unsigned char *buf, int writelen)
{
    mm_segment_t oldfs;
    int ret;
    unsigned long long offset = 0;

    oldfs = get_fs();
    set_fs(KERNEL_DS);

    ret = vfs_write(pFileCfg->pFile, (char *)buf, writelen, &offset);

    set_fs(oldfs);
    return ret;
}

int DrvDispOsReadFile(DrvDispOsFileConfig_t *pFileCfg, unsigned char *buf, int readlen)
{
    mm_segment_t oldfs;
    int ret;
    unsigned long long offset = 0;

    oldfs = get_fs();
    set_fs(KERNEL_DS);

    ret = vfs_read(pFileCfg->pFile, (char *)buf, readlen, &offset);

    set_fs(oldfs);
    return ret;
}

int DrvDispOsCloseFile(DrvDispOsFileConfig_t *pFileCfg)
{
    filp_close(pFileCfg->pFile, NULL);
    return 0;
}

void DrvDispOsSplitByToken(DrvDispOsStrConfig_t *pstStrCfg, unsigned char *pBuf, unsigned char *token)
{
    pstStrCfg->argc = DrvDispOsSplit(pstStrCfg->argv, pBuf, token);
}

void DrvDispOsParsingTxt(unsigned char *pFileName, DrvDispOsTextConfig_t *pstTxtCfg)
{
    DrvDispOsFileConfig_t stReadFileCfg;
    char *pBuf;
    int FileSize;
    char filedel[] = "\n";
    char linedel[] = " ";
    int i, j, len;
    char LinePattern[1024];
    DrvDispOsStrConfig_t stLineStrCfg;
    DrvDispOsStrConfig_t stFileStrCfg;
    DrvDispOsTextItemConfig_t *pstTxtItemCfg;
    u32 u32LineCnt;

    DrvDispOsOpenFile(pFileName, O_RDONLY, 0, &stReadFileCfg);
    if (stReadFileCfg.pFile)
    {
        FileSize = DrvDispOsGetFileSize(pFileName);
        pBuf = DrvDispOsMemAlloc(FileSize + 1);
        if (pBuf)
        {
            DrvDispOsReadFile(&stReadFileCfg, (u8 *)pBuf, FileSize);
            DrvDispOsCloseFile(&stReadFileCfg);
            pBuf[FileSize] = '\0';
            DrvDispOsSplitByToken(&stFileStrCfg, (u8 *)pBuf, (u8 *)filedel);
            u32LineCnt = stFileStrCfg.argc;
            pstTxtCfg->pstItem = DrvDispOsMemAlloc(sizeof(DrvDispOsTextItemConfig_t) * u32LineCnt);
            pstTxtCfg->u32Size = 0;
            if (pstTxtCfg->pstItem)
            {
                for (i = 0; i < u32LineCnt; i++)
                {
                    if (i >= DISP_OS_STRING_MAX)
                    {
                        DISP_ERR("%s %d, Out Of Max String Size\n", __FUNCTION__, 557);
                        break;
                    }
                    if (stFileStrCfg.argv[i] == NULL)
                    {
                        DISP_ERR("NULL Point, %d\n", i);
                        continue;
                    }
                    memset(LinePattern, 0, 1024);
                    len = strlen((char *)stFileStrCfg.argv[i]);
                    memcpy(LinePattern, stFileStrCfg.argv[i], len);
                    DrvDispOsSplitByToken(&stLineStrCfg, (u8 *)LinePattern, (u8 *)linedel);
                    len = strlen((char *)stLineStrCfg.argv[0]);
                    if ((len == 0) || (stLineStrCfg.argv[0][0] == '#'))
                        continue;
                    pstTxtItemCfg = &pstTxtCfg->pstItem[pstTxtCfg->u32Size++];
                    len = strlen((char *)stLineStrCfg.argv[0]);
                    memcpy(pstTxtItemCfg->pu8Name, stLineStrCfg.argv[0], len);
                    pstTxtItemCfg->pu8Name[len] = '\0';
                    for (j = 1; j < stLineStrCfg.argc; j++)
                    {
                        if (j >= DISP_OS_STRING_MAX)
                        {
                            DISP_ERR("%s %d, Out Of Max String Size\n", __FUNCTION__, 587);
                            break;
                        }
                        if (stLineStrCfg.argv[j][0] == '#')
                            break;
                        len = strlen((char *)stLineStrCfg.argv[j]);
                        if (len != 0 && (strcmp((char *)stLineStrCfg.argv[j], "=") != 0))
                        {
                            memcpy(pstTxtItemCfg->pu8Value, stLineStrCfg.argv[j], len);
                            pstTxtItemCfg->pu8Value[len] = '\0';
                        }
                    }
                }
            }
            CamOsMemRelease(pBuf);
        }
    }
}

void DrvDispOsStrToL(unsigned char *pStr, short unsigned int u16Base, short unsigned int *pu16Val)
{
    int ret;
    long u16Val = 0;

    ret = kstrtol((char *)pStr, u16Base, &u16Val);
    *pu16Val = (u16)u16Val;
}

bool DrvDispOsStrCmp(unsigned char *pu8Str, unsigned char *pu8Pat)
{
    if (strcmp((char *)pu8Str, (char *)pu8Pat) == 0)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

bool DrvDispOsCreateMutex(DrvDispOsMutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexInit(&pstMutexCfg->stMutxCfg) == 0)
    {
        pstMutexCfg->s32Id = 1;
        return true;
    }
    pstMutexCfg->s32Id = -1;
    CamOsPrintf("\x1b[1;31m%s %d, MutexCreate Fail\n\x1b[m", __FUNCTION__, 0x288);
    return false;
}

bool DrvDispOsDestroyMutex(DrvDispOsMutexConfig_t *pstMutexCfg)
{
    bool bRet;

    if (CamOsMutexDestroy(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        pstMutexCfg->s32Id = -1;
        bRet = 1;
    }
    else
    {
        DISP_ERR("%s %d, Mutex Destroy Fail\n", __FUNCTION__, 665);
        bRet = 0;
    }
    return bRet;
}

bool DrvDispOsObtainMutex(DrvDispOsMutexConfig_t *pstMutexCfg)
{
    u32 uVar1;

    uVar1 = CamOsMutexLock(&pstMutexCfg->stMutxCfg);
    if (uVar1 == 0)
        return uVar1 == 0;
    CamOsPrintf("\033[1;31m%s %d, Mutex Lock Fail\n\033[m", __FUNCTION__, 0x2a9);
    return uVar1 == 0;
}

bool DrvDispOsReleaseMutex(DrvDispOsMutexConfig_t *pstMutexCfg)
{
    int iVar1;

    iVar1 = CamOsMutexUnlock(&pstMutexCfg->stMutxCfg);
    if (iVar1 == 0)
        return iVar1 == 0;
    CamOsPrintf("\x1b[1;31m%s %d, Mutex UnLock Fail\n\x1b[m", __FUNCTION__, 0x2b8);
    return iVar1 == 0;
}

EXPORT_SYMBOL(MHAL_DISP_DeviceSetBackGroundColor);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerUnBind);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerCreateInstance);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerDestoryInstance);
EXPORT_SYMBOL(MHAL_DISP_DeviceCreateInstance);
EXPORT_SYMBOL(MHAL_DISP_InputPortSetAttr);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetHdmiParam);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerBind);
EXPORT_SYMBOL(MHAL_DISP_DeviceEnable);
EXPORT_SYMBOL(MHAL_DISP_InputPortShow);
EXPORT_SYMBOL(MHAL_DISP_InputPortAttrEnd);
EXPORT_SYMBOL(MHAL_DISP_ClearDevInterrupt);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerEnable);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetOutputTiming);
EXPORT_SYMBOL(MHAL_DISP_DeviceDestroyInstance);
EXPORT_SYMBOL(MHAL_DISP_InputPortCreateInstance);
EXPORT_SYMBOL(MHAL_DISP_InputPortEnable);
EXPORT_SYMBOL(MHAL_DISP_InitPanelConfig);
EXPORT_SYMBOL(MHAL_DISP_GetDevIrq);
EXPORT_SYMBOL(MHAL_DISP_GetDevIrqFlag);
EXPORT_SYMBOL(MHAL_DISP_InitMmapConfig);
EXPORT_SYMBOL(MHAL_DISP_DeviceAttach);
EXPORT_SYMBOL(MHAL_DISP_InputPortAttrBegin);
EXPORT_SYMBOL(MHAL_DISP_InputPortFlip);
EXPORT_SYMBOL(MHAL_DISP_DeviceDetach);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetCvbsParam);
EXPORT_SYMBOL(MHAL_DISP_InputPortDestroyInstance);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerCheckBufferFired);
EXPORT_SYMBOL(MHAL_DISP_InputPortHide);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetVgaParam);
EXPORT_SYMBOL(MHAL_DISP_VideoLayerSetAttr);
EXPORT_SYMBOL(MHAL_DISP_DeviceAddOutInterface);
EXPORT_SYMBOL(MHAL_DISP_EnableDevIrq);
EXPORT_SYMBOL(MHAL_DISP_DbgLevel);
EXPORT_SYMBOL(MHAL_DISP_InputPortRotate);
EXPORT_SYMBOL(MHAL_DISP_InputPortSetCropAttr);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetColorTempeture);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetLcdParam);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetGammaParam);
EXPORT_SYMBOL(MHAL_DISP_DeviceGetTimeZone);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetTimeZoneConfig);
EXPORT_SYMBOL(MHAL_DISP_DeviceGetDisplayInfo);
EXPORT_SYMBOL(MHAL_DISP_DeviceGetInstance);
EXPORT_SYMBOL(MHAL_DISP_DeviceSetPqConfig);
EXPORT_SYMBOL(MHAL_DISP_SetRegAccessConfig);
EXPORT_SYMBOL(MHAL_DISP_SetRegFlipConfig);
EXPORT_SYMBOL(MHAL_DISP_SetRegWaitDoneConfig);
EXPORT_SYMBOL(MHAL_DISP_DmaCreateInstance);
EXPORT_SYMBOL(MHAL_DISP_DmaDestoryInstance);
EXPORT_SYMBOL(MHAL_DISP_DmaBind);
EXPORT_SYMBOL(MHAL_DISP_DmaUnBind);
EXPORT_SYMBOL(MHAL_DISP_DmaSetAttr);
EXPORT_SYMBOL(MHAL_DISP_DmaSetBufferAttr);
EXPORT_SYMBOL(MHAL_DISP_EnableDmaIrq);
EXPORT_SYMBOL(MHAL_DISP_ClearDmaInterrupt);
EXPORT_SYMBOL(MHAL_DISP_GetDmaIrqFlag);
EXPORT_SYMBOL(MHAL_DISP_InputPortSetRingBuffAttr);
EXPORT_SYMBOL(MHAL_DISP_GetDmaIrq);
EXPORT_SYMBOL(DrvDispOsMemRelease);
EXPORT_SYMBOL(DrvDispOsMemAlloc);
EXPORT_SYMBOL(DrvDispOsCreateTask);
EXPORT_SYMBOL(DrvDispOsDestroyTask);
EXPORT_SYMBOL(DrvDispOsMsSleep);
EXPORT_SYMBOL(DrvDispOsGetSystemTime);
EXPORT_SYMBOL(DrvDispOsGetSystemTimeStamp);
