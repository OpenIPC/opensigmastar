#include "mi_rgn_impl.h"
#include "rgn/mhal_rgn_internal.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "sys/mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_drv.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_sys.h"
#include "mi_sys_datatype.h"

#define MI_RGN_IMPL_CHECK_RANGE(line, para, min, max)                                                       \
    do                                                                                                      \
    {                                                                                                       \
        if ((para) < (min) || (para) > (max))                                                               \
        {                                                                                                   \
            DBG_EXIT_ERR(line, " parameter is out of range.[MIN %d MAX %d PARA %d]\n", min, max, para);     \
            return MI_ERR_RGN_ILLEGAL_PARAM;                                                                \
        }                                                                                                   \
    } while (0)

#define MI_RGN_IMPL_CHECK_HANDLE(line, hHandle)                \
    do                                                         \
    {                                                          \
        if ((hHandle) >= MI_RGN_MAX_HANDLE)                    \
        {                                                      \
            DBG_EXIT_ERR(line, "Handle num out of range.\n");  \
            return MI_ERR_RGN_INVALID_HANDLE;                  \
        }                                                      \
    } while (0)

#define MI_RGN_IMPL_CHECK_INIT(line)                                                    \
    do                                                                                  \
    {                                                                                   \
        if (!g_stRegionList.bUsrInitFlag)                                               \
        {                                                                               \
            DBG_EXIT_ERR(line, "RGN did not init\n", MI_SYS_Proc_FuncName(), line);     \
            return MI_ERR_RGN_NOTREADY;                                                 \
        }                                                                               \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_BIT(line, fmt, pixel, bit) \
    do                                                    \
    {                                                     \
        switch (fmt)                                      \
        {                                                 \
            case E_MI_RGN_BUF_FMT_ARGB1555:               \
            case E_MI_RGN_BUF_FMT_ARGB4444:               \
            case E_MI_RGN_BUF_FMT_RGB565:                 \
                bit = (pixel)*16;                         \
                break;                                    \
            case E_MI_RGN_BUF_FMT_2BPP:                   \
                bit = (pixel)*2;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_4BPP:                   \
                bit = (pixel)*4;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_8BPP:                   \
                bit = (pixel)*8;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_ARGB8888:               \
                bit = (pixel)*32;                         \
                break;                                    \
            default:                                      \
                bit = 0;                                  \
                DBG_ERR(line, "Err format!!\n");          \
                break;                                    \
        }                                                 \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(buffmt, fmt) \
    do                                                \
    {                                                 \
        switch (buffmt)                               \
        {                                             \
            case E_MI_RGN_BUF_FMT_ARGB1555:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB1555; \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB4444:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB4444; \
                break;                                \
            case E_MI_RGN_BUF_FMT_2BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I2;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_4BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I4;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_8BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I8;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_RGB565:             \
                fmt = E_MI_RGN_PIXEL_FORMAT_RGB565;   \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB8888:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB8888; \
                break;                                \
            default:                                  \
                fmt = E_MI_RGN_PIXEL_FORMAT_MAX;      \
                break;                                \
        }                                             \
    } while (0)

#define MI_RGN_TIME_CNT_INIT(pstFifo)                              \
    do                                                             \
    {                                                              \
        CamOsMemset(pstFifo, 0, sizeof(mi_rgn_TimeCntFifo_t));     \
        (pstFifo)->u8Front = 10;                                   \
    } while (0)

struct MI_RGN_IMPL_BufCntData_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32Line;
    mi_rgn_BufType_e eType;
    MI_U32 u32Size;
    MI_PHY pAddr;
};

typedef struct MI_RGN_IMPL_BufCntData_s MI_RGN_IMPL_BufCntData_t;

CamOsAtomic_t g_atInitDrvRefCnt;
static CamOsAtomic_t g_atImplInitRefCnt;
static CamOsTsem_t gp_stRgnListSem;
static CamOsTsem_t gp_stBufCntSem;
static mi_rgn_BufCntHead_t g_stBufCntHead = {.listBufCnt = CAM_OS_LIST_HEAD_INIT(g_stBufCntHead.listBufCnt)};
static mi_rgn_HandleListHead_t g_stRegionList = {.handleList = CAM_OS_LIST_HEAD_INIT(g_stRegionList.handleList)};
static mi_rgn_DrvCapability_t g_stCapablity;
static mi_rgn_ModRefOpsParam_t g_stRgnModDbgPams;

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara)
{
    MI_RGN_IMPL_CHECK_RANGE(71, pstOsdInitPara->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(73, pstOsdInitPara->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    if (pstOsdInitPara->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    switch (pstOsdInitPara->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            if (pstOsdInitPara->stSize.u32Width & 3)
            {
                DBG_EXIT_ERR(84, "Check ALIGN false!\n");
                DBG_ERR(85, "I2 format need to align up to 1 byte a pixel\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            if (pstOsdInitPara->stSize.u32Width & 1)
            {
                DBG_EXIT_ERR(89, "Check ALIGN false!\n");
                DBG_ERR(90, "I4 format need to align up to 1 byte a pixel\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdModCap(MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    CamOsMemset(&stModTypeCap, 0, sizeof(stModTypeCap));
    g_stRegionList.stWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    if (!stModTypeCap.baSupportOsdFmt[(MI_U8)ePixelFmt])
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(MI_RGN_PixelFormat_e ePixelFmt, MI_U8 u8PaletteIdx)
{
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 4)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 16)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData)
{
    mi_rgn_HandleListData_t *pstPos;

    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &g_stRegionList.handleList, handleList)
    {
        if (pstPos->hHandle == hHandle)
        {
            *ppHandleListData = pstPos;
            break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckBufAttr(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_RGN_IMPL_CHECK_RANGE(162, pstBufInfo->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(164, pstBufInfo->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    if (pstBufInfo->eFmt >= E_MI_RGN_BUF_FMT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    switch (pstBufInfo->eFmt)
    {
        case E_MI_RGN_BUF_FMT_2BPP:
            if (pstBufInfo->stSize.u32Width & 3)
            {
                DBG_EXIT_ERR(173, "Check ALIGN false!\n");
                DBG_ERR(173, "%s\n", "Index format need to align up to 1 byte");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_BUF_FMT_4BPP:
            if (pstBufInfo->stSize.u32Width & 1)
            {
                DBG_EXIT_ERR(177, "Check ALIGN false!\n");
                DBG_ERR(177, "%s\n", "Index format need to align up to 1 byte");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckMffAttr(MI_RGN_Rect_t *pstRect)
{
    MI_RGN_IMPL_CHECK_RANGE(188, pstRect->u32Height, g_stCapablity.u16MffMinHeight, g_stCapablity.u16MffMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(190, pstRect->u32Width, g_stCapablity.u16MffMinWidth, g_stCapablity.u16MffMaxWidth);
    MI_RGN_IMPL_CHECK_RANGE(192, pstRect->s32Y, 0, g_stCapablity.u16MffMaxHeight - 1);
    MI_RGN_IMPL_CHECK_RANGE(193, pstRect->s32X, 0, g_stCapablity.u16MffMaxWidth - 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckPolyAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Poly_t *pstPoly)
{
    MI_RGN_Point_t astPoint[MI_RGN_POLY_VERTEX_MAX + 2];
    mi_rgn_DrvModTypeCapability_t stModTypeCap;
    MI_BOOL bInit = FALSE;
    MI_BOOL bPositive = FALSE;
    MI_S32 s32Cross;
    MI_U8 i;

    CamOsMemset(&stModTypeCap, 0, sizeof(stModTypeCap));
    g_stRegionList.stWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    if (!stModTypeCap.bSupportCoverPoly && !stModTypeCap.bSupportMosaicPoly)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstPoly->u8VertexNum < 3 || pstPoly->u8VertexNum > MI_RGN_POLY_VERTEX_MAX)
    {
        DBG_ERR(211, "Illegal poly vertex num.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMemcpy(astPoint, pstPoly->astCoord, pstPoly->u8VertexNum * sizeof(MI_RGN_Point_t));
    astPoint[pstPoly->u8VertexNum].u32X = pstPoly->astCoord[0].u32X;
    astPoint[pstPoly->u8VertexNum].u32Y = pstPoly->astCoord[0].u32Y;
    astPoint[pstPoly->u8VertexNum + 1].u32X = pstPoly->astCoord[1].u32X;
    astPoint[pstPoly->u8VertexNum + 1].u32Y = pstPoly->astCoord[1].u32Y;
    for (i = 0; i < pstPoly->u8VertexNum; i++)
    {
        s32Cross = (astPoint[i + 1].u32X - astPoint[i].u32X) * (astPoint[i + 2].u32Y - astPoint[i + 1].u32Y)
                   - (astPoint[i + 1].u32Y - astPoint[i].u32Y) * (astPoint[i + 2].u32X - astPoint[i + 1].u32X);
        if (s32Cross < 0)
        {
            if (!bInit)
            {
                bInit = TRUE;
                bPositive = FALSE;
            }
            else if (bPositive)
            {
                DBG_ERR(234, "This polygon is not a convex polygon\n");
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
        }
        else if (s32Cross > 0)
        {
            if (!bInit)
            {
                bInit = TRUE;
                bPositive = TRUE;
            }
            else if (!bPositive)
            {
                DBG_ERR(243, "This polygon is not a convex polygon\n");
                return E_MI_ERR_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit)
{
    MI_RGN_IMPL_CHECK_RANGE(261, pstPonit->u32X, 0, g_stCapablity.u16OsdMaxWidth - 1);
    MI_RGN_IMPL_CHECK_RANGE(262, pstPonit->u32Y, 0, g_stCapablity.u16OsdMaxHeight - 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr)
{
    if (pstAttr->eAlphaMode != E_MI_RGN_PIXEL_ALPHA && pstAttr->eAlphaMode != E_MI_RGN_CONSTANT_ALPHA)
    {
        DBG_ERR(274, "Alpha mode error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWindowListData(mi_rgn_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, mi_rgn_WindowHandler_t **ppstWinHandler)
{
    mi_rgn_WindowHandler_t *pstPos;
    MI_RGN_ChnPort_t stChnPort;

    *ppstWinHandler = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpGetChPort)
        {
            g_stRegionList.stWinManger.fpGetChPort(pstPos->hWinHandler, &stChnPort);
        }
        else
        {
            DBG_EXIT_ERR(299, "fpGetChPort null\n");
            *ppstWinHandler = NULL;
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        if (stChnPort.s32ChnId == pstChPort->s32ChnId && stChnPort.s32DevId == pstChPort->s32DevId && stChnPort.eModId == pstChPort->eModId)
        {
            if (stChnPort.eModId != E_MI_MODULE_ID_SCL || (stChnPort.s32PortId == pstChPort->s32PortId && stChnPort.bInputPort == pstChPort->bInputPort))
            {
                *ppstWinHandler = pstPos;
                break;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void)
{
    mi_rgn_HandleListData_t *pstHandlePos;
    mi_rgn_HandleListData_t *pstHandleNext;
    mi_rgn_WindowHandler_t *pstWinPos;
    mi_rgn_WindowHandler_t *pstWinNext;

    CamOsTsemDown(&gp_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandlePos, pstHandleNext, &g_stRegionList.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWinPos, pstWinNext, &pstHandlePos->handleToWinHandler, handleToWinHandler)
        {
            if (g_stRegionList.stWinManger.fpDestroy)
            {
                g_stRegionList.stWinManger.fpDestroy(pstWinPos->hWinHandler);
            }
            else
            {
                DBG_EXIT_ERR(336, "fpDestroy null\n");
            }
            CAM_OS_LIST_DEL(&pstWinPos->handleToWinHandler);
            CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\x1b[0m", pstWinPos->hWinHandler);
            mi_rgn_MemFreeCnt((MI_U32)pstWinPos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinPos);
        }
        if (pstHandlePos->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            if (pstHandlePos->pstBufInfo)
            {
                MI_RGN_SYS_Munmap(pstHandlePos->pstBufInfo);
            }
            pstHandlePos->pstBufListHeadData->stBufListOps.fpDestroyUnusedBuf(pstHandlePos->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstHandlePos->pstBufListHeadData);
        }
        CAM_OS_LIST_DEL(&pstHandlePos->handleList);
        CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\x1b[0m", pstHandlePos->hHandle);
        mi_rgn_MemFreeCnt((MI_U32)pstHandlePos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstHandlePos);
    }
    CamOsTsemUp(&gp_stRgnListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_MemCntPrint(void)
{
    MI_RGN_IMPL_BufCntData_t *pstPos;
    MI_RGN_IMPL_BufCntData_t *pstNext;

    if (CamOsAtomicRead(&g_atImplInitRefCnt))
    {
        return MI_ERR_RGN_NOTREADY;
    }
    CamOsTsemDown(&gp_stBufCntSem);
    if (!g_stBufCntHead.u32BufferCntKmalloc && !g_stBufCntHead.u32BufferCntMma)
    {
        CamOsPrintf("\x1b[5;36mRegion Buffer Clear ready!!!!\n\x1b[0m");
    }
    else
    {
        CamOsPrintf("\x1b[1;31mOops!!!!! Region buffer not clearly!! kmalloc %d mma %d\n\x1b[0m", g_stBufCntHead.u32BufferCntKmalloc, g_stBufCntHead.u32BufferCntMma);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &g_stBufCntHead.listBufCnt, listBufCnt)
        {
            DBG_ERR(380, "No free addr is %llx. Type:%d, size is %u, alloc at line[%d]\n", pstPos->pAddr, pstPos->eType, pstPos->u32Size, pstPos->u32Line);
        }
    }
    CamOsTsemUp(&gp_stBufCntSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_AccessDevice(void)
{
    if (MI_RGN_DRV_Init())
    {
        return MI_ERR_RGN_BUSY;
    }
    return MI_RGN_SYS_Init(&g_stRgnModDbgPams);
}

static MI_S32 _MI_RGN_IMPL_LeaveDevice(void)
{
    if (MI_RGN_DRV_Deinit())
    {
        return MI_ERR_RGN_BUSY;
    }
    _MI_RGN_IMPL_MemCntPrint();
    MI_RGN_SYS_Deinit();
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_RGN_PaletteTable_t *pstTmpPaletteTable;
    MI_S32 s32Ret;

    if (g_stRegionList.bUsrInitFlag)
    {
        pstTmpPaletteTable = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
        mi_rgn_MemAllocCnt((MI_U32)pstTmpPaletteTable, sizeof(MI_RGN_PaletteTable_t), E_MI_RGN_BUF_TYPE_MAX, 417);
        CamOsMemset(pstTmpPaletteTable, 0, sizeof(MI_RGN_PaletteTable_t));
        if (g_stRegionList.stWinManger.fpGetPalette)
        {
            g_stRegionList.stWinManger.fpGetPalette(pstTmpPaletteTable);
        }
        s32Ret = CamOsMemcmp(&pstTmpPaletteTable->astElement[1], &pstPaletteTable->astElement[1], sizeof(MI_RGN_PaletteTable_t) - sizeof(MI_RGN_PaletteElement_t));
        if (s32Ret)
        {
            DBG_ERR(428, "Multi call MI_RGN init with different param. ret:%d\n", s32Ret);
            mi_rgn_MemFreeCnt((MI_U32)pstTmpPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstTmpPaletteTable);
            return MI_ERR_RGN_BUSY;
        }
        mi_rgn_MemFreeCnt((MI_U32)pstTmpPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstTmpPaletteTable);
    }
    CamOsAtomicIncReturn(&g_stRegionList.stInitCnt);
    if (!g_stRegionList.bUsrInitFlag)
    {
        _MI_RGN_IMPL_AccessDevice();
        MI_RGN_DRV_InitBufWork();
        if (g_stRegionList.stWinManger.fpSetPalette)
        {
            g_stRegionList.stWinManger.fpSetPalette(pstPaletteTable);
        }
        CamOsMemset(&g_stCapablity, 0, sizeof(g_stCapablity));
        if (g_stRegionList.stWinManger.fpGetCapability)
        {
            g_stRegionList.stWinManger.fpGetCapability(&g_stCapablity);
        }
        g_stRegionList.bUsrInitFlag = TRUE;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_DeInit(void)
{
    MI_RGN_IMPL_CHECK_INIT(459);
    if (CamOsAtomicDecReturn(&g_stRegionList.stInitCnt) == 0)
    {
        g_stRegionList.bUsrInitFlag = FALSE;
        _MI_RGN_IMPL_ClearRgnBuffer();
        MI_RGN_DRV_DeinitBufWork();
        _MI_RGN_IMPL_LeaveDevice();
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(478, hHandle);
    MI_RGN_CHECK_POINTER_RET(479, pstRegion, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(480);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (pstHandleListData)
    {
        DBG_EXIT_ERR(486, "Handle is exist.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    pstHandleListData = CamOsMemAlloc(sizeof(mi_rgn_HandleListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstHandleListData, sizeof(mi_rgn_HandleListData_t), E_MI_RGN_BUF_TYPE_MAX, 491);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(492, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), 492);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstHandleListData, 0, sizeof(mi_rgn_HandleListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstHandleListData->handleToWinHandler);
    switch (pstRegion->eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdAttr(&pstRegion->stOsdInitParam);
            if (s32Ret)
            {
                DBG_EXIT_ERR(503, "Check osd attr error!\n");
                mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstHandleListData);
                s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstHandleListData->pstBufListHeadData = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_OSD, 1, pstRegion->stOsdInitParam.u16MaxCanvasNum);
            if (!pstHandleListData->pstBufListHeadData)
            {
                DBG_EXIT_ERR(510, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), 510);
                mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstHandleListData);
                s32Ret = MI_ERR_RGN_NOMEM;
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
            break;
        default:
            DBG_EXIT_ERR(519, "Region type error!\n");
            mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstHandleListData);
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
            goto EXIT;
    }
    pstHandleListData->hHandle = hHandle;
    CamOsMemcpy(&pstHandleListData->stRegAttr, pstRegion, sizeof(MI_RGN_Attr_t));
    CAM_OS_LIST_ADD_TAIL(&pstHandleListData->handleList, &g_stRegionList.handleList);
    MI_RGN_TIME_CNT_INIT(&pstHandleListData->stUpdateCvs);
    MI_RGN_TIME_CNT_INIT(&pstHandleListData->stSetDispAttr);
    DBG_INFO(531, "handle %d type:%d\n", pstHandleListData->hHandle, pstHandleListData->stRegAttr.eType);

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstNext;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(544, hHandle);
    MI_RGN_IMPL_CHECK_INIT(545);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(552, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpDestroy)
        {
            g_stRegionList.stWinManger.fpDestroy(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(564, "fpDestroy null\n");
        }
        CAM_OS_LIST_DEL(&pstPos->handleToWinHandler);
        mi_rgn_MemFreeCnt((MI_U32)pstPos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstPos);
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDestroyUnusedBuf(pstHandleListData->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstHandleListData->pstBufListHeadData);
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
            break;
        default:
            MI_SYS_Proc_BugOn(581);
            break;
    }
    CAM_OS_LIST_DEL(&pstHandleListData->handleList);
    mi_rgn_MemFreeCnt((MI_U32)pstHandleListData, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstHandleListData);
    DBG_INFO(586, "handle %d\n", hHandle);

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(598, hHandle);
    MI_RGN_IMPL_CHECK_INIT(599);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(606, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CamOsMemcpy(pstRegion, &pstHandleListData->stRegAttr, sizeof(MI_RGN_Attr_t));

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstPrePos;
    mi_rgn_BufInfo_t stUserBufInfo = {0};
    mi_rgn_BufInfo_t stBufInfo = {0};
    mi_rgn_BufInitParam_t stInitPara = {0};
    MI_U8 au8Name[16] = {0};
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    mi_rgn_BufFmt_e eFmt;
    MI_U32 u32UserOffset = 0;
    MI_U32 u32Offset = 0;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Bit;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 i;

    MI_RGN_IMPL_CHECK_HANDLE(639, hHandle);
    MI_RGN_CHECK_POINTER_RET(640, pstBitmap->pData, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(641);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETBITMAP)
    {
        DBG_WRN(645, "SetBitMap have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(656, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(662, "Reg type error.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstHandleListData->pstBufInfo)
    {
        DBG_WRN(668, "Warning! GetCavas by another process, so ignore SetBitMap\n");
        goto EXIT;
    }
    if (!CamOsAccessOk(pstBitmap->pData, 0))
    {
        DBG_EXIT_ERR(675, "User data error.\n");
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    MI_RGN_CONVERT_BUF_FORMAT(pstBitmap->ePixelFormat, eFmt);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(682, eFmt, pstBitmap->stSize.u32Width, u32Bit);
    if (!u32Bit)
    {
        DBG_EXIT_ERR(685, "ePixelFmt not support %d!\n", pstBitmap->ePixelFormat);
        goto EXIT;
    }
    stUserBufInfo.u32Stride = (u32Bit + 7) / 8;
    stUserBufInfo.eFmt = eFmt;
    stUserBufInfo.stSize.u32Height = pstBitmap->stSize.u32Height;
    stUserBufInfo.stSize.u32Width = pstBitmap->stSize.u32Width;
    stUserBufInfo.virtAddr = (MI_VIRT)pstBitmap->pData;
    s32Ret = _MI_RGN_IMPL_CheckBufAttr(&stUserBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(696, "pstBitmap error!\n");
        goto EXIT;
    }
    CamOsSprintf((char *)au8Name, "rgn_cvs_%d", pstHandleListData->hHandle);
    s32Ret = MI_RGN_HAL_CalOsdBufInitPara(&stInitPara, pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, &pstHandleListData->stRegAttr.stOsdInitParam.stSize);
    if (s32Ret)
    {
        DBG_EXIT_ERR(704, "Unsupport OSD.\n");
        goto EXIT;
    }
    s32Ret = pstHandleListData->pstBufListHeadData->stBufListOps.fpGetBuf(pstHandleListData->pstBufListHeadData, &stInitPara, au8Name, &pstBufLd);
    if (s32Ret == MI_ERR_RGN_BUSY)
    {
        goto EXIT;
    }
    if (s32Ret)
    {
        DBG_EXIT_ERR(715, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    stBufInfo = pstBufLd->stBufInfo;
    if (stBufInfo.eFmt != stUserBufInfo.eFmt)
    {
        DBG_EXIT_ERR(721, "Pix fmt not match.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        goto EXIT;
    }
    u32Width = MI_RGN_MIN(stBufInfo.stSize.u32Width, stUserBufInfo.stSize.u32Width);
    u32Height = MI_RGN_MIN(stBufInfo.stSize.u32Height, stUserBufInfo.stSize.u32Height);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(729, stBufInfo.eFmt, u32Width, u32Bit);
    if (!u32Bit)
    {
        DBG_EXIT_ERR(732, "internal ePixelFmt error!\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        MI_SYS_Proc_BugOn(735);
    }
    s32Ret = MI_RGN_SYS_Vmap(&stBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(742, "Map data error.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    if (stBufInfo.stSize.u32Height > u32Height || stBufInfo.stSize.u32Width > u32Width)
    {
        pstHandleListData->pstBufListHeadData->stBufListOps.fpSyncBuf(pstHandleListData->pstBufListHeadData);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (!g_stRegionList.stWinManger.fpHoldFrontBuffer)
        {
            DBG_EXIT_ERR(760, "fpHoldFrontBuffer null\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
        else
        {
            s32Ret = g_stRegionList.stWinManger.fpHoldFrontBuffer(pstPos->hWinHandler);
        }
        if (s32Ret)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPrePos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
            {
                if (pstPos == pstPrePos)
                {
                    break;
                }
                if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
                {
                    g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstPrePos->hWinHandler);
                }
                else
                {
                    DBG_EXIT_ERR(779, "fpUnholdFrontBuffer null\n");
                }
            }
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
            goto EXIT;
        }
    }
    for (i = 0; i < u32Height; i++)
    {
        CamOsCopyFromUpperLayer((void *)(stBufInfo.virtAddr + u32Offset), (void *)(stUserBufInfo.virtAddr + u32UserOffset), (u32Bit + 7) / 8);
        u32UserOffset += stUserBufInfo.u32Stride;
        u32Offset += stBufInfo.u32Stride;
    }
    MI_RGN_SYS_UnVmap(&stBufInfo);
    pstHandleListData->pstBufListHeadData->stBufListOps.fpUpdateBuf(pstHandleListData->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(805, "fpBlitOsdFrontBuffer null\n");
        }
    }
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stUpdateCvs, stStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32SitBitMap++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *pstPrePos;
    mi_rgn_BufInitParam_t stInitPara = {0};
    MI_U8 au8Name[16] = {0};
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(829, hHandle);
    MI_RGN_CHECK_POINTER_RET(830, pstCanvasInfo, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(831);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_GETCANVAS)
    {
        DBG_WRN(835, "GetCanvas have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(844, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(850, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    CamOsSprintf((char *)au8Name, "rgn_cvs_%d", pstHandleListData->hHandle);
    s32Ret = MI_RGN_HAL_CalOsdBufInitPara(&stInitPara, pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, &pstHandleListData->stRegAttr.stOsdInitParam.stSize);
    if (s32Ret)
    {
        DBG_EXIT_ERR(859, "Unsupport GOP.\n");
        goto EXIT;
    }
    s32Ret = pstHandleListData->pstBufListHeadData->stBufListOps.fpGetBuf(pstHandleListData->pstBufListHeadData, &stInitPara, au8Name, &pstBufLd);
    if (s32Ret == MI_ERR_RGN_BUSY)
    {
        goto EXIT;
    }
    if (s32Ret)
    {
        DBG_EXIT_ERR(870, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    pstHandleListData->pstBufListHeadData->stBufListOps.fpSyncBuf(pstHandleListData->pstBufListHeadData);
    s32Ret = MI_RGN_SYS_Mmap(&pstBufLd->stBufInfo);
    if (s32Ret)
    {
        DBG_EXIT_ERR(877, "mmap failed.\n");
        pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (!g_stRegionList.stWinManger.fpHoldFrontBuffer)
        {
            DBG_EXIT_ERR(890, "fpHoldFrontBuffer null\n");
            s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        }
        else
        {
            s32Ret = g_stRegionList.stWinManger.fpHoldFrontBuffer(pstPos->hWinHandler);
        }
        if (s32Ret)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPrePos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
            {
                if (pstPos == pstPrePos)
                {
                    break;
                }
                if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
                {
                    g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstPrePos->hWinHandler);
                }
                else
                {
                    DBG_EXIT_ERR(909, "fpUnholdFrontBuffer null\n");
                }
            }
            pstHandleListData->pstBufListHeadData->stBufListOps.fpDiscardUserBuf(pstHandleListData->pstBufListHeadData);
            goto EXIT;
        }
    }
    MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(pstBufLd->stBufInfo.eFmt, pstCanvasInfo->ePixelFmt);
    pstCanvasInfo->stSize = pstBufLd->stBufInfo.stSize;
    pstCanvasInfo->u32Stride = pstBufLd->stBufInfo.u32Stride;
    pstCanvasInfo->phyAddr = pstBufLd->stBufInfo.phyAddr;
    pstCanvasInfo->virtAddr = pstBufLd->stBufInfo.virtAddr;
    pstHandleListData->pstBufInfo = &pstBufLd->stBufInfo;
    CamOsGetMonotonicTime(&pstHandleListData->stTempStart);
    pstHandleListData->stOperateRefCnt.u32GetCanvasCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetCanvasVirtAddr(MI_RGN_HANDLE hHandle, MI_VIRT *pVirtAddr, MI_U32 *pu32Length)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(940, hHandle);
    MI_RGN_CHECK_POINTER_RET(941, pVirtAddr, MI_ERR_RGN_NULL_PTR);
    MI_RGN_CHECK_POINTER_RET(942, pu32Length, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(943);
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(950, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(956, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (!pstHandleListData->pstBufInfo)
    {
        DBG_EXIT_ERR(962, "Canvas didn't get.\n");
        s32Ret = MI_ERR_RGN_NOT_PERM;
        goto EXIT;
    }
    *pVirtAddr = pstHandleListData->pstBufInfo->virtAddr;
    *pu32Length = pstHandleListData->pstBufInfo->stSize.u32Height * pstHandleListData->pstBufInfo->u32Stride;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    CamOsTimespec_t stEnd;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(982, hHandle);
    MI_RGN_IMPL_CHECK_INIT(983);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_UPDATECANVAS)
    {
        DBG_WRN(987, "UpdateCanvas have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    s32Ret = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(996, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (pstHandleListData->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(1002, "Region is not osd.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    if (!pstHandleListData->pstBufInfo)
    {
        DBG_EXIT_ERR(1008, "Canvas didn't get.\n");
        s32Ret = MI_ERR_RGN_NOT_PERM;
        goto EXIT;
    }
    MI_RGN_SYS_Munmap(pstHandleListData->pstBufInfo);
    pstHandleListData->pstBufListHeadData->stBufListOps.fpUpdateBuf(pstHandleListData->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstHandleListData->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstPos->hWinHandler);
        }
        else
        {
            DBG_EXIT_ERR(1024, "fpBlitOsdFrontBuffer null\n");
        }
    }
    pstHandleListData->pstBufInfo = NULL;
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stUpdateCvs, pstHandleListData->stTempStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32UpdateCanvasCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1047, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1048);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_ATTACH)
    {
        DBG_WRN(1052, "Attach have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(1061, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || pstWinHandler)
    {
        DBG_EXIT_ERR(1068, "Channel port had been attached.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnAttr->stOsdChnPort.stOsdAlphaAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1080, "Osd alpha para error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnAttr->stOsdChnPort.stPoint);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1086, "Osd pos error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdModCap(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnPort);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1092, "Osd format not support\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnAttr->stOsdChnPort.u8PaletteIdx);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1099, "Osd palette index is too large\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            switch (pstChnAttr->stCoverChnPort.eAreaType)
            {
                case E_MI_RGN_AREA_TYPE_RECT:
                    s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stCoverChnPort.stRect);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(1113, "Cover attr error!\n");
                        goto EXIT;
                    }
                    break;
                case E_MI_RGN_AREA_TYPE_POLY:
                    s32Ret = _MI_RGN_IMPL_CheckPolyAttr(pstChnPort, &pstChnAttr->stCoverChnPort.stPoly);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(1123, "Poly attr error!\n");
                        goto EXIT;
                    }
                    break;
                default:
                    DBG_EXIT_ERR(1130, "Illegal cover area mode.\n");
                    s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                    goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stFrameChnPort.stRect);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1142, "Rect attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_Proc_BugOn(1149);
            break;
    }
    pstWinHandler = CamOsMemAlloc(sizeof(mi_rgn_WindowHandler_t));
    mi_rgn_MemAllocCnt((MI_U32)pstWinHandler, sizeof(mi_rgn_WindowHandler_t), E_MI_RGN_BUF_TYPE_MAX, 1154);
    if (!pstWinHandler)
    {
        DBG_EXIT_ERR(1155, "parameter pointer is null.[%s,%d]\n", MI_SYS_Proc_FuncName(), 1155);
        s32Ret = MI_ERR_RGN_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstWinHandler, 0, sizeof(mi_rgn_WindowHandler_t));
    if (g_stRegionList.stWinManger.fpCreate)
    {
        s32Ret = g_stRegionList.stWinManger.fpCreate(&pstWinHandler->hWinHandler, pstChnPort, pstChnAttr, &pstHandleListData->stRegAttr, pstHandleListData->pstBufListHeadData);
        if (s32Ret)
        {
            DBG_EXIT_ERR(1168, "Window create error.\n");
            mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinHandler);
            goto EXIT;
        }
    }
    else
    {
        DBG_EXIT_ERR(1164, "fpCreate null\n");
    }
    CAM_OS_LIST_ADD_TAIL(&pstWinHandler->handleToWinHandler, &pstHandleListData->handleToWinHandler);
    DBG_INFO(1174, "Handle %d attached to [%d-%d-%d-%d-%d] success\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstHandleListData->stOperateRefCnt.u32AttachCnt++;
    s32Ret = MI_SUCCESS;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1190, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1191);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_DETACH)
    {
        DBG_WRN(1195, "Detach have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(1204, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(1211, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpDestroy)
    {
        g_stRegionList.stWinManger.fpDestroy(pstWinHandler->hWinHandler);
    }
    else
    {
        DBG_EXIT_ERR(1221, "fpDestroy null\n");
    }
    CAM_OS_LIST_DEL(&pstWinHandler->handleToWinHandler);
    mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstWinHandler);
    DBG_INFO(1225, "Handle %d detached success [%d-%d-%d-%d-%d]\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstHandleListData->stOperateRefCnt.u32DetachCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1242, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1243);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETATTR)
    {
        DBG_WRN(1247, "SetDisplayAttr have be masked\n");
        return s32Ret;
    }
    CamOsTsemDown(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(1258, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    switch (pstHandleListData->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32Ret = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnPortAttr->stOsdChnPort.stOsdAlphaAttr);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1269, "Osd alpha para error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnPortAttr->stOsdChnPort.stPoint);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1275, "Osd pos error\n");
                goto EXIT;
            }
            s32Ret = _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(pstHandleListData->stRegAttr.stOsdInitParam.ePixelFmt, pstChnPortAttr->stOsdChnPort.u8PaletteIdx);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1282, "Osd palette index is too large\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            switch (pstChnPortAttr->stCoverChnPort.eAreaType)
            {
                case E_MI_RGN_AREA_TYPE_RECT:
                    s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnPortAttr->stCoverChnPort.stRect);
                    if (s32Ret)
                    {
                        DBG_EXIT_ERR(1296, "Cover attr error!\n");
                        goto EXIT;
                    }
                    break;
                case E_MI_RGN_AREA_TYPE_POLY:
                    s32Ret = _MI_RGN_IMPL_CheckPolyAttr(pstChnPort, &pstChnPortAttr->stCoverChnPort.stPoly);
                    if (s32Ret)
                    {
                        goto EXIT;
                    }
                    break;
                default:
                    DBG_EXIT_ERR(1312, "Illegal cover area mode.\n");
                    s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
                    goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32Ret = _MI_RGN_IMPL_CheckMffAttr(&pstChnPortAttr->stFrameChnPort.stRect);
            if (s32Ret)
            {
                DBG_EXIT_ERR(1324, "Rect attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_Proc_BugOn(1331);
            break;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(1338, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpSetAttr)
    {
        s32Ret = g_stRegionList.stWinManger.fpSetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
        if (s32Ret)
        {
            DBG_EXIT_ERR(1352, "Set chn attr error.\n");
            goto EXIT;
        }
    }
    else
    {
        DBG_EXIT_ERR(1348, "fpSetAttr null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    MI_RGN_TIME_CNT_UPDATE(&pstHandleListData->stSetDispAttr, stStart, stEnd);
    pstHandleListData->stOperateRefCnt.u32SetAttrCnt++;

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstHandleListData = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32Ret;

    MI_RGN_IMPL_CHECK_HANDLE(1373, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1374);
    CamOsTsemDown(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHandleListData);
    if (!pstHandleListData)
    {
        DBG_EXIT_ERR(1381, "Handle not found.\n");
        s32Ret = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32Ret = _MI_RGN_IMPL_GetWindowListData(pstHandleListData, pstChnPort, &pstWinHandler);
    if (s32Ret || !pstWinHandler)
    {
        DBG_EXIT_ERR(1388, "pstChnPort and handle not matched.\n");
        s32Ret = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    if (g_stRegionList.stWinManger.fpGetAttr)
    {
        s32Ret = g_stRegionList.stWinManger.fpGetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
        if (s32Ret)
        {
            DBG_EXIT_ERR(1402, "Get chn attr error.\n");
        }
    }
    else
    {
        DBG_EXIT_ERR(1398, "fpCreate null\n");
    }

EXIT:
    CamOsTsemUp(&gp_stRgnListSem);
    return s32Ret;
}

MI_S32 MI_RGN_IMPL_GetLumaVirtAddr(MI_RGN_ChnPort_t *pstChnPort, MI_VIRT *pvirtAddr, MI_U32 *pu32Length)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    if (pstColorInvertAttr->bEnable)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_GetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_GetLuma(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetEnv(void)
{
    CamOsTsemInit(&gp_stRgnListSem, 1);
    CamOsTsemInit(&gp_stBufCntSem, 1);
    CamOsAtomicSet(&g_atImplInitRefCnt, 0);
    CamOsAtomicSet(&g_atInitDrvRefCnt, 0);
    CamOsAtomicSet(&g_stRegionList.stInitCnt, 0);
    CamOsMemset(&g_stRgnModDbgPams, 0, sizeof(g_stRgnModDbgPams));
    g_stRgnModDbgPams.pRegionList = &g_stRegionList;
    g_stRgnModDbgPams.pBufCntHead = &g_stBufCntHead;
    g_stRgnModDbgPams.pstRgnListSem = &gp_stRgnListSem;
    g_stRgnModDbgPams.pstBufCntSem = &gp_stBufCntSem;
    g_stRgnModDbgPams.pstMhalInternalApi = MHAL_RGN_GetInternalApis();
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_RGN, &g_stRgnModDbgPams);
    MI_RGN_DRV_SetEnv();
    MI_RGN_DRV_GetInstance(&g_stRegionList.stWinManger);
    return MI_SUCCESS;
}

void MI_RGN_IMPL_Rmmod(void)
{
    MI_RGN_DRV_Rmmod();
    CamOsTsemDeinit(&gp_stBufCntSem);
    CamOsTsemDeinit(&gp_stRgnListSem);
}

MI_BOOL MI_RGN_IMPL_GetInitState(void)
{
    return g_stRegionList.bUsrInitFlag;
}

MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, mi_rgn_BufType_e eType, MI_U32 u32Line)
{
    MI_RGN_IMPL_BufCntData_t *pstBufCnt;

    MI_BUG_ON(1598, !pAddr);
    CamOsTsemDown(&gp_stBufCntSem);
    pstBufCnt = CamOsMemAlloc(sizeof(MI_RGN_IMPL_BufCntData_t));
    MI_BUG_ON(1603, !pstBufCnt);
    pstBufCnt->pAddr   = pAddr;
    pstBufCnt->eType   = eType;
    pstBufCnt->u32Line = u32Line;
    if (!pstBufCnt->pAddr)
    {
        DBG_ERR(1609, "Buf NULL\n");
    }
    pstBufCnt->u32Size = u32Size;
    g_stBufCntHead.u32BufferCntKmalloc += sizeof(MI_RGN_IMPL_BufCntData_t);
    if (eType < E_MI_RGN_BUF_TYPE_MAX)
    {
        g_stBufCntHead.u32BufferCntMma += u32Size;
    }
    else
    {
        g_stBufCntHead.u32BufferCntKmalloc += u32Size;
    }
    DBG_TRACE(1621, "Alloc phy:%llx type:%d size:%d line:%d\n", pstBufCnt->pAddr, pstBufCnt->eType, pstBufCnt->u32Size, pstBufCnt->u32Line);
    CAM_OS_LIST_ADD_TAIL(&pstBufCnt->listBufCnt, &g_stBufCntHead.listBufCnt);
    CamOsTsemUp(&gp_stBufCntSem);
    return MI_SUCCESS;
}

MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, mi_rgn_BufType_e eType)
{
    MI_RGN_IMPL_BufCntData_t *pstPos;
    MI_RGN_IMPL_BufCntData_t *pstNext;

    CamOsTsemDown(&gp_stBufCntSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, pstNext, &g_stBufCntHead.listBufCnt, listBufCnt)
    {
        if (pstPos->pAddr == addr)
        {
            CAM_OS_LIST_DEL(&pstPos->listBufCnt);
            DBG_TRACE(1645, "Free phy:%llx type:%d size:%d line:%d, allocLine:%d\n", pstPos->pAddr, pstPos->eType, pstPos->u32Size, eType,
                      pstPos->u32Line);
            g_stBufCntHead.u32BufferCntKmalloc -= sizeof(MI_RGN_IMPL_BufCntData_t);
            if (pstPos->eType < E_MI_RGN_BUF_TYPE_MAX)
            {
                g_stBufCntHead.u32BufferCntMma -= pstPos->u32Size;
            }
            else
            {
                g_stBufCntHead.u32BufferCntKmalloc -= pstPos->u32Size;
            }
            CamOsMemRelease(pstPos);
            CamOsTsemUp(&gp_stBufCntSem);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&gp_stBufCntSem);
    DBG_ERR(1665, "Free buf error Bad addr is %llx.\n", addr);
    MI_SYS_Proc_BugOn(1666);
    return MI_ERR_RGN_BADADDR;
}

#define MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist)                      \
    do                                                                  \
    {                                                                   \
        MHAL_RGN_DevType_e eDevType;                                    \
        bExist = FALSE;                                                 \
        for (eDevType = 0; eDevType < E_MHAL_RGN_DEV_TYPE_MAX; eDevType++) \
        {                                                               \
            bExist |= MI_RGN_HAL_CheckInstanceExist(enType, eDevType);  \
        }                                                               \
    } while (0)

static MI_S32 _MI_RGN_IMPL_NotifyFrameDone(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_BOOL bExist;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_BUG_ON(1680, pstCmdInfo == NULL);
    MI_BUG_ON(1681, pstCtx == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    DBG_INFO(1694, "Done > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpDone)
    {
        s32Ret = g_stRegionList.stWinManger.fpDone(pstCmdInfo, pstCtx);
        if (s32Ret)
        {
            DBG_EXIT_ERR(1715, "stWinManger done error.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_EXIT_ERR(1711, "fpDone null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(1721, "Done < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32Ret;
}

static MI_S32 _MI_RGN_IMPL_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_BOOL bExist;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_BUG_ON(1734, pstCmdInfo == NULL);
    MI_BUG_ON(1735, pstCtx == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    DBG_INFO(1748, "Process > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpUpdate)
    {
        s32Ret = g_stRegionList.stWinManger.fpUpdate(pstCmdInfo, cmdinf, pstCtx);
        if (s32Ret)
        {
            DBG_EXIT_ERR(1772, "Process error.\n");
            s32Ret = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_EXIT_ERR(1768, "fpUpdate null\n");
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(1778, "Process < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32Ret;
}

static MI_S32 _MI_RGN_IMPL_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_BOOL bExist;

    MI_BUG_ON(1790, pstChnPort == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOnline)
    {
        if (g_stRegionList.stWinManger.fpOnline(pstChnPort, enType, s32ProcessSourceId, cmdinf))
        {
            DBG_EXIT_ERR(1808, "Offline error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_BOOL bExist;

    MI_BUG_ON(1824, pstChnPort == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOffline)
    {
        if (g_stRegionList.stWinManger.fpOffline(pstChnPort, enType, s32ProcessSourceId, cmdinf))
        {
            DBG_EXIT_ERR(1842, "Offline error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MS_S32 _MI_RGN_IMPL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    if (MI_RGN_HAL_Suspend(enType, s32ProcessSourceId))
    {
        DBG_EXIT_ERR(1857, "Suspend error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MS_S32 _MI_RGN_IMPL_Resume(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    if (MI_RGN_HAL_Resume(enType, s32ProcessSourceId))
    {
        DBG_EXIT_ERR(1872, "Rsume error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWinInstance(mi_rgn_WindowManger_t *pstWm)
{
    if (!pstWm)
    {
        return MI_ERR_RGN_BADADDR;
    }
    *pstWm = g_stRegionList.stWinManger;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_PassDeinit(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_BOOL bExist;

    MI_BUG_ON(1898, pstCmdInfo == NULL);
    MI_RGN_IMPL_CHECK_INSTANCE(pstCmdInfo->stChnPortAttr.enType, bExist);
    if (!bExist)
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpPassDeinit)
    {
        if (g_stRegionList.stWinManger.fpPassDeinit(pstCmdInfo, pstCmdqInt))
        {
            DBG_EXIT_ERR(1916, "PassDeinit error.\n");
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_RGN_IMPL_HasAnyRegion(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_BUG_ON(1926, pstChnPort == NULL);
    if (g_stRegionList.stWinManger.fpHasAnyRegion)
    {
        return g_stRegionList.stWinManger.fpHasAnyRegion(pstChnPort);
    }
    DBG_ERR(1929, "fpHasAnyRegion is null\n");
    return FALSE;
}

static MI_U32 _MI_RGN_IMPL_GetcmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    if (g_stRegionList.stWinManger.fpGetCmdqSize)
    {
        return g_stRegionList.stWinManger.fpGetCmdqSize(eType);
    }
    DBG_ERR(1939, "fpGetCmdqSize is null\n");
    return MI_ERR_RGN_NOT_SUPPORT;
}

mi_rgn_InternalApis_t g_miRgnInternalApis = {
    .fpOnline = _MI_RGN_IMPL_Online,
    .fpOffline = _MI_RGN_IMPL_Offline,
    .fpProcess = _MI_RGN_IMPL_Process,
    .fpNotifyFrameDone = _MI_RGN_IMPL_NotifyFrameDone,
    .fpSuspend = _MI_RGN_IMPL_Suspend,
    .fpResume = _MI_RGN_IMPL_Resume,
    .fpPassDeinit = _MI_RGN_IMPL_PassDeinit,
    .fpHasAnyRegion = _MI_RGN_IMPL_HasAnyRegion,
    .fpGetCmdqSize = _MI_RGN_IMPL_GetcmdqSize,
    .fpAccessDevice = _MI_RGN_IMPL_AccessDevice,
    .fpLeaveDevice = _MI_RGN_IMPL_LeaveDevice,
    .fpGetWinInstance = _MI_RGN_IMPL_GetWinInstance,
};

void *mi_rgn_GetInternalApis(void)
{
    return &g_miRgnInternalApis;
}
