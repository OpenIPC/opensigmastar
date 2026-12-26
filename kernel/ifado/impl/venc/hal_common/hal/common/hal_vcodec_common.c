#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "inc/hal_vcodec_common.h"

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
        s32Ret = CamOsSnprintf(u8Str, s32BufLen, tag);                               \
        if (s32Ret < 0)                                                              \
            s32Ret = 0;                                                              \
        s32TagLen = s32Ret >= s32BufLen ? 0 : s32Ret;                                \
        va_start(stVaList, fmt);                                                     \
        CamOsVsnprintf(u8Str + s32TagLen, s32BufLen - s32TagLen, fmt, stVaList);     \
        va_end(stVaList);                                                            \
        CamOsPrintString(u8Str);                                                     \
    } while (0)

uint32 g_u32VenLogLevel = 1;

void VenLogOutKmsg(char *pu8Fmt, ...);
void VenLogI(char *pu8Fmt, ...);
void VenLogD(char *pu8Fmt, ...);
void HalVcodecDumpReg(uint32 u32LogLevel, uint64 u64BankAddr, const char *pu8Msg);
int32 HalVcodecCheckVer(const char *pu8Name, uint32 u32SizeA, uint32 u32SizeB, uint32 u32VerA, uint32 u32VerB);

void VenLogOut(char *pu8Fmt, ...)
{
    VEN_LOG("[ven-m]", pu8Fmt);
}

void VenLogOutKmsg(char *pu8Fmt, ...)
{
    VEN_LOG("\0017[ven-k]", pu8Fmt);
}

void VenLogE(char *pu8Fmt, ...)
{
    VEN_LOG("[ven-e]", pu8Fmt);
}

void VenLogW(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 1)
        VEN_LOG("[ven-w]", pu8Fmt);
}

void VenLogKmsg(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 2)
        VEN_LOG("[ven-k]", pu8Fmt);
    else if (g_u32VenLogLevel >= 1)
        VEN_LOG("\0017[ven-k]", pu8Fmt);
}

void VenLogI(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 3)
        VEN_LOG("[ven-i]", pu8Fmt);
}

void VenLogD(char *pu8Fmt, ...)
{
    if (g_u32VenLogLevel >= 4)
        VEN_LOG("[ven-d]", pu8Fmt);
}

