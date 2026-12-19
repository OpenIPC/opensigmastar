#include "cam_os_wrapper.h"
#include "../../pub/drv_isrcb.h"

typedef struct
{
    void *pData;
    ISRCB_fp fpISRCB;
} CBInfo_t;

CBInfo_t g_CBInfo[60][8];

int ISRCB_EarlyInit(void)
{
    int nID, n;

    for (nID = 0; nID < 60; ++nID)
    {
        for (n = 0; n < 8; ++n)
        {
            g_CBInfo[nID][n].fpISRCB = NULL;
            g_CBInfo[nID][n].pData = NULL;
        }
    }
    return 0;
}

ISRCB_Handle ISRCB_RegisterCallback(ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData)
{
    int n;

    for (n = 0; n < 8; ++n)
    {
        if (g_CBInfo[eID][n].fpISRCB == NULL)
        {
            g_CBInfo[eID][n].pData = pData;
            g_CBInfo[eID][n].fpISRCB = fpCB;
            return (ISRCB_Handle)&g_CBInfo[eID][n];
        }
    }
    return NULL;
}

void ISRCB_UnRegisterCallback(ISRCB_Handle hHnd)
{
    CBInfo_t *pInfo = (CBInfo_t *)hHnd;

    pInfo->pData = NULL;
    pInfo->fpISRCB = NULL;
}

void ISRCB_Proc(ISRCB_ID_e eID)
{
    int n;

    for (n = 0; n < 8; ++n)
    {
        if (g_CBInfo[eID][n].fpISRCB)
            g_CBInfo[eID][n].fpISRCB(g_CBInfo[eID][n].pData);
    }
}
