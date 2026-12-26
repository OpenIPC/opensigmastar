#include "cam_os_wrapper.h"
#include "drv_gpio.h"
#include "drv_gpio_io.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_pub.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_link.h"
#include "drv_vif_devtree.h"
#include "drv_vif_log.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

typedef enum
{
    E_VIF_VIRT_SWITCH_CMD_GPIO,
    E_VIF_VIRT_SWITCH_CMD_FIFOMUX,
    E_VIF_VIRT_SWITCH_CMD_MAX,
} DRV_VIF_VirtSwitchCmd_e;

typedef union
{
    struct
    {
        u32 no;
        u32 value;
    } gpio;
    struct
    {
        u32 afifo_id;
        u32 afifo_sel;
    } fifomux;
} DRV_VIF_VIRT_SWITCH_PARAM_U;

typedef struct
{
    struct CamOsListHead_t      cmdListNode;
    DRV_VIF_VirtSwitchCmd_e     switchCmd;
    DRV_VIF_VIRT_SWITCH_PARAM_U switchParam;
} cmd_node_t;

typedef struct
{
    struct CamOsListHead_t switchListNode;
    u32                    chId;
} switch_node_t;

typedef struct DRV_VIF_VirtHd_s
{
    u32                    input_map_tb[VIF_PHY_INPUT_MAX];
    u32                    chn_map_tb[VIF_PHY_CHN_MAX];
    u32                    output_map_tb[VIF_PHY_OUTPUT_MAX];
    switch_cmds_t          ch_mux_table[VIF_VIRT_CHN_MAX];
    struct CamOsListHead_t switch_list_head;
} virt_hd_t;

static virt_hd_t g_virtHd;

s32 DRV_VIF_VirtInit(void)
{
    u32             id       = 0;
    VifSubdev_t *   sd       = NULL;
    VifChnParams_t *chnPa    = NULL;
    switch_cmds_t * muxTable = NULL;

    for (id = 0; id < VIF_VIRT_CHN_MAX; id++)
    {
        muxTable           = &g_virtHd.ch_mux_table[id];
        muxTable->cmd_hash = 0;
        CAM_OS_INIT_LIST_HEAD(&muxTable->cmd_list_head);
    }
    CAM_OS_INIT_LIST_HEAD(&g_virtHd.switch_list_head);

    for (id = 0; id < VIF_PHY_CHN_MAX; id++)
    {
        sd                             = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, id);
        chnPa                          = sd->subdev_priv;
        chnPa->mux_check_list.cmd_hash = 0;
        CAM_OS_INIT_LIST_HEAD(&chnPa->mux_check_list.cmd_list_head);
    }
    return 0;
}

void DRV_VIF_VirtDeInit(void)
{
    u32             id           = 0;
    VifSubdev_t *   sd           = NULL;
    VifChnParams_t *chnPa        = NULL;
    cmd_node_t *    cmdNode      = NULL, *cmdNodeN = NULL;
    switch_node_t * switchChNode = NULL, *switchChNodeN = NULL;

    for (id = 0; id < VIF_VIRT_CHN_MAX; id++)
    {
        g_virtHd.ch_mux_table[id].cmd_hash = 0;
        if (!CAM_OS_LIST_EMPTY(&g_virtHd.ch_mux_table[id].cmd_list_head))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(cmdNode, cmdNodeN, &g_virtHd.ch_mux_table[id].cmd_list_head, cmdListNode)
            {
                CAM_OS_LIST_DEL(&cmdNode->cmdListNode);
                CamOsMemRelease(cmdNode);
            }
        }
    }

    for (id = 0; id < VIF_PHY_CHN_MAX; id++)
    {
        sd                             = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, id);
        chnPa                          = sd->subdev_priv;
        chnPa->mux_check_list.cmd_hash = 0;
        if (!CAM_OS_LIST_EMPTY(&chnPa->mux_check_list.cmd_list_head))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(cmdNode, cmdNodeN, &chnPa->mux_check_list.cmd_list_head, cmdListNode)
            {
                CAM_OS_LIST_DEL(&cmdNode->cmdListNode);
                CamOsMemRelease(cmdNode);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(switchChNode, switchChNodeN, &g_virtHd.switch_list_head, switchListNode)
    {
        CAM_OS_LIST_DEL(&switchChNode->switchListNode);
        CamOsMemRelease(switchChNode);
    }
}