void HalVcodecDumpReg(uint32 u32LogLevel, uint64 u64BankAddr, const char *pu8Msg)
{
    void *pBaseAddr = (void *)(uint32)u64BankAddr;
    int i;

    if (u32LogLevel > g_u32VenLogLevel)
        return;
    VenLogOutKmsg("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    VenLogOutKmsg("BANK: 0x%llx\n", u64BankAddr);
    VenLogOutKmsg("      0x0000 0x0001 0x0002 0x0003 0x0004 0x0005 0x0006 0x0007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        VenLogOutKmsg("0x%.2x: 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x\n", i, VCODEC_REG16(pBaseAddr, i + 0), VCODEC_REG16(pBaseAddr, i + 1), VCODEC_REG16(pBaseAddr, i + 2), VCODEC_REG16(pBaseAddr, i + 3), VCODEC_REG16(pBaseAddr, i + 4), VCODEC_REG16(pBaseAddr, i + 5), VCODEC_REG16(pBaseAddr, i + 6), VCODEC_REG16(pBaseAddr, i + 7));
    }
}

void HalVcodecDumpRegx16(void *pBaseAddr, const char *pu8Msg)
{
    int i;

    VenLogOut("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    VenLogOut("Addr: (0x%px)->bank: 0x%x\n", pBaseAddr, ((uint32)pBaseAddr >> 9) & 0x7fff);
    VenLogOut("      0x0000 0x0001 0x0002 0x0003 0x0004 0x0005 0x0006 0x0007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        VenLogOut("0x%.2x: 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x\n", i, VCODEC_REG16(pBaseAddr, i + 0), VCODEC_REG16(pBaseAddr, i + 1), VCODEC_REG16(pBaseAddr, i + 2), VCODEC_REG16(pBaseAddr, i + 3), VCODEC_REG16(pBaseAddr, i + 4), VCODEC_REG16(pBaseAddr, i + 5), VCODEC_REG16(pBaseAddr, i + 6), VCODEC_REG16(pBaseAddr, i + 7));
    }
}

void HalVcodecDumpRegx32(void *pBaseAddr, const char *pu8Msg)
{
    int i;

    VenLogOut("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");
    VenLogOut("Addr: (0x%px)->bank: 0x%x\n", pBaseAddr, ((uint32)pBaseAddr >> 9) & 0x7fff);
    VenLogOut("      0x00000000 0x00000001 0x00000002 0x00000003 0x00000004 0x00000005 0x00000006 0x00000007\n");
    for (i = 0; i < 0x80; i += 8)
    {
        VenLogOut("0x%.2x: 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x 0x%.8x\n", i, VCODEC_REG32(pBaseAddr, i + 0), VCODEC_REG32(pBaseAddr, i + 1), VCODEC_REG32(pBaseAddr, i + 2), VCODEC_REG32(pBaseAddr, i + 3), VCODEC_REG32(pBaseAddr, i + 4), VCODEC_REG32(pBaseAddr, i + 5), VCODEC_REG32(pBaseAddr, i + 6), VCODEC_REG32(pBaseAddr, i + 7));
    }
}

int32 HalVcodecCheckVer(const char *pu8Name, uint32 u32SizeA, uint32 u32SizeB, uint32 u32VerA, uint32 u32VerB)
{
    if (u32SizeA != u32SizeB || u32VerA != u32VerB)
    {
        VenLogE("%s,parameter size:(%u vs %u) version:(%u vs %u) does not match\n", pu8Name, u32SizeA, u32SizeB, u32VerA, u32VerB);
        return -1;
    }
    return 0;
}

void HalVcodecDumpBuffer(char *u8FileName, uint32 u32Filelen, uint64 u64PhyAddr, void *pVirAddr, uint32 u32BufSize, EncMMACB *pstVcodecMmaCb)
{
    CamFsFd pu8Fd = NULL;
    int32 s32WriteLen;
    void *pMapAddr;
    void *pDumpVirtAddr;
    uint64 u64AlignPhyAddr;
    uint32 u32AlignedBufSize;

    if (u8FileName == NULL)
    {
        VenLogE("File path NULL\n");
        return;
    }
    if (u32Filelen == 0)
    {
        VenLogE("the size of file is invalid\n");
        return;
    }
    VenLogOut("dump:%s, size is %d\n", u8FileName, u32Filelen);
    if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        VenLogE("Open %s FAIL\n", u8FileName);
        return;
    }
    if (pVirAddr == NULL)
    {
        if (u64PhyAddr == 0)
        {
            VenLogE("VirAddr and PhyAddr NULL\n");
            goto exit;
        }
        pMapAddr        = NULL;
        u64AlignPhyAddr = u64PhyAddr & 0xfffff000;
        if (pstVcodecMmaCb && pstVcodecMmaCb->Map && pstVcodecMmaCb->Unmap)
        {
            u32AlignedBufSize = (u32BufSize + 0xfff + (uint32)(u64PhyAddr & 0xfff)) & 0xfffff000;
            pMapAddr          = pstVcodecMmaCb->Map(u64AlignPhyAddr, u32AlignedBufSize, 0);
        }
        else
        {
            VenLogE("mi_sys_Vmap isn't use, need check and refine\n");
        }
        if (pMapAddr == NULL)
        {
            VenLogE("Map VirAddr FAIL\n");
            goto exit;
        }
        pDumpVirtAddr = (char *)pMapAddr + (uint32)(u64PhyAddr & 0xfff);
        s32WriteLen   = CamFsWrite(pu8Fd, pDumpVirtAddr, u32Filelen);
        if (s32WriteLen <= 0)
            VenLogE("s32WriteLen= %d,pDumpVirtAddr=%px\n", s32WriteLen, pDumpVirtAddr);
        CamFsClose(pu8Fd);
        pstVcodecMmaCb->Unmap(pMapAddr);
        return;
    }
    s32WriteLen = CamFsWrite(pu8Fd, pVirAddr, u32Filelen);
    if (s32WriteLen <= 0)
        VenLogE("s32WriteLen= %d,pVirtAddr=%px\n", s32WriteLen, pVirAddr);
exit:
    CamFsClose(pu8Fd);
}
