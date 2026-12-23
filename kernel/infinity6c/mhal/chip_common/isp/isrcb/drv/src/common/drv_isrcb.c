#include "cam_os_wrapper.h"
#include "../../pub/drv_isrcb.h"

int ISRCB_EarlyInit(void);
ISRCB_Handle ISRCB_RegisterCallback(u32 nDevId, ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData, void *pDevId);
void ISRCB_UnRegisterCallback(ISRCB_Handle hHnd);
void ISRCB_Proc(u32 nDevId, ISRCB_ID_e eID);

int ISRCB_EarlyInit(void)
{
    return 0;
}

ISRCB_Handle ISRCB_RegisterCallback(u32 nDevId, ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData, void *pDevId)
{
    return NULL;
}

void ISRCB_UnRegisterCallback(ISRCB_Handle hHnd)
{
}

void ISRCB_Proc(u32 nDevId, ISRCB_ID_e eID)
{
}
