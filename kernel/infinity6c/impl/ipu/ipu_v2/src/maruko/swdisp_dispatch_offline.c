#include "../../../../../interface/include/ipu/swdisp_task_datatype.h"
#include "../../../../../interface/include/ipu/swdisp_utility.h"
#include "../../../../../interface/include/ipu/hal_ipu_datatype.h"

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
void sgs_swdisp_initOfflineInfo(void *pFuncZone, SGS_U32 u32FuncEntryNum, SGS_U32 u32ParamSize);
EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId);
void sgs_swdisp_deinitOfflineInfo(void);

static ST_SwDispFuncOffline_Manager_t _stDispFuncOfflineManager;

void *swdisp_io_remap(uint32_t u32SwdispIoAddr, uint32_t u32SwdispIoSize)
{
    return (void *)(u32SwdispIoAddr << 4);
}

static const pFnSwDispFunc gOfflineFuncTab[SWDISP_OFFLINE_FUNC_NUM] = {
    NULL,
    sgs_swdisp_RoiPooling_param,
    sgs_swdisp_PsRoiPooling_param,
};

void sgs_swdisp_initOfflineInfo(void *pFuncZone, SGS_U32 u32FuncEntryNum, SGS_U32 u32ParamSize)
{
    _stDispFuncOfflineManager.pStaticFuncZone = (SGS_U8 *)pFuncZone;
    _stDispFuncOfflineManager.u32FuncEntryNum = u32FuncEntryNum;
    _stDispFuncOfflineManager.u32ParamSize    = u32ParamSize;
    _stDispFuncOfflineManager.bInited         = 1;
}

EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId)
{
    SGS_U8        u8CoreIndex    = u8CoreId;
    SGS_U16       u16FuncType    = u32TaskId & 0xffff;
    SGS_U32       u32TmpTaskId   = u32TaskId;
    SGS_U8 *      ptrParam       = NULL;
    SGS_U32       u32ParamOffset = 0;
    SGS_U32       idx            = 0;
    pFnSwDispFunc pFnSwdisp      = NULL;

    if (_stDispFuncOfflineManager.bInited)
    {
        ST_SwDispOfflineFuncParamInfoEntry_t *pFuncTab =
            (ST_SwDispOfflineFuncParamInfoEntry_t *)_stDispFuncOfflineManager.pStaticFuncZone;
        SGS_BOOL bFound = 0;

        for (idx = 0; idx != _stDispFuncOfflineManager.u32FuncEntryNum; idx++)
        {
            if (pFuncTab[idx].u32TaskId == u32TmpTaskId)
            {
                bFound = 1;
                break;
            }
        }

        if (!bFound)
        {
            return E_SWDISP_FUNC_UNFINDTASKID;
        }

        if (u16FuncType == 0 || u16FuncType >= SWDISP_OFFLINE_FUNC_NUM)
        {
            return E_SWDISP_FUNC_UNREGISTER;
        }

        pFnSwdisp = gOfflineFuncTab[u16FuncType];
        if (!pFnSwdisp)
        {
            return E_SWDISP_FUNC_UNREGISTER;
        }

        u32ParamOffset = pFuncTab[idx].u32FuncParamOffsetInZone;
        ptrParam       = _stDispFuncOfflineManager.pStaticFuncZone + u32ParamOffset;

        return pFnSwdisp(u8CoreIndex, ptrParam);
    }

    return E_SWDISP_FUNC_UNEXPECTED;
}

void sgs_swdisp_deinitOfflineInfo(void)
{
    if (_stDispFuncOfflineManager.bInited)
    {
        _stDispFuncOfflineManager.pStaticFuncZone = NULL;
        _stDispFuncOfflineManager.u32FuncEntryNum = 0;
        _stDispFuncOfflineManager.u32ParamSize    = 0;
        _stDispFuncOfflineManager.bInited         = 0;
    }
}
