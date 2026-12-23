#include <linux/err.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "../inc/drv_codec40_common.h"

#define VEN_ERR(fmt, args...)  CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_MSG(fmt, args...)  CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_KMSG(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_INREG16(x)          (*(volatile unsigned short *)(x))
#define VEN_OUTREG16(x, y)      (*(volatile unsigned short *)(x) = (y))
#define VEN_SETREG16(x, y)      VEN_OUTREG16(x, VEN_INREG16(x) | (y))
#define VEN_CLRREG16(x, y)      VEN_OUTREG16(x, VEN_INREG16(x) & ~(y))
#define VEN_REG(base, idx)      ((unsigned char *)(base) + (idx)*4)

#define VCODEC_IO_OFFSET        0xDE000000

#define VCODEC_CLK_GATE_REG     0xFD203C7C
#define VCODEC_CLK_SEL_REG      0xFD203DB8
#define VCODEC_SPEC_OTP_REG     0xFD203FC0

#define VCODEC_MAX_MIU_CHN      64
#define VCODEC_VENC_CHN_MIU     0x1C000
#define VCODEC_VDEC_CHN_MIU     0x31000
#define VCODEC_FW_MAX_SIZE      (512 * 1024)

#define VCODEC_MAX_VENC_DEV     1
#define VCODEC_MAX_VDEC_DEV     0
#define VCODEC_DEV_MAGIC        0x55AAAA55

#define VCODEC_FW_PATH_DEFAULT  "/config/venc_fw/chagall.bin"
#define VCODEC_FW_PATH_UT       "/data/ut/chagall.bin"

extern CamOsMutex_t g_stVencProcMutex;

int DrvVcodec40InitMhalCodecDev(uint8 bIsVdecDev, unsigned int u32InternalCodec3DevId, struct venc_device *pstVencDev);

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

CamOsMutex_t g_stCodecDevMutex;

static MhalVcodecAttr g_stMhalVcodecAttr;

char g_u8CodecFwPath[128];

static char g_u8FwPath[128];
module_param_string(fw_load_path, g_u8FwPath, sizeof(g_u8FwPath), 0644);

static inline uint32 _DrvVcodec40CalculateMaxMiuProtectHeapSize(unsigned int u32MaxVencChn, unsigned int u32MaxVdecChn)
{
    uint32 u32DevId = 0;
    uint32 u32MaxMiuProtectHeapSize = 0;
    codec3_info_t *pstCodec3Device;

    VEN_MSG("vcodec miu protect channel:venc:%d vdec:%d\n", u32MaxVencChn, u32MaxVdecChn);

    for (u32DevId = 0; u32DevId < VCODEC_MAX_VENC_DEV; u32DevId++)
    {
        pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32DevId);
        u32MaxMiuProtectHeapSize += DrvVcodecVdiGetCommonBufferSize(pstCodec3Device);
    }

    u32MaxMiuProtectHeapSize += u32MaxVencChn * VCODEC_VENC_CHN_MIU + u32MaxVdecChn * VCODEC_VDEC_CHN_MIU;

    return u32MaxMiuProtectHeapSize;
}

static inline uint8 _DrvVencCheckSpecDisable(void)
{
    uint8 ret = 0;
    uint16 u16OtpRegVal70;

    u16OtpRegVal70 = VEN_INREG16(VCODEC_SPEC_OTP_REG) & 0xC;
    if (u16OtpRegVal70 == 0x4)
        ret = 1;
    else if (u16OtpRegVal70 == 0x8)
        ret = 2;

    return ret;
}

inline MhalVcodecAttr *DrvVcodec40GetMhalVcodecAttr(void)
{
    return &g_stMhalVcodecAttr;
}

