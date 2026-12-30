#include "cam_os_wrapper.h"
#include "../../inc/vif_log.h"

void VIFLogSetEn(int id, int en);
unsigned int VIFLogGetEn(void);

static u32 g_uLogEn = VIF_LOG_LV_DBG | VIF_LOG_LV_ERR;

static u32 g_pdbgEn;

void VIFLogSetEn(int id, int en)
{
    u32 mask = id;

    if (en)
        g_uLogEn |= mask;
    else
        g_uLogEn &= ~mask;
}

unsigned int VIFLogGetEn(void)
{
    return g_uLogEn;
}

void VIFPipeDbgSetEn(u8 nPipe, u8 bEn)
{
    if (bEn)
        g_pdbgEn |= 1 << nPipe;
    else
        g_pdbgEn &= ~(1 << nPipe);
}

int VIFPipeDbgGetEn(u8 nPipe)
{
    return g_pdbgEn & (1 << nPipe);
}
