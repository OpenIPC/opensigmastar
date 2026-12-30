#include <linux/types.h>

int camdriver_init(void);
void camdriver_exit(void);

int ISRCB_EarlyInit(void);
int mstar_csi_init(void);
s32 DrvVif_Init(void);
int mstar_sensorif_init_driver(void);
int drv_venc_init(void);
void _DrvSclVpeModuleInit(void);
void _DrvPnlModuleInit(void);
void _DrvDispModuleInit(void);
int Isp_Driver_Init(void);
int IspMid_Driver_Init(void);
int mload_init(void);
void RgnSysfsInit(void);
int MHAL_DIVP_Init(int enDeviceId);
void DivpProcInit(void);
void RgnSysfsDeInit(void);
int MHAL_DIVP_DeInit(int enDeviceId);
void DivpProcDeInit(void);
void mstar_sensorif_exit_driver(void);
void mload_cleanup(void);
void IspMid_Driver_Exit(void);
void Isp_Driver_Exit(void);
void drv_venc_exit(void);
void mstar_csi_exit(void);
s32 DrvVif_Deinit(void);

int camdriver_init(void)
{
    ISRCB_EarlyInit();
    mstar_csi_init();
    DrvVif_Init();
    mstar_sensorif_init_driver();
    drv_venc_init();
    _DrvSclVpeModuleInit();
    _DrvPnlModuleInit();
    _DrvDispModuleInit();
    Isp_Driver_Init();
    IspMid_Driver_Init();
    mload_init();
    RgnSysfsInit();
    MHAL_DIVP_Init(0);
    DivpProcInit();
    return 0;
}

void camdriver_exit(void)
{
    RgnSysfsDeInit();
    DivpProcDeInit();
    mstar_sensorif_exit_driver();
    MHAL_DIVP_DeInit(0);
    mload_cleanup();
    IspMid_Driver_Exit();
    Isp_Driver_Exit();
    drv_venc_exit();
    mstar_csi_exit();
    DrvVif_Deinit();
}
