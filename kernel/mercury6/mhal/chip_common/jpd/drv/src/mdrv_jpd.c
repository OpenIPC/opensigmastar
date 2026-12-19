#include "cam_os_wrapper.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mdrv_jpd.h"
#include "../../hal/common/inc/njpeg_def.h"
#include "../inc/mdrv_jpd_st.h"
#include "../../hal/common/inc/apiJPD.h"
#include "../inc/vdi.h"
#include "../inc/mdrv_jpd_proc.h"
#include "../inc/mdrv_jpd_os.h"
#include "../inc/mdrv_jpd_ctx.h"
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/interrupt.h>
#include <linux/module.h>

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE                        1
#endif
#ifndef FALSE
#define FALSE                       0
#endif

#define JPEG_DEFAULT_EXIF_SIZE      (64 * 1024 + 128)

#define E_MHAL_JPD_DBG_NONE         0
#define E_MHAL_JPD_DBG_INFO         1
#define E_MHAL_JPD_DBG_DBG          2
#define E_MHAL_JPD_DBG_WARN         3
#define E_MHAL_JPD_DBG_ERR          4

#define MHAL_JPD_MSG(dbglv, _fmt, _args...)                                 \
    do                                                                      \
    {                                                                       \
        if (debug_level <= dbglv)                                           \
        {                                                                   \
            CamOsPrintf(#dbglv "[MHAL_JPD,%s]" _fmt, __func__, ## _args);   \
        }                                                                   \
    } while (0)

#define MHAL_JPD_CHECK_POINTER(pointer, line)                                                       \
    if (pointer == NULL)                                                                            \
    {                                                                                               \
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "Fun:%s Line:%d Check pointer is NULL !\n", __FUNCTION__, line); \
        return -1;                                                                                  \
    }

u64 _JpdTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
MS_S32 JPD_CtxInitialize(JPD_Ctx_t *pCtx);
void JPD_CtxRelease(void *pCtxIn);
MS_S32 JPD_CtxRegister(JPD_Dev_t *pDev, JPD_Ctx_t *pCtx);
MS_S32 JPD_CtxUnregister(JPD_Dev_t *pDev, JPD_Ctx_t *pCtx);
inline MS_S32 MHAL_JPD_SetDebugLvl(MHAL_JPD_INST_HANDLE hInst);
inline MS_S32 MHAL_JPD_Init(void *pUserData);
MS_S32 MHAL_JPD_CreateDevice(MS_U32 u32DevId, MHAL_JPD_DEV_HANDLE *phDev, MHAL_JPD_DevParam_t *pstDevParam);
MS_S32 MHAL_JPD_DestroyDevice(MHAL_JPD_DEV_HANDLE hDev);
inline MS_S32 MHAL_JPD_CreateInstance(MHAL_JPD_DEV_HANDLE hDev, MHAL_JPD_INST_HANDLE *phInst);
MS_S32 MHAL_JPD_DestroyInstance(MHAL_JPD_INST_HANDLE hInst);
inline MS_S32 MHAL_JPD_ResetDev(MHAL_JPD_DEV_HANDLE hDev, MHAL_JPD_InitParam_t *pstInitParam);
MS_S32 MHAL_JPD_SetParam(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_PARAM_CMD_e eParamCmd, MHAL_JPD_Param_t *pstParam);
MS_S32 MHAL_JPD_GetParam(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_PARAM_CMD_e eParamCmd, MHAL_JPD_Param_t *pstParam);
static inline MS_S32 MHAL_JPD_DefaultConfig(JPD_Ctx_t *pCtx);
MS_S32 MHAL_JPD_ExtractJpgInfo(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_InputBuf_t *pstInputBuf, MHAL_JPD_JpgInfo_t *pstJpgInfo);
MS_S32 MHAL_JPD_StartDecodeOneFrame(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_JpgFrame_t *pstJpgFrame);
inline MS_S32 MHAL_JPD_CheckDecodeStatus(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_Status_Flag_e *pstDecodeStatus);
inline MS_S32 MHAL_JPD_RegisterIsrCallback(MHAL_JPD_DEV_HANDLE hDev, JPD_IsrFuncCallBack IsrCb);
MS_S32 MHAL_JPD_UnRegisterIsrCallback(JPD_IsrFuncCallBack IsrCb);
MS_S32 MHAL_JPD_Decodetimes(MHAL_JPD_INST_HANDLE hInst);

