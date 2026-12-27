#ifndef _DRV_IVE_H_
#define _DRV_IVE_H_


#include "cam_os_wrapper.h"
#include "drv_ive_datatype.h"
#include "drv_ive_st.h"

DRV_IVE_STATE_e DRV_IVE_IsrHandler(int irq, DRV_IVE_HANDLE *handle);

void DRV_IVE_ExtractRequest(DRV_IVE_HANDLE *handle);

void DRV_IVE_ExtractRequestByChn(DRV_IVE_HANDLE *handle, DRV_IVE_FILE_DATA *file_data);

void DRV_IVE_Init(DRV_IVE_HANDLE *handle, ss_phys_addr_t *u64BankBase);

void DRV_IVE_Release(DRV_IVE_HANDLE *handle);

DRV_IVE_IOC_ERROR_e DRV_IVE_Process(DRV_IVE_HANDLE *handle, DRV_IVE_FILE_DATA *file_data);

void DRV_IVE_PostProcess(DRV_IVE_HANDLE *handle);

DRV_IVE_FILE_DATA *DRV_IVE_PreProcess(DRV_IVE_HANDLE *handle);

void DRV_IVE_Reset(DRV_IVE_HANDLE *handle);

void DRV_IVE_DebugRegDump(DRV_IVE_FILE_DATA *file_data);

#endif
