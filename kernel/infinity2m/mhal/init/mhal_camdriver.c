int camdriver_init(void);
void camdriver_exit(void);

void _DrvPnlModuleInit(void);
void _DrvPnlModuleExit(void);
void _DrvDispModuleInit(void);
void _DrvDispModuleExit(void);
void _DrvGeModuleInit(void);
void _DrvGeModuleExit(void);
int drv_venc_init(void);
void drv_venc_exit(void);
void DivpProcInit(void);
void DivpProcDeInit(void);

int camdriver_init(void)
{
    _DrvPnlModuleInit();
    _DrvDispModuleInit();
    _DrvGeModuleInit();
    drv_venc_init();
    DivpProcInit();
    return 0;
}

void camdriver_exit(void)
{
    DivpProcDeInit();
    drv_venc_exit();
    _DrvGeModuleExit();
    _DrvDispModuleExit();
    _DrvPnlModuleExit();
}
