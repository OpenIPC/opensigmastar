#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "ldc_disalgo.h"

void LDC_DISALGO_Init(LDC_DISALGO_Instance_t **ppstInst)
{
    LDC_DISALGO_Instance_t *pstInst = CamOsMemCalloc(1, sizeof(LDC_DISALGO_Instance_t));

    LDC_ASSERT(pstInst != NULL);
    *ppstInst = pstInst;
}

void LDC_DISALGO_DeInit(LDC_DISALGO_Instance_t *pstInst)
{
    if (pstInst != NULL)
    {
        CamOsMemRelease(pstInst);
    }
}

static void _LDC_DISALGO_RegisterAlgoOps(LDC_DISALGO_Instance_t *pstInst)
{
    switch (pstInst->eDisMode)
    {
    case MI_LDC_DIS_NONE:
    case MI_LDC_DIS_GME_6DOF:
    case MI_LDC_DIS_GME_8DOF:
        pstInst->stDisAlgoOps.startAlgo = NULL;
        pstInst->stDisAlgoOps.stopAlgo = NULL;
        pstInst->stDisAlgoOps.calMatrix = NULL;
        break;
    case MI_LDC_DIS_GYRO:
        pstInst->stDisAlgoOps.startAlgo = LDC_DISALGO_GYRO_StartAlgo;
        pstInst->stDisAlgoOps.stopAlgo = LDC_DISALGO_GYRO_StopAlgo;
        pstInst->stDisAlgoOps.calMatrix = LDC_DISALGO_GYRO_CalMatrix;
        break;
    default:
        pstInst->stDisAlgoOps.startAlgo = NULL;
        pstInst->stDisAlgoOps.stopAlgo = NULL;
        pstInst->stDisAlgoOps.calMatrix = NULL;
        DBG_ERR("Can't support this dis type[%d]\n", pstInst->eDisMode);
        break;
    }
}

static void _LDC_DISALGO_UnRegisterAlgoOps(LDC_DISALGO_Instance_t *pstInst)
{
    pstInst->stDisAlgoOps.startAlgo = NULL;
    pstInst->stDisAlgoOps.stopAlgo = NULL;
    pstInst->stDisAlgoOps.calMatrix = NULL;
}

MI_S32 LDC_DISALGO_StartOps(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisAlgoAttr_t *pstDisalgoAttr)
{
    MI_S32 s32Ret;

    if (pstDisalgoAttr->bReady == TRUE && !pstInst->bStarted)
    {
        pstInst->eDisMode = pstDisalgoAttr->eDisMode;
        _LDC_DISALGO_RegisterAlgoOps(pstInst);
        if (pstInst->stDisAlgoOps.startAlgo != NULL)
        {
            s32Ret = pstInst->stDisAlgoOps.startAlgo(pstInst, pstDisalgoAttr);
            if (s32Ret != MI_SUCCESS)
            {
                return s32Ret;
            }
        }
        pstInst->bStarted = TRUE;
    }
    return MI_SUCCESS;
}

void LDC_DISALGO_StopOps(LDC_DISALGO_Instance_t *pstInst)
{
    if (pstInst->bStarted == TRUE)
    {
        if (pstInst->stDisAlgoOps.stopAlgo != NULL)
        {
            pstInst->stDisAlgoOps.stopAlgo(pstInst);
        }
        pstInst->bStarted = FALSE;
    }
    _LDC_DISALGO_UnRegisterAlgoOps(pstInst);
}

MI_S32 LDC_DISALGO_CalMatrix(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData,
                             mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr)
{
    MI_U32 u32Index;
    MI_U32 s32Ret = MI_SUCCESS;

    if (pstInst->stDisAlgoOps.calMatrix != NULL)
    {
        s32Ret = pstInst->stDisAlgoOps.calMatrix(pstInst, pstDisData, pstDisAlgoAttr);
    }
    for (u32Index = 0; u32Index < pstDisData->u32SliceNum; u32Index++)
    {
        MI_S32 *ps32Matrix = &pstDisData->as32Matrix[u32Index * LDC_MAXTRIX_NUM];

        DBG_INFO("matrix[%d] :0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n\n", u32Index, ps32Matrix[0], ps32Matrix[1],
                 ps32Matrix[2], ps32Matrix[3], ps32Matrix[4], ps32Matrix[5], ps32Matrix[6], ps32Matrix[7], ps32Matrix[8]);
    }
    return s32Ret;
}
