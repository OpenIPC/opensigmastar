#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "mi_common_datatype.h"
#include "../pub/mhal_vpe.h"
#include "../inc/hal_scl_common.h"
#include "../inc/hal_scl_debug.h"
#include "../../hal/infinity6c/inc/hal_scl_irq.h"
#include "../inc/hal_scl_clk.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl_sysfs.h"
#include "../inc/hal_scl_module.h"

#define HAL_SCL_MODULE_NAME        "mscl"
#define HAL_SCL_MODULE_DEV_COUNT   1
#define HAL_SCL_MODULE_FIRST_MINOR 0

typedef struct
{
    dev_t stDevNumber;
    u32 refCnt;
    struct cdev cdev;
    struct file_operations fops;
    struct device *pstDevice;
} HAL_SCL_MODULE_Device_t;

void DrvSclVpeModuleInit(void);
void DrvSclVpeModuleDeInit(void);

static HAL_SCL_MODULE_Device_t g_stSclDev = {
    .stDevNumber = 0,
    .refCnt = 0,
    .cdev =
        {
            .kobj = {.name = HAL_SCL_MODULE_NAME},
        },
    .fops = {},
    .pstDevice = NULL,
};

MI_U64 g_u64SclDmaMask = 0xffffffffUL;
struct platform_device g_stSclPfDev = {
    .name = HAL_SCL_MODULE_NAME,
    .id = 0,
    .dev =
        {
            .of_node = NULL,
            .dma_mask = &g_u64SclDmaMask,
            .coherent_dma_mask = 0xffffffffUL,
        },
};

struct class *g_pstSclClass = NULL;
struct clk *g_pstFclk = NULL;

static inline void _HAL_SCL_MODULE_GetClkFromDevNode(void)
{
    struct device_node *pstDevNode = g_stSclPfDev.dev.of_node;
    u32 u32ClkId;
    struct clk *pstClk;
    HAL_SCL_Clk_Config_t *pstClkCfg = HAL_SCL_CLK_GetClkCfg();

    pstClk = of_clk_get(pstDevNode, 0);
    pstClkCfg->u32CurClkIdx = 0;
    g_pstFclk = pstClk;
    pstClkCfg->u32MaxClkIdx = CamClkHwGetNumParents(__CamClkGetHw(pstClk));

    for (u32ClkId = 0; u32ClkId < pstClkCfg->u32MaxClkIdx; u32ClkId++)
    {
        if (!CamClkGetParentByIndex(__CamClkGetHw(g_pstFclk), u32ClkId))
        {
            HAL_SCL_ERR("[%s @ %d] NULL pointer! Set max to [%d]\n", __FUNCTION__, 106, u32ClkId);
            pstClkCfg->u32MaxClkIdx = u32ClkId;
            break;
        }
        pstClkCfg->au32ClkRateHz[u32ClkId] =
            CamClkGetRate(CamClkGetParentByIndex(__CamClkGetHw(g_pstFclk), u32ClkId)->clk);
    }
}

static inline void _HAL_SCL_MODULE_ClearClk(void)
{
    HAL_SCL_Clk_Config_t *pstClkCfg = HAL_SCL_CLK_GetClkCfg();

    memset(pstClkCfg, 0, sizeof(HAL_SCL_Clk_Config_t));
    clk_put(g_pstFclk);
}

void HAL_SCL_MODULE_SetClk(MI_U32 u32ClkId)
{
    HAL_SCL_Clk_Config_t *pstClkCfg = HAL_SCL_CLK_GetClkCfg();

    if (u32ClkId >= pstClkCfg->u32MaxClkIdx)
    {
        HAL_SCL_ERR("[%s @ %d] clock idx [%d] over max [%d]\n", __FUNCTION__, 133, u32ClkId, pstClkCfg->u32MaxClkIdx);
        return;
    }

    pstClkCfg->u32CurClkIdx = u32ClkId;
    if (g_pstFclk)
    {
        CamClkSetParent(g_pstFclk, CamClkGetParentByIndex(__CamClkGetHw(g_pstFclk), u32ClkId)->clk);
        CamClkSetRate(g_pstFclk, pstClkCfg->au32ClkRateHz[u32ClkId]);
    }
}