void DrvVcodec40CodecAttrParametersInit(void)
{
    MhalVcodecAttr *pstVcodecAttr = &g_stMhalVcodecAttr;

    memset(pstVcodecAttr, 0, sizeof(MhalVcodecAttr));

    if ((g_u16VenMiuPChn || g_u16VdeMiuPChn) && g_u16VenMiuPChn <= VCODEC_MAX_MIU_CHN
        && g_u16VdeMiuPChn <= VCODEC_MAX_MIU_CHN)
    {
        pstVcodecAttr->u32VencMaxMiuProtectChn = g_u16VenMiuPChn;
        pstVcodecAttr->u32VdecMaxMiuProtectChn = g_u16VdeMiuPChn;
    }
    else
    {
        VEN_ERR("Invalid miu pro channl num:Ven:%d Vde:%d\n", g_u16VenMiuPChn, g_u16VdeMiuPChn);
    }

    pstVcodecAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexInit(&pstVcodecAttr->vcodecNodeMutex);
    CamOsMutexInit(&g_stVencProcMutex);
    CamOsMutexInit(&g_stCodecDevMutex);
}

void DrvVcodec40CodecAttrParametersDeinit(void)
{
    int i;
    MhalVcodecAttr *pstVcodecAttr = &g_stMhalVcodecAttr;

    pstVcodecAttr->u32VcodecMiuProtectChn = 0;
    CamOsMutexDestroy(&pstVcodecAttr->vcodecNodeMutex);

    for (i = 0; i < 2; i++)
    {
        if (pstVcodecAttr->pau8VencHvsdFilterTable[i][0])
        {
            CamOsMemRelease(pstVcodecAttr->pau8VencHvsdFilterTable[i][0]);
            g_s32VenMemAllcReleaseCnt--;
        }
    }

    memset(pstVcodecAttr, 0, sizeof(MhalVcodecAttr));
    CamOsMutexDestroy(&g_stVencProcMutex);
    CamOsMutexDestroy(&g_stCodecDevMutex);
}

int DrvVcodec40CodecMiuProtectEnable(EncMMACB *pstMmaCb)
{
    MhalVcodecAttr *pstVcodecAttr = &g_stMhalVcodecAttr;

    if (!pstMmaCb)
    {
        VEN_ERR("%s:%d no MMACB to use\n", __FUNCTION__, 153);
        return -1;
    }

    CamOsMutexLock(&pstVcodecAttr->vcodecNodeMutex);

    if (pstVcodecAttr->u8MiuProtectExecutedCnt == 0)
    {
        if (pstMmaCb->GetMMaHeapName && pstMmaCb->SetMiuProtectMMa && !pstVcodecAttr->bMiuProtectHeapValid)
        {
            int32 s32Ret;
            uint32 u32ProtectIdArray[2] = {0xC, 0x70};
            uint32 u32ProtectIdNum = 2;

            pstVcodecAttr->u32MaxMiuProtectHeapSize = _DrvVcodec40CalculateMaxMiuProtectHeapSize(
                pstVcodecAttr->u32VencMaxMiuProtectChn, pstVcodecAttr->u32VdecMaxMiuProtectChn);

            memset(pstVcodecAttr->u8MMAHeapName, 0, sizeof(pstVcodecAttr->u8MMAHeapName));
            s32Ret = pstMmaCb->GetMMaHeapName(pstVcodecAttr->u8MMAHeapName, sizeof(pstVcodecAttr->u8MMAHeapName), 0,
                                              pstVcodecAttr->u32MaxMiuProtectHeapSize);
            pstVcodecAttr->bMiuProtectHeapValid = (s32Ret == 0 && pstVcodecAttr->u8MMAHeapName[0] != '\0') ? 1 : 0;

            VEN_KMSG("%s:%d s32Ret=0x%x, bMiuProtectHeapValid=%d u8MMAHeapName=%s, heapsize=%d.\n", __FUNCTION__, 191,
                     s32Ret, pstVcodecAttr->bMiuProtectHeapValid, pstVcodecAttr->u8MMAHeapName,
                     pstVcodecAttr->u32MaxMiuProtectHeapSize);

            if (pstVcodecAttr->bMiuProtectHeapValid)
            {
                s32Ret = pstMmaCb->SetMiuProtectMMa(pstVcodecAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 1);
                VEN_KMSG("%s:%d SetMiuProtectMMa s32Ret=0x%x.\n", __FUNCTION__, 205, s32Ret);
            }
        }
        else
        {
            pstVcodecAttr->bMiuProtectHeapValid = 0;
        }
    }

    pstVcodecAttr->u8MiuProtectExecutedCnt++;
    CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);

    return 0;
}

