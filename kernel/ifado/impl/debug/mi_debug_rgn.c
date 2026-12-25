#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

static mi_rgn_ModRefOpsParam_t **g_pstRgnModDbgParam;

static const char *const g_apszType[] = {"OSD", "COVER", "FRAME", "LINE"};

static void MI_RGN_DEBUG_DumpBuffers(MI_SYS_DEBUG_HANDLE_t handle, mi_rgn_BufListHeadData_t *pstHead)
{
    struct CamOsListHead_t *pstNode;
    mi_rgn_BufListData_t *  pstBuf;

    if (pstHead == NULL)
    {
        return;
    }
    CamOsTsemDown(&pstHead->stBufListSem);
    DBG_OUT("\tCanvases %d of %d, users %d, wait for free %d\n", CamOsAtomicRead(&pstHead->stBufCnt),
            pstHead->u16MaxBufNum, pstHead->u32RefCnt, pstHead->pstWaitEmpty != NULL);
    DBG_OUT("\t%8s%8s%8s%8s%13s%13s\n", "Width", "Height", "Stride", "Format", "PhyAddr", "UsingCnt");
    CAM_OS_LIST_FOR_EACH(pstNode, &pstHead->stBufList)
    {
        pstBuf = CAM_OS_LIST_ENTRY(pstNode, mi_rgn_BufListData_t, stBufList);
        DBG_OUT("\t%8d%8d%8d%8d%13llx%13d\n", pstBuf->stBufInfo.stSize.u32Width, pstBuf->stBufInfo.stSize.u32Height,
                pstBuf->stBufInfo.u32Stride, pstBuf->stBufInfo.eFmt, pstBuf->stBufInfo.phyAddr, pstBuf->u16UsingCnt);
    }
    CamOsTsemUp(&pstHead->stBufListSem);
}

static MI_S32 MI_RGN_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    mi_rgn_ModRefOpsParam_t *pstParam = *g_pstRgnModDbgParam;
    mi_rgn_HandleListData_t *pstRgn;
    struct CamOsListHead_t * pstNode;

    DBG_OUT("\n------------------------------ Regions ------------------------------\n");
    CamOsTsemDown(pstParam->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstNode, &pstParam->pRegionList->handleList)
    {
        pstRgn = CAM_OS_LIST_ENTRY(pstNode, mi_rgn_HandleListData_t, handleList);
        DBG_OUT("%8s%8s%11s%11s%11s%11s%13s%16s\n", "Handle", "Type", "AttachCnt", "DetachCnt", "SetAttrCnt",
                "SetBitMap", "GetCanvasCnt", "UpdateCanvasCnt");
        DBG_OUT("%8d%8s%11d%11d%11d%11d%13d%16d\n", pstRgn->hHandle, DBG_NAME(g_apszType, pstRgn->stRegAttr.eType),
                pstRgn->stOperateRefCnt.u32AttachCnt, pstRgn->stOperateRefCnt.u32DetachCnt,
                pstRgn->stOperateRefCnt.u32SetAttrCnt, pstRgn->stOperateRefCnt.u32SitBitMap,
                pstRgn->stOperateRefCnt.u32GetCanvasCnt, pstRgn->stOperateRefCnt.u32UpdateCanvasCnt);
        MI_RGN_DEBUG_DumpBuffers(handle, pstRgn->pstBufListHeadData);
    }
    CamOsTsemUp(pstParam->pstRgnListSem);
    return MI_SUCCESS;
}

static mi_sys_ModuleDevProcfsOps_t g_stRgnDbgOps = {
    .OnDumpDevAttr = MI_RGN_DEBUG_OnDumpDevAttr,
};

void MI_DEBUG_Rgn_Init(void)
{
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_RGN, &g_stRgnDbgOps, (void ***)&g_pstRgnModDbgParam);
}

void MI_DEBUG_Rgn_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_RGN);
}
