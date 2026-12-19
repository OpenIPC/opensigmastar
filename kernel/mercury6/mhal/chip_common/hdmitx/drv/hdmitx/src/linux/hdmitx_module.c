#include "../../../../../../include/common/mhal_common.h"
#include "../../inc/drv_hdmitx_module.h"
#include "cam_os_wrapper.h"
#include "../../inc/hdmitx_sysfs.h"
#include "../../inc/drv_hdmitx_os.h"
#include <linux/module.h>
#include <linux/of.h>
#include "cam_sysfs.h"
#include "ms_msys.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

#ifndef TRUE
#define TRUE                    1
#endif
#ifndef FALSE
#define FALSE                   0
#endif

#define DRV_HDMITX_DEVICE_COUNT 1
#define DRV_HDMITX_DEVICE_NAME  "mhdmitx"

#define PRINT_NONE              "\33[m"
#define PRINT_RED               "\33[1;31m"

#define printf(fmt, args...)    CamOsPrintf(fmt, ## args)

void _DrvHdmiTxUpdateHpdIrq(struct platform_device *pDev);
void _DrvHdmitxUpdateI2cId(struct platform_device *pDev);
inline void _DrvHdmitxUpdateHpdGpio(struct platform_device *pDev);
void _DrvHdmixUpdateSWDdcGpio(struct platform_device *pDev);
void _DrvHdmitxModuleInit(void);
void _DrvHdmitxModuleDeInit(void);

DrvHdmitxModuleDevice_t _tHdmitxDevice =
{
    .refCnt = 0,
    .devicenode = NULL,
    .cdev =
    {
        .kobj = {.name = DRV_HDMITX_DEVICE_NAME, },
        .owner = THIS_MODULE,
    },
};

struct class *_tHdmitxClass = NULL;
char *HdmitxClassName = "m_hdmitx_class";

u64 u64Hdmitx_DmaMask = 0xffffffffUL;

struct platform_device stDrvHdmitxPlatformDevice =
{
    .name = DRV_HDMITX_DEVICE_NAME,
    .id = 0,
    .dev =
    {
        .of_node = NULL,
        .dma_mask = &u64Hdmitx_DmaMask,
        .coherent_dma_mask = 0xffffffffUL
    }
};

void _DrvHdmiTxUpdateHpdIrq(struct platform_device *pDev)
{
    u32 u32HpdInt = 0;

    if (CamofPropertyReadU32(pDev->dev.of_node, "hpd_irq", &u32HpdInt))
    {
        u32HpdInt = 0;
    }

    DrvHdmitxOsSetHpdIrq(u32HpdInt ? 1 : 0);
}

void _DrvHdmitxUpdateI2cId(struct platform_device *pDev)
{
    u32 u32Val;

    if (CamofPropertyReadU32(pDev->dev.of_node, "i2c_id", &u32Val))
    {
        u32Val = 0;
    }

    DrvHdmitxOsSetI2cId(u32Val);
}

inline void _DrvHdmitxUpdateHpdGpio(struct platform_device *pDev)
{
    u32 u32Val;

    if (CamofPropertyReadU32(pDev->dev.of_node, "hpd_gpio", &u32Val))
    {
        printf(PRINT_RED "%s %d, No hpd_gpio property \n" PRINT_NONE, __FUNCTION__, 85);
    }
    else
    {
        MS_U8 u8Pin = u32Val & 0xFF;

        DrvHdmitxOsSetHpdGpinPin(u8Pin);
        DrvHdmitxOsGpioRequestInput(u8Pin);
    }
}

void _DrvHdmixUpdateSWDdcGpio(struct platform_device *pDev)
{
    u32 u32SwI2c = 0;
    u32 u32I2cSda = 0;
    u32 u32I2cScl = 0;

    if (CamofPropertyReadU32(pDev->dev.of_node, "i2c_sw", &u32SwI2c))
    {
        printf(PRINT_RED "%s %d, No sw i2c property \n" PRINT_NONE, __FUNCTION__, 103);
        u32SwI2c = 0;
    }

    DrvHdmitxOsSetSwI2cEn(u32SwI2c ? TRUE : FALSE);

    if (u32SwI2c)
    {
        if (CamofPropertyReadU32(pDev->dev.of_node, "i2c_sda_gpio", &u32I2cSda))
        {
            printf(PRINT_RED "%s %d, No i2c_sda_gpio property \n" PRINT_NONE, __FUNCTION__, 113);
            u32I2cSda = 0;
        }

        if (CamofPropertyReadU32(pDev->dev.of_node, "i2c_scl_gpio", &u32I2cScl))
        {
            printf(PRINT_RED "%s %d, No i2c_sda_gpio property \n" PRINT_NONE, __FUNCTION__, 119);
            u32I2cSda = 0;
        }

        DrvHdmitxOsSetSwI2cPin(u32I2cSda, u32I2cScl);
    }
}

