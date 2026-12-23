#include <linux/types.h>

int ISRCB_EarlyInit(void);
int mstar_csi_init(void);
s32 DrvVif_Init(void);
int mstar_sensorif_init_driver(void);
int drv_venc_init(void);
void DRV_LDC_Init_KernelModule(void);
void _DrvSclVpeModuleInit(void);
int Isp_Driver_Init(void);
int IspScl_Driver_Init(void);
int IspMid_Driver_Init(void);
int mload_init(void);
void _DrvGeModuleInit(void);
void DrvJPDModuleInit(void);
void _DrvHdmitxModuleInit(void);
void _DrvPnlModuleInit(void);
void _DrvDispModuleInit(void);
void _DrvMipiTxCsiModuleInit(void);
void RgnSysfsInit(void);
void DRV_DIVP_PROC_Init(void);
void mload_cleanup(void);
void IspMid_Driver_Exit(void);
void IspScl_Driver_Exit(void);
void Isp_Driver_Exit(void);
void mstar_sensorif_exit_driver(void);
void _DrvHdmitxModuleDeInit(void);
void _DrvPnlModuleDeInit(void);
void _DrvDispModuleDeInit(void);
void _DrvSclVpeModuleDeInit(void);
void DRV_LDC_DeInit_KernelModule(void);
void drv_venc_exit(void);
void _DrvGeRemove(void);
s32 DrvVif_Deinit(void);
void _DrvMipiTxCsiModuleDeInit(void);
void DrvJPDModuleExit(void);
void mstar_csi_exit(void);
void RgnSysfsDeInit(void);
void DRV_DIVP_PROC_DeInit(void);
void MDRV_IPU_UnmappingIO(void);

int camdriver_init(void)
{
    ISRCB_EarlyInit();
    mstar_csi_init();
    DrvVif_Init();
    mstar_sensorif_init_driver();
    drv_venc_init();
    DRV_LDC_Init_KernelModule();
    _DrvSclVpeModuleInit();
    Isp_Driver_Init();
    IspScl_Driver_Init();
    IspMid_Driver_Init();
    mload_init();
    _DrvGeModuleInit();
    DrvJPDModuleInit();
    _DrvHdmitxModuleInit();
    _DrvPnlModuleInit();
    _DrvDispModuleInit();
    _DrvMipiTxCsiModuleInit();
    RgnSysfsInit();
    DRV_DIVP_PROC_Init();
    return 0;
}

void camdriver_exit(void)
{
    mload_cleanup();
    IspMid_Driver_Exit();
    IspScl_Driver_Exit();
    Isp_Driver_Exit();
    mstar_sensorif_exit_driver();
    _DrvMipiTxCsiModuleDeInit();
    _DrvHdmitxModuleDeInit();
    _DrvPnlModuleDeInit();
    _DrvDispModuleDeInit();
    _DrvSclVpeModuleDeInit();
    DRV_LDC_DeInit_KernelModule();
    drv_venc_exit();
    _DrvGeRemove();
    DrvJPDModuleExit();
    DrvVif_Deinit();
    mstar_csi_exit();
    RgnSysfsDeInit();
    DRV_DIVP_PROC_DeInit();
    MDRV_IPU_UnmappingIO();
}