s32 DRV_VIF_VirtAddChSwitchListItem(u32 virtChId)
{
    s32            ret          = 0;
    switch_node_t *switchChNode = NULL;

    switchChNode = CamOsMemAlloc(sizeof(switch_node_t));
    if (!switchChNode)
    {
        ret = -1;
        goto EXIT;
    }
    switchChNode->chId = virtChId;
    CAM_OS_LIST_ADD_TAIL(&switchChNode->switchListNode, &g_virtHd.switch_list_head);
EXIT:
    return ret;
}

s32 DRV_VIF_VirtAddInputMapItem(u32 virt_input_id, u32 phyInputId)
{
    u32 virtChId = 0;
    u32 phyChId  = 0;

    if (virt_input_id >= VIF_VIRT_INPUT_MAX || phyInputId >= VIF_PHY_INPUT_MAX)
        return -1;

    virtChId = virt_input_id * 4;
    phyChId  = phyInputId * 4;
    g_virtHd.input_map_tb[phyInputId] |= 1 << virt_input_id;
    g_virtHd.chn_map_tb[phyChId] |= 1 << virtChId;
    VIF_DRV_MSG("[VIF] input %d map to phy input %d", virt_input_id, phyInputId);
    return DRV_VIF_VirtAddChSwitchListItem(virtChId);
}

static void _DRV_VIF_VirtCmdListHashUpdate(switch_cmds_t *cmd_list)
{
    u64         hashValue = 0;
    u32         index     = 0;
    cmd_node_t *cmdNode   = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(cmdNode, &cmd_list->cmd_list_head, cmdListNode)
    {
        hashValue <<= index * 16;
        switch (cmdNode->switchCmd)
        {
            case E_VIF_VIRT_SWITCH_CMD_GPIO:
                hashValue |= cmdNode->switchParam.gpio.value & 0xFF;
                hashValue |= (cmdNode->switchParam.gpio.no & 0xFF) << 8;
                break;
            case E_VIF_VIRT_SWITCH_CMD_FIFOMUX:
                hashValue |= cmdNode->switchParam.fifomux.afifo_sel & 0xFF;
                hashValue |= (cmdNode->switchParam.fifomux.afifo_id & 0xFF) << 8;
                break;
            default:
                break;
        }
        index++;
    }
    cmd_list->cmd_hash = hashValue;
}

static s32 _DRV_VIF_VirtCmdListFind(switch_cmds_t *check_list, u32 *chId)
{
    s32 ret = -1;
    u32 id  = 0;

    _DRV_VIF_VirtCmdListHashUpdate(check_list);
    for (id = 0; id < VIF_VIRT_CHN_MAX; id++)
    {
        if (g_virtHd.ch_mux_table[id].cmd_hash && g_virtHd.ch_mux_table[id].cmd_hash == check_list->cmd_hash)
        {
            *chId = id;
            ret   = 0;
            break;
        }
    }
    return ret;
}

static s32 _DRV_VIF_VirtCmdListAddItem(u32 virtChId, DRV_VIF_VirtSwitchCmd_e switchCmd, DRV_VIF_VIRT_SWITCH_PARAM_U switchParam)
{
    s32            ret      = 0;
    switch_cmds_t *muxTable = &g_virtHd.ch_mux_table[virtChId];
    cmd_node_t *   cmdNode  = NULL;

    cmdNode = CamOsMemAlloc(sizeof(cmd_node_t));
    if (!cmdNode)
    {
        ret = -1;
        goto EXIT;
    }
    cmdNode->switchCmd = switchCmd;
    CamOsMemcpy(&cmdNode->switchParam, &switchParam, sizeof(DRV_VIF_VIRT_SWITCH_PARAM_U));
    CAM_OS_LIST_ADD_TAIL(&cmdNode->cmdListNode, &muxTable->cmd_list_head);
    _DRV_VIF_VirtCmdListHashUpdate(muxTable);
EXIT:
    return ret;
}

s32 DRV_VIF_VirtAddGpioSwitchItem(u32 virtChId, u32 gpio_no, u32 gpio_value)
{
    DRV_VIF_VirtSwitchCmd_e     switchCmd = E_VIF_VIRT_SWITCH_CMD_GPIO;
    DRV_VIF_VIRT_SWITCH_PARAM_U switchParam;

    switchParam.gpio.no    = gpio_no;
    switchParam.gpio.value = gpio_value;
    return _DRV_VIF_VirtCmdListAddItem(virtChId, switchCmd, switchParam);
}