Jpd_AddrBuffer_t g_tJpd_Interbuf[2];

static MS_U8 jpd_init_flag = 0;
static MS_U8 debug_level = E_MHAL_JPD_DBG_WARN;

u64 _JpdTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop) { return (u64)(stop->nSec - start->nSec) * 1000000000ULL + ((u64)stop->nNanoSec - start->nNanoSec); }

MS_S32 JPD_CtxInitialize(JPD_Ctx_t *pCtx)
{
    CamOsMutexInit(&pCtx->m_Mutex);
    CamOsTsemInit(&pCtx->m_Sem, 1);

    return 0;
}

void JPD_CtxRelease(void *pCtxIn)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)pCtxIn;

    if (pCtx)
    {
        CamOsMutexUnlock(&pCtx->m_Mutex);
        CamOsMutexDestroy(&pCtx->m_Mutex);
        CamOsTsemDeinit(&pCtx->m_Sem);
        CamOsMemRelease(pCtx);
    }
}

MS_S32 JPD_CtxRegister(JPD_Dev_t *pDev, JPD_Ctx_t *pCtx)
{
    int i = 0;

    CamOsMutexLock(&pDev->m_Mutex);
    pCtx->s32Index = -1;
    for (i = 0; i < 16; i++)
    {
        if (pDev->user[i].pCtx == NULL)
        {
            pDev->user[i].pCtx = pCtx;
            pCtx->pDev = pDev;
            MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "<notice> pCtx->pDev is register i=%d\n", i);
            pCtx->s32Index = i;
            break;
        }
    }

    CamOsMutexUnlock(&pDev->m_Mutex);

    return pCtx->s32Index;
}

MS_S32 JPD_CtxUnregister(JPD_Dev_t *pDev, JPD_Ctx_t *pCtx)
{
    if (!pDev || !pCtx)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    CamOsMutexLock(&pDev->m_Mutex);
    pDev->user[pCtx->s32Index].pCtx = NULL;
    pCtx->pDev = NULL;
    pCtx->s32Index = -1;
    CamOsMutexUnlock(&pDev->m_Mutex);

    return 0;
}

inline MS_S32 MHAL_JPD_SetDebugLvl(MHAL_JPD_INST_HANDLE hInst)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    MHAL_JPD_CHECK_POINTER(pCtx, 299)

    if (pCtx->JPD_DbgLevel <= E_MHAL_JPD_DBG_ERR)
    {
        debug_level = pCtx->JPD_DbgLevel;
    }
    else
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

inline MS_S32 MHAL_JPD_Init(void *pUserData)
{
    if (jpd_init_flag == 0)
    {
        MApi_JPD_Init();
        DrvJpdOsSetClk(JPD_CLKGEN_432MHZ);
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);
        jpd_init_flag = 1;
    }

    return 0;
}

