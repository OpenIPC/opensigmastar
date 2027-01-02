#include <linux/types.h>

int camdriver_init(void);
void camdriver_exit(void);

int ISRCB_EarlyInit(void);
int mstar_csi_init(void);
s32 DrvVif_Init(void);
int mstar_sensorif_init_driver(void);
int drv_venc_init(void);
void DRV_LDC_Init_KernelModule(void);
void _DrvSclVpeModuleInit(void);
int Isp_Driver_Init(void);
int IspMid_Driver_Init(void);
int mload_init(void);
void _DrvPnlModuleInit(void);
void _DrvDispModuleInit(void);
void _DrvMipiTxCsiModuleInit(void);
void RgnSysfsInit(void);
void DivpProcInit(void);
void mload_cleanup(void);
void IspMid_Driver_Exit(void);
void Isp_Driver_Exit(void);
void mstar_sensorif_exit_driver(void);
void _DrvSclVpeModuleDeInit(void);
void DRV_LDC_DeInit_KernelModule(void);
void drv_venc_exit(void);
void mstar_csi_exit(void);
void RgnSysfsDeInit(void);
void DivpProcDeInit(void);

/* a board can do without one of them, so the others are still started */
#define CAMDRIVER_CHECK(fn)                                      \
    do {                                                         \
        int ret = fn();                                          \
        if (ret)                                                 \
            printk(KERN_ERR "mhal: %s failed: %d\n", #fn, ret); \
    } while (0)

int camdriver_init(void)
{
    ISRCB_EarlyInit();
    CAMDRIVER_CHECK(mstar_csi_init);
    CAMDRIVER_CHECK(DrvVif_Init);
    CAMDRIVER_CHECK(mstar_sensorif_init_driver);
    drv_venc_init();
    DRV_LDC_Init_KernelModule();
    _DrvSclVpeModuleInit();
    CAMDRIVER_CHECK(Isp_Driver_Init);
    CAMDRIVER_CHECK(IspMid_Driver_Init);
    CAMDRIVER_CHECK(mload_init);
    _DrvPnlModuleInit();
    _DrvDispModuleInit();
    _DrvMipiTxCsiModuleInit();
    RgnSysfsInit();
    DivpProcInit();
    return 0;
}

void camdriver_exit(void)
{
    mload_cleanup();
    IspMid_Driver_Exit();
    Isp_Driver_Exit();
    mstar_sensorif_exit_driver();
    _DrvSclVpeModuleDeInit();
    DRV_LDC_DeInit_KernelModule();
    drv_venc_exit();
    mstar_csi_exit();
    RgnSysfsDeInit();
    DivpProcDeInit();
}