int DrvVcodec40CodecMiuProtectDisable(EncMMACB *pstMmaCb)
{
    MhalVcodecAttr *pstVcodecAttr = &g_stMhalVcodecAttr;

    if (!pstMmaCb)
    {
        VEN_ERR("%s:%d no MMACB to use\n", __FUNCTION__, 225);
        return -1;
    }

    CamOsMutexLock(&pstVcodecAttr->vcodecNodeMutex);
    pstVcodecAttr->u8MiuProtectExecutedCnt--;

    if (pstVcodecAttr->u8MiuProtectExecutedCnt == 0 && pstVcodecAttr->bMiuProtectHeapValid)
    {
        int32 s32Ret;
        uint32 u32ProtectIdArray[2] = {0xC, 0x70};
        uint32 u32ProtectIdNum = 2;
        uint32 u32MiuProtectHeapDestoryValue = 0xFFFFFFFF;

        if (!pstMmaCb->SetMiuProtectMMa || !pstMmaCb->GetMMaHeapName)
        {
            VEN_ERR("%s:%d pfnMmaCb->SetMiuProtectMMa/GetMMaHeapName is null.\n", __FUNCTION__, 246);
            CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);
            return -1;
        }

        s32Ret = pstMmaCb->SetMiuProtectMMa(pstVcodecAttr->u8MMAHeapName, u32ProtectIdArray, u32ProtectIdNum, 0);
        VEN_KMSG("%s:%d disable SetMiuProtectMMa s32Ret=0x%x.\n", __FUNCTION__, 261, s32Ret);

        if (pstVcodecAttr->u32MaxMiuProtectHeapSize)
        {
            s32Ret = pstMmaCb->GetMMaHeapName(pstVcodecAttr->u8MMAHeapName, sizeof(pstVcodecAttr->u8MMAHeapName), 0,
                                              u32MiuProtectHeapDestoryValue);
            if (s32Ret)
                VEN_ERR("%s:%d destory mma_codec_heap, s32Ret=0x%x.\n", __FUNCTION__, 269, s32Ret);

            VEN_KMSG("%s:%d destory GetMMaHeapName=%s s32Ret=0x%x.\n", __FUNCTION__, 271, pstVcodecAttr->u8MMAHeapName,
                     s32Ret);
        }

        pstVcodecAttr->bMiuProtectHeapValid = 0;
        pstVcodecAttr->u32MaxMiuProtectHeapSize = 0;
        memset(pstVcodecAttr->u8MMAHeapName, 0, sizeof(pstVcodecAttr->u8MMAHeapName));
    }

    CamOsMutexUnlock(&pstVcodecAttr->vcodecNodeMutex);

    return 0;
}

