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

CBInfo_t g_CBInfo[37][8];

int ISRCB_EarlyInit(void)
{
    CBInfo_t (*paCVar1) [8];
    CBInfo_t *pCVar2;
    int iVar3;
    int iVar4;
    paCVar1 = g_CBInfo;
    iVar4 = 0;
    do
    {
        iVar3 = 0;
        pCVar2 = *paCVar1;
        do
        {
            iVar3 = iVar3 + 1;
            pCVar2->fpISRCB = (ISRCB_fp)0x0;
            ((CBInfo_t *)&pCVar2->pData)->pData = NULL;
            pCVar2 = pCVar2 + 1;
        } while (iVar3 != 8);
        iVar4 = iVar4 + 1;
        paCVar1 = (CBInfo_t (*) [8])((int)paCVar1 + 0x40);
    } while (iVar4 != 0x25);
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
