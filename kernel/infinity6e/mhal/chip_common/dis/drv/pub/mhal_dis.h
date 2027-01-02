#ifndef MHAL_DIS_H
#define MHAL_DIS_H

#include "cam_os_wrapper.h"
#include "gyro.h"

#define DIS_MATRIX_NUM      9
#define DIS_MAX_SLICE_NUM   30

typedef struct
{
    u16 u16TotalLines;
    u16 u16VbLines;
    u16 u16CellWidth;
    u16 u16CellHeight;
    u32 u32FocalLengthX;
    u32 u32FocalLengthY;
    u32 u32LineTime;
} MHAL_DIS_InitParam_t;

typedef struct
{
    u64 u64GyroPts;
    u32 u32ShutterDuration;
    u16 u16FrameRate;
    u16 u16InputWidth;
    u16 u16InputHeight;
    u16 u16OutputWidth;
    u16 u16OutputHeight;
    u16 u16UseUserMatrix;
    int as32Matrix[DIS_MATRIX_NUM];
    u32 u32FocalLengthX;
    u32 u32FocalLengthY;
    u16 u16Suspend;
} MHAL_DIS_Param_t;

typedef struct
{
    int as32Matrix[DIS_MATRIX_NUM];
} MHAL_DIS_Matrix_t;

typedef void (*MHAL_DIS_GetPts_fp)(u64 *pu64Pts);

int MHal_DIS_RegisterGyroHanderCallback(MHAL_DIS_GyroRegisterHander_t *pHander);
int MHal_DIS_UnRegisterGyroHanderCallback(void);
int MHal_DIS_RegisterGetPtsCallback(MHAL_DIS_GetPts_fp pfnGetPts);
int MHAL_DIS_CreateDevice(u32 u32DevId, void **ppDevHandle);
int MHAL_DIS_DestroyDevice(void *pDevHandle);
int MHAL_DIS_Init(u32 u32DevId, int eDisType, MHAL_DIS_InitParam_t *pstInitParam, void **ppDevHandle);
int MHAL_DIS_UpdateGyro(void *pDevHandle, MHAL_DIS_Param_t *pstParam);
int MHAL_DIS_UpdateGME(void *pDevHandle, void *pstParam);
int MHAL_DIS_QuerySliceCnt(void *pDevHandle, MHAL_DIS_Param_t *pstParam, int s32UserSliceCnt, u16 *pu16RealSliceCnt);
int MHAL_DIS_CalMatrix(void *pDevHandle, MHAL_DIS_Param_t *pstParam, int s32SliceCnt, MHAL_DIS_Matrix_t *pstMatrix);
int MHAL_DIS_Deinit(void **ppDevHandle);

#endif