MS_S32 MHAL_JPD_CreateDevice(MS_U32 u32DevId, MHAL_JPD_DEV_HANDLE *phDev, MHAL_JPD_DevParam_t *pstDevParam)
{
    JPD_Dev_t *pJpdDev = NULL;
    void *pJpdBankBase = NULL;
    MS_U32 u32BankSize = 0;

    *phDev = NULL;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_NONE, "%s\n", __FUNCTION__);

    if (!jpd_init_flag)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "JPD Warning!! MApi_JPD_Init must be executed first!!\n");
        return E_MHAL_ERR_SYS_NOTREADY;
    }

    pJpdDev = CamOsMemAlloc(sizeof(JPD_Dev_t));
    if (pJpdDev)
    {
        memset(pJpdDev, 0, sizeof(JPD_Dev_t));

        pJpdDev->u32DevId = u32DevId;
        if (0 == JPD_OS_GetResourceBank(u32DevId, &pJpdBankBase, (MS_S32 *)&u32BankSize))
        {
            MHAL_JPD_MSG(E_MHAL_JPD_DBG_DBG, "pJpdBankBase = %x\n", pJpdBankBase);

            JPD_OS_InitRegBase(u32DevId, pJpdBankBase);
        }
        else
            return E_MHAL_ERR_INVALID_DEVID;
        pJpdDev->BaseDevReg = (unsigned long)pJpdBankBase;

        if (JpdDevClkInit(pJpdDev, u32DevId, JPD_CLKGEN_432MHZ))
        {
            MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "jpd_dev get source clk failed!\n");
        }

        CamOsMutexInit(&pJpdDev->m_Mutex);
        CamOsTsemInit(&pJpdDev->m_Sem, 1);

        g_tJpd_Interbuf[u32DevId].size = 0x200000;
        Allocate_MMA_alloc(NULL, &g_tJpd_Interbuf[u32DevId], NULL, "interbuf", TRUE);

        MHAL_JPD_MSG(E_MHAL_JPD_DBG_DBG, "Interbuf(%x, %x, %x)\n", g_tJpd_Interbuf[u32DevId].phys_addr,
                     g_tJpd_Interbuf[u32DevId].virt_addr, g_tJpd_Interbuf[u32DevId].size);

        JpdProcInit(pJpdDev);

        MApi_JPD_RequestIrq(pJpdDev);
        *phDev = pJpdDev;
    }
    else
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_JPD_DestroyDevice(MHAL_JPD_DEV_HANDLE hDev)
{
    JPD_Dev_t *pJpdDev = NULL;
    MS_U32 u32DevId;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);
    pJpdDev = (JPD_Dev_t *)hDev;
    MHAL_JPD_CHECK_POINTER(pJpdDev, 233)
    u32DevId = pJpdDev->u32DevId;

    JpdProcDeInit(pJpdDev);
    JpdDevClkDeinit(pJpdDev);

    if (pJpdDev->irq)
    {
        free_irq(pJpdDev->irq, pJpdDev);
    }

    if (jpd_init_flag == 1)
    {
        memset(pJpdDev, 0, sizeof(JPD_Dev_t));
    }
    CamOsMemRelease(pJpdDev);

    Allocate_MMA_free(NULL, &g_tJpd_Interbuf[u32DevId]);

    return 0;
}

inline MS_S32 MHAL_JPD_CreateInstance(MHAL_JPD_DEV_HANDLE hDev, MHAL_JPD_INST_HANDLE *phInst)
{
    MS_S32 s32Error;
    JPD_Ctx_t *pCtx = NULL;
    JPD_Dev_t *pDev = (JPD_Dev_t *)hDev;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);

    if (!pDev)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "Pls Create JPD device first !!!\n");
        return E_MHAL_ERR_INVALID_DEVID;
    }

    pCtx = JPD_AllocCtx(pDev);
    if (!pCtx)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "JPD_AllocCtx fail !!!\n");
        return E_MHAL_ERR_UNEXIST;
    }

    s32Error = JPD_CtxRegister(pDev, pCtx);
    if (s32Error < 0)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "%s:%d Fail !!!\n", __FUNCTION__, 460);
        goto ERROR;
    }

    JPD_CtxInitialize(pCtx);

    pDev->nRefCount++;
    *phInst = pCtx;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s success\n", __FUNCTION__);
    return 0;

ERROR:
    pCtx->CtxRelease(pCtx);

    return E_MHAL_ERR_EXIST;
}

