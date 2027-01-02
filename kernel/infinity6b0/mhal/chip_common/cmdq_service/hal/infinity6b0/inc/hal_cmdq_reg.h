#ifndef _MHAL_CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6B0_INC_HAL_CMDQ_REG_H_
#define _MHAL_CHIP_COMMON_CMDQ_SERVICE_HAL_INFINITY6B0_INC_HAL_CMDQ_REG_H_


struct _REG32
{
    volatile short unsigned int L;
    volatile short unsigned int empty_L;
    volatile short unsigned int H;
    volatile short unsigned int empty_H;
};

typedef struct _REG32 REG32;

struct _REG_CMDQCtrl
{
    REG32 CMDQ_Enable;
    REG32 CMDQ_Trig_Mode;
    REG32 CMDQ_Cmd_St_Ptr;
    REG32 CMDQ_Cmd_End_Ptr;
    REG32 CMDQ_Sw_Wr_Mi_Wadr;
    REG32 CMDQ_Rd_Mi_Radr;
    REG32 CMDQ_Buf_Radr_Wadr;
    REG32 CMDQ_0F_0E;
    REG32 CMDQ_Length_ReadMode;
    REG32 CMDQ_1f_12[7];
    REG32 CMDQ_Mask_Setting;
    REG32 CMDQ_Wait_Trig;
    REG32 CMDQ_Force_Skip;
    REG32 CMDQ_27_26;
    REG32 CMDQ_Tout_Base_Amount;
    REG32 CMDQ_Cmd_Mode_Enable;
    REG32 CMDQ_One_Step_Trig;
    REG32 CMDQ_Cmd_Replace_Dat2_3;
    REG32 CMDQ_En_Clk_Miu;
    REG32 CMDQ_Debug_Sel;
    REG32 CMDQ_3b_34[4];
    REG32 CMDQ_Tout_Irq_Cmd;
    REG32 CMDQ_3f_3e;
    REG32 CMDQ_Dma_State_Rb_Cmd;
    REG32 CMDQ_Cmd_Sel_Decode_State;
    REG32 CMDQ_Raw_Irq_Final_Irq;
    REG32 CMDQ_Irq_Mask_Irq_Force;
    REG32 CMDQ_Sw_Trig_Cap_Sel_Irq_Clr;
    REG32 CMDQ_Poll_Ratio_Wait_Time;
    REG32 CMDQ_Cmd_Ptr_Vld;
    REG32 CMDQ_4f_4e;
    REG32 CMDQ_Round_Robin_Weight_01;
    REG32 CMDQ_Round_Robin_Weight_23;
    REG32 CMDQ_Trig_Bus_Irq_Clr;
    REG32 CMDQ_75_56[16];
    REG32 CMDQ_Hw_dummy;
    REG32 CMDQ_dummy;
};

typedef struct _REG_CMDQCtrl REG_CMDQCtrl;

#endif