int DrvVcodec40CodecDevPreset(uint32 u32InternalCodec3DevId)
{
    void *pRegVirtAddr;
    codec3_info_t *pstCodec3Device;
    struct venc_device *pstVencDev;
    MhalCodecDev *pstMhalCodecDev;

    pstMhalCodecDev = DrvVcodec40InternalDevId2MhalDevHandle(u32InternalCodec3DevId);
    pstVencDev = pstMhalCodecDev->pstVencDev;
    if (!pstVencDev)
        return 1;

    pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32InternalCodec3DevId);

    VEN_SETREG16(VCODEC_CLK_GATE_REG, 0x800);
    VEN_CLRREG16(VCODEC_CLK_SEL_REG, 0x1248);

    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_BRIGE_REG_IDX, pstVencDev);
    VEN_SETREG16(VEN_REG(pRegVirtAddr, 0x04), 0x8000);
    VEN_CLRREG16(VEN_REG(pRegVirtAddr, 0x31), 0xC000);

    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_BRIGE_REG_IDX, pstVencDev);
    VEN_CLRREG16(VEN_REG(pRegVirtAddr, 0x07), 0x60);

    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_GP_REG_IDX, pstVencDev);
    VEN_OUTREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[7]), 0xFE);

    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_BRIGE_REG_IDX, pstVencDev);
    VEN_OUTREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[4]), 0x6);
    VEN_OUTREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[5]), 0x4080);

    pRegVirtAddr = DrvVcodec40CodecDevGetRegVirt(E_VENC_GP_REG_IDX, pstVencDev);
    VEN_SETREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[11]), 0x1);
    VEN_SETREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[6]), 0xFE);
    VEN_CLRREG16(VEN_REG(pRegVirtAddr, pstVencDev->regOffset[6]), 0xFE);

    pstCodec3Device->stVencHwRingBlockOpt.s32VlcBlockEn = 0;
    pstCodec3Device->stVencHwRingBlockOpt.s32VlcRingEn = 0;
    pstCodec3Device->stVencHwRingBlockOpt.s32CinfoBlockEn = 0;
    pstCodec3Device->stVencHwRingBlockOpt.s32CinfoRingEn = 0;
    pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn = 1;
    pstCodec3Device->eChipId = CHIP_ID_I6C;

    if (DrvVcodecVdiUpdateMaxResAndSramSize(pstCodec3Device))
    {
        VEN_ERR("%s:%d _UpdateMaxResAndSramSize error.\n", __FUNCTION__, 448);
        return -1;
    }

    return 0;
}

int DrvVcodec40CodecLoadFirmware(uint32 u32InternalCodec3DevId)
{
    int s32Ret = 0;
    RetType eRetCode;
    unsigned int u32FileSize;
    CamFsRet_e eRet;
    void *pFd = NULL;

    if (g_u8CodecFwPath[0] != '\0')
    {
        eRet = CamFsOpen(&pFd, g_u8CodecFwPath, O_RDONLY, 0644);
        if (eRet == CAM_FS_OK)
        {
            VEN_KMSG("fw path %s\n", g_u8CodecFwPath);
            goto LOAD_FW;
        }
    }

    if (g_u8FwPath[0] != '\0')
    {
        eRet = CamFsOpen(&pFd, g_u8FwPath, O_RDONLY, 0644);
        if (eRet == CAM_FS_OK)
        {
            VEN_KMSG("g_u8FwPath %s\n", g_u8FwPath);
            goto LOAD_FW;
        }
    }

    eRet = CamFsOpen(&pFd, VCODEC_FW_PATH_DEFAULT, O_RDONLY, 0644);
    if (eRet == CAM_FS_OK)
    {
        VEN_KMSG("g_u8FwPath %s\n", VCODEC_FW_PATH_DEFAULT);
        goto LOAD_FW;
    }

    eRet = CamFsOpen(&pFd, VCODEC_FW_PATH_UT, O_RDONLY, 0644);
    if (eRet != CAM_FS_OK)
    {
        VEN_ERR("Open File Faild, PTR_ERR_filp=%ld path %s\n", PTR_ERR(pFd), VCODEC_FW_PATH_UT);
        return -1;
    }
    VEN_KMSG("g_u8FwPath %s", VCODEC_FW_PATH_UT);

LOAD_FW:
    u32FileSize = CamFsSeek(pFd, 0, SEEK_END);
    if (u32FileSize == 0 || u32FileSize > VCODEC_FW_MAX_SIZE)
    {
        VEN_ERR("file size err.\n");
        s32Ret = -1;
        goto EXIT;
    }

    CamFsSeek(pFd, 0, SEEK_SET);

    eRetCode = DrvVcodecVpuApiInitWithBitcode(u32InternalCodec3DevId, (const uint16 *)pFd, (u32FileSize + 1) >> 1);
    if (eRetCode != RETCODE_SUCCESS && eRetCode != RETCODE_CALLED_BEFORE)
    {
        VEN_ERR("Failed to vpu init with bitcode, ret: 0x%08x.\n", eRetCode);
        s32Ret = -1;
    }

EXIT:
    CamFsClose(pFd);

    return s32Ret;
}