MS_S32 MHAL_JPD_DestroyInstance(MHAL_JPD_INST_HANDLE hInst)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    JPD_Dev_t *pDev;

    MHAL_JPD_CHECK_POINTER(pCtx, 489)
    pDev = pCtx->pDev;
    MHAL_JPD_CHECK_POINTER(pDev, 490)

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);

    JPD_CtxUnregister(pCtx->pDev, pCtx);

    pCtx->CtxRelease(pCtx);

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s success\n", __FUNCTION__);
    pDev->nRefCount--;

    return 0;
}

inline MS_S32 MHAL_JPD_ResetDev(MHAL_JPD_DEV_HANDLE hDev, MHAL_JPD_InitParam_t *pstInitParam)
{
    JPD_Dev_t *pJpdDev = (JPD_Dev_t *)hDev;
    MHAL_JPD_CHECK_POINTER(pJpdDev, 508)
    MApi_JPD_Rst(pJpdDev);
    return 0;
}

MS_S32 MHAL_JPD_SetParam(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_PARAM_CMD_e eParamCmd, MHAL_JPD_Param_t *pstParam)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    MHAL_JPD_CHECK_POINTER(pstParam, 521)
    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s \n", __FUNCTION__);

    switch (eParamCmd)
    {
        case E_JPD_PARAM_MAX_DEC_RES:
        {
            MHAL_JPD_MaxDecRes_t *pstMaxDecRes = (MHAL_JPD_MaxDecRes_t *)pstParam;
            MHAL_JPD_CHECK_POINTER(pCtx, 529)
            pCtx->stResInfo.jpeg_max_width = pstMaxDecRes->u16MaxWidth;
            pCtx->stResInfo.jpeg_max_height = pstMaxDecRes->u16MaxHeight;
        }
        break;

        case E_JPD_PARAM_PRO_MAX_DEC_RES:
        {
            MHAL_JPD_MaxProDecRes_t *pstMaxProDecRes = (MHAL_JPD_MaxProDecRes_t *)pstParam;
            MHAL_JPD_CHECK_POINTER(pCtx, 537)
            pCtx->stResInfo.jpeg_pro_max_width = pstMaxProDecRes->u16ProMaxDecWidth;
            pCtx->stResInfo.jpeg_pro_max_height = pstMaxProDecRes->u16ProMaxDecHeight;
        }
        break;

        case E_JPD_PARAM_OUTPUT_FMT:
            MHAL_JPD_CHECK_POINTER(pCtx, 545)
            pCtx->eOutputFmt = *(JPD_Output_Fmt_e *)pstParam;
            break;

        case E_JPD_PARAM_INPUT_INFO:
        {
            MHAL_JPD_InputBuf_t *pstInputbuf = (MHAL_JPD_InputBuf_t *)pstParam;
            MHAL_JPD_CHECK_POINTER(pCtx, 552)

            pCtx->stInBufInfo.pInputBufVA1 = pstInputbuf->pInputBufVA1;
            pCtx->stInBufInfo.pInputBufVA2 = pstInputbuf->pInputBufVA2;
            pCtx->stInBufInfo.phyBufAddr1 = pstInputbuf->phyBufAddr1;
            pCtx->stInBufInfo.phyBufAddr2 = pstInputbuf->phyBufAddr2;
            pCtx->stInBufInfo.u32InputBufSize1 = pstInputbuf->u32InputBufSize1;
            pCtx->stInBufInfo.u32InputBufSize2 = pstInputbuf->u32InputBufSize2;
        }
        break;

        case E_JPD_PARAM_FPGA_VERIFY_INFO:
            pCtx->JPD_MODE = *(NJPD_VerificationMode *)pstParam;
            break;

        case E_JPD_PARAM_FPGA_LINE_INFO:
            pCtx->JPD_Hw_Line = *(MS_U32 *)pstParam;
            break;

        case E_JPD_PARAM_FPGA_STOP_DECODE:
            pCtx->JPD_Debug = *(MS_U32 *)pstParam;
            break;

        case E_JPD_PARAM_MMA_CB:
        {
            MDrv_JPD_MMA_CB_t *pVJpdMMACB = (MDrv_JPD_MMA_CB_t *)pstParam;
            JPD_MMA_info_t *pJPD_MMA_info;

            pJPD_MMA_info = get_Allocate_info(0);
            if (pJPD_MMA_info->JpdMMACB.AllocMma && pJPD_MMA_info->JpdMMACB.FreeMma && pJPD_MMA_info->JpdMMACB.Map
                && pJPD_MMA_info->JpdMMACB.Unmap && pJPD_MMA_info->JpdMMACB.Flush)
            {
                MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "JPD MMA callback function success\n");
            }

            if (!pVJpdMMACB->Map || !pVJpdMMACB->Unmap || !pVJpdMMACB->AllocMma || !pVJpdMMACB->FreeMma || !pVJpdMMACB->Flush)
            {
                MHAL_JPD_MSG(E_MHAL_JPD_DBG_WARN, "JPD MMA callback function is NULL!\n");
                return E_MHAL_ERR_INVALID_DEVID;
            }

            pJPD_MMA_info->JpdMMACB.AllocMma = (MS_S32 (*)(void *, MS_U8 *, MS_U8 *, MS_U32, MS_PHY *))pVJpdMMACB->AllocMma;
            pJPD_MMA_info->JpdMMACB.FreeMma = (MS_S32 (*)(void *, MS_PHY))pVJpdMMACB->FreeMma;
            pJPD_MMA_info->JpdMMACB.Map = (void *(*)(MS_PHY, MS_U32, MS_U8))pVJpdMMACB->Map;
            pJPD_MMA_info->JpdMMACB.Unmap = pVJpdMMACB->Unmap;
            pJPD_MMA_info->JpdMMACB.Flush = pVJpdMMACB->Flush;
        }
        break;

        default:
            MHAL_JPD_MSG(E_MHAL_JPD_DBG_WARN, "%s:%d_Unkwon cmd = 0x%x\n", __FUNCTION__, 599, eParamCmd);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_JPD_GetParam(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_PARAM_CMD_e eParamCmd, MHAL_JPD_Param_t *pstParam)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    MHAL_JPD_CHECK_POINTER(pCtx, 611)
    MHAL_JPD_CHECK_POINTER(pstParam, 612)
    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);

    switch (eParamCmd)
    {
        case E_JPD_PARAM_MAX_DEC_RES:
        {
            MHAL_JPD_MaxDecRes_t *pstMaxDecRes = (MHAL_JPD_MaxDecRes_t *)pstParam;
            pstMaxDecRes->u16MaxWidth = pCtx->stResInfo.jpeg_max_width;
            pstMaxDecRes->u16MaxHeight = pCtx->stResInfo.jpeg_max_height;
        }
        break;

        case E_JPD_PARAM_PRO_MAX_DEC_RES:
        {
            MHAL_JPD_MaxProDecRes_t *pstMaxProDecRes = (MHAL_JPD_MaxProDecRes_t *)pstParam;
            pstMaxProDecRes->u16ProMaxDecWidth = pCtx->stResInfo.jpeg_pro_max_width;
            pstMaxProDecRes->u16ProMaxDecHeight = pCtx->stResInfo.jpeg_pro_max_height;
        }
        break;

        case E_JPD_PARAM_IMG_INFO:
        {
            MHAL_JPD_JpgInfo_t *pstImgInfo = (MHAL_JPD_JpgInfo_t *)pstParam;
            pstImgInfo->u16JpgWidth = pCtx->stHeadInfo.u16Image_x_size;
            pstImgInfo->u16JpgHeight = pCtx->stHeadInfo.u16Image_y_size;
        }
        break;

        case E_JPD_PARAM_ORIIMG_INFO:
        {
            MHAL_JPD_JpgInfo_t *pstImgInfo = (MHAL_JPD_JpgInfo_t *)pstParam;
            pstImgInfo->u16JpgWidth = pCtx->stHeadInfo.u16OriImg_x_size;
            pstImgInfo->u16JpgHeight = pCtx->stHeadInfo.u16OriImg_y_size;
        }
        break;

        case E_JPD_PARAM_OUTPUT_FMT:
            *(MHAL_JPD_Output_Fmt_e *)pstParam = pCtx->eOutputFmt;
            break;

        case E_JPD_PARAM_INPUT_INFO:
            *(MS_U32 *)pstParam = pCtx->stDealInfo.u8Scan_type;
            break;

        case E_JPD_PARAM_OUTPUT_INFO:
            *(MS_U32 *)pstParam = pCtx->eOutputMode;
            break;

        default:
            MHAL_JPD_MSG(E_MHAL_JPD_DBG_WARN, "%s:%d_Unkwon cmd = 0x%x\n", __FUNCTION__, 654, eParamCmd);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

static inline MS_S32 MHAL_JPD_DefaultConfig(JPD_Ctx_t *pCtx)
{
    MS_S32 s32Ret;

    pCtx->stInternalBuf.phyInternalBufAddr = g_tJpd_Interbuf[pCtx->pDev->u32DevId].phys_addr;
    pCtx->stInternalBuf.pInternalBufVA = (void *)g_tJpd_Interbuf[pCtx->pDev->u32DevId].virt_addr;
    pCtx->stInternalBuf.u32InternalBufSize = g_tJpd_Interbuf[pCtx->pDev->u32DevId].size;

    s32Ret = MApi_JPD_DefaultConfig(pCtx);

    return s32Ret;
}

MS_S32 MHAL_JPD_ExtractJpgInfo(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_InputBuf_t *pstInputBuf, MHAL_JPD_JpgInfo_t *pstJpgInfo)
{
    MS_S32 s32Ret;
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;

    MHAL_JPD_CHECK_POINTER(pCtx, 703)
    MHAL_JPD_CHECK_POINTER(pstInputBuf, 704)
    MHAL_JPD_CHECK_POINTER(pstJpgInfo, 705)
    MHAL_JPD_MSG(E_MHAL_JPD_DBG_INFO, "%s\n", __FUNCTION__);

    pCtx->stInBufInfo.pInputBufVA1 = pstInputBuf->pInputBufVA1;
    pCtx->stInBufInfo.pInputBufVA2 = pstInputBuf->pInputBufVA2;
    pCtx->stInBufInfo.phyBufAddr1 = pstInputBuf->phyBufAddr1;
    pCtx->stInBufInfo.phyBufAddr2 = pstInputBuf->phyBufAddr2;
    pCtx->stInBufInfo.u32InputBufSize1 = pstInputBuf->u32InputBufSize1;
    pCtx->stInBufInfo.u32InputBufSize2 = pstInputBuf->u32InputBufSize2;

    s32Ret = MHAL_JPD_DefaultConfig(pCtx);
    if (s32Ret)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_WARN, "MHAL_JPD_DefaultConfig Fail !!!\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    if (!MApi_JPD_DecodeHdr_FirstStage(0, pCtx))
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "MApi_JPD_DecodeHdr: Fail !!!\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    s32Ret = MApi_JPD_DecodeHdr_LastStage(0, pCtx);
    if (s32Ret == 0)
    {
        MApi_JPD_Rst(pCtx->pDev);
        MApi_JPD_Exit(pCtx);
        return s32Ret;
    }

    pstJpgInfo->u16JpgWidth = pCtx->stHeadInfo.u16Image_x_size;
    pstJpgInfo->u16JpgHeight = pCtx->stHeadInfo.u16Image_y_size;

    return 0;
}

MS_S32 MHAL_JPD_StartDecodeOneFrame(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_JpgFrame_t *pstJpgFrame)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    int u8_state;
    MS_U64 u64_viroutaddr;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_NONE, "%s jpd_init_flag =%d \n", __FUNCTION__, jpd_init_flag);
    MHAL_JPD_CHECK_POINTER(pCtx, 767)
    MHAL_JPD_CHECK_POINTER(pstJpgFrame, 768)
    if (jpd_init_flag != TRUE)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "JPD already initialized.\n");
        return 0;
    }

    pCtx->eOutputMode = pstJpgFrame->stOutputBuf.eOutBuf_Mode;
    pCtx->eOutputFmt = pstJpgFrame->stOutputBuf.eOutputFmt;

    pCtx->stInBufInfo.pInputBufVA1 = pstJpgFrame->stInputBuf.pInputBufVA1;
    pCtx->stInBufInfo.pInputBufVA2 = pstJpgFrame->stInputBuf.pInputBufVA2;
    pCtx->stInBufInfo.phyBufAddr1 = pstJpgFrame->stInputBuf.phyBufAddr1;
    pCtx->stInBufInfo.phyBufAddr2 = pstJpgFrame->stInputBuf.phyBufAddr2;
    pCtx->stInBufInfo.u32InputBufSize1 = pstJpgFrame->stInputBuf.u32InputBufSize1;
    pCtx->stInBufInfo.u32InputBufSize2 = pstJpgFrame->stInputBuf.u32InputBufSize2;

    pCtx->stOutputBuf.u32Stride[0] = pstJpgFrame->stOutputBuf.u32Stride[0];
    pCtx->stOutputBuf.u32Stride[1] = pstJpgFrame->stOutputBuf.u32Stride[1];
    pCtx->stOutputBuf.u32Stride[2] = pstJpgFrame->stOutputBuf.u32Stride[2];
    pCtx->stOutputBuf.pOutputBufVA[0] = pstJpgFrame->stOutputBuf.pVirAddr[0];
    pCtx->stOutputBuf.pOutputBufVA[1] = pstJpgFrame->stOutputBuf.pVirAddr[1];
    pCtx->stOutputBuf.pOutputBufVA[2] = pstJpgFrame->stOutputBuf.pVirAddr[2];
    pCtx->stOutputBuf.phyOutputBufAddr[0] = pstJpgFrame->stOutputBuf.phyOutputBufAddr[0];
    pCtx->stOutputBuf.phyOutputBufAddr[1] = pstJpgFrame->stOutputBuf.phyOutputBufAddr[1];
    pCtx->stOutputBuf.phyOutputBufAddr[2] = pstJpgFrame->stOutputBuf.phyOutputBufAddr[2];
    pCtx->stOutputBuf.OutputBufSize = pstJpgFrame->stOutputBuf.outputBufSize;
    pCtx->stOutputBuf.outputBufWidth = pstJpgFrame->stOutputBuf.outputBufWidth;
    pCtx->stOutputBuf.outputBufHeight = pstJpgFrame->stOutputBuf.outputBufHeight;
    pCtx->stOutputBuf.outputRingBufHeight = pstJpgFrame->stOutputBuf.outputRingBufHeight;
    pCtx->stOutputBuf.outputRingTagId = pstJpgFrame->stOutputBuf.outputRingTagId;

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_NONE, "InBuf(PA):%llx,Output(PA)= %llx\n", pCtx->stInBufInfo.phyBufAddr1, pCtx->stOutputBuf.phyOutputBufAddr[0]);

    if (pCtx->JPD_MODE != E_NJPD26_IMI_RING)
    {
        u64_viroutaddr = map_phys_addr_to_virt_base(NULL, pCtx->stOutputBuf.phyOutputBufAddr[0], pCtx->stOutputBuf.OutputBufSize);
        pCtx->stOutputBuf.pOutputBufVA[0] = (void *)(unsigned long)u64_viroutaddr;
    }

    pCtx->stInBufInfo.u32InputBufSize1 = ((pCtx->stInBufInfo.u32InputBufSize1 + 15) & ~15) * 2;
    if (pCtx->stInBufInfo.u32InputBufSize1 < JPEG_DEFAULT_EXIF_SIZE)
    {
        MHAL_JPD_MSG(E_MHAL_JPD_DBG_DBG, "JPD InputBufSise to short.\n");
    }

    do
    {
        u8_state = MApi_JPD_Start_Decode(pCtx);
        switch (u8_state)
        {
            case E_JPEG_DONE:
                MHAL_JPD_MSG(E_MHAL_JPD_DBG_DBG, "Decode_state: DONE\n");
                break;
            case E_JPEG_OKAY:
                MHAL_JPD_MSG(E_MHAL_JPD_DBG_DBG, "Decode_state: OKAY\n");
                pCtx->u8FrameRdy = 1;
                break;
            default:
                MHAL_JPD_MSG(E_MHAL_JPD_DBG_ERR, "Decode_state: Decode failed\n");
                break;
        }
    } while (u8_state == E_JPEG_DONE);

    MHAL_JPD_MSG(E_MHAL_JPD_DBG_NONE, "[size:%dx%d]skip CRC\n", pCtx->stHeadInfo.u16Image_x_size, pCtx->stHeadInfo.u16Image_y_size);

    if (pCtx->JPD_MODE != E_NJPD26_IMI_RING)
    {
        ummap_virt_base((unsigned long)u64_viroutaddr);
    }

    return 0;
}

