#include <stdarg.h>
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "hal_vcodec_common.h"
#include "venc_macros.h"

int g_s32VenMemProbeAllcCnt;
int g_s32VenMemAllcReleaseCnt;

#define VEN_LOG_LEN 256

#define VCODEC_REG16(base, reg) (*(volatile uint16 *)((char *)(base) + ((reg) << 2)))
#define VCODEC_REG32(base, reg) (*(volatile uint32 *)((char *)(base) + ((reg) << 2)))

#define VEN_LOG(tag, fmt)                                                            \
    do                                                                               \
    {                                                                                \
        char    u8Str[VEN_LOG_LEN];                                                  \
        int     s32BufLen = VEN_LOG_LEN;                                             \
        int     s32TagLen;                                                           \
        int     s32Ret;                                                              \
        va_list stVaList;                                                            \
        s32Ret    = CamOsSnprintf(u8Str, s32BufLen, tag);                            \
        s32TagLen = (s32Ret < 0 || s32Ret >= s32BufLen) ? 0 : s32Ret;                \
        va_start(stVaList, fmt);                                                     \
        CamOsVsnprintf(u8Str + s32TagLen, s32BufLen - s32TagLen, fmt, stVaList);     \
        va_end(stVaList);                                                            \
        CamOsPrintString(u8Str);                                                     \
    } while (0)

uint32 g_u32VenLogLevel = 1;

void HAL_VCODEC_COMMON_VenLogOutKmsg(char *pu8Fmt, ...);
void HAL_VCODEC_COMMON_VenLogI(char *pu8Fmt, ...);
void HAL_VCODEC_COMMON_VenLogD(char *pu8Fmt, ...);
void HAL_VCODEC_COMMON_DumpReg(uint32 u32LogLevel, uint64 u64BankAddr, const char *pu8Msg);
int32 HAL_VCODEC_COMMON_CheckVer(const char *pu8Name, uint32 u32SizeA, uint32 u32SizeB, uint32 u32VerA, uint32 u32VerB);

