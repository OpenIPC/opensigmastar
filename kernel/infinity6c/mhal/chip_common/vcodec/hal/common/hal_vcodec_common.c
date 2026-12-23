#include "cam_os_wrapper.h"
#include "inc/mhve_def.h"
#include "inc/hal_vcodec_common.h"
#include <linux/types.h>

#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VCODEC_BANK_TO_ADDR(bank) (0xFD000000 + ((bank) << 9))
#define VCODEC_INREG16(addr)      (*(volatile unsigned short *)(addr))

void HalVcodecDumpReg(u64 u64Bank, const char *pu8Msg);

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_DEFAULT;

void HalVcodecDumpReg(u64 u64Bank, const char *pu8Msg)
{
    int i;
    u32 uBaseAddr;

    VEN_MSG("***** DUMP REG (%s)******\n", pu8Msg ? pu8Msg : "nil");

    uBaseAddr = (u32)VCODEC_BANK_TO_ADDR(u64Bank);

    VEN_MSG("BANK: 0x%.4x(0x%x)\n", u64Bank, uBaseAddr);
    VEN_MSG("      0x0000 0x0001 0x0002 0x0003 0x0004 0x0005 0x0006 0x0007\n");

    for (i = 0; i < 0x80; i += 8)
    {
        VEN_MSG("0x%.2x: 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x 0x%.4x\n", i,
                VCODEC_INREG16(uBaseAddr + ((i + 0) << 2)), VCODEC_INREG16(uBaseAddr + ((i + 1) << 2)),
                VCODEC_INREG16(uBaseAddr + ((i + 2) << 2)), VCODEC_INREG16(uBaseAddr + ((i + 3) << 2)),
                VCODEC_INREG16(uBaseAddr + ((i + 4) << 2)), VCODEC_INREG16(uBaseAddr + ((i + 5) << 2)),
                VCODEC_INREG16(uBaseAddr + ((i + 6) << 2)), VCODEC_INREG16(uBaseAddr + ((i + 7) << 2)));
    }
}
