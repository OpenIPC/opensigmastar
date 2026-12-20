#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_PUB_HAL_DISP_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_PUB_HAL_DISP_H_


typedef struct
{
    unsigned char bClkGpCtrl[2];
    void *pvCmdqCtx[3];
    void *pvClkGpCtrl[2];
} HalDispHwContain_t;

unsigned char HalDispGetCmdqByCtx(void *pCtx, void **pCmdqCtx);

unsigned char HalDispGetCmdqIdByDevId(long unsigned int u32DevId, long int *ps32CmdqId);

unsigned char HalDispGetCmdqIdByDmaId(long unsigned int u32DmaId, long int *ps32CmdqId);

#endif