s32 DRV_VIF_VirtAddFifoMuxSwitchItem(u32 virtChId, u32 afifo_id, u32 afifo_sel)
{
    DRV_VIF_VirtSwitchCmd_e     switchCmd = E_VIF_VIRT_SWITCH_CMD_FIFOMUX;
    DRV_VIF_VIRT_SWITCH_PARAM_U switchParam;
    cmd_node_t *                cmdNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(cmdNode, &g_virtHd.ch_mux_table[virtChId].cmd_list_head, cmdListNode)
    {
        if (cmdNode->switchCmd == E_VIF_VIRT_SWITCH_CMD_FIFOMUX && cmdNode->switchParam.fifomux.afifo_id == afifo_id
            && cmdNode->switchParam.fifomux.afifo_sel == afifo_sel)
            return 0;
    }
    switchParam.fifomux.afifo_id  = afifo_id;
    switchParam.fifomux.afifo_sel = afifo_sel;
    return _DRV_VIF_VirtCmdListAddItem(virtChId, switchCmd, switchParam);
}

s32 DRV_VIF_VirtCheckListAddExternalCmd(u32 virtChId, u32 phyChId)
{
    s32             ret     = 0;
    cmd_node_t *    cmdNode = NULL;
    cmd_node_t *    oldNode = NULL;
    VifSubdev_t *   chSd    = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phyChId);
    VifChnParams_t *chnPa   = chSd->subdev_priv;

    CAM_OS_LIST_FOR_EACH_ENTRY(cmdNode, &g_virtHd.ch_mux_table[virtChId].cmd_list_head, cmdListNode)
    {
        cmd_node_t *tmpCmdNode = NULL;
        u32         exist      = 0;

        CAM_OS_LIST_FOR_EACH_ENTRY(oldNode, &chnPa->mux_check_list.cmd_list_head, cmdListNode)
        {
            if (oldNode->switchCmd == cmdNode->switchCmd
                && (cmdNode->switchCmd == E_VIF_VIRT_SWITCH_CMD_GPIO
                        ? oldNode->switchParam.gpio.no == cmdNode->switchParam.gpio.no
                        : oldNode->switchParam.fifomux.afifo_id == cmdNode->switchParam.fifomux.afifo_id))
                exist = 1;
        }
        if (exist)
            continue;

        tmpCmdNode = CamOsMemAlloc(sizeof(cmd_node_t));
        if (!tmpCmdNode)
        {
            ret = -1;
            goto EXIT;
        }
        tmpCmdNode->switchCmd = cmdNode->switchCmd;
        CamOsMemcpy(&tmpCmdNode->switchParam, &cmdNode->switchParam, sizeof(DRV_VIF_VIRT_SWITCH_PARAM_U));
        CAM_OS_LIST_ADD_TAIL(&tmpCmdNode->cmdListNode, &chnPa->mux_check_list.cmd_list_head);
    }
EXIT:
    return ret;
}

s32 DRV_VIF_VirtCheckListAddFifoMuxCmd(u32 phy_chn_id, u32 afifo_id)
{
    s32             ret        = 0;
    VifSubdev_t *   phyChSd    = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phy_chn_id);
    VifChnParams_t *chnPa      = phyChSd->subdev_priv;
    cmd_node_t *    cmdNode    = NULL;
    cmd_node_t *    tmpCmdNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(tmpCmdNode, &chnPa->mux_check_list.cmd_list_head, cmdListNode)
    {
        if (tmpCmdNode->switchCmd == E_VIF_VIRT_SWITCH_CMD_FIFOMUX && tmpCmdNode->switchParam.fifomux.afifo_id == afifo_id)
            goto EXIT;
    }

    cmdNode = CamOsMemAlloc(sizeof(cmd_node_t));
    if (!cmdNode)
    {
        ret = -1;
        goto EXIT;
    }
    cmdNode->switchCmd                     = E_VIF_VIRT_SWITCH_CMD_FIFOMUX;
    cmdNode->switchParam.fifomux.afifo_id  = afifo_id;
    cmdNode->switchParam.fifomux.afifo_sel = phy_chn_id;
    CAM_OS_LIST_ADD_TAIL(&cmdNode->cmdListNode, &chnPa->mux_check_list.cmd_list_head);