inline MS_S32 MHAL_JPD_CheckDecodeStatus(MHAL_JPD_INST_HANDLE hInst, MHAL_JPD_Status_Flag_e *pstDecodeStatus)
{
    JPD_Ctx_t *pCtx = (JPD_Ctx_t *)hInst;
    MHAL_JPD_CHECK_POINTER(pCtx, 876)
    MHAL_JPD_CHECK_POINTER(pstDecodeStatus, 877)

    *pstDecodeStatus = (MHAL_JPD_Status_Flag_e)MApi_JPD_GetEventStatus(pCtx);
    MHAL_JPD_MSG(E_MHAL_JPD_DBG_NONE, "%s : %x\n", __FUNCTION__, *pstDecodeStatus);

    return (*pstDecodeStatus & E_JPD_DECODE_DONE) ? 0 : 1;
}

inline MS_S32 MHAL_JPD_RegisterIsrCallback(MHAL_JPD_DEV_HANDLE hDev, JPD_IsrFuncCallBack IsrCb)
{
    JPD_Dev_t *pJpdDev = (JPD_Dev_t *)hDev;
    MHAL_JPD_CHECK_POINTER(pJpdDev, 897)

    MApi_JPD_SetCbFunc((void *)IsrCb, TRUE, pJpdDev->u32DevId);
    return 0;
}

