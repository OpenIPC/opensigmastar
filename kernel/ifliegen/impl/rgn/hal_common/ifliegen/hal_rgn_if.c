#include "hal_rgn_if.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "hal_rgn_gop.h"
#include "hal_rgn_mff.h"
#include "rgn_macros.h"

static struct
{
    MHAL_RGN_Dev_t *apstDispGopDev[1];
    MHAL_RGN_Dev_t *apstSclGopDev[3];
    MHAL_RGN_Dev_t *apstVencGopDev[1];
    MHAL_RGN_Dev_t *apstJpeGopDev[1];
    MHAL_RGN_Dev_t *apstSclMffDev[3];
    MHAL_RGN_Dev_t *apstVencMffDev[1];
} g_stRgnDevs;

static struct
{
    MHAL_RGN_Mux_t astSclGopMuxs[1];
} g_stRgnMuxs;

#define HAL_RGN_IF_DEVS(member)                                               \
    {                                                                         \
        g_stRgnDevs.member, sizeof(g_stRgnDevs.member) / sizeof(g_stRgnDevs.member[0]) \
    }

static const struct
{
    MHAL_RGN_Dev_t **apstDevs;
    MS_U32 u32Size;
} g_astDevMap[E_MHAL_RGN_DEV_TYPE_MAX][E_MHAL_RGN_TARGET_TYPE_MAX] = {
    [E_MHAL_RGN_DEV_TYPE_GOP] =
        {
            [E_MHAL_RGN_TARGET_TYPE_SCL] = HAL_RGN_IF_DEVS(apstSclGopDev),
            [E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0] = HAL_RGN_IF_DEVS(apstDispGopDev),
            [E_MHAL_RGN_TARGET_TYPE_VENC] = HAL_RGN_IF_DEVS(apstVencGopDev),
            [E_MHAL_RGN_TARGET_TYPE_JPE] = HAL_RGN_IF_DEVS(apstJpeGopDev),
        },
    [E_MHAL_RGN_DEV_TYPE_MFF] =
        {
            [E_MHAL_RGN_TARGET_TYPE_SCL] = HAL_RGN_IF_DEVS(apstSclMffDev),
            [E_MHAL_RGN_TARGET_TYPE_VENC] = HAL_RGN_IF_DEVS(apstVencMffDev),
        },
};

static const struct
{
    MHAL_RGN_Dev_t *(*fpCreate)(const MHAL_RGN_DevAttr_t *);
    void (*fpDestory)(const MHAL_RGN_Dev_t *);
} g_stDevOpsMap[E_MHAL_RGN_DEV_TYPE_MAX] = {
    [E_MHAL_RGN_DEV_TYPE_GOP] = {HAL_RGN_GOP_Create, HAL_RGN_GOP_Destory},
    [E_MHAL_RGN_DEV_TYPE_MFF] = {HAL_RGN_MFF_Create, HAL_RGN_MFF_Destory},
};

static MHAL_RGN_Dev_t **_HAL_RGN_IF_GetDevItem(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    if (pstRgnDevAttr->eDevType >= E_MHAL_RGN_DEV_TYPE_MAX || pstRgnDevAttr->eTargetType >= E_MHAL_RGN_TARGET_TYPE_MAX)
    {
        return NULL;
    }
    if (!g_astDevMap[pstRgnDevAttr->eDevType][pstRgnDevAttr->eTargetType].apstDevs)
    {
        return NULL;
    }
    if (pstRgnDevAttr->u32Id >= g_astDevMap[pstRgnDevAttr->eDevType][pstRgnDevAttr->eTargetType].u32Size)
    {
        return NULL;
    }
    return &g_astDevMap[pstRgnDevAttr->eDevType][pstRgnDevAttr->eTargetType].apstDevs[pstRgnDevAttr->u32Id];
}

static inline MHAL_RGN_Mux_t *_HAL_RGN_IF_GetMux(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    if (pstRgnDevAttr->eDevType == E_MHAL_RGN_DEV_TYPE_GOP
        && (pstRgnDevAttr->eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL || pstRgnDevAttr->eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0))
    {
        return &g_stRgnMuxs.astSclGopMuxs[0];
    }
    return NULL;
}

