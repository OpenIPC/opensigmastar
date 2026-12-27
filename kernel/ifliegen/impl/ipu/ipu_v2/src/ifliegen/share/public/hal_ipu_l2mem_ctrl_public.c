#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_l2mem_ctrl.h"
#include "ipu_macros.h"

#define IPU_L2_TABLE_NUM     17
#define IPU_L2_TABLE_SIZE    0x100
#define IPU_L2_TABLE2_OFFSET 0x80

int Hal_Ipu_L2MemCtrlSetVrTable(uint32_t u32DevId, uint8_t buffer_id, l2_table_index m_tbl_idx, uint16_t *table_entry, uint8_t table_entry_num)
{
    int                i;
    ipu_dev *          pDev = _gpstDev;
    volatile uint16_t *reg_for_buffer;

    if (buffer_id >= IPU_L2_TABLE_NUM)
    {
        return -1;
    }
    if (m_tbl_idx == E_TBL1)
    {
        reg_for_buffer = (volatile uint16_t *)((ulong)pDev->reg_vr_entry[u32DevId] + buffer_id * IPU_L2_TABLE_SIZE);
        for (i = 0; i < table_entry_num; i++)
        {
            reg_for_buffer[i] = table_entry[i];
        }
    }
    else if (m_tbl_idx == E_TBL2)
    {
        reg_for_buffer = (volatile uint16_t *)((ulong)pDev->reg_vr_entry[u32DevId] + buffer_id * IPU_L2_TABLE_SIZE + IPU_L2_TABLE2_OFFSET);
        for (i = 0; i < table_entry_num; i++)
        {
            reg_for_buffer[i] = table_entry[i];
        }
    }
    else
    {
        return -2;
    }
    return 0;
}

int Hal_Ipu_L2MemCtrlSetMrTable(uint32_t u32DevId, uint8_t buffer_id, uint16_t *table_entry, uint8_t table_entry_num)
{
    int                i;
    ipu_dev *          pDev = _gpstDev;
    volatile uint16_t *reg_for_buffer;

    if (buffer_id >= IPU_L2_TABLE_NUM)
    {
        return -1;
    }
    reg_for_buffer = (volatile uint16_t *)((ulong)pDev->reg_mr_entry[u32DevId] + buffer_id * IPU_L2_TABLE_SIZE);
    for (i = 0; i < table_entry_num; i++)
    {
        reg_for_buffer[i] = table_entry[i];
    }
    return 0;
}

int Hal_Ipu_L2MemCtrlSetPadding(uint32_t u32DevId, uint16_t padding_data)
{
    ipu_dev *          pDev            = _gpstDev;
    volatile uint16_t *reg_for_padding = pDev->reg_l2mem_ctrl[u32DevId];

    *reg_for_padding = padding_data;
    return 0;
}
