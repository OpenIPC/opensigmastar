#include "../../../include/ipu_std_datatype.h"
#include "../../../include/swdisp_task_datatype.h"
#include "../../../include/swdisp_utility.h"
#include "../../../include/hal_ipu_datatype.h"
#include "cam_os_wrapper.h"

EN_SWDISP_FUNC_STATUS sgs_swdisp_RoiPooling_param(SGS_U8 u8CoreIndex, void *param);
EN_SWDISP_FUNC_STATUS sgs_swdisp_PsRoiPooling_param(SGS_U8 u8CoreIndex, void *param);

typedef struct
{
    SGS_U8 *pStaticFuncZone;
    SGS_U32 u32FuncEntryNum;
    SGS_U32 u32ParamSize;
    SGS_BOOL bInited;
} ST_SwDispFuncOffline_Manager_t;

static ST_SwDispFuncOffline_Manager_t _stDispFuncOfflineManager;

static pFnSwDispFunc gOfflineFuncTab[3] = {NULL, sgs_swdisp_RoiPooling_param, sgs_swdisp_PsRoiPooling_param};

void *__attribute__((weak)) swdisp_io_remap(uint32_t u32SwdispIoAddr, uint32_t u32SwdispIoSize)
{
    return (void *)(u32SwdispIoAddr << 4);
}

void sgs_swdisp_initOfflineInfo(void *pFuncZone, SGS_U32 u32FuncEntryNum, SGS_U32 u32ParamSize)
{
    _stDispFuncOfflineManager.pStaticFuncZone = pFuncZone;
    _stDispFuncOfflineManager.u32FuncEntryNum = u32FuncEntryNum;
    _stDispFuncOfflineManager.bInited = 1;
    _stDispFuncOfflineManager.u32ParamSize = u32ParamSize;
}

EN_SWDISP_FUNC_STATUS sgs_swdisp_dispatchCallbackOffline(SGS_U8 u8CoreId, SGS_U32 u32TaskId)
{
    EN_SWDISP_FUNC_STATUS EVar1;
    SGS_U32 SVar2;

    if (_stDispFuncOfflineManager.bInited == 0)
    {
        EVar1 = E_SWDISP_FUNC_UNEXPECTED;
    }
    else
    {
        for (SVar2 = 0; _stDispFuncOfflineManager.u32FuncEntryNum != SVar2; SVar2 = SVar2 + 1)
        {
            if (u32TaskId == *(SGS_U32 *)(_stDispFuncOfflineManager.pStaticFuncZone + SVar2 * 8))
            {
                if ((((u32TaskId - 1) & 0xffff) < 2) && (gOfflineFuncTab[u32TaskId & 0xffff] != (pFnSwDispFunc)0x0))
                {
                    EVar1 = (*gOfflineFuncTab[u32TaskId & 0xffff]) (u8CoreId,_stDispFuncOfflineManager.pStaticFuncZone + *(int *)(_stDispFuncOfflineManager.pStaticFuncZone + SVar2 * 8 + 4));
                    return EVar1;
                }
                return E_SWDISP_FUNC_UNREGISTER;
            }
        }
        EVar1 = E_SWDISP_FUNC_UNFINDTASKID;
    }
    return EVar1;
}

void sgs_swdisp_deinitOfflineInfo(void)
{
    if (_stDispFuncOfflineManager.bInited != 0)
    {
        _stDispFuncOfflineManager.bInited = 0;
        _stDispFuncOfflineManager.pStaticFuncZone = NULL;
        _stDispFuncOfflineManager.u32FuncEntryNum = 0;
        _stDispFuncOfflineManager.u32ParamSize = 0;
    }
}
