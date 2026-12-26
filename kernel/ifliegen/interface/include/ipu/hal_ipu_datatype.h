#ifndef _HAL_IPU_DATATYPE_H_
#define _HAL_IPU_DATATYPE_H_

typedef struct _ipu_dev ipu_dev;
typedef struct _reg_imi_peri_ reg_imi_peri;
typedef struct _reg_ipu_cctrl0_ reg_ipu_cctrl;
typedef struct _reg_ipu_ctrl0_ reg_ipu_ctrl;
typedef struct _reg_ipu_debug_ reg_ipu_debug;
typedef struct _reg_ipu_dma_para0_ reg_ipu_dma_para;
typedef struct _reg_ipu_global_ctrl_ reg_ipu_global_ctrl;
typedef struct _reg_ipu_l2mem_ctrl0_ reg_ipu_l2mem_ctrl;
typedef struct _reg_ipu_log_ reg_ipu_log;
typedef struct _reg_ipu_lut_ctrl_ reg_ipu_lut_ctrl;
typedef struct _reg_ipu_mmu_ctrl_ reg_ipu_mmu_ctrl;
typedef struct _reg_ipu_sr_region reg_ipu_sr_region;
typedef struct _reg_ipu_sys_ctrl_reg_ reg_ipu_sys_ctrl_reg;
typedef struct _riscv_remap riscv_remap;

#include "ipu_std_datatype.h"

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

typedef enum
{
    E_ACCESS_REG_BY_BIT_FIELD = 0,
    E_ACCESS_REG_BY_RIU = 1,
    E_ACCESS_REG_BY_CMDQ = 2,
} e_AccessRegMethod;

struct _ipu_dev
{
    reg_ipu_global_ctrl *ipu_global_ctrl[2];
    reg_ipu_ctrl *ipu_ctrl[2];
    reg_ipu_cctrl *ipu_core_ctrl[2];
    reg_ipu_sr_region *sr[2];
    reg_ipu_dma_para *dma_para[2];
    reg_ipu_sys_ctrl_reg *sys_ctrl_reg;
    reg_ipu_mmu_ctrl *mmu_ctrl[2];
    reg_ipu_log *ipu_log[2];
    void *reg_vr_entry[2];
    void *reg_mr_entry[2];
    void *reg_l2mem_ctrl[2];
    void *reg_l2maskmem_ctrl[2];
    void *reg_bias_mem[2];
    unsigned int *table0_raw[2];
    unsigned int *table0_den[2];
    unsigned int *table1_raw[2];
    unsigned int *table1_den[2];
    reg_ipu_lut_ctrl *table0_param[2];
    reg_ipu_lut_ctrl *table1_param[2];
    reg_ipu_l2mem_ctrl *l2mem_ctrl[2];
    reg_ipu_debug *ipu_debug[2];
    reg_imi_peri *imi_peri;
    void *pChiptopBase;
    void *pIpuBase;
    void *pPrivate;
    int access_reg_method[2];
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

enum _l2_table_index
{
    E_TBL1 = 0,
    E_TBL2 = 1,
};

typedef enum _l2_table_index l2_table_index;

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
    uint32_t imi_cfg_size;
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
    uint32_t u32DmaLoadSwitch;
    uint32_t u32AxiModeForceEn;
    uint32_t u32AxiModeForceMode;
    uint32_t u32EmiPortSel;
    uint32_t u32PerfTimeoutCnt;
    uint32_t u32EngineTimeoutCnt;
    uint8_t u8Exclusive;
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
    unsigned char outDiv;
    unsigned char postDiv;
    unsigned int freq_mhz;
} IPU_FreqTable_t;

typedef struct
{
    uint32_t u32ImiBaseAddr;
    uint32_t u32ImiSize;
    uint32_t u32InstAddr;
    uint32_t u32InstSize;
    uint8_t bTrigerStInst;
} StaticInstInfo_t;

typedef struct
{
    StaticInstInfo_t *pstStaticInfo;
    void *pstDynamicInfo;
    uint32_t bEnableDyInstInL3;
} OfflineInstInfo_t;

#endif
