#ifndef _HAL_REG_ISP_DNR04_H_
#define _HAL_REG_ISP_DNR04_H_



typedef struct
{
    unsigned int reg_rdma_en : 1;
    unsigned int : 1;
    unsigned int reg_rreq_rst : 1;
    unsigned int reg_rbase_clr : 1;
    unsigned int reg_raddr_fifo_push : 1;
    unsigned int reg_rstatus_clr : 1;
    unsigned int reg_nofire_rst : 1;
    unsigned int reg_ring_renew : 1;
    unsigned int reg_trigger : 1;
    unsigned int reg_vsync_falling_md : 1;
    unsigned int reg_trigger_md : 2;
    unsigned int reg_swrst_eng : 1;
    unsigned int reg_swrst_axi : 1;
    unsigned int reg_swrst_top : 1;
    unsigned int reg_swrst_glue : 1;
    unsigned int : 16;
    unsigned int : 1;
    unsigned int reg_vsync_prot_disable : 1;
    unsigned int : 1;
    unsigned int reg_mirror : 1;
    unsigned int reg_rfifo_mode : 2;
    unsigned int reg_rfifo_nums : 2;
    unsigned int reg_rfifosize : 3;
    unsigned int reg_linear_en : 1;
    unsigned int reg_rfifostart : 3;
    unsigned int reg_flip : 1;
    unsigned int : 16;
    unsigned int reg_rwidth : 13;
    unsigned int : 19;
    unsigned int reg_rheight : 16;
    unsigned int : 16;
    unsigned int reg_rpitch : 15;
    unsigned int reg_rskip : 1;
    unsigned int : 16;
    unsigned int reg_rwidth_pixels : 16;
    unsigned int : 16;
    unsigned int reg_raddr0_0 : 16;
    unsigned int : 16;
    unsigned int reg_raddr0_1 : 16;
    unsigned int : 16;
    unsigned int reg_raddr1_0 : 16;
    unsigned int : 16;
    unsigned int reg_raddr1_1 : 16;
    unsigned int : 16;
    unsigned int reg_rreqth : 9;
    unsigned int : 3;
    unsigned int reg_rsize : 3;
    unsigned int : 17;
    unsigned int reg_rqosth : 9;
    unsigned int : 3;
    unsigned int reg_rsize_max : 3;
    unsigned int : 17;
    unsigned int reg_r_nofifoemptyirq_md : 2;
    unsigned int reg_ralmostempty_irq_en : 2;
    unsigned int reg_rfifoirq_th : 2;
    unsigned int : 2;
    unsigned int reg_rinfo_sel : 6;
    unsigned int : 18;
    unsigned int reg_rdummy : 16;
    unsigned int : 16;
    unsigned int reg_rinfo_0 : 16;
    unsigned int : 16;
    unsigned int reg_rinfo_1 : 16;
    unsigned int : 16;
    unsigned int reg_revent_clr_axi : 4;
    unsigned int reg_revent_clr_eng : 4;
    unsigned int reg_revent_status : 8;
    unsigned int : 16;
    unsigned int reg_revent_mask : 8;
    unsigned int : 24;
    unsigned int : 8;
    unsigned int reg_revent_cut_mode : 8;
    unsigned int : 16;
    unsigned int reg_ring_buf_linesm1 : 16;
    unsigned int : 16;
    unsigned int reg_crc_mode : 2;
    unsigned int reg_waitburst3_en : 1;
    unsigned int reg_addrcrc_en : 1;
    unsigned int reg_ring_buf_mode : 2;
    unsigned int reg_ring_holdext_mode : 2;
    unsigned int : 1;
    unsigned int reg_ring_r2w_mode : 1;
    unsigned int : 22;
    unsigned int reg_rirqlinex : 16;
    unsigned int : 16;
    unsigned int reg_rreqmax : 9;
    unsigned int : 23;
} __attribute__((packed)) hal_reg_isp_dnr04;

#endif