EXIT:
    return ret;
}

s32 DRV_VIF_VirtCheckListUpdate(VifSubdev_t *sd)
{
    s32             ret     = 0;
    VifChnParams_t *chnPa   = sd->subdev_priv;
    cmd_node_t *    cmdNode = NULL;

    if (CAM_OS_LIST_EMPTY(&chnPa->mux_check_list.cmd_list_head))
    {
        ret = -1;
        goto EXIT;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(cmdNode, &chnPa->mux_check_list.cmd_list_head, cmdListNode)
    {
        VifSubdev_t *afifoSd = NULL;

        switch (cmdNode->switchCmd)
        {
            case E_VIF_VIRT_SWITCH_CMD_GPIO:
            {
                drv_gpio_reg_info gpioReg;

                if (camdriver_gpio_get_reg_cfg(NULL, cmdNode->switchParam.gpio.no, &gpioReg))
                    cmdNode->switchParam.gpio.value = 0xFF;
                else
                    HAL_VIF_GpioRead(gpioReg.reg_out & 0xFF, gpioReg.mask_out, &cmdNode->switchParam.gpio.value);
                break;
            }
            case E_VIF_VIRT_SWITCH_CMD_FIFOMUX:
                afifoSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, cmdNode->switchParam.fifomux.afifo_id);
                afifoSd->ops->afifo->g_chn_sel(afifoSd, &cmdNode->switchParam.fifomux.afifo_sel);
                break;
            default:
                break;
        }
    }
EXIT:
    return ret;
}

s32 DRV_VIF_VirtGpioSelectWM(void *pCmdqIfHnd, u32 gpio, u32 value)
{
    drv_gpio_reg_info gpioReg;

    if (gpio == 0xFF)
        return -1;

    if (camdriver_gpio_get_reg_cfg(NULL, gpio, &gpioReg))
        return -1;

    if (pCmdqIfHnd)
        HAL_VIF_GpioSelectWM(pCmdqIfHnd, gpioReg.reg_out & 0xFF, gpioReg.mask_out, value);
    else
        camdriver_gpio_direction_output(NULL, gpio, value);
    return 0;
}

u32 DRV_VIF_VirtGetCurRealtimeChn(u32 phyChId)
{
    VifSubdev_t *phySd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phyChId);
    u32          chId  = phyChId;

    if (phySd->owner->device_type == E_VIF_DEVICE_TYPE_CHN)
    {
        VifChnParams_t *chnPa = NULL;

        DRV_VIF_VirtCheckListUpdate(phySd);
        chnPa = phySd->subdev_priv;
        if (_DRV_VIF_VirtCmdListFind(&chnPa->mux_check_list, &chId))
            chId = phySd->subdev_id;
    }
    return chId;
}

s32 DRV_VIF_VirtGetNextRealtimeChn(u32 cur_ch_id, u32 *next_ch_id)
{
    s32            ret          = 0;
    switch_node_t *switchChNode = NULL, *switchChNodeN = NULL, *switchChNodeFirst = NULL;

    *next_ch_id = cur_ch_id;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(switchChNode, switchChNodeN, &g_virtHd.switch_list_head, switchListNode)
    {
        if (switchChNode->chId == cur_ch_id)
        {
            if (CAM_OS_LIST_IS_LAST(&switchChNode->switchListNode, &g_virtHd.switch_list_head))
            {
                switchChNodeFirst = CAM_OS_LIST_ENTRY(switchChNodeN->switchListNode.pNext, switch_node_t, switchListNode);
                *next_ch_id       = switchChNodeFirst->chId;
            }
            else
            {
                *next_ch_id = switchChNodeN->chId;
            }
        }
    }
    return ret;
}