static inline MHAL_RGN_Mux_t *_HAL_RGN_IF_GetMuxDep(const MHAL_RGN_DevAttr_t *pstRgnDevAttr, MHAL_RGN_DevAttr_t *pstDepDevAttr)
{
    return NULL;
}

static MS_BOOL _HAL_RGN_IF_ActiveDepMux(MHAL_RGN_Mux_t *pstRgnMux, const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MHAL_RGN_DevAttr_t stDepDevAttr = {0};
    MHAL_RGN_Mux_t *pstDepMux;

    if (!pstRgnMux)
    {
        return 1;
    }
    if ((pstRgnMux->eTargetType != pstRgnDevAttr->eTargetType || pstRgnMux->u32Id != pstRgnDevAttr->u32Id) && pstRgnMux->u32RefCnt)
    {
        return 0;
    }
    pstDepMux = _HAL_RGN_IF_GetMuxDep(pstRgnDevAttr, &stDepDevAttr);
    if (pstDepMux && !_HAL_RGN_IF_ActiveDepMux(pstDepMux, &stDepDevAttr))
    {
        return 0;
    }
    pstRgnMux->eTargetType = pstRgnDevAttr->eTargetType;
    pstRgnMux->u32Id = pstRgnDevAttr->u32Id;
    pstRgnMux->u32RefCnt++;
    return 1;
}

static MS_BOOL _HAL_RGN_IF_DeactiveDepMux(MHAL_RGN_Mux_t *pstRgnMux, const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MHAL_RGN_DevAttr_t stDepDevAttr = {0};
    MHAL_RGN_Mux_t *pstDepMux;

    if (!pstRgnMux)
    {
        return 1;
    }
    if (pstRgnMux->eTargetType != pstRgnDevAttr->eTargetType || pstRgnMux->u32Id != pstRgnDevAttr->u32Id || !pstRgnMux->u32RefCnt)
    {
        return 0;
    }
    pstDepMux = _HAL_RGN_IF_GetMuxDep(pstRgnDevAttr, &stDepDevAttr);
    if (pstDepMux && !_HAL_RGN_IF_DeactiveDepMux(pstDepMux, &stDepDevAttr))
    {
        return 0;
    }
    pstRgnMux->u32RefCnt--;
    return 1;
}

static MS_U32 _HAL_RGN_IF_GetMaxCmdqSize(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return 9984;
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return 15856;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return 1136;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return 10224;
        default:
            return 0;
    }
}

MS_S32 HAL_RGN_IF_GetChipCapOps(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    HAL_RGN_GOP_GetCap(pstChipCapOps);
    HAL_RGN_MFF_GetCap(pstChipCapOps);
    pstChipCapOps->fpGetMaxCmdqSize = _HAL_RGN_IF_GetMaxCmdqSize;
    return 0;
}

MHAL_RGN_Dev_t *HAL_RGN_IF_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MHAL_RGN_Dev_t **ppstDevItem = _HAL_RGN_IF_GetDevItem(pstRgnDevAttr);
    MHAL_RGN_Dev_t *pstRgnDev;

    if (!ppstDevItem)
    {
        RGN_ERR(259, "Dev %d-%d-%d Create", pstRgnDevAttr->eDevType, pstRgnDevAttr->eTargetType, pstRgnDevAttr->u32Id);
        return NULL;
    }
    if (*ppstDevItem)
    {
        return *ppstDevItem;
    }
    pstRgnDev = g_stDevOpsMap[pstRgnDevAttr->eDevType].fpCreate(pstRgnDevAttr);
    if (!pstRgnDev)
    {
        RGN_ERR(271, "Dev %d-%d-%d Create", pstRgnDevAttr->eDevType, pstRgnDevAttr->eTargetType, pstRgnDevAttr->u32Id);
        return NULL;
    }
    pstRgnDev->stRgnDevAttr = *pstRgnDevAttr;
    pstRgnDev->pstRgnCmdq = HAL_RGN_CMDQ_Create(pstRgnDevAttr->eTargetType);
    if (!pstRgnDev->pstRgnCmdq)
    {
        RGN_ERR(278, "Cmdq %d-%d-%d Create", pstRgnDevAttr->eDevType, pstRgnDevAttr->eTargetType, pstRgnDevAttr->u32Id);
        g_stDevOpsMap[pstRgnDevAttr->eDevType].fpDestory(pstRgnDev);
        return NULL;
    }
    pstRgnDev->pstRgnMux = _HAL_RGN_IF_GetMux(pstRgnDevAttr);
    if (pstRgnDev->pstRgnMux)
    {
        HAL_RGN_CMDQ_Disable(pstRgnDev->pstRgnCmdq);
        pstRgnDev->pstOps->fpReset(pstRgnDev, E_MHAL_RESET_MD_SW_INIT);
    }
    else
    {
        pstRgnDev->pstOps->fpReset(pstRgnDev, E_MHAL_RESET_MD_HW_INIT | E_MHAL_RESET_MD_SW_INIT | E_MHAL_RESET_MD_REG_SYNC);
    }
    *ppstDevItem = pstRgnDev;
    RGN_INFO(295, "Dev %d-%d-%d", pstRgnDevAttr->eDevType, pstRgnDevAttr->eTargetType, pstRgnDevAttr->u32Id);
    return pstRgnDev;
}

