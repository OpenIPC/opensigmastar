#ifndef _INTERFACE_INCLUDE_IPU_HAL_IPU_DATATYPE_H_
#define _INTERFACE_INCLUDE_IPU_HAL_IPU_DATATYPE_H_

#include "reg_ipu_cctrl.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_dma_ctrl.h"
#include "reg_ipu_dma_para.h"
#include "reg_ipu_global_ctrl.h"
#include "reg_ipu_log.h"
#include "reg_ipu_lut_ctrl.h"
#include "reg_ipu_mmu_ctrl.h"
#include "reg_ipu_sr.h"
#include <linux/types.h>

struct _riscv_remap
{
    volatile unsigned int enable;
    volatile unsigned int start_addr;
    volatile unsigned int end_addr;
    volatile unsigned int offset;
};

typedef struct _riscv_remap riscv_remap;

typedef struct
{
    riscv_remap remap[4];
} riscv_remap_group;

struct _ipu_dev
{
    reg_ipu_global_ctrl *ipu_global_ctrl[1];
    reg_ipu_ctrl *ipu_ctrl[1];
    reg_ipu_cctrl *ipu_core_ctrl[1];
    reg_ipu_sr_region *sr[1];
    reg_ipu_dma_ctrl *dma_ctrl[1];
    reg_ipu_dma_para *dma_para[1];
    reg_ipu_mmu_ctrl *mmu_ctrl[1];
    reg_ipu_log *ipu_log[1];
    void *reg_vr_entry[1];
    void *reg_mr_entry[1];
    void *reg_l2mem_ctrl[1];
    void *reg_l2maskmem_ctrl[1];
    void *reg_bias_mem[1];
    unsigned int *table0_raw[1];
    unsigned int *table0_den[1];
    unsigned int *table1_raw[1];
    unsigned int *table1_den[1];
    reg_ipu_lut_ctrl *table0_param[1];
    reg_ipu_lut_ctrl *table1_param[1];
};

typedef struct _ipu_dev ipu_dev;

enum _ipu_op_type
{
    E_IPU_NA = 0,
    E_IPU_VR = 1,
    E_IPU_MR = 2,
    E_IPU_EVR = 3,
    E_IPU_SR8 = 4,
    E_IPU_SR16 = 5,
    E_IPU_SR32 = 6,
    E_IPU_SRV = 8,
    E_IPU_SR2V = 9,
    E_IPU_SR4V = 10,
    E_IPU_DMA_CHANNEL = 10,
    E_IPU_ENGINE = 11,
    E_IPU_INSTQ = 12,
    E_IPU_BR32 = 13,
    E_IPU_EBR32 = 14,
    E_IPU_ESR32 = 15,
};

typedef enum _ipu_op_type ipu_mtype;

typedef enum
{
    EN_DMA_STASTIC_TYPE_LOAD_E = 0,
    EN_DMA_STASTIC_TYPE_LOAD_I = 1,
    EN_DMA_STASTIC_TYPE_STORE_E = 2,
    EN_DMA_STASTIC_TYPE_STORE_I = 3,
    EN_DMA_STASTIC_TYPE_MAX = 4,
} EN_DMA_STASTIC_TYPE_e;

typedef enum
{
    EN_L3DMA_STASTIC_TYPE_LOAD_QID0 = 0,
    EN_L3DMA_STASTIC_TYPE_LOAD_QID1 = 1,
    EN_L3DMA_STASTIC_TYPE_LOAD_INST = 2,
    EN_L3DMA_STASTIC_TYPE_LOAD_TCM = 3,
    EN_L3DMA_STASTIC_TYPE_STORE_QID0 = 4,
    EN_L3DMA_STASTIC_TYPE_STORE_QID1 = 5,
    EN_L3DMA_STASTIC_TYPE_STORE_LOG = 6,
    EN_L3DMA_STASTIC_TYPE_MOVE = 7,
    EN_L3DMA_STASTIC_TYPE_MAX = 8,
} EN_L3DMA_STASTIC_TYPE_e;

typedef struct
{
    uint32_t mmu_en;
    uint32_t l3_cfg_size;
    int32_t remap_cfg;
    uint32_t remap_cfg_mask;
    uint32_t burst_ost_num_mask;
    uint32_t burst_len_set_mask;
    uint64_t mmu_cfg_addr;
    uint32_t mmu_cfg_size;
    uint32_t l2_dma_e_qos_mask;
    uint32_t l2_dma_i_qos_mask;
    uint32_t l3_dma_qos_mask;
} ipu_dma_param;

typedef enum
{
    IPU_MULTICORE_MODE = 0,
    IPU_SINGLECORE_MODE = 1,
} IPU_WORK_MODE_TYPE;

typedef struct
{
    IPU_WORK_MODE_TYPE work_mode;
    uint32_t dev_id;
    ipu_dma_param dma_param;
    uint32_t bSerialMode;
} ipu_dev_param;

typedef struct
{
    uint32_t u32TcmEmiAddr;
    uint32_t u32TcmOffsetAddr;
    uint32_t u32TcmRiscvAddr;
    uint32_t u32TcmLen;
    uint32_t u32TcmPri;
} L3DmaTcmParam_t;

typedef struct
{
    unsigned char high;
    unsigned char mid;
    unsigned char low;
    unsigned int freq_mhz;
} IPU_FreqTable_t;

#endif
