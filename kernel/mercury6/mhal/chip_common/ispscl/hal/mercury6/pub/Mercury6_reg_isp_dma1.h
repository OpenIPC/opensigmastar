#ifndef _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_MERCURY6_REG_ISP_DMA1_H_
#define _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_MERCURY6_REG_ISP_DMA1_H_


typedef struct
{
    unsigned int reg_isp_rdma_en : 1;
    unsigned int reg_vs_selwdma : 1;
    unsigned int reg_isp_dma_ring_buf_en : 1;
    unsigned int reg_isp_dma_ring_hold_disable : 1;
    unsigned int reg_isp_rdma_auto : 1;
    unsigned int reg_rvsync_wait_md : 1;
    unsigned int reg_load_reg : 1;
    unsigned int reg_isp_rdma_rreq_hpri_set : 1;
    unsigned int reg_isp_rdma_mode : 4;
    unsigned int reg_isp_rdma_miu_sel : 2;
    unsigned int reg_lock_mode : 1;
    unsigned int reg_isp_rdma_rreq_rst : 1;
    unsigned int : 16;
    unsigned int reg_isp_rdma_pitch : 13;
    unsigned int : 19;
    unsigned int reg_isp_dma_ring_buf_sz : 13;
    unsigned int : 19;
    unsigned int reg_isp_rdma_dummy : 16;
    unsigned int : 16;
    unsigned int reg_isp_rdma_width_m1 : 13;
    unsigned int : 19;
    unsigned int reg_isp_rdma_height_m1 : 13;
    unsigned int : 19;
    unsigned int reg_isp_rdma_startx : 6;
    unsigned int : 2;
    unsigned int reg_isp_dma_ring_vch : 2;
    unsigned int : 22;
    unsigned int : 32;
    unsigned int reg_isp_rdma_base0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_rdma_base0_1 : 12;
    unsigned int : 20;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_rdma_rreq_thrd : 8;
    unsigned int reg_isp_rdma_rreq_max : 8;
    unsigned int : 16;
    unsigned int reg_isp_rdma_tg_hblk : 6;
    unsigned int : 26;
    unsigned int reg_isp_rdma_rreq_hpri : 8;
    unsigned int : 24;
    unsigned int : 32;
    unsigned int reg_isp_rdma_trigger : 1;
    unsigned int : 31;
    unsigned int reg_isp_rdma_eof_read : 1;
    unsigned int : 31;
    unsigned int reg_isp_rdma_base1 : 16;
    unsigned int : 16;
    unsigned int reg_isp_rdma_base1_1 : 12;
    unsigned int : 20;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_rdma_msb_align : 1;
    unsigned int reg_isp_rdma_valid_mode : 2;
    unsigned int : 29;
    unsigned int reg_isp_rdma_fidx : 1;
    unsigned int : 3;
    unsigned int reg_isp_rdma_fidx_md : 1;
    unsigned int : 3;
    unsigned int reg_roll_rlcnt_th : 2;
    unsigned int : 22;
    unsigned int reg_fbd_imgw_m1 : 13;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) Mercury6_reg_isp_dma1;

#endif
