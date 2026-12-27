#ifndef _DRV_VIF_UTILS_H_
#define _DRV_VIF_UTILS_H_

typedef struct DRV_VIF_DrvVifRegDumpOpt_s DRV_VIF_DrvVifRegDumpOpt_t;
typedef struct DRV_VIF_FramesInfo_s VifFramesInfo_t;

#include "cam_os_wrapper.h"
#include "hal_vif_datatype_pub.h"
#include <asm-generic/int-ll64.h>

u32 DRV_VIF_Crc32Check(void *ptr, u32 length);

void *DRV_VIF_DevGet(void);

int DRV_VIF_InIrq(void);

int DRV_VIF_IrqOfParseAndMap(int cnt);

int DRV_VIF_RequestIrq(unsigned int virq, const char *name, void *dev);

void DRV_VIF_FreeIrq(unsigned int virq, void *dev);

int DRV_VIF_DevnodeInit(void);
void DRV_VIF_DevnodeDeInit(void);
int DRV_VIF_Unmap(void *addr);

int DRV_VIF_RegisterMiscDevice(void);

void DRV_VIF_UnregisterMiscDevice(void);

void *DRV_VIF_ModuleGetClkHd(u32 core_id, VifClkType_e clk_type);

int DRV_VIF_ModuleInsmod(void);

int DRV_VIF_ModuleRmmod(void);

u8 DRV_VIF_VifRegBitShift(u16 nBitmask);

int DRV_VIF_ClkCtrl(u32 core_id, VifClkType_e clk_type, u8 enable);

int DRV_VIF_ClkSetRate(u32 core_id, VifClkType_e clk_type, u32 rate);

int DRV_VIF_ClkGetPreRate(u32 core_id, VifClkType_e clk_type, u32 *prate);

s32 DRV_VIF_ClkSetPreRate(u32 core_id, VifClkType_e clk_type, u32 rate);

s32 DRV_VIF_ClkGetNodeRate(u32 core_id, VifClkType_e clk_type, u32 *pu32Rate);

u32 DRV_VIF_ClkGetRateByIdx(u32 core_id, VifClkType_e clk_type, u32 idx);

u32 DRV_VIF_ClkGetClkDfs(u32 core_id, VifClkType_e clk_type, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator);

s32 DRV_VIF_SwIdMappingPhyId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits);

s32 DRV_VIF_PhyIdMappingSwId(u32 id, u32 grp_num, u32 num_per_grp, u32 maskbits);

u64 DRV_VIF_GetUsTimeStamp(void);

void DRV_VIF_FrameCalculatePts(VifFramesInfo_t *buff_info, u64 pts1, u64 pts2);

s32 DRV_VIF_ShowInfo(u32 ch, void *m);

struct DRV_VIF_DrvVifRegDumpOpt_s
{
    void *p_out;
    void (*fpPrintBank)(void *, u16, const void *, char *);
};

typedef struct DRV_VIF_DrvVifRegDumpOpt_s DRV_VIF_DrvVifRegDumpOpt_t;

void DRV_VIF_SetLastErrMsg(const char *fmt, ...);

#endif
