#ifndef _REG_ISP_MCM_H_
#define _REG_ISP_MCM_H_



typedef struct
{
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_mcm_ctrl_isp_dmagw0 : 8;
    unsigned int reg_mcm_ctrl_isp_dmagw1 : 8;
    unsigned int : 16;
    unsigned int reg_mcm_ctrl_isp_sta : 8;
    unsigned int : 24;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 8;
    unsigned int reg_mcm_ctrl_isp_vif_sta : 8;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) reg_isp_mcm;

#endif
