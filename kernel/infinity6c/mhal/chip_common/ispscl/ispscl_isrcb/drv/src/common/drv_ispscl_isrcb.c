#include "cam_os_wrapper.h"
#include "../../pub/drv_ispscl_isrcb.h"

#define ISPSCL_ISRCB_DEV_MAX 1
#define ISPSCL_ISRCB_CB_MAX  8

typedef struct
{
    void *pData;
    ISPSCL_ISRCB_fp fpISRCB;
    void *pDevId;
} CBInfo_t;

CBInfo_t g_ISPSCL_CBInfo[ISPSCL_ISRCB_DEV_MAX][101][ISPSCL_ISRCB_CB_MAX];

int ISPSCL_ISRCB_EarlyInit(void);

int ISPSCL_ISRCB_EarlyInit(void)
{
    int n;
    int nID;
    u32 nDevId;

    for (nDevId = 0; nDevId < ISPSCL_ISRCB_DEV_MAX; nDevId++)
    {
        for (nID = 0; nID < 101; nID++)
        {
            for (n = 0; n < ISPSCL_ISRCB_CB_MAX; n++)
            {
                g_ISPSCL_CBInfo[nDevId][nID][n].pData = NULL;
                g_ISPSCL_CBInfo[nDevId][nID][n].fpISRCB = NULL;
                g_ISPSCL_CBInfo[nDevId][nID][n].pDevId = NULL;
            }
        }
    }

    return 0;
}
EXPORT_SYMBOL(ISPSCL_ISRCB_EarlyInit);

ISPSCL_ISRCB_Handle ISPSCL_ISRCB_RegisterCallback(u32 nDevId, ISPSCL_ISRCB_ID_e eID, ISPSCL_ISRCB_fp fpCB, void *pData, void *pDevId)
{
    int n;

    if (nDevId >= ISPSCL_ISRCB_DEV_MAX)
        return NULL;

    for (n = 0; n < ISPSCL_ISRCB_CB_MAX; n++)
    {
        if (g_ISPSCL_CBInfo[nDevId][eID][n].fpISRCB == NULL)
        {
            g_ISPSCL_CBInfo[nDevId][eID][n].fpISRCB = fpCB;
            g_ISPSCL_CBInfo[nDevId][eID][n].pData = pData;
            g_ISPSCL_CBInfo[nDevId][eID][n].pDevId = pDevId;
            return (ISPSCL_ISRCB_Handle)&g_ISPSCL_CBInfo[nDevId][eID][n];
        }
    }

    return NULL;
}
EXPORT_SYMBOL(ISPSCL_ISRCB_RegisterCallback);

void ISPSCL_ISRCB_UnRegisterCallback(ISPSCL_ISRCB_Handle hHnd)
{
    CBInfo_t *pInfo = (CBInfo_t *)hHnd;

    pInfo->fpISRCB = NULL;
    pInfo->pData = NULL;
    pInfo->pDevId = NULL;
}
EXPORT_SYMBOL(ISPSCL_ISRCB_UnRegisterCallback);

void ISPSCL_ISRCB_Proc(u32 nDevId, ISPSCL_ISRCB_ID_e eID)
{
    int n;

    for (n = 0; n < ISPSCL_ISRCB_CB_MAX; n++)
    {
        if (g_ISPSCL_CBInfo[nDevId][eID][n].fpISRCB)
            g_ISPSCL_CBInfo[nDevId][eID][n].fpISRCB(g_ISPSCL_CBInfo[nDevId][eID][n].pData, g_ISPSCL_CBInfo[nDevId][eID][n].pDevId);
    }
}
EXPORT_SYMBOL(ISPSCL_ISRCB_Proc);
