#include "mi_module_define.h"
#include "swdisp_task_datatype.h"
#include "swdisp_utility.h"
#include "hal_ipu_datatype.h"
#include "cam_os_wrapper.h"
#include "ipu_macros.h"

#define SWDISP_OFFLINE_FUNC_NUM 3

EN_SWDISP_FUNC_STATUS sgs_swdisp_RoiPooling_param(SGS_U8 u8CoreIndex, void *param);
EN_SWDISP_FUNC_STATUS sgs_swdisp_PsRoiPooling_param(SGS_U8 u8CoreIndex, void *param);

typedef struct
{
    SGS_U8 *pStaticFuncZone;
    SGS_U32 u32FuncEntryNum;
    SGS_U32 u32ParamSize;
    SGS_BOOL bInited;
} ST_SwDispFuncOffline_Manager_t;

void *swdisp_io_remap(uint32_t u32SwdispIoAddr, uint32_t u32SwdispIoSize);
EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId);

static ST_SwDispFuncOffline_Manager_t _astDispFuncOfflineManager[IPU_CORE_NUM];
static CamOsSpinlock_t                _stDispFuncOfflineLock;

void *swdisp_io_remap(uint32_t u32SwdispIoAddr, uint32_t u32SwdispIoSize)
{
    return (void *)(u32SwdispIoAddr << 4);
}

static const pFnSwDispFunc gOfflineFuncTab[SWDISP_OFFLINE_FUNC_NUM] = {
    NULL,
    sgs_swdisp_RoiPooling_param,
    sgs_swdisp_PsRoiPooling_param,
};

void sgs_swdisp_init(void)
{
    CamOsSpinInit(&_stDispFuncOfflineLock);
}

void sgs_swdisp_deinit(void)
{
    CamOsSpinDeinit(&_stDispFuncOfflineLock);
}

void sgs_swdisp_setOfflineInfo(uint32_t u32CoreId, void *pFuncZone, uint32_t u32FuncEntryNum, uint32_t u32ParamSize)
{
    ST_SwDispFuncOffline_Manager_t *pstManager = &_astDispFuncOfflineManager[u32CoreId];

    CamOsSpinLockIrqSave(&_stDispFuncOfflineLock);
    pstManager->bInited         = 1;
    pstManager->pStaticFuncZone = (SGS_U8 *)pFuncZone;
    pstManager->u32FuncEntryNum = u32FuncEntryNum;
    pstManager->u32ParamSize    = u32ParamSize;
    CamOsSpinUnlockIrqRestore(&_stDispFuncOfflineLock);
}

static EN_SWDISP_FUNC_STATUS _sgs_swdisp_runCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId)
{
    ST_SwDispFuncOffline_Manager_t *pstManager = &_astDispFuncOfflineManager[u8CoreId];

    SGS_U8        u8CoreIndex    = u8CoreId;
    SGS_U16       u16FuncType    = u32TaskId & 0xffff;
    SGS_U32       u32TmpTaskId   = u32TaskId;
    SGS_U8 *      ptrParam       = NULL;
    SGS_U32       u32ParamOffset = 0;
    SGS_U32       idx            = 0;
    pFnSwDispFunc pFnSwdisp      = NULL;

    if (pstManager->bInited)
    {
        ST_SwDispOfflineFuncParamInfoEntry_t *pFuncTab =
            (ST_SwDispOfflineFuncParamInfoEntry_t *)pstManager->pStaticFuncZone;
        SGS_BOOL bFound = 0;

        for (idx = 0; idx != pstManager->u32FuncEntryNum; idx++)
        {
            if (u32TmpTaskId == pFuncTab[idx].u32TaskId)
            {
                bFound = 1;
                break;
            }
        }

        if (!bFound)
        {
            return E_SWDISP_FUNC_UNFINDTASKID;
        }

        u32ParamOffset = pFuncTab[idx].u32FuncParamOffsetInZone;
        if (u16FuncType > 0 && u16FuncType < SWDISP_OFFLINE_FUNC_NUM)
        {
            pFnSwdisp = gOfflineFuncTab[u16FuncType];
        }
        if (pFnSwdisp)
        {
            ptrParam = pstManager->pStaticFuncZone + u32ParamOffset;
            return pFnSwdisp(u8CoreIndex, ptrParam);
        }
        return E_SWDISP_FUNC_UNREGISTER;
    }

    return E_SWDISP_FUNC_UNEXPECTED;
}

EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId)
{
    EN_SWDISP_FUNC_STATUS eRet;

    CamOsSpinLockIrqSave(&_stDispFuncOfflineLock);
    eRet = _sgs_swdisp_runCallbackOffline(u8CoreId, u32TaskId);
    CamOsSpinUnlockIrqRestore(&_stDispFuncOfflineLock);

    return eRet;
}

void sgs_swdisp_clearOfflineInfo(uint32_t u32CoreId)
{
    CamOsSpinLockIrqSave(&_stDispFuncOfflineLock);
    CamOsMemset(&_astDispFuncOfflineManager[u32CoreId], 0, sizeof(ST_SwDispFuncOffline_Manager_t));
    CamOsSpinUnlockIrqRestore(&_stDispFuncOfflineLock);
}

void sgs_swdisp_removeOfflineInfo(void *pFuncZone)
{
    SGS_U32 i;

    CamOsSpinLockIrqSave(&_stDispFuncOfflineLock);
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (_astDispFuncOfflineManager[i].pStaticFuncZone == pFuncZone)
        {
            CamOsMemset(&_astDispFuncOfflineManager[i], 0, sizeof(ST_SwDispFuncOffline_Manager_t));
        }
    }
    CamOsSpinUnlockIrqRestore(&_stDispFuncOfflineLock);
}
