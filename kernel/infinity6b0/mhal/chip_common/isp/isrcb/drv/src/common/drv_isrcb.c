#include "../../pub/drv_isrcb.h"

int ISRCB_EarlyInit(void);
ISRCB_Handle ISRCB_RegisterCallback(ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData);
void ISRCB_UnRegisterCallback(ISRCB_Handle hHnd);
void ISRCB_Proc(ISRCB_ID_e eID);

typedef struct
{
    void *pData;
    ISRCB_fp fpISRCB;
} CBInfo_t;

CBInfo_t g_CBInfo[36][8];

int ISRCB_EarlyInit(void)
{
    int nID, n;

    for (nID = 0; nID < 36; ++nID)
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
    *(u32 *)((int)hHnd + 4) = 0;
    *(u32 *)hHnd = 0;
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