inline void *DrvVcodec40CodecDevGetRegVirt(E_DTS_REG_BANK_IDX eIdx, struct venc_device *pstVencDev)
{
    void *pVirtAddr = NULL;

    if (eIdx < E_DTS_REG_IDX_MAX)
    {
        if (pstVencDev)
            pVirtAddr = (void *)((u32)pstVencDev->regBanks.base[eIdx] + VCODEC_IO_OFFSET);

        if (pstVencDev->regBase[eIdx] != pVirtAddr)
            VEN_ERR("error BRIGE_BASE regBanks.base %p regBase 0x%llx base_idx 0x%x.\n", pVirtAddr,
                    pstVencDev->regBase[eIdx], eIdx);
    }
    else if (eIdx < E_REG_BANK_IDX_MAX)
    {
        pVirtAddr = pstVencDev->regBase[eIdx];
    }
    else
    {
        VEN_ERR("%s %d: error eIdx %d\n", __FUNCTION__, 568, eIdx);
    }

    return pVirtAddr;
}

inline uint32 DrvVcodec40MhalDevId2CodecDevId(uint32 u32DevId, uint8 bIsVdecModule)
{
    uint32 u32Ret = 1;

    if (!bIsVdecModule && u32DevId == 0)
        u32Ret = 0;
    else
        VEN_ERR("%s:%d error u32DevId=0x%x bIsVdecModule=%d.\n", __FUNCTION__, 587, u32DevId, bIsVdecModule);

    return u32Ret;
}

inline uint32 DrvVcodec40CodecDevId2MhalDevId(uint32 u32InternalCodec3DevId, uint8 bIsVdecModule)
{
    uint32 u32Ret = bIsVdecModule ? VCODEC_MAX_VDEC_DEV : VCODEC_MAX_VENC_DEV;

    if (!bIsVdecModule && u32InternalCodec3DevId == 0)
        u32Ret = 0;
    else
        VEN_ERR("%s:%d error u32InternalCodec3DevId=0x%x bIsVdecModule=%d.\n", __FUNCTION__, 608, u32InternalCodec3DevId,
                bIsVdecModule);

    return u32Ret;
}

uint32 DrvVcodec40MhalDevHandle2DevId(void *pDev, uint8 bIsVdecModule)
{
    uint32 u32MaxDevNum = bIsVdecModule ? VCODEC_MAX_VDEC_DEV : VCODEC_MAX_VENC_DEV;
    uint32 u32Ret = 0;
    int i;

    if (!pDev)
        return 0;

    if (*(uint32 *)pDev != VCODEC_DEV_MAGIC && *(uint32 *)pDev <= u32MaxDevNum)
        return *(uint32 *)pDev;

    for (i = 0; i < u32MaxDevNum; i++)
    {
        if (pDev == (bIsVdecModule ? DrvVcodecAllocVdecDev(i) : DrvVcodecAllocVencDev(i)))
            return i;
    }

    VEN_ERR("%s:%d error hDev=0x%x, default return u32DevId=0.\n", __FUNCTION__, 637, pDev);

    return u32Ret;
}

MhalCodecDev *DrvVcodec40InternalDevId2MhalDevHandle(uint32 u32InternalDevId)
{
    int i;
    MhalCodecDev *pstMhalCodecDev;

    for (i = 0; i < VCODEC_MAX_VENC_DEV; i++)
    {
        pstMhalCodecDev = DrvVcodecGetVencDev(i);
        if (pstMhalCodecDev && pstMhalCodecDev->pstVencDev->u32InternalCodec3DevId == u32InternalDevId
            && pstMhalCodecDev->pstVencDev)
            return pstMhalCodecDev;
    }

    VEN_ERR("%s:%d error InternalDevId(%d) is invalid.\n", __FUNCTION__, 679, u32InternalDevId);

    return NULL;
}

