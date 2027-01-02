#include "../drv_isrcb.h"
#include "cam_os_wrapper.h"

typedef struct
{
    void *pData;
    ISRCB_fp fpISRCB;
    void *pDevId;
} CBInfo_t;

CBInfo_t g_cbInfo[1][101][8];

int DRV_ISRCB_EarlyInit(void)
{
    CBInfo_t(*paaCVar1) [101] [8];
    int iVar2;
    int iVar3;
    CBInfo_t *pCVar4;
    paaCVar1 = g_cbInfo;
    iVar3 = 0;
    do
    {
        iVar2 = 0;
        pCVar4 = (CBInfo_t *)paaCVar1;
        do
        {
            iVar2 = iVar2 + 1;
            (*(CBInfo_t (*) [8])&pCVar4->pData)[0].pData = NULL;
            pCVar4->fpISRCB = (ISRCB_fp)0x0;
            pCVar4->pDevId = NULL;
            pCVar4 = pCVar4 + 1;
        } while (iVar2 != 8);
        iVar3 = iVar3 + 1;
        paaCVar1 = (CBInfo_t (*) [101] [8])((int)paaCVar1 + 0x60);
    } while (iVar3 != 0x65);
    return 0;
}

ISRCB_Handle DRV_ISRCB_RegisterCallback(u32 nDevId, ISRCB_ID_e eID, ISRCB_fp fpCB, void *pData, void *pDevId)
{
    int iVar1;
    CBInfo_t *pCVar2;

    iVar1 = 0;
    pCVar2 = g_cbInfo[nDevId][eID];
    do
    {
        if (pCVar2->fpISRCB == (ISRCB_fp)0x0)
        {
            g_cbInfo[nDevId][eID][iVar1].pData = pData;
            g_cbInfo[nDevId][eID][iVar1].fpISRCB = fpCB;
            g_cbInfo[nDevId][eID][iVar1].pDevId = pDevId;
            return g_cbInfo[nDevId][eID] + iVar1;
        }
        iVar1 = iVar1 + 1;
        pCVar2 = pCVar2 + 1;
    } while (iVar1 != 8);
    return (ISRCB_Handle)0x0;
}

void DRV_ISRCB_UnRegisterCallback(ISRCB_Handle hHnd)
{
    *(u32 *)hHnd = 0;
    *(u32 *)((int)hHnd + 4) = 0;
    *(u32 *)((int)hHnd + 8) = 0;
}

void DRV_ISRCB_Proc(u32 nDevId, ISRCB_ID_e eID)
{
    CBInfo_t *pCVar1;
    int iVar2;

    iVar2 = 0;
    pCVar1 = g_cbInfo[nDevId][eID];
    do
    {
        if (pCVar1->fpISRCB != (ISRCB_fp)0x0)
            (*pCVar1->fpISRCB)(((CBInfo_t *)&pCVar1->pData)->pData,pCVar1->pDevId);
        iVar2 = iVar2 + 1;
        pCVar1 = pCVar1 + 1;
    } while (iVar2 != 8);
}