void HAL_RGN_IF_Destory(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_Dev_t **ppstDevItem = _HAL_RGN_IF_GetDevItem(&pstRgnDev->stRgnDevAttr);

    if (ppstDevItem && *ppstDevItem == pstRgnDev)
    {
        pstRgnDev->pstOps->fpReset(pstRgnDev, E_MHAL_RESET_MD_HW_INIT);
        pstRgnDev->pstOps->fpProcess(pstRgnDev);
        HAL_RGN_CMDQ_Destory(pstRgnDev->pstRgnCmdq);
        RGN_INFO(325, "Dev %d-%d-%d", pstRgnDev->stRgnDevAttr.eDevType, pstRgnDev->stRgnDevAttr.eTargetType, pstRgnDev->stRgnDevAttr.u32Id);
        g_stDevOpsMap[pstRgnDev->stRgnDevAttr.eDevType].fpDestory(pstRgnDev);
        *ppstDevItem = NULL;
    }
}

MS_S32 HAL_RGN_IF_Active(const MHAL_RGN_Dev_t *pstRgnDev)
{
    if (!pstRgnDev->pstRgnMux)
    {
        return 0;
    }
    if (!_HAL_RGN_IF_ActiveDepMux(pstRgnDev->pstRgnMux, &pstRgnDev->stRgnDevAttr))
    {
        return -1;
    }
    HAL_RGN_CMDQ_Enable(pstRgnDev->pstRgnCmdq);
    pstRgnDev->pstOps->fpActivate(pstRgnDev);
    pstRgnDev->pstOps->fpReset(pstRgnDev, E_MHAL_RESET_MD_HW_INIT | E_MHAL_RESET_MD_REG_SYNC);
    RGN_INFO(347, "Dev %d-%d-%d", pstRgnDev->stRgnDevAttr.eDevType, pstRgnDev->stRgnDevAttr.eTargetType, pstRgnDev->stRgnDevAttr.u32Id);
    return 0;
}

MS_S32 HAL_RGN_IF_Deactive(const MHAL_RGN_Dev_t *pstRgnDev)
{
    if (!pstRgnDev->pstRgnMux)
    {
        return 0;
    }
    if (!_HAL_RGN_IF_DeactiveDepMux(pstRgnDev->pstRgnMux, &pstRgnDev->stRgnDevAttr))
    {
        return -1;
    }
    HAL_RGN_CMDQ_Disable(pstRgnDev->pstRgnCmdq);
    pstRgnDev->pstOps->fpDeactivate(pstRgnDev);
    RGN_INFO(368, "Dev %d-%d-%d", pstRgnDev->stRgnDevAttr.eDevType, pstRgnDev->stRgnDevAttr.eTargetType, pstRgnDev->stRgnDevAttr.u32Id);
    return 0;
}

MS_S32 HAL_RGN_IF_Reset(const MHAL_RGN_Dev_t *pstRgnDev)
{
    pstRgnDev->pstOps->fpReset(pstRgnDev, E_MHAL_RESET_MD_HW_INIT);
    return 0;
}
