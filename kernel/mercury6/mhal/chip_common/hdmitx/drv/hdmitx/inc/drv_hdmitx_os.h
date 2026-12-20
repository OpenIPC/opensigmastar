#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_OS_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_DRV_HDMITX_OS_H_

#include "../../../../../include/common/mhal_common.h"
#include "linux/drv_hdmitx_os_header.h"

MS_BOOL DrvHdmitxOsInit(void);

MS_U32 DrvHdmitxOsGetSystemTime(void);

MS_BOOL DrvHdmitxOsCreateTimer(DrvHdmitxOsTimerConfig_t *pTimerCfg);

MS_BOOL DrvHdmitxOsDeleteTimer(DrvHdmitxOsTimerConfig_t *pTimerCfg);

MS_BOOL DrvHdmitxOsStopTimer(DrvHdmitxOsTimerConfig_t *pTimerCfg);

MS_BOOL DrvHdmitxOsStartTimer(DrvHdmitxOsTimerConfig_t *pTimerCfg);

MS_BOOL DrvHdmitxOsCreateMutex(DrvHdmitxOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvHdmitxOsDestroyMutex(DrvHdmitxOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvHdmitxOsObtainMutex(DrvHdmitxOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvHdmitxOsReleaseMutex(DrvHdmitxOsMutexConfig_t *pstMutexCfg);

MS_S32 DrvHdmitxOsCreateEventGroup(char *pEventName);

MS_BOOL DrvHdmitxOsDeleteEventGroup(MS_S32 s32EventGroupId);

MS_BOOL DrvHdmitxOsSetEvent(MS_S32 s32EventGroupId, MS_U32 u32EventFlag);

MS_BOOL DrvHdmitxOsWaitEvent(MS_S32 s32EventGroupId, MS_U32 u32WaitEventFlag, MS_U32 *pu32RetrievedEventFlag, DrvHdmitxOsEventWaitMoodeType_e eWaitMode, MS_U32 u32WaitMs);

MS_U32 DrvHdmitxOsDisableAllInterrupts(void);

MS_BOOL DrvHdmitxOsRestoreAllInterrupts(MS_U32 u32OldInterrupts);

MS_BOOL DrvHdmitxOsCreateSemaphore(DrvHdmitxOsSemConfig_t *pstSemaphoreCfg, MS_U32 u32InitVal);

void DrvHdmitxOsObtainSemaphore(DrvHdmitxOsSemConfig_t *pstSemaphoreCfg);

void DrvHdmitxOsReleaseSemaphore(DrvHdmitxOsSemConfig_t *pstSemaphoreCfg);

MS_BOOL DrvHdmitxOsCreateTask(DrvHdmitxOsTaskConfig_t *pstTaskCfg, TaskEntryCb pTaskEntry, void *pDataPtr, char *pTaskName, MS_BOOL bAuotStart);

MS_BOOL DrvHdmitxOsGetMmioBase(MS_VIRT *pu32BaseAddr, MS_PHY *pu32BaseSize, DrvHdmitxOsMmioType_e enType);

MS_BOOL DrvHdmitxOsSetGpioValue(MS_U8 u8GpioNum, MS_U8 u8Val);

MS_BOOL DrvHdmitxOsGetGpioValue(MS_U8 u8GpioNum);

MS_BOOL DrvHdmitxOsGpioRequestOutput(MS_U8 u8GpioNum);

MS_BOOL DrvHdmitxOsGpioRequestInput(MS_U8 u8GpioNum);

MS_BOOL DrvHdmitxOsGpioIrq(MS_U8 u8GpioNum, InterruptCb pIsrCb, MS_BOOL bEn);

void DrvHdmitxOsSetHpdIrq(MS_BOOL bEn);

MS_BOOL DrvHdmitxOsSetI2cAdapter(MS_U16 u16Id);

MS_BOOL DrvHdmitxOsSetI2cWriteBytes(MS_U8 u8SlaveAdr, MS_U8 u8SubAdr, MS_U8 *pBuf, MS_U16 u16BufLen, MS_BOOL bSendStop);

MS_BOOL DrvHdmitxOsSetI2cReadBytes(MS_U8 u8SlaveAdr, MS_U8 u8SubAdr, MS_U8 *pBuf, MS_U16 u16BufLen);

void *DrvHdmitxOsMemAlloc(MS_U32 u32Size);

void DrvHdmitxOsMemRelease(void *pPtr);

void DrvHdmitxOsMsSleep(MS_U32 u32Msec);

void DrvHdmitxOsMsDelay(MS_U32 u32Msec);

void DrvHdmitxOsUsDelay(MS_U32 u32Usec);

void DrvHdmitxOsSetI2cId(MS_U16 u16Id);

MS_U16 DrvHdmitxOsGetI2cId(void);

MS_BOOL DrvHdmitxOsSetDeviceNode(void *pPlatFormDev);

MS_BOOL DrvHdmitxOsSetClkOn(void *pClkEn, void *pClkRate, MS_U32 u32ClkRateSize);

MS_BOOL DrvHdmitxOsSetClkOff(void *pClkEn, void *pClkRate, MS_U32 u32ClkRateSize);

MS_BOOL DrvHdmitxOsSetHpdGpinPin(MS_U8 u8Pin);

MS_U8 DrvHdmitxOsGetHpdGpinPin(void);

void DrvHdmitxOsSetSwI2cPin(MS_U8 u8SdaPin, MS_U8 u8SclPin);

void DrvHdmitxOsSetSwI2cEn(MS_BOOL bEn);

MS_U32 DrvHdmitxOsGetCpuSpeedMhz(void);

void DrvHdmitxOsSetDebugEnable(MS_BOOL bEn);

#endif