void HAL_VCODEC_COMMON_VenLogOut(char *pu8Fmt, ...)
{
    VEN_LOG("[ven-m]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogOutKmsg(char *pu8Fmt, ...)
{
    VEN_LOG("\0017[ven-k]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogE(char *pu8Fmt, ...)
{
    VEN_LOG("[ven-e]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogW(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 1)
        VEN_LOG("[ven-w]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogKmsg(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 2)
        VEN_LOG("[ven-w]", pu8Fmt);
    else if (g_u32VenLogLevel >= 1)
        VEN_LOG("\0017[ven-k]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogI(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 3)
        VEN_LOG("[ven-i]", pu8Fmt);
}

void HAL_VCODEC_COMMON_VenLogD(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 4)
        VEN_LOG("[ven-d]", pu8Fmt);
}

void HAL_VCODEC_COMMON_DumpReg(uint32 u32LogLevel, uint64 u64BankAddr, const char *pu8Msg)
{
    void *pBaseAddr = (void *)(uint32)u64BankAddr;
    int i;

    if (u32LogLevel > g_u32VenLogLevel)
        return;
    HAL_VCODEC_COMMON_VenLogOutKmsg("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    HAL_VCODEC_COMMON_VenLogOutKmsg("BANK: 0x%llx\n", u64BankAddr);
    HAL_VCODEC_COMMON_VenLogOutKmsg("      0x0000 0x0001 0x0002 0x0003 0x0004 0x0005 0x0006 0x0007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        HAL_VCODEC_COMMON_VenLogOutKmsg("0x%.2x: 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x\n", i, VCODEC_REG16(pBaseAddr, i + 0), VCODEC_REG16(pBaseAddr, i + 1), VCODEC_REG16(pBaseAddr, i + 2), VCODEC_REG16(pBaseAddr, i + 3), VCODEC_REG16(pBaseAddr, i + 4), VCODEC_REG16(pBaseAddr, i + 5), VCODEC_REG16(pBaseAddr, i + 6), VCODEC_REG16(pBaseAddr, i + 7));
    }
}

void HAL_VCODEC_COMMON_DumpRegx16(void *pBaseAddr, const char *pu8Msg)
{
    int i;

    HAL_VCODEC_COMMON_VenLogOut("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    HAL_VCODEC_COMMON_VenLogOut("Addr: (0x%px)->bank: 0x%x\n", pBaseAddr, ((uint32)pBaseAddr >> 9) & 0x7fff);
    HAL_VCODEC_COMMON_VenLogOut("      0x0000 0x0001 0x0002 0x0003 0x0004 0x0005 0x0006 0x0007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        HAL_VCODEC_COMMON_VenLogOut("0x%.2x: 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x\n", i, VCODEC_REG16(pBaseAddr, i + 0), VCODEC_REG16(pBaseAddr, i + 1), VCODEC_REG16(pBaseAddr, i + 2), VCODEC_REG16(pBaseAddr, i + 3), VCODEC_REG16(pBaseAddr, i + 4), VCODEC_REG16(pBaseAddr, i + 5), VCODEC_REG16(pBaseAddr, i + 6), VCODEC_REG16(pBaseAddr, i + 7));
    }
}

void HAL_VCODEC_COMMON_DumpRegx32(void *pBaseAddr, const char *pu8Msg)
{
    int i;

    HAL_VCODEC_COMMON_VenLogOut("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    HAL_VCODEC_COMMON_VenLogOut("Addr: (0x%px)->bank: 0x%x\n", pBaseAddr, ((uint32)pBaseAddr >> 9) & 0x7fff);
    HAL_VCODEC_COMMON_VenLogOut("      0x00000000 0x00000001 0x00000002 0x00000003 0x00000004 0x00000005 0x00000006 0x00000007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        HAL_VCODEC_COMMON_VenLogOut("0x%.2x: 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x\n", i, VCODEC_REG32(pBaseAddr, i + 0), VCODEC_REG32(pBaseAddr, i + 1), VCODEC_REG32(pBaseAddr, i + 2), VCODEC_REG32(pBaseAddr, i + 3), VCODEC_REG32(pBaseAddr, i + 4), VCODEC_REG32(pBaseAddr, i + 5), VCODEC_REG32(pBaseAddr, i + 6), VCODEC_REG32(pBaseAddr, i + 7));
    }
}

int32 HAL_VCODEC_COMMON_CheckVer(const char *pu8Name, uint32 u32SizeA, uint32 u32SizeB, uint32 u32VerA, uint32 u32VerB)
{
    if (u32SizeA != u32SizeB || u32VerA != u32VerB)
    {
        HAL_VCODEC_COMMON_VenLogE("%s,parameter size:(%u vs %u) version:(%u vs %u) does not match\n", pu8Name, u32SizeA, u32SizeB, u32VerA, u32VerB);
        return -1;
    }
    return 0;
}

static uint32 _HAL_VCODEC_COMMON_ConvertToDat(char *pu8OutputAddr, char *pu8InputAddr, uint32 u32Size)
{
    int        i;
    int        t1, t2;
    const char u8hexDigits[] = "0123456789abcdef";

    if (pu8InputAddr == NULL)
    {
        return 0;
    }
    for (i = 0; i < u32Size; i++)
    {
        t1                       = (pu8InputAddr[i] & 0xF0) >> 4;
        t2                       = pu8InputAddr[i] & 0x0F;
        pu8OutputAddr[i * 2]     = u8hexDigits[t1];
        pu8OutputAddr[i * 2 + 1] = u8hexDigits[t2];
    }
    pu8OutputAddr[u32Size * 2] = '\n';
    return u32Size * 2 + 1;
}

void HAL_VCODEC_COMMON_WriteAddrCfg(char *u8FileName, char *pDatFileName, uint64 u64Phyaddr)
{
    char    u8TempBuf[128] = {0};
    CamFsFd pu8Fd          = NULL;
    int32   s32WriteLen;

    if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("Open %s FAIL\n", u8FileName);
        return;
    }
    CamOsMemset(u8TempBuf, 0, sizeof(u8TempBuf));
    CamOsSprintf(u8TempBuf, "%s 0x%llx\n", pDatFileName, u64Phyaddr >> 4);
    CamFsSeek(pu8Fd, 0, CAM_FS_SEEK_END);
    s32WriteLen = CamFsWrite(pu8Fd, u8TempBuf, CamOsStrlen(u8TempBuf));
    if (s32WriteLen <= 0)
    {
        HAL_VCODEC_COMMON_VenLogE("s32WriteLen= %d\n", s32WriteLen);
    }
    CamFsClose(pu8Fd);
}

void HAL_VCODEC_COMMON_DumpBuffer(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, HAL_VCODEC_COMMON_MMACB_t *pstVcodecMmaCb)
{
    CamFsFd pu8Fd = NULL;
    int32 s32WriteLen;
    void *pMapAddr;
    void *pDumpVirtAddr;
    uint64 u64AlignPhyAddr;
    uint32 u32AlignedBufSize;

    if (u8FileName == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("File path NULL\n");
        return;
    }
    if (u32Filelen == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("the size of file is invalid\n");
        return;
    }
    HAL_VCODEC_COMMON_VenLogOut("dump:%s, size is %d\n", u8FileName, u32Filelen);
    if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("Open %s FAIL\n", u8FileName);
        return;
    }
    if (pVirAddr == NULL)
    {
        if (u64PhyAddr == 0)
        {
            HAL_VCODEC_COMMON_VenLogE("VirAddr and PHY_ADDR NULL\n");
            CamFsClose(pu8Fd);
            return;
        }
        pMapAddr        = NULL;
        u64AlignPhyAddr = u64PhyAddr & ~(uint64)0x3f;
        if (pstVcodecMmaCb && pstVcodecMmaCb->Map && pstVcodecMmaCb->Unmap)
        {
            u32AlignedBufSize = (u32BufSize + 0x3f + (uint32)(u64PhyAddr & 0x3f)) & ~0x3f;
            pMapAddr          = pstVcodecMmaCb->Map(u64AlignPhyAddr, u32AlignedBufSize, 0);
        }
        else
        {
            HAL_VCODEC_COMMON_VenLogE("mi_sys_Vmap isn't use, need check and refine\n");
        }
        if (pMapAddr == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("Map VirAddr FAIL\n");
            goto exit;
        }
        pDumpVirtAddr = (char *)pMapAddr + (uint32)(u64PhyAddr & 0x3f);
        s32WriteLen   = CamFsWrite(pu8Fd, pDumpVirtAddr, u32Filelen);
        if (s32WriteLen <= 0)
            HAL_VCODEC_COMMON_VenLogE("s32WriteLen= %d,pDumpVirtAddr=%px\n", s32WriteLen, pDumpVirtAddr);
        CamFsClose(pu8Fd);
        pstVcodecMmaCb->Unmap(pMapAddr);
        return;
    }
    s32WriteLen = CamFsWrite(pu8Fd, pVirAddr, u32Filelen);
    if (s32WriteLen <= 0)
        HAL_VCODEC_COMMON_VenLogE("s32WriteLen= %d,pVirtAddr=%px\n", s32WriteLen, pVirAddr);
exit:
    CamFsClose(pu8Fd);
}

void HAL_VCODEC_COMMON_DumpBufferDat(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, HAL_VCODEC_COMMON_MMACB_t *pstVcodecMmaCb)
{
    CamFsFd pu8Fd = NULL;
    int32   s32WriteLen;
    int     i;
    char    u8DataBuf[128] = {0};
    void *  pDumpVirtAddr  = pVirAddr;
    void *  pMapAddr       = NULL;

    if (u8FileName == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("File path NULL\n");
        return;
    }
    if (u32Filelen == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("the size of file is invalid\n");
        return;
    }
    HAL_VCODEC_COMMON_VenLogOut("dump:%s, size is %d\n", u8FileName, u32Filelen);
    if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("Open %s FAIL\n", u8FileName);
        return;
    }
    if (pDumpVirtAddr == NULL && u64PhyAddr)
    {
        uint64 u64AlignPhyAddr = u64PhyAddr & ~(uint64)0x3f;
        uint32 u32AlignedBufSize;

        if (pstVcodecMmaCb && pstVcodecMmaCb->Map && pstVcodecMmaCb->Unmap)
        {
            u32AlignedBufSize = (u32BufSize + 0x3f + (uint32)(u64PhyAddr & 0x3f)) & ~0x3f;
            pMapAddr          = pstVcodecMmaCb->Map(u64AlignPhyAddr, u32AlignedBufSize, 0);
        }
        else
        {
            HAL_VCODEC_COMMON_VenLogE("mi_sys_Vmap isn't use, need check and refine\n");
        }
        if (pMapAddr == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("Map VirAddr FAIL\n");
            goto exit;
        }
        pDumpVirtAddr = (char *)pMapAddr + (uint32)(u64PhyAddr & 0x3f);
    }
    if (pDumpVirtAddr)
    {
        int ext = u32Filelen % 16;
        int n;

        for (i = 0; i < u32Filelen / 16 * 16; i += 16)
        {
            n           = _HAL_VCODEC_COMMON_ConvertToDat(u8DataBuf, (char *)pDumpVirtAddr + i, 16);
            s32WriteLen = CamFsWrite(pu8Fd, u8DataBuf, n);
            if (s32WriteLen <= 0)
            {
                HAL_VCODEC_COMMON_VenLogE("s32WriteLen= %d,pDumpVirtAddr=%px\n", s32WriteLen, pDumpVirtAddr);
            }
        }
        n = _HAL_VCODEC_COMMON_ConvertToDat(u8DataBuf, (char *)pDumpVirtAddr + (u32Filelen - ext), ext);
        CamFsWrite(pu8Fd, u8DataBuf, n);
        if (pMapAddr != NULL)
        {
            pstVcodecMmaCb->Unmap(pMapAddr);
        }
    }
exit:
    CamFsClose(pu8Fd);
}