s32 DRV_VIF_VirtGetPrevRealtimeChn(u32 cur_ch_id, u32 *prev_ch_id)
{
    s32            ret          = 0;
    switch_node_t *switchChNode = NULL, *switchChNodePrev = NULL, *switchChNodeLast = NULL;

    *prev_ch_id = cur_ch_id;

    for (switchChNode     = CAM_OS_LIST_ENTRY(g_virtHd.switch_list_head.pPrev, switch_node_t, switchListNode),
        switchChNodePrev = CAM_OS_LIST_ENTRY(switchChNode->switchListNode.pPrev, switch_node_t, switchListNode);
         &switchChNode->switchListNode != &g_virtHd.switch_list_head; switchChNode = switchChNodePrev,
        switchChNodePrev = CAM_OS_LIST_ENTRY(switchChNodePrev->switchListNode.pPrev, switch_node_t, switchListNode))
    {
        if (switchChNode->chId == cur_ch_id)
        {
            if (switchChNode->switchListNode.pPrev == &g_virtHd.switch_list_head)
            {
                switchChNodeLast = CAM_OS_LIST_ENTRY(g_virtHd.switch_list_head.pPrev, switch_node_t, switchListNode);
                *prev_ch_id      = switchChNodeLast->chId;
            }
            else
            {
                *prev_ch_id = switchChNodePrev->chId;
            }
        }
    }
    return ret;
}

u32 DRV_VIF_VirtInputIdTransToPhyId(u32 input_id)
{
    u32 phyInputId = 0;
    u32 tmpInputId = 0;

    for (phyInputId = 0; phyInputId < VIF_PHY_INPUT_MAX; phyInputId++)
    {
        tmpInputId = g_virtHd.input_map_tb[phyInputId];
        if (tmpInputId & (1 << input_id))
            return phyInputId;
    }
    return input_id;
}

u32 DRV_VIF_InputIdTransToFristVirtId(u32 phyInputId)
{
    u32 swInputId = phyInputId;
    u32 index     = 0;
    u32 tmpMapTb  = g_virtHd.input_map_tb[phyInputId];

    if (tmpMapTb)
    {
        do
        {
            if (tmpMapTb & 1)
            {
                swInputId = index;
                break;
            }
            tmpMapTb >>= 1;
            index++;
        } while (tmpMapTb);
    }
    return swInputId;
}

u32 DRV_VIF_VirtChnIdTransToPhyId(u32 chn_id)
{
    s32 phyInputId = DRV_VIF_VirtInputIdTransToPhyId(chn_id / 4), phyChnId = phyInputId * 4 + chn_id % 4;

    return phyChnId;
}

u32 DRV_VIF_ChnIdTransToFirstVirtChId(u32 phy_chn_id)
{
    s32 swInputId = DRV_VIF_InputIdTransToFristVirtId(phy_chn_id / 4), swChnId = swInputId * 4 + phy_chn_id % 4;

    return swChnId;
}

u32 DRV_VIF_VirtOutputIdTransToPhyId(u32 output_id)
{
    VifSubdev_t *realispSd = NULL;
    u32          phyId     = output_id;

    if (output_id >= VIF_PHY_OUTPUT_MAX)
    {
        realispSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_REAL_ISP, 0);
        phyId     = DRV_VIF_LinkGetOutputIdBySubdev(realispSd);
    }
    return phyId;
}

s32 DRV_VIF_VirtSwitchRealtimeWorkCh(u32 IspDevId, void *pCmdqIfHnd, u32 ispPipeId, u32 VifChnId)
{
    VifCmdqIf_t *  cmdqHd    = pCmdqIfHnd;
    s32            bRet      = 0;
    VifSubdev_t *  afifoSd   = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_AFIFO, 0);
    VifSubdev_t *  nextChnSd = NULL;
    VifCmdqParam_t vifCmdqPa;
    cmd_node_t *   cmdNode = NULL;

    if (!DRV_VIF_GetModRefCnt())
        return -1;

    vifCmdqPa.IspDevId = IspDevId;
    if (VifChnId >= VIF_VIRT_CHN_MAX)
    {
        VIF_DRV_ERR("%s bad vifChn:%d\n", __FUNCTION__, VifChnId);
        return -1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(cmdNode, &g_virtHd.ch_mux_table[VifChnId].cmd_list_head, cmdListNode)
    {
        switch (cmdNode->switchCmd)
        {
            case E_VIF_VIRT_SWITCH_CMD_GPIO:
                DRV_VIF_VirtGpioSelectWM(cmdqHd, cmdNode->switchParam.gpio.no, cmdNode->switchParam.gpio.value);
                break;
            case E_VIF_VIRT_SWITCH_CMD_FIFOMUX:
                nextChnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_VirtChnIdTransToPhyId(VifChnId));
                if (nextChnSd)
                    afifoSd->ops->afifo->s_chn_sel(afifoSd, nextChnSd, cmdqHd, &vifCmdqPa);
                break;
            default:
                break;
        }
    }
    return bRet;
}