void _DrvHdmitxModuleInit(void)
{
    int s32Ret;

    if (_tHdmitxDevice.refCnt == 0)
    {
        _tHdmitxDevice.refCnt++;

        s32Ret = alloc_chrdev_region(&_tHdmitxDevice.tDevNumber, 0, DRV_HDMITX_DEVICE_COUNT, DRV_HDMITX_DEVICE_NAME);
        if (s32Ret < 0)
        {
            printf(PRINT_RED "%s %d major number alloc fail\r\n", __FUNCTION__, 139);
        }

        if (!_tHdmitxClass)
        {
            _tHdmitxClass = msys_get_sysfs_class();
            if (!_tHdmitxClass)
            {
                _tHdmitxClass = CamClassCreate(THIS_MODULE, HdmitxClassName);
            }
        }
        else
        {
            cdev_init(&_tHdmitxDevice.cdev, &_tHdmitxDevice.fops);
            if (0 != (s32Ret = cdev_add(&_tHdmitxDevice.cdev, _tHdmitxDevice.tDevNumber, DRV_HDMITX_DEVICE_COUNT)))
            {
                printf(PRINT_RED "%s %d Unable add a character device\n" PRINT_NONE, __FUNCTION__, 155);
            }
        }

        if (_tHdmitxDevice.devicenode == NULL && _tHdmitxClass)
        {
            _tHdmitxDevice.devicenode = CamDeviceCreate(_tHdmitxClass, NULL, _tHdmitxDevice.tDevNumber, NULL, DRV_HDMITX_DEVICE_NAME);

            if (_tHdmitxDevice.devicenode == NULL)
            {
                printf(PRINT_RED "%s %d device_create() fail\n" PRINT_NONE, __FUNCTION__, 165);
            }

            DrvHdmitxSysfsInit(_tHdmitxDevice.devicenode);
        }

        if (stDrvHdmitxPlatformDevice.dev.of_node == NULL)
        {
            stDrvHdmitxPlatformDevice.dev.of_node = of_find_compatible_node(NULL, NULL, "sstar,hdmitx");

            if (stDrvHdmitxPlatformDevice.dev.of_node == NULL)
            {
                printf(PRINT_RED "%s %d Get Device mode Fail!!\n" PRINT_NONE, __FUNCTION__, 177);
            }
        }

        _DrvHdmitxUpdateI2cId(&stDrvHdmitxPlatformDevice);

        _DrvHdmitxUpdateHpdGpio(&stDrvHdmitxPlatformDevice);
        _DrvHdmiTxUpdateHpdIrq(&stDrvHdmitxPlatformDevice);
        _DrvHdmixUpdateSWDdcGpio(&stDrvHdmitxPlatformDevice);
        DrvHdmitxOsSetDeviceNode(&stDrvHdmitxPlatformDevice);
    }
}

void _DrvHdmitxModuleDeInit(void)
{
    if (_tHdmitxDevice.refCnt)
    {
        _tHdmitxDevice.refCnt--;
    }

    if (_tHdmitxDevice.refCnt == 0)
    {
        if (_tHdmitxDevice.cdev.count)
        {
            cdev_del(&_tHdmitxDevice.cdev);
        }

        unregister_chrdev_region(_tHdmitxDevice.tDevNumber, 1);

        if (_tHdmitxDevice.devicenode)
        {
            CamDeviceUnregister(_tHdmitxDevice.devicenode);
            _tHdmitxDevice.devicenode = NULL;
        }

        stDrvHdmitxPlatformDevice.dev.of_node = NULL;
        _tHdmitxClass = NULL;
    }
}