int DrvVcodec40InitMhalCodecDev(uint8 bIsVdecDev, unsigned int u32InternalCodec3DevId, struct venc_device *pstVencDev)
{
    int s32Err = 0;
    uint32 u32DevId;
    MhalCodecDev *pstMhalCodecDev;

    u32DevId = DrvVcodec40CodecDevId2MhalDevId(u32InternalCodec3DevId, bIsVdecDev);

    if (bIsVdecDev)
        pstMhalCodecDev = DrvVcodecAllocVdecDev(u32DevId);
    else
        pstMhalCodecDev = DrvVcodecAllocVencDev(u32DevId);

    if (!pstMhalCodecDev)
    {
        VEN_ERR("%s:%d g_mhal_dev is null.\n", __FUNCTION__, 700);
        s32Err = -1;
    }

    if (u32InternalCodec3DevId == 0)
    {
        pstVencDev->regOffset[0] = 0x10;
        pstVencDev->regOffset[1] = 0x11;
        pstVencDev->regOffset[2] = 0x12;
        pstVencDev->regOffset[3] = 0x71;
        pstVencDev->regOffset[4] = 0x00;
        pstVencDev->regOffset[5] = 0x01;
        pstVencDev->regOffset[6] = 0x21;
        pstVencDev->regOffset[7] = 0x22;
        pstVencDev->regOffset[8] = 0x23;
        pstVencDev->regOffset[9] = 0x53;
        pstVencDev->regOffset[10] = 0x6D;
        pstVencDev->regOffset[11] = 0x26;
        pstVencDev->regOffset[12] = 0x30;

        pstVencDev->regBase[E_VPU_REG_IDX] = (void *)0xFD34D000;
        pstVencDev->regBase[E_VENC_BRIGE_REG_IDX] = (void *)0xFD2C5400;
        pstVencDev->regBase[E_HW_UART0_REG_IDX] = (void *)0xFD203C00;
        pstVencDev->regBase[E_HW_UART1_REG_IDX] = (void *)0xFD207800;
        pstVencDev->regBase[E_VENC_GP_REG_IDX] = (void *)0xFD2C5400;
        pstVencDev->regBase[E_MCM_REG_IDX] = (void *)0xFD228200;
        pstVencDev->regBase[E_VENC_CLK_REG_IDX] = (void *)0xFD207E00;
    }
    else
    {
        VEN_ERR("%s:%d error u32InternalCodec3DevId=%d.\n", __FUNCTION__, 814, u32InternalCodec3DevId);
    }

    pstVencDev->u32DevId = u32DevId;
    pstVencDev->u32InternalCodec3DevId = u32InternalCodec3DevId;
    pstMhalCodecDev->pstVencDev = pstVencDev;
    pstMhalCodecDev->u8SpecCheckNeed = _DrvVencCheckSpecDisable();

    return s32Err;
}

uint32 DrvVcodec40IrqNum2InternalDevId(int s32Irq, MhalCodecDev **ppstMhalVencDev, MhalCodecDev **ppstMhalVdecDev)
{
    int i;
    uint32 u32InternalDevId = 1;

    *ppstMhalVencDev = NULL;
    *ppstMhalVdecDev = NULL;

    for (i = 0; i < VCODEC_MAX_VENC_DEV; i++)
    {
        MhalCodecDev *pstMhalCodecDev = DrvVcodecGetVencDev(i);

        if (pstMhalCodecDev && pstMhalCodecDev->pstVencDev && pstMhalCodecDev->pstVencDev->mheIrq == s32Irq)
        {
            *ppstMhalVencDev = pstMhalCodecDev;
            return i;
        }
    }

    VEN_ERR("%s:%d invalid irq=%d, Ven:%p vdec:%p.\n", __FUNCTION__, 862, s32Irq, *ppstMhalVencDev, *ppstMhalVdecDev);

    return u32InternalDevId;
}