void HAL_SCL_MODULE_ClkInit(void)
{
    HAL_SCL_Clk_Config_t *pstClkCfg = HAL_SCL_CLK_GetClkCfg();

    HAL_SCL_MODULE_SetClk(pstClkCfg->u32CurClkIdx);
    CamClkPrepareEnable(g_pstFclk);
}

void HAL_SCL_MODULE_ClkDeinit(void)
{
    CamClkDisableUnprepare(g_pstFclk);
}

void DrvSclVpeModuleInit(void)
{
    MI_S32 s32Ret;
    HAL_SCL_COMMON_InModeType_e enHalInMode;
    MI_U8 u8Idx;
    MI_U32 u32IrqId;

    g_stSclDev.refCnt++;
    if (g_stSclDev.refCnt == 1)
    {
        HAL_SCL_ERR("[%s @ %d]\n", __FUNCTION__, 173);
        s32Ret = alloc_chrdev_region(&g_stSclDev.stDevNumber, HAL_SCL_MODULE_FIRST_MINOR, HAL_SCL_MODULE_DEV_COUNT,
                                     HAL_SCL_MODULE_NAME);
        if (s32Ret < 0)
        {
            HAL_SCL_ERR("[%s @ %d] major number alloc fail\n", __FUNCTION__, 177);
            return;
        }

        if (!g_pstSclClass)
        {
            g_pstSclClass = msys_get_sysfs_class();
        }

        cdev_init(&g_stSclDev.cdev, &g_stSclDev.fops);
        s32Ret = cdev_add(&g_stSclDev.cdev, g_stSclDev.stDevNumber, HAL_SCL_MODULE_DEV_COUNT);
        if (s32Ret)
        {
            HAL_SCL_ERR("[%s @ %d] cdev_add fail\n", __FUNCTION__, 192);
            return;
        }

        if (!g_stSclDev.pstDevice && g_pstSclClass)
        {
            g_stSclDev.pstDevice =
                CamDeviceCreate(g_pstSclClass, NULL, g_stSclDev.stDevNumber, NULL, HAL_SCL_MODULE_NAME);
            if (!g_stSclDev.pstDevice)
            {
                HAL_SCL_ERR("[%s @ %d] device_create fail\n", __FUNCTION__, 203);
                return;
            }
            HAL_SCL_SYSFS_Init(g_stSclDev.pstDevice);
        }

        if (!g_stSclPfDev.dev.of_node)
        {
            g_stSclPfDev.dev.of_node = of_find_compatible_node(NULL, NULL, "sigmastar,vpe");
            if (!g_stSclPfDev.dev.of_node)
            {
                HAL_SCL_ERR("[%s @ %d] Get device node fail\n", __FUNCTION__, 217);
                return;
            }
        }

        for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP, u8Idx = 0; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX;
             enHalInMode++, u8Idx++)
        {
            u32IrqId = CamOfIrqToResource(g_stSclPfDev.dev.of_node, u8Idx, NULL);
            if (!u32IrqId)
            {
                HAL_SCL_ERR("[%s @ %d] Can't get scl IRQ number\n", __FUNCTION__, 231);
                return;
            }
            HAL_SCL_IRQ_SetIrqId(enHalInMode, u32IrqId);
        }
    }

    _HAL_SCL_MODULE_GetClkFromDevNode();
}
EXPORT_SYMBOL(DrvSclVpeModuleInit);

void DrvSclVpeModuleDeInit(void)
{
    _HAL_SCL_MODULE_ClearClk();

    if (g_stSclDev.refCnt)
    {
        g_stSclDev.refCnt--;
    }

    if (g_stSclDev.refCnt == 0)
    {
        HAL_SCL_ERR("[%s @ %d]\n", __FUNCTION__, 253);
        if (g_stSclDev.cdev.count)
        {
            cdev_del(&g_stSclDev.cdev);
        }
        unregister_chrdev_region(g_stSclDev.stDevNumber, HAL_SCL_MODULE_DEV_COUNT);
        g_stSclPfDev.dev.of_node = NULL;
        g_pstSclClass = NULL;
    }
    CamDeviceUnregister(g_stSclDev.pstDevice);
}
EXPORT_SYMBOL(DrvSclVpeModuleDeInit);
