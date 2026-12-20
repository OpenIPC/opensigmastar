#include <linux/stddef.h>
#include "drv/inc/drv_sensor_i2c.h"
#include "drv/inc/drv_sensorif_work_pool.h"
#include "drv/inc/sensor_drv_math.h"
#include "drv/inc/sensorif_earlyinit.h"
#include "drv/inc/sensorif_log.h"
#include "drv/inc/sensorif_ut.h"
#include "drv/pub/drv_sensor_if.h"
#include "drv/pub/drv_sensor_io.h"
#include "hal/mercury6/inc/hal_sensor_if.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(SensorShutterInfo_t, 16);
CHECK_OFF(SensorShutterInfo_t, length, 0);
CHECK_OFF(SensorShutterInfo_t, max, 4);
CHECK_OFF(SensorShutterInfo_t, min, 8);
CHECK_OFF(SensorShutterInfo_t, step, 12);
CHECK_SIZE(SensorIfAttr_u, 36);
CHECK_SIZE(SensorCamRes_t, 72);
CHECK_OFF(SensorCamRes_t, width, 0);
CHECK_OFF(SensorCamRes_t, height, 4);
CHECK_OFF(SensorCamRes_t, max_fps, 8);
CHECK_OFF(SensorCamRes_t, min_fps, 12);
CHECK_OFF(SensorCamRes_t, crop_start_x, 16);
CHECK_OFF(SensorCamRes_t, crop_start_y, 20);
CHECK_OFF(SensorCamRes_t, nOutputWidth, 24);
CHECK_OFF(SensorCamRes_t, nOutputHeight, 28);
CHECK_OFF(SensorCamRes_t, strResDesc, 32);
CHECK_OFF(SensorCamRes_t, nMinFrameLengthLine, 64);
CHECK_OFF(SensorCamRes_t, nRowTime, 68);
CHECK_SIZE(SensorPlaneInfo_t, 112);
CHECK_OFF(SensorPlaneInfo_t, nSNRPadID, 0);
CHECK_OFF(SensorPlaneInfo_t, nWidth, 4);
CHECK_OFF(SensorPlaneInfo_t, nHeight, 8);
CHECK_OFF(SensorPlaneInfo_t, nMaxFps, 12);
CHECK_OFF(SensorPlaneInfo_t, nMinFps, 16);
CHECK_OFF(SensorPlaneInfo_t, nCropStartX, 20);
CHECK_OFF(SensorPlaneInfo_t, nCropStartY, 24);
CHECK_OFF(SensorPlaneInfo_t, eBayerID, 28);
CHECK_OFF(SensorPlaneInfo_t, eRGBIRID, 32);
CHECK_OFF(SensorPlaneInfo_t, eDataPrec, 36);
CHECK_OFF(SensorPlaneInfo_t, nVCNum, 40);
CHECK_OFF(SensorPlaneInfo_t, nAEGainDelay, 44);
CHECK_OFF(SensorPlaneInfo_t, nAEShutterDelay, 48);
CHECK_OFF(SensorPlaneInfo_t, nAEGainCtrlNum, 52);
CHECK_OFF(SensorPlaneInfo_t, nAEShutterCtrlNum, 56);
CHECK_OFF(SensorPlaneInfo_t, aModelID, 60);
CHECK_OFF(SensorPlaneInfo_t, u32ShutterUs, 92);
CHECK_OFF(SensorPlaneInfo_t, u32SensorGainX1024, 96);
CHECK_OFF(SensorPlaneInfo_t, u32CompGain, 100);
CHECK_OFF(SensorPlaneInfo_t, eYuvOder, 104);
CHECK_OFF(SensorPlaneInfo_t, u8RgbOrYuv, 108);
CHECK_SIZE(SensorInfo_t, 80);
CHECK_OFF(SensorInfo_t, eIfBusType, 0);
CHECK_OFF(SensorInfo_t, uIfAttr, 4);
CHECK_OFF(SensorInfo_t, ePwdnPol, 40);
CHECK_OFF(SensorInfo_t, eRstPol, 44);
CHECK_OFF(SensorInfo_t, eVsyncPol, 48);
CHECK_OFF(SensorInfo_t, eHsyncPol, 52);
CHECK_OFF(SensorInfo_t, ePclkPol, 56);
CHECK_OFF(SensorInfo_t, eHDRSupport, 60);
CHECK_OFF(SensorInfo_t, nChnBitMask, 64);
CHECK_OFF(SensorInfo_t, nPlaneCount, 68);
CHECK_OFF(SensorInfo_t, nMclk, 72);
CHECK_OFF(SensorInfo_t, nPixelSize, 76);
CHECK_SIZE(struct SensorAnadecSrcAttr_s, 24);
CHECK_OFF(struct SensorAnadecSrcAttr_s, eStatus, 0);
CHECK_OFF(struct SensorAnadecSrcAttr_s, eTransferMode, 4);
CHECK_OFF(struct SensorAnadecSrcAttr_s, eFormat, 8);
CHECK_OFF(struct SensorAnadecSrcAttr_s, width, 12);
CHECK_OFF(struct SensorAnadecSrcAttr_s, height, 16);
CHECK_OFF(struct SensorAnadecSrcAttr_s, u32Fps, 20);
CHECK_SIZE(SensorAnadecSrcAttr_t, 24);
CHECK_OFF(SensorAnadecSrcAttr_t, eStatus, 0);
CHECK_OFF(SensorAnadecSrcAttr_t, eTransferMode, 4);
CHECK_OFF(SensorAnadecSrcAttr_t, eFormat, 8);
CHECK_OFF(SensorAnadecSrcAttr_t, width, 12);
CHECK_OFF(SensorAnadecSrcAttr_t, height, 16);
CHECK_OFF(SensorAnadecSrcAttr_t, u32Fps, 20);
CHECK_SIZE(SensorI2cParam, 24);
CHECK_OFF(SensorI2cParam, u32SlaveAddr, 0);
CHECK_OFF(SensorI2cParam, u32RegLen, 4);
CHECK_OFF(SensorI2cParam, u32DataLen, 8);
CHECK_OFF(SensorI2cParam, u32I2cSpeed, 12);
CHECK_OFF(SensorI2cParam, u32Reg, 16);
CHECK_OFF(SensorI2cParam, u32Data, 20);
CHECK_SIZE(SensorIfThreadWork_t, 12);
CHECK_OFF(SensorIfThreadWork_t, fpCB, 0);
CHECK_OFF(SensorIfThreadWork_t, pData, 4);
CHECK_OFF(SensorIfThreadWork_t, eStatus, 8);
CHECK_SIZE(SensorIfThreadWqPool_t, 280);
CHECK_OFF(SensorIfThreadWqPool_t, tLock, 0);
CHECK_OFF(SensorIfThreadWqPool_t, tNumWorks, 40);
CHECK_OFF(SensorIfThreadWqPool_t, nWIdx, 44);
CHECK_OFF(SensorIfThreadWqPool_t, nRIdx, 48);
CHECK_OFF(SensorIfThreadWqPool_t, tTsem, 52);
CHECK_OFF(SensorIfThreadWqPool_t, tThread, 84);
CHECK_OFF(SensorIfThreadWqPool_t, tWorks, 88);
CHECK_SIZE(union SENSOR_IOCTL_CMD, 84);
CHECK_SIZE(SensorIoCmd_u, 84);
}