MS_S32 MHAL_JPD_UnRegisterIsrCallback(JPD_IsrFuncCallBack IsrCb)
{
    MApi_JPD_SetCbFunc((void *)IsrCb, FALSE, 0);

    return 0;
}

MS_S32 MHAL_JPD_Decodetimes(MHAL_JPD_INST_HANDLE hInst)
{
    return 0;
}

EXPORT_SYMBOL(MHAL_JPD_SetDebugLvl);
EXPORT_SYMBOL(MHAL_JPD_Init);
EXPORT_SYMBOL(MHAL_JPD_CreateDevice);
EXPORT_SYMBOL(MHAL_JPD_DestroyDevice);
EXPORT_SYMBOL(MHAL_JPD_CreateInstance);
EXPORT_SYMBOL(MHAL_JPD_DestroyInstance);
EXPORT_SYMBOL(MHAL_JPD_ResetDev);
EXPORT_SYMBOL(MHAL_JPD_SetParam);
EXPORT_SYMBOL(MHAL_JPD_GetParam);
EXPORT_SYMBOL(MHAL_JPD_ExtractJpgInfo);
EXPORT_SYMBOL(MHAL_JPD_StartDecodeOneFrame);
EXPORT_SYMBOL(MHAL_JPD_CheckDecodeStatus);
EXPORT_SYMBOL(MHAL_JPD_RegisterIsrCallback);
EXPORT_SYMBOL(MHAL_JPD_UnRegisterIsrCallback);
EXPORT_SYMBOL(MHAL_JPD_Decodetimes);
