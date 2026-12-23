#include "cam_os_wrapper.h"
#include "../../inc/vif_log.h"

void VIFLogSetEn(int id, int en);
unsigned int VIFLogGetEn(void);
void VIFPipeDbgSetEn(u8 pipe, u8 en);
u32 VIFPipeDbgGetEn(u8 pipe);

static u32 g_uLogEn = 0x3;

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

void VIFPipeDbgSetEn(u8 pipe, u8 en)
{
    u32 mask = 1 << pipe;

    if (en)
        g_pdbgEn |= mask;
    else
        g_pdbgEn &= ~mask;
}

u32 VIFPipeDbgGetEn(u8 pipe)
{
    return g_pdbgEn & (1 << pipe);
}
