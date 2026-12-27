#ifndef _REG_IPU_L2MEM_CTRL_H_
#define _REG_IPU_L2MEM_CTRL_H_

typedef struct _reg_ipu_l2mem_ctrl0_ reg_ipu_l2mem_ctrl;

#include "ipu_std_datatype.h"

struct _reg_ipu_l2mem_ctrl0_
{
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low0 : 12;
            volatile uint32_t buf00_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf00_tb0_group_hig0 : 12;
            volatile uint32_t buf00_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low1 : 12;
            volatile uint32_t buf00_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf00_tb0_group_hig1 : 12;
            volatile uint32_t buf00_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low2 : 12;
            volatile uint32_t buf00_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf00_tb0_group_hig2 : 12;
            volatile uint32_t buf00_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low3 : 12;
            volatile uint32_t buf00_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf00_tb0_group_hig3 : 12;
            volatile uint32_t buf00_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low4 : 12;
            volatile uint32_t buf00_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf00_tb0_group_hig4 : 12;
            volatile uint32_t buf00_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low5 : 12;
            volatile uint32_t buf00_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf00_tb0_group_hig5 : 12;
            volatile uint32_t buf00_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low6 : 12;
            volatile uint32_t buf00_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf00_tb0_group_hig6 : 12;
            volatile uint32_t buf00_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low7 : 12;
            volatile uint32_t buf00_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf00_tb0_group_hig7 : 12;
            volatile uint32_t buf00_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low8 : 12;
            volatile uint32_t buf00_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf00_tb0_group_hig8 : 12;
            volatile uint32_t buf00_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low9 : 12;
            volatile uint32_t buf00_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf00_tb0_group_hig9 : 12;
            volatile uint32_t buf00_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low10 : 12;
            volatile uint32_t buf00_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf00_tb0_group_hig10 : 12;
            volatile uint32_t buf00_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb0_group_low11 : 12;
            volatile uint32_t buf00_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf00_tb0_group_hig11 : 12;
            volatile uint32_t buf00_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf00_tb0_reg11;
    };
    volatile uint32_t rsvd0;
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
    volatile uint32_t rsvd3;
    volatile uint32_t rsvd4;
    volatile uint32_t rsvd5;
    volatile uint32_t rsvd6;
    volatile uint32_t rsvd7;
    volatile uint32_t rsvd8;
    volatile uint32_t rsvd9;
    volatile uint32_t rsvd10;
    volatile uint32_t rsvd11;
    volatile uint32_t rsvd12;
    volatile uint32_t rsvd13;
    volatile uint32_t rsvd14;
    volatile uint32_t rsvd15;
    volatile uint32_t rsvd16;
    volatile uint32_t rsvd17;
    volatile uint32_t rsvd18;
    volatile uint32_t rsvd19;
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low0 : 12;
            volatile uint32_t buf00_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf00_tb1_group_hig0 : 12;
            volatile uint32_t buf00_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low1 : 12;
            volatile uint32_t buf00_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf00_tb1_group_hig1 : 12;
            volatile uint32_t buf00_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low2 : 12;
            volatile uint32_t buf00_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf00_tb1_group_hig2 : 12;
            volatile uint32_t buf00_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low3 : 12;
            volatile uint32_t buf00_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf00_tb1_group_hig3 : 12;
            volatile uint32_t buf00_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low4 : 12;
            volatile uint32_t buf00_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf00_tb1_group_hig4 : 12;
            volatile uint32_t buf00_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low5 : 12;
            volatile uint32_t buf00_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf00_tb1_group_hig5 : 12;
            volatile uint32_t buf00_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low6 : 12;
            volatile uint32_t buf00_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf00_tb1_group_hig6 : 12;
            volatile uint32_t buf00_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low7 : 12;
            volatile uint32_t buf00_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf00_tb1_group_hig7 : 12;
            volatile uint32_t buf00_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low8 : 12;
            volatile uint32_t buf00_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf00_tb1_group_hig8 : 12;
            volatile uint32_t buf00_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low9 : 12;
            volatile uint32_t buf00_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf00_tb1_group_hig9 : 12;
            volatile uint32_t buf00_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low10 : 12;
            volatile uint32_t buf00_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf00_tb1_group_hig10 : 12;
            volatile uint32_t buf00_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_tb1_group_low11 : 12;
            volatile uint32_t buf00_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf00_tb1_group_hig11 : 12;
            volatile uint32_t buf00_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf00_tb1_reg11;
    };
    volatile uint32_t rsvd20;
    volatile uint32_t rsvd21;
    volatile uint32_t rsvd22;
    volatile uint32_t rsvd23;
    volatile uint32_t rsvd24;
    volatile uint32_t rsvd25;
    volatile uint32_t rsvd26;
    volatile uint32_t rsvd27;
    volatile uint32_t rsvd28;
    volatile uint32_t rsvd29;
    volatile uint32_t rsvd30;
    volatile uint32_t rsvd31;
    volatile uint32_t rsvd32;
    volatile uint32_t rsvd33;
    volatile uint32_t rsvd34;
    volatile uint32_t rsvd35;
    volatile uint32_t rsvd36;
    volatile uint32_t rsvd37;
    volatile uint32_t rsvd38;
    volatile uint32_t rsvd39;
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low0 : 12;
            volatile uint32_t buf01_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf01_tb0_group_hig0 : 12;
            volatile uint32_t buf01_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low1 : 12;
            volatile uint32_t buf01_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf01_tb0_group_hig1 : 12;
            volatile uint32_t buf01_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low2 : 12;
            volatile uint32_t buf01_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf01_tb0_group_hig2 : 12;
            volatile uint32_t buf01_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low3 : 12;
            volatile uint32_t buf01_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf01_tb0_group_hig3 : 12;
            volatile uint32_t buf01_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low4 : 12;
            volatile uint32_t buf01_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf01_tb0_group_hig4 : 12;
            volatile uint32_t buf01_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low5 : 12;
            volatile uint32_t buf01_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf01_tb0_group_hig5 : 12;
            volatile uint32_t buf01_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low6 : 12;
            volatile uint32_t buf01_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf01_tb0_group_hig6 : 12;
            volatile uint32_t buf01_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low7 : 12;
            volatile uint32_t buf01_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf01_tb0_group_hig7 : 12;
            volatile uint32_t buf01_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low8 : 12;
            volatile uint32_t buf01_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf01_tb0_group_hig8 : 12;
            volatile uint32_t buf01_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low9 : 12;
            volatile uint32_t buf01_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf01_tb0_group_hig9 : 12;
            volatile uint32_t buf01_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low10 : 12;
            volatile uint32_t buf01_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf01_tb0_group_hig10 : 12;
            volatile uint32_t buf01_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb0_group_low11 : 12;
            volatile uint32_t buf01_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf01_tb0_group_hig11 : 12;
            volatile uint32_t buf01_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf01_tb0_reg11;
    };
    volatile uint32_t rsvd40;
    volatile uint32_t rsvd41;
    volatile uint32_t rsvd42;
    volatile uint32_t rsvd43;
    volatile uint32_t rsvd44;
    volatile uint32_t rsvd45;
    volatile uint32_t rsvd46;
    volatile uint32_t rsvd47;
    volatile uint32_t rsvd48;
    volatile uint32_t rsvd49;
    volatile uint32_t rsvd50;
    volatile uint32_t rsvd51;
    volatile uint32_t rsvd52;
    volatile uint32_t rsvd53;
    volatile uint32_t rsvd54;
    volatile uint32_t rsvd55;
    volatile uint32_t rsvd56;
    volatile uint32_t rsvd57;
    volatile uint32_t rsvd58;
    volatile uint32_t rsvd59;
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low0 : 12;
            volatile uint32_t buf01_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf01_tb1_group_hig0 : 12;
            volatile uint32_t buf01_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low1 : 12;
            volatile uint32_t buf01_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf01_tb1_group_hig1 : 12;
            volatile uint32_t buf01_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low2 : 12;
            volatile uint32_t buf01_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf01_tb1_group_hig2 : 12;
            volatile uint32_t buf01_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low3 : 12;
            volatile uint32_t buf01_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf01_tb1_group_hig3 : 12;
            volatile uint32_t buf01_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low4 : 12;
            volatile uint32_t buf01_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf01_tb1_group_hig4 : 12;
            volatile uint32_t buf01_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low5 : 12;
            volatile uint32_t buf01_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf01_tb1_group_hig5 : 12;
            volatile uint32_t buf01_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low6 : 12;
            volatile uint32_t buf01_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf01_tb1_group_hig6 : 12;
            volatile uint32_t buf01_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low7 : 12;
            volatile uint32_t buf01_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf01_tb1_group_hig7 : 12;
            volatile uint32_t buf01_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low8 : 12;
            volatile uint32_t buf01_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf01_tb1_group_hig8 : 12;
            volatile uint32_t buf01_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low9 : 12;
            volatile uint32_t buf01_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf01_tb1_group_hig9 : 12;
            volatile uint32_t buf01_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low10 : 12;
            volatile uint32_t buf01_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf01_tb1_group_hig10 : 12;
            volatile uint32_t buf01_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_tb1_group_low11 : 12;
            volatile uint32_t buf01_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf01_tb1_group_hig11 : 12;
            volatile uint32_t buf01_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf01_tb1_reg11;
    };
    volatile uint32_t rsvd60;
    volatile uint32_t rsvd61;
    volatile uint32_t rsvd62;
    volatile uint32_t rsvd63;
    volatile uint32_t rsvd64;
    volatile uint32_t rsvd65;
    volatile uint32_t rsvd66;
    volatile uint32_t rsvd67;
    volatile uint32_t rsvd68;
    volatile uint32_t rsvd69;
    volatile uint32_t rsvd70;
    volatile uint32_t rsvd71;
    volatile uint32_t rsvd72;
    volatile uint32_t rsvd73;
    volatile uint32_t rsvd74;
    volatile uint32_t rsvd75;
    volatile uint32_t rsvd76;
    volatile uint32_t rsvd77;
    volatile uint32_t rsvd78;
    volatile uint32_t rsvd79;
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low0 : 12;
            volatile uint32_t buf02_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf02_tb0_group_hig0 : 12;
            volatile uint32_t buf02_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low1 : 12;
            volatile uint32_t buf02_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf02_tb0_group_hig1 : 12;
            volatile uint32_t buf02_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low2 : 12;
            volatile uint32_t buf02_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf02_tb0_group_hig2 : 12;
            volatile uint32_t buf02_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low3 : 12;
            volatile uint32_t buf02_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf02_tb0_group_hig3 : 12;
            volatile uint32_t buf02_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low4 : 12;
            volatile uint32_t buf02_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf02_tb0_group_hig4 : 12;
            volatile uint32_t buf02_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low5 : 12;
            volatile uint32_t buf02_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf02_tb0_group_hig5 : 12;
            volatile uint32_t buf02_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low6 : 12;
            volatile uint32_t buf02_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf02_tb0_group_hig6 : 12;
            volatile uint32_t buf02_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low7 : 12;
            volatile uint32_t buf02_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf02_tb0_group_hig7 : 12;
            volatile uint32_t buf02_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low8 : 12;
            volatile uint32_t buf02_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf02_tb0_group_hig8 : 12;
            volatile uint32_t buf02_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low9 : 12;
            volatile uint32_t buf02_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf02_tb0_group_hig9 : 12;
            volatile uint32_t buf02_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low10 : 12;
            volatile uint32_t buf02_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf02_tb0_group_hig10 : 12;
            volatile uint32_t buf02_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb0_group_low11 : 12;
            volatile uint32_t buf02_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf02_tb0_group_hig11 : 12;
            volatile uint32_t buf02_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf02_tb0_reg11;
    };
    volatile uint32_t rsvd80;
    volatile uint32_t rsvd81;
    volatile uint32_t rsvd82;
    volatile uint32_t rsvd83;
    volatile uint32_t rsvd84;
    volatile uint32_t rsvd85;
    volatile uint32_t rsvd86;
    volatile uint32_t rsvd87;
    volatile uint32_t rsvd88;
    volatile uint32_t rsvd89;
    volatile uint32_t rsvd90;
    volatile uint32_t rsvd91;
    volatile uint32_t rsvd92;
    volatile uint32_t rsvd93;
    volatile uint32_t rsvd94;
    volatile uint32_t rsvd95;
    volatile uint32_t rsvd96;
    volatile uint32_t rsvd97;
    volatile uint32_t rsvd98;
    volatile uint32_t rsvd99;
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low0 : 12;
            volatile uint32_t buf02_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf02_tb1_group_hig0 : 12;
            volatile uint32_t buf02_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low1 : 12;
            volatile uint32_t buf02_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf02_tb1_group_hig1 : 12;
            volatile uint32_t buf02_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low2 : 12;
            volatile uint32_t buf02_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf02_tb1_group_hig2 : 12;
            volatile uint32_t buf02_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low3 : 12;
            volatile uint32_t buf02_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf02_tb1_group_hig3 : 12;
            volatile uint32_t buf02_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low4 : 12;
            volatile uint32_t buf02_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf02_tb1_group_hig4 : 12;
            volatile uint32_t buf02_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low5 : 12;
            volatile uint32_t buf02_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf02_tb1_group_hig5 : 12;
            volatile uint32_t buf02_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low6 : 12;
            volatile uint32_t buf02_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf02_tb1_group_hig6 : 12;
            volatile uint32_t buf02_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low7 : 12;
            volatile uint32_t buf02_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf02_tb1_group_hig7 : 12;
            volatile uint32_t buf02_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low8 : 12;
            volatile uint32_t buf02_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf02_tb1_group_hig8 : 12;
            volatile uint32_t buf02_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low9 : 12;
            volatile uint32_t buf02_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf02_tb1_group_hig9 : 12;
            volatile uint32_t buf02_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low10 : 12;
            volatile uint32_t buf02_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf02_tb1_group_hig10 : 12;
            volatile uint32_t buf02_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_tb1_group_low11 : 12;
            volatile uint32_t buf02_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf02_tb1_group_hig11 : 12;
            volatile uint32_t buf02_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf02_tb1_reg11;
    };
    volatile uint32_t rsvd100;
    volatile uint32_t rsvd101;
    volatile uint32_t rsvd102;
    volatile uint32_t rsvd103;
    volatile uint32_t rsvd104;
    volatile uint32_t rsvd105;
    volatile uint32_t rsvd106;
    volatile uint32_t rsvd107;
    volatile uint32_t rsvd108;
    volatile uint32_t rsvd109;
    volatile uint32_t rsvd110;
    volatile uint32_t rsvd111;
    volatile uint32_t rsvd112;
    volatile uint32_t rsvd113;
    volatile uint32_t rsvd114;
    volatile uint32_t rsvd115;
    volatile uint32_t rsvd116;
    volatile uint32_t rsvd117;
    volatile uint32_t rsvd118;
    volatile uint32_t rsvd119;
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low0 : 12;
            volatile uint32_t buf03_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf03_tb0_group_hig0 : 12;
            volatile uint32_t buf03_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low1 : 12;
            volatile uint32_t buf03_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf03_tb0_group_hig1 : 12;
            volatile uint32_t buf03_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low2 : 12;
            volatile uint32_t buf03_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf03_tb0_group_hig2 : 12;
            volatile uint32_t buf03_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low3 : 12;
            volatile uint32_t buf03_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf03_tb0_group_hig3 : 12;
            volatile uint32_t buf03_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low4 : 12;
            volatile uint32_t buf03_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf03_tb0_group_hig4 : 12;
            volatile uint32_t buf03_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low5 : 12;
            volatile uint32_t buf03_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf03_tb0_group_hig5 : 12;
            volatile uint32_t buf03_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low6 : 12;
            volatile uint32_t buf03_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf03_tb0_group_hig6 : 12;
            volatile uint32_t buf03_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low7 : 12;
            volatile uint32_t buf03_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf03_tb0_group_hig7 : 12;
            volatile uint32_t buf03_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low8 : 12;
            volatile uint32_t buf03_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf03_tb0_group_hig8 : 12;
            volatile uint32_t buf03_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low9 : 12;
            volatile uint32_t buf03_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf03_tb0_group_hig9 : 12;
            volatile uint32_t buf03_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low10 : 12;
            volatile uint32_t buf03_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf03_tb0_group_hig10 : 12;
            volatile uint32_t buf03_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low11 : 12;
            volatile uint32_t buf03_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf03_tb0_group_hig11 : 12;
            volatile uint32_t buf03_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low12 : 12;
            volatile uint32_t buf03_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf03_tb0_group_hig12 : 12;
            volatile uint32_t buf03_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low13 : 12;
            volatile uint32_t buf03_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf03_tb0_group_hig13 : 12;
            volatile uint32_t buf03_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low14 : 12;
            volatile uint32_t buf03_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf03_tb0_group_hig14 : 12;
            volatile uint32_t buf03_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb0_group_low15 : 12;
            volatile uint32_t buf03_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf03_tb0_group_hig15 : 12;
            volatile uint32_t buf03_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf03_tb0_reg15;
    };
    volatile uint32_t rsvd120;
    volatile uint32_t rsvd121;
    volatile uint32_t rsvd122;
    volatile uint32_t rsvd123;
    volatile uint32_t rsvd124;
    volatile uint32_t rsvd125;
    volatile uint32_t rsvd126;
    volatile uint32_t rsvd127;
    volatile uint32_t rsvd128;
    volatile uint32_t rsvd129;
    volatile uint32_t rsvd130;
    volatile uint32_t rsvd131;
    volatile uint32_t rsvd132;
    volatile uint32_t rsvd133;
    volatile uint32_t rsvd134;
    volatile uint32_t rsvd135;
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low0 : 12;
            volatile uint32_t buf03_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf03_tb1_group_hig0 : 12;
            volatile uint32_t buf03_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low1 : 12;
            volatile uint32_t buf03_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf03_tb1_group_hig1 : 12;
            volatile uint32_t buf03_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low2 : 12;
            volatile uint32_t buf03_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf03_tb1_group_hig2 : 12;
            volatile uint32_t buf03_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low3 : 12;
            volatile uint32_t buf03_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf03_tb1_group_hig3 : 12;
            volatile uint32_t buf03_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low4 : 12;
            volatile uint32_t buf03_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf03_tb1_group_hig4 : 12;
            volatile uint32_t buf03_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low5 : 12;
            volatile uint32_t buf03_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf03_tb1_group_hig5 : 12;
            volatile uint32_t buf03_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low6 : 12;
            volatile uint32_t buf03_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf03_tb1_group_hig6 : 12;
            volatile uint32_t buf03_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low7 : 12;
            volatile uint32_t buf03_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf03_tb1_group_hig7 : 12;
            volatile uint32_t buf03_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low8 : 12;
            volatile uint32_t buf03_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf03_tb1_group_hig8 : 12;
            volatile uint32_t buf03_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low9 : 12;
            volatile uint32_t buf03_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf03_tb1_group_hig9 : 12;
            volatile uint32_t buf03_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low10 : 12;
            volatile uint32_t buf03_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf03_tb1_group_hig10 : 12;
            volatile uint32_t buf03_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_tb1_group_low11 : 12;
            volatile uint32_t buf03_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf03_tb1_group_hig11 : 12;
            volatile uint32_t buf03_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf03_tb1_reg11;
    };
    volatile uint32_t rsvd136;
    volatile uint32_t rsvd137;
    volatile uint32_t rsvd138;
    volatile uint32_t rsvd139;
    volatile uint32_t rsvd140;
    volatile uint32_t rsvd141;
    volatile uint32_t rsvd142;
    volatile uint32_t rsvd143;
    volatile uint32_t rsvd144;
    volatile uint32_t rsvd145;
    volatile uint32_t rsvd146;
    volatile uint32_t rsvd147;
    volatile uint32_t rsvd148;
    volatile uint32_t rsvd149;
    volatile uint32_t rsvd150;
    volatile uint32_t rsvd151;
    volatile uint32_t rsvd152;
    volatile uint32_t rsvd153;
    volatile uint32_t rsvd154;
    volatile uint32_t rsvd155;
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low0 : 12;
            volatile uint32_t buf04_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf04_tb0_group_hig0 : 12;
            volatile uint32_t buf04_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low1 : 12;
            volatile uint32_t buf04_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf04_tb0_group_hig1 : 12;
            volatile uint32_t buf04_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low2 : 12;
            volatile uint32_t buf04_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf04_tb0_group_hig2 : 12;
            volatile uint32_t buf04_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low3 : 12;
            volatile uint32_t buf04_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf04_tb0_group_hig3 : 12;
            volatile uint32_t buf04_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low4 : 12;
            volatile uint32_t buf04_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf04_tb0_group_hig4 : 12;
            volatile uint32_t buf04_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low5 : 12;
            volatile uint32_t buf04_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf04_tb0_group_hig5 : 12;
            volatile uint32_t buf04_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low6 : 12;
            volatile uint32_t buf04_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf04_tb0_group_hig6 : 12;
            volatile uint32_t buf04_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low7 : 12;
            volatile uint32_t buf04_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf04_tb0_group_hig7 : 12;
            volatile uint32_t buf04_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low8 : 12;
            volatile uint32_t buf04_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf04_tb0_group_hig8 : 12;
            volatile uint32_t buf04_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low9 : 12;
            volatile uint32_t buf04_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf04_tb0_group_hig9 : 12;
            volatile uint32_t buf04_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low10 : 12;
            volatile uint32_t buf04_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf04_tb0_group_hig10 : 12;
            volatile uint32_t buf04_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low11 : 12;
            volatile uint32_t buf04_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf04_tb0_group_hig11 : 12;
            volatile uint32_t buf04_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low12 : 12;
            volatile uint32_t buf04_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf04_tb0_group_hig12 : 12;
            volatile uint32_t buf04_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low13 : 12;
            volatile uint32_t buf04_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf04_tb0_group_hig13 : 12;
            volatile uint32_t buf04_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low14 : 12;
            volatile uint32_t buf04_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf04_tb0_group_hig14 : 12;
            volatile uint32_t buf04_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb0_group_low15 : 12;
            volatile uint32_t buf04_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf04_tb0_group_hig15 : 12;
            volatile uint32_t buf04_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf04_tb0_reg15;
    };
    volatile uint32_t rsvd156;
    volatile uint32_t rsvd157;
    volatile uint32_t rsvd158;
    volatile uint32_t rsvd159;
    volatile uint32_t rsvd160;
    volatile uint32_t rsvd161;
    volatile uint32_t rsvd162;
    volatile uint32_t rsvd163;
    volatile uint32_t rsvd164;
    volatile uint32_t rsvd165;
    volatile uint32_t rsvd166;
    volatile uint32_t rsvd167;
    volatile uint32_t rsvd168;
    volatile uint32_t rsvd169;
    volatile uint32_t rsvd170;
    volatile uint32_t rsvd171;
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low0 : 12;
            volatile uint32_t buf04_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf04_tb1_group_hig0 : 12;
            volatile uint32_t buf04_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low1 : 12;
            volatile uint32_t buf04_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf04_tb1_group_hig1 : 12;
            volatile uint32_t buf04_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low2 : 12;
            volatile uint32_t buf04_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf04_tb1_group_hig2 : 12;
            volatile uint32_t buf04_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low3 : 12;
            volatile uint32_t buf04_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf04_tb1_group_hig3 : 12;
            volatile uint32_t buf04_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low4 : 12;
            volatile uint32_t buf04_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf04_tb1_group_hig4 : 12;
            volatile uint32_t buf04_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low5 : 12;
            volatile uint32_t buf04_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf04_tb1_group_hig5 : 12;
            volatile uint32_t buf04_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low6 : 12;
            volatile uint32_t buf04_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf04_tb1_group_hig6 : 12;
            volatile uint32_t buf04_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low7 : 12;
            volatile uint32_t buf04_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf04_tb1_group_hig7 : 12;
            volatile uint32_t buf04_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low8 : 12;
            volatile uint32_t buf04_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf04_tb1_group_hig8 : 12;
            volatile uint32_t buf04_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low9 : 12;
            volatile uint32_t buf04_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf04_tb1_group_hig9 : 12;
            volatile uint32_t buf04_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low10 : 12;
            volatile uint32_t buf04_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf04_tb1_group_hig10 : 12;
            volatile uint32_t buf04_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_tb1_group_low11 : 12;
            volatile uint32_t buf04_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf04_tb1_group_hig11 : 12;
            volatile uint32_t buf04_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf04_tb1_reg11;
    };
    volatile uint32_t rsvd172;
    volatile uint32_t rsvd173;
    volatile uint32_t rsvd174;
    volatile uint32_t rsvd175;
    volatile uint32_t rsvd176;
    volatile uint32_t rsvd177;
    volatile uint32_t rsvd178;
    volatile uint32_t rsvd179;
    volatile uint32_t rsvd180;
    volatile uint32_t rsvd181;
    volatile uint32_t rsvd182;
    volatile uint32_t rsvd183;
    volatile uint32_t rsvd184;
    volatile uint32_t rsvd185;
    volatile uint32_t rsvd186;
    volatile uint32_t rsvd187;
    volatile uint32_t rsvd188;
    volatile uint32_t rsvd189;
    volatile uint32_t rsvd190;
    volatile uint32_t rsvd191;
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low0 : 12;
            volatile uint32_t buf05_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf05_tb0_group_hig0 : 12;
            volatile uint32_t buf05_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low1 : 12;
            volatile uint32_t buf05_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf05_tb0_group_hig1 : 12;
            volatile uint32_t buf05_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low2 : 12;
            volatile uint32_t buf05_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf05_tb0_group_hig2 : 12;
            volatile uint32_t buf05_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low3 : 12;
            volatile uint32_t buf05_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf05_tb0_group_hig3 : 12;
            volatile uint32_t buf05_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low4 : 12;
            volatile uint32_t buf05_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf05_tb0_group_hig4 : 12;
            volatile uint32_t buf05_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low5 : 12;
            volatile uint32_t buf05_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf05_tb0_group_hig5 : 12;
            volatile uint32_t buf05_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low6 : 12;
            volatile uint32_t buf05_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf05_tb0_group_hig6 : 12;
            volatile uint32_t buf05_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low7 : 12;
            volatile uint32_t buf05_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf05_tb0_group_hig7 : 12;
            volatile uint32_t buf05_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low8 : 12;
            volatile uint32_t buf05_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf05_tb0_group_hig8 : 12;
            volatile uint32_t buf05_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low9 : 12;
            volatile uint32_t buf05_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf05_tb0_group_hig9 : 12;
            volatile uint32_t buf05_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low10 : 12;
            volatile uint32_t buf05_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf05_tb0_group_hig10 : 12;
            volatile uint32_t buf05_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low11 : 12;
            volatile uint32_t buf05_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf05_tb0_group_hig11 : 12;
            volatile uint32_t buf05_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low12 : 12;
            volatile uint32_t buf05_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf05_tb0_group_hig12 : 12;
            volatile uint32_t buf05_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low13 : 12;
            volatile uint32_t buf05_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf05_tb0_group_hig13 : 12;
            volatile uint32_t buf05_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low14 : 12;
            volatile uint32_t buf05_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf05_tb0_group_hig14 : 12;
            volatile uint32_t buf05_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb0_group_low15 : 12;
            volatile uint32_t buf05_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf05_tb0_group_hig15 : 12;
            volatile uint32_t buf05_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf05_tb0_reg15;
    };
    volatile uint32_t rsvd192;
    volatile uint32_t rsvd193;
    volatile uint32_t rsvd194;
    volatile uint32_t rsvd195;
    volatile uint32_t rsvd196;
    volatile uint32_t rsvd197;
    volatile uint32_t rsvd198;
    volatile uint32_t rsvd199;
    volatile uint32_t rsvd200;
    volatile uint32_t rsvd201;
    volatile uint32_t rsvd202;
    volatile uint32_t rsvd203;
    volatile uint32_t rsvd204;
    volatile uint32_t rsvd205;
    volatile uint32_t rsvd206;
    volatile uint32_t rsvd207;
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low0 : 12;
            volatile uint32_t buf05_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf05_tb1_group_hig0 : 12;
            volatile uint32_t buf05_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low1 : 12;
            volatile uint32_t buf05_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf05_tb1_group_hig1 : 12;
            volatile uint32_t buf05_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low2 : 12;
            volatile uint32_t buf05_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf05_tb1_group_hig2 : 12;
            volatile uint32_t buf05_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low3 : 12;
            volatile uint32_t buf05_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf05_tb1_group_hig3 : 12;
            volatile uint32_t buf05_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low4 : 12;
            volatile uint32_t buf05_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf05_tb1_group_hig4 : 12;
            volatile uint32_t buf05_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low5 : 12;
            volatile uint32_t buf05_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf05_tb1_group_hig5 : 12;
            volatile uint32_t buf05_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low6 : 12;
            volatile uint32_t buf05_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf05_tb1_group_hig6 : 12;
            volatile uint32_t buf05_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low7 : 12;
            volatile uint32_t buf05_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf05_tb1_group_hig7 : 12;
            volatile uint32_t buf05_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low8 : 12;
            volatile uint32_t buf05_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf05_tb1_group_hig8 : 12;
            volatile uint32_t buf05_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low9 : 12;
            volatile uint32_t buf05_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf05_tb1_group_hig9 : 12;
            volatile uint32_t buf05_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low10 : 12;
            volatile uint32_t buf05_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf05_tb1_group_hig10 : 12;
            volatile uint32_t buf05_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_tb1_group_low11 : 12;
            volatile uint32_t buf05_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf05_tb1_group_hig11 : 12;
            volatile uint32_t buf05_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf05_tb1_reg11;
    };
    volatile uint32_t rsvd208;
    volatile uint32_t rsvd209;
    volatile uint32_t rsvd210;
    volatile uint32_t rsvd211;
    volatile uint32_t rsvd212;
    volatile uint32_t rsvd213;
    volatile uint32_t rsvd214;
    volatile uint32_t rsvd215;
    volatile uint32_t rsvd216;
    volatile uint32_t rsvd217;
    volatile uint32_t rsvd218;
    volatile uint32_t rsvd219;
    volatile uint32_t rsvd220;
    volatile uint32_t rsvd221;
    volatile uint32_t rsvd222;
    volatile uint32_t rsvd223;
    volatile uint32_t rsvd224;
    volatile uint32_t rsvd225;
    volatile uint32_t rsvd226;
    volatile uint32_t rsvd227;
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low0 : 12;
            volatile uint32_t buf06_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf06_tb0_group_hig0 : 12;
            volatile uint32_t buf06_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low1 : 12;
            volatile uint32_t buf06_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf06_tb0_group_hig1 : 12;
            volatile uint32_t buf06_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low2 : 12;
            volatile uint32_t buf06_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf06_tb0_group_hig2 : 12;
            volatile uint32_t buf06_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low3 : 12;
            volatile uint32_t buf06_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf06_tb0_group_hig3 : 12;
            volatile uint32_t buf06_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low4 : 12;
            volatile uint32_t buf06_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf06_tb0_group_hig4 : 12;
            volatile uint32_t buf06_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low5 : 12;
            volatile uint32_t buf06_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf06_tb0_group_hig5 : 12;
            volatile uint32_t buf06_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low6 : 12;
            volatile uint32_t buf06_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf06_tb0_group_hig6 : 12;
            volatile uint32_t buf06_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low7 : 12;
            volatile uint32_t buf06_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf06_tb0_group_hig7 : 12;
            volatile uint32_t buf06_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low8 : 12;
            volatile uint32_t buf06_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf06_tb0_group_hig8 : 12;
            volatile uint32_t buf06_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low9 : 12;
            volatile uint32_t buf06_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf06_tb0_group_hig9 : 12;
            volatile uint32_t buf06_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low10 : 12;
            volatile uint32_t buf06_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf06_tb0_group_hig10 : 12;
            volatile uint32_t buf06_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low11 : 12;
            volatile uint32_t buf06_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf06_tb0_group_hig11 : 12;
            volatile uint32_t buf06_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low12 : 12;
            volatile uint32_t buf06_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf06_tb0_group_hig12 : 12;
            volatile uint32_t buf06_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low13 : 12;
            volatile uint32_t buf06_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf06_tb0_group_hig13 : 12;
            volatile uint32_t buf06_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low14 : 12;
            volatile uint32_t buf06_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf06_tb0_group_hig14 : 12;
            volatile uint32_t buf06_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb0_group_low15 : 12;
            volatile uint32_t buf06_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf06_tb0_group_hig15 : 12;
            volatile uint32_t buf06_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf06_tb0_reg15;
    };
    volatile uint32_t rsvd228;
    volatile uint32_t rsvd229;
    volatile uint32_t rsvd230;
    volatile uint32_t rsvd231;
    volatile uint32_t rsvd232;
    volatile uint32_t rsvd233;
    volatile uint32_t rsvd234;
    volatile uint32_t rsvd235;
    volatile uint32_t rsvd236;
    volatile uint32_t rsvd237;
    volatile uint32_t rsvd238;
    volatile uint32_t rsvd239;
    volatile uint32_t rsvd240;
    volatile uint32_t rsvd241;
    volatile uint32_t rsvd242;
    volatile uint32_t rsvd243;
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low0 : 12;
            volatile uint32_t buf06_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf06_tb1_group_hig0 : 12;
            volatile uint32_t buf06_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low1 : 12;
            volatile uint32_t buf06_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf06_tb1_group_hig1 : 12;
            volatile uint32_t buf06_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low2 : 12;
            volatile uint32_t buf06_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf06_tb1_group_hig2 : 12;
            volatile uint32_t buf06_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low3 : 12;
            volatile uint32_t buf06_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf06_tb1_group_hig3 : 12;
            volatile uint32_t buf06_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low4 : 12;
            volatile uint32_t buf06_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf06_tb1_group_hig4 : 12;
            volatile uint32_t buf06_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low5 : 12;
            volatile uint32_t buf06_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf06_tb1_group_hig5 : 12;
            volatile uint32_t buf06_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low6 : 12;
            volatile uint32_t buf06_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf06_tb1_group_hig6 : 12;
            volatile uint32_t buf06_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low7 : 12;
            volatile uint32_t buf06_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf06_tb1_group_hig7 : 12;
            volatile uint32_t buf06_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low8 : 12;
            volatile uint32_t buf06_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf06_tb1_group_hig8 : 12;
            volatile uint32_t buf06_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low9 : 12;
            volatile uint32_t buf06_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf06_tb1_group_hig9 : 12;
            volatile uint32_t buf06_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low10 : 12;
            volatile uint32_t buf06_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf06_tb1_group_hig10 : 12;
            volatile uint32_t buf06_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_tb1_group_low11 : 12;
            volatile uint32_t buf06_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf06_tb1_group_hig11 : 12;
            volatile uint32_t buf06_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf06_tb1_reg11;
    };
    volatile uint32_t rsvd244;
    volatile uint32_t rsvd245;
    volatile uint32_t rsvd246;
    volatile uint32_t rsvd247;
    volatile uint32_t rsvd248;
    volatile uint32_t rsvd249;
    volatile uint32_t rsvd250;
    volatile uint32_t rsvd251;
    volatile uint32_t rsvd252;
    volatile uint32_t rsvd253;
    volatile uint32_t rsvd254;
    volatile uint32_t rsvd255;
    volatile uint32_t rsvd256;
    volatile uint32_t rsvd257;
    volatile uint32_t rsvd258;
    volatile uint32_t rsvd259;
    volatile uint32_t rsvd260;
    volatile uint32_t rsvd261;
    volatile uint32_t rsvd262;
    volatile uint32_t rsvd263;
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low0 : 12;
            volatile uint32_t buf07_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf07_tb0_group_hig0 : 12;
            volatile uint32_t buf07_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low1 : 12;
            volatile uint32_t buf07_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf07_tb0_group_hig1 : 12;
            volatile uint32_t buf07_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low2 : 12;
            volatile uint32_t buf07_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf07_tb0_group_hig2 : 12;
            volatile uint32_t buf07_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low3 : 12;
            volatile uint32_t buf07_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf07_tb0_group_hig3 : 12;
            volatile uint32_t buf07_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low4 : 12;
            volatile uint32_t buf07_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf07_tb0_group_hig4 : 12;
            volatile uint32_t buf07_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low5 : 12;
            volatile uint32_t buf07_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf07_tb0_group_hig5 : 12;
            volatile uint32_t buf07_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low6 : 12;
            volatile uint32_t buf07_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf07_tb0_group_hig6 : 12;
            volatile uint32_t buf07_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low7 : 12;
            volatile uint32_t buf07_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf07_tb0_group_hig7 : 12;
            volatile uint32_t buf07_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low8 : 12;
            volatile uint32_t buf07_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf07_tb0_group_hig8 : 12;
            volatile uint32_t buf07_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low9 : 12;
            volatile uint32_t buf07_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf07_tb0_group_hig9 : 12;
            volatile uint32_t buf07_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low10 : 12;
            volatile uint32_t buf07_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf07_tb0_group_hig10 : 12;
            volatile uint32_t buf07_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low11 : 12;
            volatile uint32_t buf07_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf07_tb0_group_hig11 : 12;
            volatile uint32_t buf07_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low12 : 12;
            volatile uint32_t buf07_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf07_tb0_group_hig12 : 12;
            volatile uint32_t buf07_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low13 : 12;
            volatile uint32_t buf07_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf07_tb0_group_hig13 : 12;
            volatile uint32_t buf07_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low14 : 12;
            volatile uint32_t buf07_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf07_tb0_group_hig14 : 12;
            volatile uint32_t buf07_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb0_group_low15 : 12;
            volatile uint32_t buf07_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf07_tb0_group_hig15 : 12;
            volatile uint32_t buf07_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf07_tb0_reg15;
    };
    volatile uint32_t rsvd264;
    volatile uint32_t rsvd265;
    volatile uint32_t rsvd266;
    volatile uint32_t rsvd267;
    volatile uint32_t rsvd268;
    volatile uint32_t rsvd269;
    volatile uint32_t rsvd270;
    volatile uint32_t rsvd271;
    volatile uint32_t rsvd272;
    volatile uint32_t rsvd273;
    volatile uint32_t rsvd274;
    volatile uint32_t rsvd275;
    volatile uint32_t rsvd276;
    volatile uint32_t rsvd277;
    volatile uint32_t rsvd278;
    volatile uint32_t rsvd279;
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low0 : 12;
            volatile uint32_t buf07_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf07_tb1_group_hig0 : 12;
            volatile uint32_t buf07_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low1 : 12;
            volatile uint32_t buf07_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf07_tb1_group_hig1 : 12;
            volatile uint32_t buf07_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low2 : 12;
            volatile uint32_t buf07_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf07_tb1_group_hig2 : 12;
            volatile uint32_t buf07_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low3 : 12;
            volatile uint32_t buf07_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf07_tb1_group_hig3 : 12;
            volatile uint32_t buf07_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low4 : 12;
            volatile uint32_t buf07_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf07_tb1_group_hig4 : 12;
            volatile uint32_t buf07_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low5 : 12;
            volatile uint32_t buf07_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf07_tb1_group_hig5 : 12;
            volatile uint32_t buf07_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low6 : 12;
            volatile uint32_t buf07_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf07_tb1_group_hig6 : 12;
            volatile uint32_t buf07_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low7 : 12;
            volatile uint32_t buf07_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf07_tb1_group_hig7 : 12;
            volatile uint32_t buf07_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low8 : 12;
            volatile uint32_t buf07_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf07_tb1_group_hig8 : 12;
            volatile uint32_t buf07_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low9 : 12;
            volatile uint32_t buf07_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf07_tb1_group_hig9 : 12;
            volatile uint32_t buf07_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low10 : 12;
            volatile uint32_t buf07_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf07_tb1_group_hig10 : 12;
            volatile uint32_t buf07_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_tb1_group_low11 : 12;
            volatile uint32_t buf07_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf07_tb1_group_hig11 : 12;
            volatile uint32_t buf07_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf07_tb1_reg11;
    };
    volatile uint32_t rsvd280;
    volatile uint32_t rsvd281;
    volatile uint32_t rsvd282;
    volatile uint32_t rsvd283;
    volatile uint32_t rsvd284;
    volatile uint32_t rsvd285;
    volatile uint32_t rsvd286;
    volatile uint32_t rsvd287;
    volatile uint32_t rsvd288;
    volatile uint32_t rsvd289;
    volatile uint32_t rsvd290;
    volatile uint32_t rsvd291;
    volatile uint32_t rsvd292;
    volatile uint32_t rsvd293;
    volatile uint32_t rsvd294;
    volatile uint32_t rsvd295;
    volatile uint32_t rsvd296;
    volatile uint32_t rsvd297;
    volatile uint32_t rsvd298;
    volatile uint32_t rsvd299;
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low0 : 12;
            volatile uint32_t buf08_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf08_tb0_group_hig0 : 12;
            volatile uint32_t buf08_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low1 : 12;
            volatile uint32_t buf08_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf08_tb0_group_hig1 : 12;
            volatile uint32_t buf08_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low2 : 12;
            volatile uint32_t buf08_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf08_tb0_group_hig2 : 12;
            volatile uint32_t buf08_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low3 : 12;
            volatile uint32_t buf08_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf08_tb0_group_hig3 : 12;
            volatile uint32_t buf08_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low4 : 12;
            volatile uint32_t buf08_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf08_tb0_group_hig4 : 12;
            volatile uint32_t buf08_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low5 : 12;
            volatile uint32_t buf08_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf08_tb0_group_hig5 : 12;
            volatile uint32_t buf08_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low6 : 12;
            volatile uint32_t buf08_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf08_tb0_group_hig6 : 12;
            volatile uint32_t buf08_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low7 : 12;
            volatile uint32_t buf08_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf08_tb0_group_hig7 : 12;
            volatile uint32_t buf08_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low8 : 12;
            volatile uint32_t buf08_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf08_tb0_group_hig8 : 12;
            volatile uint32_t buf08_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low9 : 12;
            volatile uint32_t buf08_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf08_tb0_group_hig9 : 12;
            volatile uint32_t buf08_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low10 : 12;
            volatile uint32_t buf08_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf08_tb0_group_hig10 : 12;
            volatile uint32_t buf08_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low11 : 12;
            volatile uint32_t buf08_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf08_tb0_group_hig11 : 12;
            volatile uint32_t buf08_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low12 : 12;
            volatile uint32_t buf08_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf08_tb0_group_hig12 : 12;
            volatile uint32_t buf08_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low13 : 12;
            volatile uint32_t buf08_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf08_tb0_group_hig13 : 12;
            volatile uint32_t buf08_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low14 : 12;
            volatile uint32_t buf08_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf08_tb0_group_hig14 : 12;
            volatile uint32_t buf08_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb0_group_low15 : 12;
            volatile uint32_t buf08_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf08_tb0_group_hig15 : 12;
            volatile uint32_t buf08_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf08_tb0_reg15;
    };
    volatile uint32_t rsvd300;
    volatile uint32_t rsvd301;
    volatile uint32_t rsvd302;
    volatile uint32_t rsvd303;
    volatile uint32_t rsvd304;
    volatile uint32_t rsvd305;
    volatile uint32_t rsvd306;
    volatile uint32_t rsvd307;
    volatile uint32_t rsvd308;
    volatile uint32_t rsvd309;
    volatile uint32_t rsvd310;
    volatile uint32_t rsvd311;
    volatile uint32_t rsvd312;
    volatile uint32_t rsvd313;
    volatile uint32_t rsvd314;
    volatile uint32_t rsvd315;
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low0 : 12;
            volatile uint32_t buf08_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf08_tb1_group_hig0 : 12;
            volatile uint32_t buf08_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low1 : 12;
            volatile uint32_t buf08_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf08_tb1_group_hig1 : 12;
            volatile uint32_t buf08_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low2 : 12;
            volatile uint32_t buf08_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf08_tb1_group_hig2 : 12;
            volatile uint32_t buf08_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low3 : 12;
            volatile uint32_t buf08_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf08_tb1_group_hig3 : 12;
            volatile uint32_t buf08_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low4 : 12;
            volatile uint32_t buf08_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf08_tb1_group_hig4 : 12;
            volatile uint32_t buf08_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low5 : 12;
            volatile uint32_t buf08_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf08_tb1_group_hig5 : 12;
            volatile uint32_t buf08_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low6 : 12;
            volatile uint32_t buf08_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf08_tb1_group_hig6 : 12;
            volatile uint32_t buf08_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low7 : 12;
            volatile uint32_t buf08_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf08_tb1_group_hig7 : 12;
            volatile uint32_t buf08_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low8 : 12;
            volatile uint32_t buf08_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf08_tb1_group_hig8 : 12;
            volatile uint32_t buf08_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low9 : 12;
            volatile uint32_t buf08_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf08_tb1_group_hig9 : 12;
            volatile uint32_t buf08_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low10 : 12;
            volatile uint32_t buf08_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf08_tb1_group_hig10 : 12;
            volatile uint32_t buf08_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low11 : 12;
            volatile uint32_t buf08_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf08_tb1_group_hig11 : 12;
            volatile uint32_t buf08_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low12 : 12;
            volatile uint32_t buf08_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf08_tb1_group_hig12 : 12;
            volatile uint32_t buf08_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low13 : 12;
            volatile uint32_t buf08_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf08_tb1_group_hig13 : 12;
            volatile uint32_t buf08_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low14 : 12;
            volatile uint32_t buf08_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf08_tb1_group_hig14 : 12;
            volatile uint32_t buf08_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf08_tb1_group_low15 : 12;
            volatile uint32_t buf08_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf08_tb1_group_hig15 : 12;
            volatile uint32_t buf08_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf08_tb1_reg15;
    };
    volatile uint32_t rsvd316;
    volatile uint32_t rsvd317;
    volatile uint32_t rsvd318;
    volatile uint32_t rsvd319;
    volatile uint32_t rsvd320;
    volatile uint32_t rsvd321;
    volatile uint32_t rsvd322;
    volatile uint32_t rsvd323;
    volatile uint32_t rsvd324;
    volatile uint32_t rsvd325;
    volatile uint32_t rsvd326;
    volatile uint32_t rsvd327;
    volatile uint32_t rsvd328;
    volatile uint32_t rsvd329;
    volatile uint32_t rsvd330;
    volatile uint32_t rsvd331;
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low0 : 12;
            volatile uint32_t buf09_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf09_tb0_group_hig0 : 12;
            volatile uint32_t buf09_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low1 : 12;
            volatile uint32_t buf09_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf09_tb0_group_hig1 : 12;
            volatile uint32_t buf09_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low2 : 12;
            volatile uint32_t buf09_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf09_tb0_group_hig2 : 12;
            volatile uint32_t buf09_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low3 : 12;
            volatile uint32_t buf09_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf09_tb0_group_hig3 : 12;
            volatile uint32_t buf09_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low4 : 12;
            volatile uint32_t buf09_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf09_tb0_group_hig4 : 12;
            volatile uint32_t buf09_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low5 : 12;
            volatile uint32_t buf09_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf09_tb0_group_hig5 : 12;
            volatile uint32_t buf09_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low6 : 12;
            volatile uint32_t buf09_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf09_tb0_group_hig6 : 12;
            volatile uint32_t buf09_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low7 : 12;
            volatile uint32_t buf09_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf09_tb0_group_hig7 : 12;
            volatile uint32_t buf09_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low8 : 12;
            volatile uint32_t buf09_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf09_tb0_group_hig8 : 12;
            volatile uint32_t buf09_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low9 : 12;
            volatile uint32_t buf09_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf09_tb0_group_hig9 : 12;
            volatile uint32_t buf09_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low10 : 12;
            volatile uint32_t buf09_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf09_tb0_group_hig10 : 12;
            volatile uint32_t buf09_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low11 : 12;
            volatile uint32_t buf09_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf09_tb0_group_hig11 : 12;
            volatile uint32_t buf09_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low12 : 12;
            volatile uint32_t buf09_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf09_tb0_group_hig12 : 12;
            volatile uint32_t buf09_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low13 : 12;
            volatile uint32_t buf09_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf09_tb0_group_hig13 : 12;
            volatile uint32_t buf09_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low14 : 12;
            volatile uint32_t buf09_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf09_tb0_group_hig14 : 12;
            volatile uint32_t buf09_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb0_group_low15 : 12;
            volatile uint32_t buf09_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf09_tb0_group_hig15 : 12;
            volatile uint32_t buf09_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf09_tb0_reg15;
    };
    volatile uint32_t rsvd332;
    volatile uint32_t rsvd333;
    volatile uint32_t rsvd334;
    volatile uint32_t rsvd335;
    volatile uint32_t rsvd336;
    volatile uint32_t rsvd337;
    volatile uint32_t rsvd338;
    volatile uint32_t rsvd339;
    volatile uint32_t rsvd340;
    volatile uint32_t rsvd341;
    volatile uint32_t rsvd342;
    volatile uint32_t rsvd343;
    volatile uint32_t rsvd344;
    volatile uint32_t rsvd345;
    volatile uint32_t rsvd346;
    volatile uint32_t rsvd347;
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low0 : 12;
            volatile uint32_t buf09_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf09_tb1_group_hig0 : 12;
            volatile uint32_t buf09_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low1 : 12;
            volatile uint32_t buf09_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf09_tb1_group_hig1 : 12;
            volatile uint32_t buf09_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low2 : 12;
            volatile uint32_t buf09_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf09_tb1_group_hig2 : 12;
            volatile uint32_t buf09_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low3 : 12;
            volatile uint32_t buf09_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf09_tb1_group_hig3 : 12;
            volatile uint32_t buf09_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low4 : 12;
            volatile uint32_t buf09_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf09_tb1_group_hig4 : 12;
            volatile uint32_t buf09_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low5 : 12;
            volatile uint32_t buf09_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf09_tb1_group_hig5 : 12;
            volatile uint32_t buf09_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low6 : 12;
            volatile uint32_t buf09_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf09_tb1_group_hig6 : 12;
            volatile uint32_t buf09_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low7 : 12;
            volatile uint32_t buf09_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf09_tb1_group_hig7 : 12;
            volatile uint32_t buf09_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low8 : 12;
            volatile uint32_t buf09_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf09_tb1_group_hig8 : 12;
            volatile uint32_t buf09_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low9 : 12;
            volatile uint32_t buf09_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf09_tb1_group_hig9 : 12;
            volatile uint32_t buf09_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low10 : 12;
            volatile uint32_t buf09_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf09_tb1_group_hig10 : 12;
            volatile uint32_t buf09_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low11 : 12;
            volatile uint32_t buf09_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf09_tb1_group_hig11 : 12;
            volatile uint32_t buf09_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low12 : 12;
            volatile uint32_t buf09_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf09_tb1_group_hig12 : 12;
            volatile uint32_t buf09_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low13 : 12;
            volatile uint32_t buf09_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf09_tb1_group_hig13 : 12;
            volatile uint32_t buf09_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low14 : 12;
            volatile uint32_t buf09_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf09_tb1_group_hig14 : 12;
            volatile uint32_t buf09_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf09_tb1_group_low15 : 12;
            volatile uint32_t buf09_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf09_tb1_group_hig15 : 12;
            volatile uint32_t buf09_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf09_tb1_reg15;
    };
    volatile uint32_t rsvd348;
    volatile uint32_t rsvd349;
    volatile uint32_t rsvd350;
    volatile uint32_t rsvd351;
    volatile uint32_t rsvd352;
    volatile uint32_t rsvd353;
    volatile uint32_t rsvd354;
    volatile uint32_t rsvd355;
    volatile uint32_t rsvd356;
    volatile uint32_t rsvd357;
    volatile uint32_t rsvd358;
    volatile uint32_t rsvd359;
    volatile uint32_t rsvd360;
    volatile uint32_t rsvd361;
    volatile uint32_t rsvd362;
    volatile uint32_t rsvd363;
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low0 : 12;
            volatile uint32_t buf10_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf10_tb0_group_hig0 : 12;
            volatile uint32_t buf10_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low1 : 12;
            volatile uint32_t buf10_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf10_tb0_group_hig1 : 12;
            volatile uint32_t buf10_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low2 : 12;
            volatile uint32_t buf10_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf10_tb0_group_hig2 : 12;
            volatile uint32_t buf10_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low3 : 12;
            volatile uint32_t buf10_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf10_tb0_group_hig3 : 12;
            volatile uint32_t buf10_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low4 : 12;
            volatile uint32_t buf10_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf10_tb0_group_hig4 : 12;
            volatile uint32_t buf10_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low5 : 12;
            volatile uint32_t buf10_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf10_tb0_group_hig5 : 12;
            volatile uint32_t buf10_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low6 : 12;
            volatile uint32_t buf10_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf10_tb0_group_hig6 : 12;
            volatile uint32_t buf10_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low7 : 12;
            volatile uint32_t buf10_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf10_tb0_group_hig7 : 12;
            volatile uint32_t buf10_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low8 : 12;
            volatile uint32_t buf10_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf10_tb0_group_hig8 : 12;
            volatile uint32_t buf10_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low9 : 12;
            volatile uint32_t buf10_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf10_tb0_group_hig9 : 12;
            volatile uint32_t buf10_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low10 : 12;
            volatile uint32_t buf10_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf10_tb0_group_hig10 : 12;
            volatile uint32_t buf10_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low11 : 12;
            volatile uint32_t buf10_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf10_tb0_group_hig11 : 12;
            volatile uint32_t buf10_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low12 : 12;
            volatile uint32_t buf10_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf10_tb0_group_hig12 : 12;
            volatile uint32_t buf10_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low13 : 12;
            volatile uint32_t buf10_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf10_tb0_group_hig13 : 12;
            volatile uint32_t buf10_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low14 : 12;
            volatile uint32_t buf10_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf10_tb0_group_hig14 : 12;
            volatile uint32_t buf10_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb0_group_low15 : 12;
            volatile uint32_t buf10_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf10_tb0_group_hig15 : 12;
            volatile uint32_t buf10_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf10_tb0_reg15;
    };
    volatile uint32_t rsvd364;
    volatile uint32_t rsvd365;
    volatile uint32_t rsvd366;
    volatile uint32_t rsvd367;
    volatile uint32_t rsvd368;
    volatile uint32_t rsvd369;
    volatile uint32_t rsvd370;
    volatile uint32_t rsvd371;
    volatile uint32_t rsvd372;
    volatile uint32_t rsvd373;
    volatile uint32_t rsvd374;
    volatile uint32_t rsvd375;
    volatile uint32_t rsvd376;
    volatile uint32_t rsvd377;
    volatile uint32_t rsvd378;
    volatile uint32_t rsvd379;
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low0 : 12;
            volatile uint32_t buf10_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf10_tb1_group_hig0 : 12;
            volatile uint32_t buf10_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low1 : 12;
            volatile uint32_t buf10_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf10_tb1_group_hig1 : 12;
            volatile uint32_t buf10_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low2 : 12;
            volatile uint32_t buf10_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf10_tb1_group_hig2 : 12;
            volatile uint32_t buf10_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low3 : 12;
            volatile uint32_t buf10_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf10_tb1_group_hig3 : 12;
            volatile uint32_t buf10_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low4 : 12;
            volatile uint32_t buf10_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf10_tb1_group_hig4 : 12;
            volatile uint32_t buf10_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low5 : 12;
            volatile uint32_t buf10_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf10_tb1_group_hig5 : 12;
            volatile uint32_t buf10_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low6 : 12;
            volatile uint32_t buf10_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf10_tb1_group_hig6 : 12;
            volatile uint32_t buf10_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low7 : 12;
            volatile uint32_t buf10_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf10_tb1_group_hig7 : 12;
            volatile uint32_t buf10_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low8 : 12;
            volatile uint32_t buf10_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf10_tb1_group_hig8 : 12;
            volatile uint32_t buf10_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low9 : 12;
            volatile uint32_t buf10_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf10_tb1_group_hig9 : 12;
            volatile uint32_t buf10_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low10 : 12;
            volatile uint32_t buf10_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf10_tb1_group_hig10 : 12;
            volatile uint32_t buf10_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low11 : 12;
            volatile uint32_t buf10_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf10_tb1_group_hig11 : 12;
            volatile uint32_t buf10_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low12 : 12;
            volatile uint32_t buf10_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf10_tb1_group_hig12 : 12;
            volatile uint32_t buf10_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low13 : 12;
            volatile uint32_t buf10_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf10_tb1_group_hig13 : 12;
            volatile uint32_t buf10_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low14 : 12;
            volatile uint32_t buf10_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf10_tb1_group_hig14 : 12;
            volatile uint32_t buf10_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf10_tb1_group_low15 : 12;
            volatile uint32_t buf10_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf10_tb1_group_hig15 : 12;
            volatile uint32_t buf10_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf10_tb1_reg15;
    };
    volatile uint32_t rsvd380;
    volatile uint32_t rsvd381;
    volatile uint32_t rsvd382;
    volatile uint32_t rsvd383;
    volatile uint32_t rsvd384;
    volatile uint32_t rsvd385;
    volatile uint32_t rsvd386;
    volatile uint32_t rsvd387;
    volatile uint32_t rsvd388;
    volatile uint32_t rsvd389;
    volatile uint32_t rsvd390;
    volatile uint32_t rsvd391;
    volatile uint32_t rsvd392;
    volatile uint32_t rsvd393;
    volatile uint32_t rsvd394;
    volatile uint32_t rsvd395;
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low0 : 12;
            volatile uint32_t buf11_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf11_tb0_group_hig0 : 12;
            volatile uint32_t buf11_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low1 : 12;
            volatile uint32_t buf11_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf11_tb0_group_hig1 : 12;
            volatile uint32_t buf11_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low2 : 12;
            volatile uint32_t buf11_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf11_tb0_group_hig2 : 12;
            volatile uint32_t buf11_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low3 : 12;
            volatile uint32_t buf11_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf11_tb0_group_hig3 : 12;
            volatile uint32_t buf11_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low4 : 12;
            volatile uint32_t buf11_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf11_tb0_group_hig4 : 12;
            volatile uint32_t buf11_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low5 : 12;
            volatile uint32_t buf11_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf11_tb0_group_hig5 : 12;
            volatile uint32_t buf11_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low6 : 12;
            volatile uint32_t buf11_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf11_tb0_group_hig6 : 12;
            volatile uint32_t buf11_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low7 : 12;
            volatile uint32_t buf11_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf11_tb0_group_hig7 : 12;
            volatile uint32_t buf11_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low8 : 12;
            volatile uint32_t buf11_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf11_tb0_group_hig8 : 12;
            volatile uint32_t buf11_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low9 : 12;
            volatile uint32_t buf11_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf11_tb0_group_hig9 : 12;
            volatile uint32_t buf11_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low10 : 12;
            volatile uint32_t buf11_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf11_tb0_group_hig10 : 12;
            volatile uint32_t buf11_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low11 : 12;
            volatile uint32_t buf11_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf11_tb0_group_hig11 : 12;
            volatile uint32_t buf11_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low12 : 12;
            volatile uint32_t buf11_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf11_tb0_group_hig12 : 12;
            volatile uint32_t buf11_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low13 : 12;
            volatile uint32_t buf11_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf11_tb0_group_hig13 : 12;
            volatile uint32_t buf11_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low14 : 12;
            volatile uint32_t buf11_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf11_tb0_group_hig14 : 12;
            volatile uint32_t buf11_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb0_group_low15 : 12;
            volatile uint32_t buf11_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf11_tb0_group_hig15 : 12;
            volatile uint32_t buf11_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf11_tb0_reg15;
    };
    volatile uint32_t rsvd396;
    volatile uint32_t rsvd397;
    volatile uint32_t rsvd398;
    volatile uint32_t rsvd399;
    volatile uint32_t rsvd400;
    volatile uint32_t rsvd401;
    volatile uint32_t rsvd402;
    volatile uint32_t rsvd403;
    volatile uint32_t rsvd404;
    volatile uint32_t rsvd405;
    volatile uint32_t rsvd406;
    volatile uint32_t rsvd407;
    volatile uint32_t rsvd408;
    volatile uint32_t rsvd409;
    volatile uint32_t rsvd410;
    volatile uint32_t rsvd411;
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low0 : 12;
            volatile uint32_t buf11_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf11_tb1_group_hig0 : 12;
            volatile uint32_t buf11_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low1 : 12;
            volatile uint32_t buf11_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf11_tb1_group_hig1 : 12;
            volatile uint32_t buf11_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low2 : 12;
            volatile uint32_t buf11_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf11_tb1_group_hig2 : 12;
            volatile uint32_t buf11_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low3 : 12;
            volatile uint32_t buf11_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf11_tb1_group_hig3 : 12;
            volatile uint32_t buf11_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low4 : 12;
            volatile uint32_t buf11_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf11_tb1_group_hig4 : 12;
            volatile uint32_t buf11_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low5 : 12;
            volatile uint32_t buf11_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf11_tb1_group_hig5 : 12;
            volatile uint32_t buf11_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low6 : 12;
            volatile uint32_t buf11_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf11_tb1_group_hig6 : 12;
            volatile uint32_t buf11_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low7 : 12;
            volatile uint32_t buf11_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf11_tb1_group_hig7 : 12;
            volatile uint32_t buf11_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low8 : 12;
            volatile uint32_t buf11_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf11_tb1_group_hig8 : 12;
            volatile uint32_t buf11_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low9 : 12;
            volatile uint32_t buf11_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf11_tb1_group_hig9 : 12;
            volatile uint32_t buf11_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low10 : 12;
            volatile uint32_t buf11_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf11_tb1_group_hig10 : 12;
            volatile uint32_t buf11_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low11 : 12;
            volatile uint32_t buf11_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf11_tb1_group_hig11 : 12;
            volatile uint32_t buf11_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low12 : 12;
            volatile uint32_t buf11_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf11_tb1_group_hig12 : 12;
            volatile uint32_t buf11_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low13 : 12;
            volatile uint32_t buf11_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf11_tb1_group_hig13 : 12;
            volatile uint32_t buf11_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low14 : 12;
            volatile uint32_t buf11_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf11_tb1_group_hig14 : 12;
            volatile uint32_t buf11_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf11_tb1_group_low15 : 12;
            volatile uint32_t buf11_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf11_tb1_group_hig15 : 12;
            volatile uint32_t buf11_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf11_tb1_reg15;
    };
    volatile uint32_t rsvd412;
    volatile uint32_t rsvd413;
    volatile uint32_t rsvd414;
    volatile uint32_t rsvd415;
    volatile uint32_t rsvd416;
    volatile uint32_t rsvd417;
    volatile uint32_t rsvd418;
    volatile uint32_t rsvd419;
    volatile uint32_t rsvd420;
    volatile uint32_t rsvd421;
    volatile uint32_t rsvd422;
    volatile uint32_t rsvd423;
    volatile uint32_t rsvd424;
    volatile uint32_t rsvd425;
    volatile uint32_t rsvd426;
    volatile uint32_t rsvd427;
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low0 : 12;
            volatile uint32_t buf12_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf12_tb0_group_hig0 : 12;
            volatile uint32_t buf12_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low1 : 12;
            volatile uint32_t buf12_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf12_tb0_group_hig1 : 12;
            volatile uint32_t buf12_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low2 : 12;
            volatile uint32_t buf12_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf12_tb0_group_hig2 : 12;
            volatile uint32_t buf12_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low3 : 12;
            volatile uint32_t buf12_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf12_tb0_group_hig3 : 12;
            volatile uint32_t buf12_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low4 : 12;
            volatile uint32_t buf12_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf12_tb0_group_hig4 : 12;
            volatile uint32_t buf12_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low5 : 12;
            volatile uint32_t buf12_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf12_tb0_group_hig5 : 12;
            volatile uint32_t buf12_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low6 : 12;
            volatile uint32_t buf12_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf12_tb0_group_hig6 : 12;
            volatile uint32_t buf12_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low7 : 12;
            volatile uint32_t buf12_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf12_tb0_group_hig7 : 12;
            volatile uint32_t buf12_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low8 : 12;
            volatile uint32_t buf12_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf12_tb0_group_hig8 : 12;
            volatile uint32_t buf12_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low9 : 12;
            volatile uint32_t buf12_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf12_tb0_group_hig9 : 12;
            volatile uint32_t buf12_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low10 : 12;
            volatile uint32_t buf12_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf12_tb0_group_hig10 : 12;
            volatile uint32_t buf12_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low11 : 12;
            volatile uint32_t buf12_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf12_tb0_group_hig11 : 12;
            volatile uint32_t buf12_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low12 : 12;
            volatile uint32_t buf12_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf12_tb0_group_hig12 : 12;
            volatile uint32_t buf12_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low13 : 12;
            volatile uint32_t buf12_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf12_tb0_group_hig13 : 12;
            volatile uint32_t buf12_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low14 : 12;
            volatile uint32_t buf12_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf12_tb0_group_hig14 : 12;
            volatile uint32_t buf12_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb0_group_low15 : 12;
            volatile uint32_t buf12_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf12_tb0_group_hig15 : 12;
            volatile uint32_t buf12_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf12_tb0_reg15;
    };
    volatile uint32_t rsvd428;
    volatile uint32_t rsvd429;
    volatile uint32_t rsvd430;
    volatile uint32_t rsvd431;
    volatile uint32_t rsvd432;
    volatile uint32_t rsvd433;
    volatile uint32_t rsvd434;
    volatile uint32_t rsvd435;
    volatile uint32_t rsvd436;
    volatile uint32_t rsvd437;
    volatile uint32_t rsvd438;
    volatile uint32_t rsvd439;
    volatile uint32_t rsvd440;
    volatile uint32_t rsvd441;
    volatile uint32_t rsvd442;
    volatile uint32_t rsvd443;
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low0 : 12;
            volatile uint32_t buf12_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf12_tb1_group_hig0 : 12;
            volatile uint32_t buf12_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low1 : 12;
            volatile uint32_t buf12_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf12_tb1_group_hig1 : 12;
            volatile uint32_t buf12_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low2 : 12;
            volatile uint32_t buf12_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf12_tb1_group_hig2 : 12;
            volatile uint32_t buf12_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low3 : 12;
            volatile uint32_t buf12_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf12_tb1_group_hig3 : 12;
            volatile uint32_t buf12_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low4 : 12;
            volatile uint32_t buf12_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf12_tb1_group_hig4 : 12;
            volatile uint32_t buf12_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low5 : 12;
            volatile uint32_t buf12_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf12_tb1_group_hig5 : 12;
            volatile uint32_t buf12_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low6 : 12;
            volatile uint32_t buf12_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf12_tb1_group_hig6 : 12;
            volatile uint32_t buf12_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low7 : 12;
            volatile uint32_t buf12_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf12_tb1_group_hig7 : 12;
            volatile uint32_t buf12_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low8 : 12;
            volatile uint32_t buf12_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf12_tb1_group_hig8 : 12;
            volatile uint32_t buf12_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low9 : 12;
            volatile uint32_t buf12_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf12_tb1_group_hig9 : 12;
            volatile uint32_t buf12_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low10 : 12;
            volatile uint32_t buf12_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf12_tb1_group_hig10 : 12;
            volatile uint32_t buf12_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low11 : 12;
            volatile uint32_t buf12_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf12_tb1_group_hig11 : 12;
            volatile uint32_t buf12_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low12 : 12;
            volatile uint32_t buf12_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf12_tb1_group_hig12 : 12;
            volatile uint32_t buf12_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low13 : 12;
            volatile uint32_t buf12_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf12_tb1_group_hig13 : 12;
            volatile uint32_t buf12_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low14 : 12;
            volatile uint32_t buf12_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf12_tb1_group_hig14 : 12;
            volatile uint32_t buf12_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf12_tb1_group_low15 : 12;
            volatile uint32_t buf12_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf12_tb1_group_hig15 : 12;
            volatile uint32_t buf12_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf12_tb1_reg15;
    };
    volatile uint32_t rsvd444;
    volatile uint32_t rsvd445;
    volatile uint32_t rsvd446;
    volatile uint32_t rsvd447;
    volatile uint32_t rsvd448;
    volatile uint32_t rsvd449;
    volatile uint32_t rsvd450;
    volatile uint32_t rsvd451;
    volatile uint32_t rsvd452;
    volatile uint32_t rsvd453;
    volatile uint32_t rsvd454;
    volatile uint32_t rsvd455;
    volatile uint32_t rsvd456;
    volatile uint32_t rsvd457;
    volatile uint32_t rsvd458;
    volatile uint32_t rsvd459;
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low0 : 12;
            volatile uint32_t buf13_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf13_tb0_group_hig0 : 12;
            volatile uint32_t buf13_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low1 : 12;
            volatile uint32_t buf13_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf13_tb0_group_hig1 : 12;
            volatile uint32_t buf13_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low2 : 12;
            volatile uint32_t buf13_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf13_tb0_group_hig2 : 12;
            volatile uint32_t buf13_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low3 : 12;
            volatile uint32_t buf13_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf13_tb0_group_hig3 : 12;
            volatile uint32_t buf13_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low4 : 12;
            volatile uint32_t buf13_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf13_tb0_group_hig4 : 12;
            volatile uint32_t buf13_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low5 : 12;
            volatile uint32_t buf13_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf13_tb0_group_hig5 : 12;
            volatile uint32_t buf13_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low6 : 12;
            volatile uint32_t buf13_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf13_tb0_group_hig6 : 12;
            volatile uint32_t buf13_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low7 : 12;
            volatile uint32_t buf13_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf13_tb0_group_hig7 : 12;
            volatile uint32_t buf13_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low8 : 12;
            volatile uint32_t buf13_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf13_tb0_group_hig8 : 12;
            volatile uint32_t buf13_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low9 : 12;
            volatile uint32_t buf13_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf13_tb0_group_hig9 : 12;
            volatile uint32_t buf13_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low10 : 12;
            volatile uint32_t buf13_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf13_tb0_group_hig10 : 12;
            volatile uint32_t buf13_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low11 : 12;
            volatile uint32_t buf13_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf13_tb0_group_hig11 : 12;
            volatile uint32_t buf13_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low12 : 12;
            volatile uint32_t buf13_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf13_tb0_group_hig12 : 12;
            volatile uint32_t buf13_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low13 : 12;
            volatile uint32_t buf13_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf13_tb0_group_hig13 : 12;
            volatile uint32_t buf13_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low14 : 12;
            volatile uint32_t buf13_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf13_tb0_group_hig14 : 12;
            volatile uint32_t buf13_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb0_group_low15 : 12;
            volatile uint32_t buf13_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf13_tb0_group_hig15 : 12;
            volatile uint32_t buf13_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf13_tb0_reg15;
    };
    volatile uint32_t rsvd460;
    volatile uint32_t rsvd461;
    volatile uint32_t rsvd462;
    volatile uint32_t rsvd463;
    volatile uint32_t rsvd464;
    volatile uint32_t rsvd465;
    volatile uint32_t rsvd466;
    volatile uint32_t rsvd467;
    volatile uint32_t rsvd468;
    volatile uint32_t rsvd469;
    volatile uint32_t rsvd470;
    volatile uint32_t rsvd471;
    volatile uint32_t rsvd472;
    volatile uint32_t rsvd473;
    volatile uint32_t rsvd474;
    volatile uint32_t rsvd475;
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low0 : 12;
            volatile uint32_t buf13_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf13_tb1_group_hig0 : 12;
            volatile uint32_t buf13_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low1 : 12;
            volatile uint32_t buf13_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf13_tb1_group_hig1 : 12;
            volatile uint32_t buf13_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low2 : 12;
            volatile uint32_t buf13_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf13_tb1_group_hig2 : 12;
            volatile uint32_t buf13_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low3 : 12;
            volatile uint32_t buf13_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf13_tb1_group_hig3 : 12;
            volatile uint32_t buf13_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low4 : 12;
            volatile uint32_t buf13_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf13_tb1_group_hig4 : 12;
            volatile uint32_t buf13_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low5 : 12;
            volatile uint32_t buf13_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf13_tb1_group_hig5 : 12;
            volatile uint32_t buf13_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low6 : 12;
            volatile uint32_t buf13_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf13_tb1_group_hig6 : 12;
            volatile uint32_t buf13_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low7 : 12;
            volatile uint32_t buf13_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf13_tb1_group_hig7 : 12;
            volatile uint32_t buf13_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low8 : 12;
            volatile uint32_t buf13_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf13_tb1_group_hig8 : 12;
            volatile uint32_t buf13_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low9 : 12;
            volatile uint32_t buf13_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf13_tb1_group_hig9 : 12;
            volatile uint32_t buf13_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low10 : 12;
            volatile uint32_t buf13_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf13_tb1_group_hig10 : 12;
            volatile uint32_t buf13_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low11 : 12;
            volatile uint32_t buf13_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf13_tb1_group_hig11 : 12;
            volatile uint32_t buf13_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low12 : 12;
            volatile uint32_t buf13_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf13_tb1_group_hig12 : 12;
            volatile uint32_t buf13_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low13 : 12;
            volatile uint32_t buf13_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf13_tb1_group_hig13 : 12;
            volatile uint32_t buf13_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low14 : 12;
            volatile uint32_t buf13_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf13_tb1_group_hig14 : 12;
            volatile uint32_t buf13_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf13_tb1_group_low15 : 12;
            volatile uint32_t buf13_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf13_tb1_group_hig15 : 12;
            volatile uint32_t buf13_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf13_tb1_reg15;
    };
    volatile uint32_t rsvd476;
    volatile uint32_t rsvd477;
    volatile uint32_t rsvd478;
    volatile uint32_t rsvd479;
    volatile uint32_t rsvd480;
    volatile uint32_t rsvd481;
    volatile uint32_t rsvd482;
    volatile uint32_t rsvd483;
    volatile uint32_t rsvd484;
    volatile uint32_t rsvd485;
    volatile uint32_t rsvd486;
    volatile uint32_t rsvd487;
    volatile uint32_t rsvd488;
    volatile uint32_t rsvd489;
    volatile uint32_t rsvd490;
    volatile uint32_t rsvd491;
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low0 : 12;
            volatile uint32_t buf14_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf14_tb0_group_hig0 : 12;
            volatile uint32_t buf14_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low1 : 12;
            volatile uint32_t buf14_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf14_tb0_group_hig1 : 12;
            volatile uint32_t buf14_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low2 : 12;
            volatile uint32_t buf14_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf14_tb0_group_hig2 : 12;
            volatile uint32_t buf14_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low3 : 12;
            volatile uint32_t buf14_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf14_tb0_group_hig3 : 12;
            volatile uint32_t buf14_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low4 : 12;
            volatile uint32_t buf14_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf14_tb0_group_hig4 : 12;
            volatile uint32_t buf14_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low5 : 12;
            volatile uint32_t buf14_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf14_tb0_group_hig5 : 12;
            volatile uint32_t buf14_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low6 : 12;
            volatile uint32_t buf14_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf14_tb0_group_hig6 : 12;
            volatile uint32_t buf14_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low7 : 12;
            volatile uint32_t buf14_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf14_tb0_group_hig7 : 12;
            volatile uint32_t buf14_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low8 : 12;
            volatile uint32_t buf14_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf14_tb0_group_hig8 : 12;
            volatile uint32_t buf14_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low9 : 12;
            volatile uint32_t buf14_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf14_tb0_group_hig9 : 12;
            volatile uint32_t buf14_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low10 : 12;
            volatile uint32_t buf14_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf14_tb0_group_hig10 : 12;
            volatile uint32_t buf14_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low11 : 12;
            volatile uint32_t buf14_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf14_tb0_group_hig11 : 12;
            volatile uint32_t buf14_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low12 : 12;
            volatile uint32_t buf14_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf14_tb0_group_hig12 : 12;
            volatile uint32_t buf14_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low13 : 12;
            volatile uint32_t buf14_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf14_tb0_group_hig13 : 12;
            volatile uint32_t buf14_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low14 : 12;
            volatile uint32_t buf14_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf14_tb0_group_hig14 : 12;
            volatile uint32_t buf14_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb0_group_low15 : 12;
            volatile uint32_t buf14_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf14_tb0_group_hig15 : 12;
            volatile uint32_t buf14_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf14_tb0_reg15;
    };
    volatile uint32_t rsvd492;
    volatile uint32_t rsvd493;
    volatile uint32_t rsvd494;
    volatile uint32_t rsvd495;
    volatile uint32_t rsvd496;
    volatile uint32_t rsvd497;
    volatile uint32_t rsvd498;
    volatile uint32_t rsvd499;
    volatile uint32_t rsvd500;
    volatile uint32_t rsvd501;
    volatile uint32_t rsvd502;
    volatile uint32_t rsvd503;
    volatile uint32_t rsvd504;
    volatile uint32_t rsvd505;
    volatile uint32_t rsvd506;
    volatile uint32_t rsvd507;
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low0 : 12;
            volatile uint32_t buf14_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf14_tb1_group_hig0 : 12;
            volatile uint32_t buf14_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low1 : 12;
            volatile uint32_t buf14_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf14_tb1_group_hig1 : 12;
            volatile uint32_t buf14_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low2 : 12;
            volatile uint32_t buf14_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf14_tb1_group_hig2 : 12;
            volatile uint32_t buf14_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low3 : 12;
            volatile uint32_t buf14_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf14_tb1_group_hig3 : 12;
            volatile uint32_t buf14_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low4 : 12;
            volatile uint32_t buf14_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf14_tb1_group_hig4 : 12;
            volatile uint32_t buf14_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low5 : 12;
            volatile uint32_t buf14_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf14_tb1_group_hig5 : 12;
            volatile uint32_t buf14_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low6 : 12;
            volatile uint32_t buf14_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf14_tb1_group_hig6 : 12;
            volatile uint32_t buf14_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low7 : 12;
            volatile uint32_t buf14_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf14_tb1_group_hig7 : 12;
            volatile uint32_t buf14_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low8 : 12;
            volatile uint32_t buf14_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf14_tb1_group_hig8 : 12;
            volatile uint32_t buf14_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low9 : 12;
            volatile uint32_t buf14_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf14_tb1_group_hig9 : 12;
            volatile uint32_t buf14_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low10 : 12;
            volatile uint32_t buf14_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf14_tb1_group_hig10 : 12;
            volatile uint32_t buf14_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low11 : 12;
            volatile uint32_t buf14_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf14_tb1_group_hig11 : 12;
            volatile uint32_t buf14_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low12 : 12;
            volatile uint32_t buf14_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf14_tb1_group_hig12 : 12;
            volatile uint32_t buf14_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low13 : 12;
            volatile uint32_t buf14_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf14_tb1_group_hig13 : 12;
            volatile uint32_t buf14_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low14 : 12;
            volatile uint32_t buf14_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf14_tb1_group_hig14 : 12;
            volatile uint32_t buf14_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf14_tb1_group_low15 : 12;
            volatile uint32_t buf14_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf14_tb1_group_hig15 : 12;
            volatile uint32_t buf14_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf14_tb1_reg15;
    };
    volatile uint32_t rsvd508;
    volatile uint32_t rsvd509;
    volatile uint32_t rsvd510;
    volatile uint32_t rsvd511;
    volatile uint32_t rsvd512;
    volatile uint32_t rsvd513;
    volatile uint32_t rsvd514;
    volatile uint32_t rsvd515;
    volatile uint32_t rsvd516;
    volatile uint32_t rsvd517;
    volatile uint32_t rsvd518;
    volatile uint32_t rsvd519;
    volatile uint32_t rsvd520;
    volatile uint32_t rsvd521;
    volatile uint32_t rsvd522;
    volatile uint32_t rsvd523;
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low0 : 12;
            volatile uint32_t buf15_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf15_tb0_group_hig0 : 12;
            volatile uint32_t buf15_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low1 : 12;
            volatile uint32_t buf15_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf15_tb0_group_hig1 : 12;
            volatile uint32_t buf15_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low2 : 12;
            volatile uint32_t buf15_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf15_tb0_group_hig2 : 12;
            volatile uint32_t buf15_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low3 : 12;
            volatile uint32_t buf15_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf15_tb0_group_hig3 : 12;
            volatile uint32_t buf15_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low4 : 12;
            volatile uint32_t buf15_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf15_tb0_group_hig4 : 12;
            volatile uint32_t buf15_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low5 : 12;
            volatile uint32_t buf15_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf15_tb0_group_hig5 : 12;
            volatile uint32_t buf15_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low6 : 12;
            volatile uint32_t buf15_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf15_tb0_group_hig6 : 12;
            volatile uint32_t buf15_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low7 : 12;
            volatile uint32_t buf15_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf15_tb0_group_hig7 : 12;
            volatile uint32_t buf15_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low8 : 12;
            volatile uint32_t buf15_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf15_tb0_group_hig8 : 12;
            volatile uint32_t buf15_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low9 : 12;
            volatile uint32_t buf15_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf15_tb0_group_hig9 : 12;
            volatile uint32_t buf15_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low10 : 12;
            volatile uint32_t buf15_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf15_tb0_group_hig10 : 12;
            volatile uint32_t buf15_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low11 : 12;
            volatile uint32_t buf15_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf15_tb0_group_hig11 : 12;
            volatile uint32_t buf15_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low12 : 12;
            volatile uint32_t buf15_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf15_tb0_group_hig12 : 12;
            volatile uint32_t buf15_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low13 : 12;
            volatile uint32_t buf15_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf15_tb0_group_hig13 : 12;
            volatile uint32_t buf15_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low14 : 12;
            volatile uint32_t buf15_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf15_tb0_group_hig14 : 12;
            volatile uint32_t buf15_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb0_group_low15 : 12;
            volatile uint32_t buf15_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf15_tb0_group_hig15 : 12;
            volatile uint32_t buf15_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf15_tb0_reg15;
    };
    volatile uint32_t rsvd524;
    volatile uint32_t rsvd525;
    volatile uint32_t rsvd526;
    volatile uint32_t rsvd527;
    volatile uint32_t rsvd528;
    volatile uint32_t rsvd529;
    volatile uint32_t rsvd530;
    volatile uint32_t rsvd531;
    volatile uint32_t rsvd532;
    volatile uint32_t rsvd533;
    volatile uint32_t rsvd534;
    volatile uint32_t rsvd535;
    volatile uint32_t rsvd536;
    volatile uint32_t rsvd537;
    volatile uint32_t rsvd538;
    volatile uint32_t rsvd539;
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low0 : 12;
            volatile uint32_t buf15_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf15_tb1_group_hig0 : 12;
            volatile uint32_t buf15_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low1 : 12;
            volatile uint32_t buf15_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf15_tb1_group_hig1 : 12;
            volatile uint32_t buf15_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low2 : 12;
            volatile uint32_t buf15_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf15_tb1_group_hig2 : 12;
            volatile uint32_t buf15_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low3 : 12;
            volatile uint32_t buf15_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf15_tb1_group_hig3 : 12;
            volatile uint32_t buf15_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low4 : 12;
            volatile uint32_t buf15_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf15_tb1_group_hig4 : 12;
            volatile uint32_t buf15_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low5 : 12;
            volatile uint32_t buf15_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf15_tb1_group_hig5 : 12;
            volatile uint32_t buf15_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low6 : 12;
            volatile uint32_t buf15_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf15_tb1_group_hig6 : 12;
            volatile uint32_t buf15_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low7 : 12;
            volatile uint32_t buf15_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf15_tb1_group_hig7 : 12;
            volatile uint32_t buf15_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low8 : 12;
            volatile uint32_t buf15_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf15_tb1_group_hig8 : 12;
            volatile uint32_t buf15_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low9 : 12;
            volatile uint32_t buf15_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf15_tb1_group_hig9 : 12;
            volatile uint32_t buf15_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low10 : 12;
            volatile uint32_t buf15_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf15_tb1_group_hig10 : 12;
            volatile uint32_t buf15_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low11 : 12;
            volatile uint32_t buf15_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf15_tb1_group_hig11 : 12;
            volatile uint32_t buf15_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low12 : 12;
            volatile uint32_t buf15_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf15_tb1_group_hig12 : 12;
            volatile uint32_t buf15_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low13 : 12;
            volatile uint32_t buf15_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf15_tb1_group_hig13 : 12;
            volatile uint32_t buf15_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low14 : 12;
            volatile uint32_t buf15_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf15_tb1_group_hig14 : 12;
            volatile uint32_t buf15_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf15_tb1_group_low15 : 12;
            volatile uint32_t buf15_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf15_tb1_group_hig15 : 12;
            volatile uint32_t buf15_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf15_tb1_reg15;
    };
    volatile uint32_t rsvd540;
    volatile uint32_t rsvd541;
    volatile uint32_t rsvd542;
    volatile uint32_t rsvd543;
    volatile uint32_t rsvd544;
    volatile uint32_t rsvd545;
    volatile uint32_t rsvd546;
    volatile uint32_t rsvd547;
    volatile uint32_t rsvd548;
    volatile uint32_t rsvd549;
    volatile uint32_t rsvd550;
    volatile uint32_t rsvd551;
    volatile uint32_t rsvd552;
    volatile uint32_t rsvd553;
    volatile uint32_t rsvd554;
    volatile uint32_t rsvd555;
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low0 : 12;
            volatile uint32_t buf16_tb0_reg0_rsvd0_2 : 4;
            volatile uint32_t buf16_tb0_group_hig0 : 12;
            volatile uint32_t buf16_tb0_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low1 : 12;
            volatile uint32_t buf16_tb0_reg1_rsvd1_2 : 4;
            volatile uint32_t buf16_tb0_group_hig1 : 12;
            volatile uint32_t buf16_tb0_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low2 : 12;
            volatile uint32_t buf16_tb0_reg2_rsvd2_2 : 4;
            volatile uint32_t buf16_tb0_group_hig2 : 12;
            volatile uint32_t buf16_tb0_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low3 : 12;
            volatile uint32_t buf16_tb0_reg3_rsvd3_2 : 4;
            volatile uint32_t buf16_tb0_group_hig3 : 12;
            volatile uint32_t buf16_tb0_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low4 : 12;
            volatile uint32_t buf16_tb0_reg4_rsvd4_2 : 4;
            volatile uint32_t buf16_tb0_group_hig4 : 12;
            volatile uint32_t buf16_tb0_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low5 : 12;
            volatile uint32_t buf16_tb0_reg5_rsvd5_2 : 4;
            volatile uint32_t buf16_tb0_group_hig5 : 12;
            volatile uint32_t buf16_tb0_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low6 : 12;
            volatile uint32_t buf16_tb0_reg6_rsvd6_2 : 4;
            volatile uint32_t buf16_tb0_group_hig6 : 12;
            volatile uint32_t buf16_tb0_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low7 : 12;
            volatile uint32_t buf16_tb0_reg7_rsvd7_2 : 4;
            volatile uint32_t buf16_tb0_group_hig7 : 12;
            volatile uint32_t buf16_tb0_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low8 : 12;
            volatile uint32_t buf16_tb0_reg8_rsvd8_2 : 4;
            volatile uint32_t buf16_tb0_group_hig8 : 12;
            volatile uint32_t buf16_tb0_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low9 : 12;
            volatile uint32_t buf16_tb0_reg9_rsvd9_2 : 4;
            volatile uint32_t buf16_tb0_group_hig9 : 12;
            volatile uint32_t buf16_tb0_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low10 : 12;
            volatile uint32_t buf16_tb0_reg10_rsvd10_2 : 4;
            volatile uint32_t buf16_tb0_group_hig10 : 12;
            volatile uint32_t buf16_tb0_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low11 : 12;
            volatile uint32_t buf16_tb0_reg11_rsvd11_2 : 4;
            volatile uint32_t buf16_tb0_group_hig11 : 12;
            volatile uint32_t buf16_tb0_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low12 : 12;
            volatile uint32_t buf16_tb0_reg12_rsvd12_2 : 4;
            volatile uint32_t buf16_tb0_group_hig12 : 12;
            volatile uint32_t buf16_tb0_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low13 : 12;
            volatile uint32_t buf16_tb0_reg13_rsvd13_2 : 4;
            volatile uint32_t buf16_tb0_group_hig13 : 12;
            volatile uint32_t buf16_tb0_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low14 : 12;
            volatile uint32_t buf16_tb0_reg14_rsvd14_2 : 4;
            volatile uint32_t buf16_tb0_group_hig14 : 12;
            volatile uint32_t buf16_tb0_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb0_group_low15 : 12;
            volatile uint32_t buf16_tb0_reg15_rsvd15_2 : 4;
            volatile uint32_t buf16_tb0_group_hig15 : 12;
            volatile uint32_t buf16_tb0_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf16_tb0_reg15;
    };
    volatile uint32_t rsvd556;
    volatile uint32_t rsvd557;
    volatile uint32_t rsvd558;
    volatile uint32_t rsvd559;
    volatile uint32_t rsvd560;
    volatile uint32_t rsvd561;
    volatile uint32_t rsvd562;
    volatile uint32_t rsvd563;
    volatile uint32_t rsvd564;
    volatile uint32_t rsvd565;
    volatile uint32_t rsvd566;
    volatile uint32_t rsvd567;
    volatile uint32_t rsvd568;
    volatile uint32_t rsvd569;
    volatile uint32_t rsvd570;
    volatile uint32_t rsvd571;
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low0 : 12;
            volatile uint32_t buf16_tb1_reg0_rsvd0_2 : 4;
            volatile uint32_t buf16_tb1_group_hig0 : 12;
            volatile uint32_t buf16_tb1_reg0_rsvd0_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low1 : 12;
            volatile uint32_t buf16_tb1_reg1_rsvd1_2 : 4;
            volatile uint32_t buf16_tb1_group_hig1 : 12;
            volatile uint32_t buf16_tb1_reg1_rsvd1_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low2 : 12;
            volatile uint32_t buf16_tb1_reg2_rsvd2_2 : 4;
            volatile uint32_t buf16_tb1_group_hig2 : 12;
            volatile uint32_t buf16_tb1_reg2_rsvd2_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low3 : 12;
            volatile uint32_t buf16_tb1_reg3_rsvd3_2 : 4;
            volatile uint32_t buf16_tb1_group_hig3 : 12;
            volatile uint32_t buf16_tb1_reg3_rsvd3_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low4 : 12;
            volatile uint32_t buf16_tb1_reg4_rsvd4_2 : 4;
            volatile uint32_t buf16_tb1_group_hig4 : 12;
            volatile uint32_t buf16_tb1_reg4_rsvd4_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low5 : 12;
            volatile uint32_t buf16_tb1_reg5_rsvd5_2 : 4;
            volatile uint32_t buf16_tb1_group_hig5 : 12;
            volatile uint32_t buf16_tb1_reg5_rsvd5_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low6 : 12;
            volatile uint32_t buf16_tb1_reg6_rsvd6_2 : 4;
            volatile uint32_t buf16_tb1_group_hig6 : 12;
            volatile uint32_t buf16_tb1_reg6_rsvd6_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg6;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low7 : 12;
            volatile uint32_t buf16_tb1_reg7_rsvd7_2 : 4;
            volatile uint32_t buf16_tb1_group_hig7 : 12;
            volatile uint32_t buf16_tb1_reg7_rsvd7_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg7;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low8 : 12;
            volatile uint32_t buf16_tb1_reg8_rsvd8_2 : 4;
            volatile uint32_t buf16_tb1_group_hig8 : 12;
            volatile uint32_t buf16_tb1_reg8_rsvd8_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg8;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low9 : 12;
            volatile uint32_t buf16_tb1_reg9_rsvd9_2 : 4;
            volatile uint32_t buf16_tb1_group_hig9 : 12;
            volatile uint32_t buf16_tb1_reg9_rsvd9_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg9;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low10 : 12;
            volatile uint32_t buf16_tb1_reg10_rsvd10_2 : 4;
            volatile uint32_t buf16_tb1_group_hig10 : 12;
            volatile uint32_t buf16_tb1_reg10_rsvd10_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg10;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low11 : 12;
            volatile uint32_t buf16_tb1_reg11_rsvd11_2 : 4;
            volatile uint32_t buf16_tb1_group_hig11 : 12;
            volatile uint32_t buf16_tb1_reg11_rsvd11_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg11;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low12 : 12;
            volatile uint32_t buf16_tb1_reg12_rsvd12_2 : 4;
            volatile uint32_t buf16_tb1_group_hig12 : 12;
            volatile uint32_t buf16_tb1_reg12_rsvd12_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg12;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low13 : 12;
            volatile uint32_t buf16_tb1_reg13_rsvd13_2 : 4;
            volatile uint32_t buf16_tb1_group_hig13 : 12;
            volatile uint32_t buf16_tb1_reg13_rsvd13_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg13;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low14 : 12;
            volatile uint32_t buf16_tb1_reg14_rsvd14_2 : 4;
            volatile uint32_t buf16_tb1_group_hig14 : 12;
            volatile uint32_t buf16_tb1_reg14_rsvd14_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg14;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_tb1_group_low15 : 12;
            volatile uint32_t buf16_tb1_reg15_rsvd15_2 : 4;
            volatile uint32_t buf16_tb1_group_hig15 : 12;
            volatile uint32_t buf16_tb1_reg15_rsvd15_4 : 4;
        };
        volatile uint32_t buf16_tb1_reg15;
    };
    volatile uint32_t rsvd572;
    volatile uint32_t rsvd573;
    volatile uint32_t rsvd574;
    volatile uint32_t rsvd575;
    volatile uint32_t rsvd576;
    volatile uint32_t rsvd577;
    volatile uint32_t rsvd578;
    volatile uint32_t rsvd579;
    volatile uint32_t rsvd580;
    volatile uint32_t rsvd581;
    volatile uint32_t rsvd582;
    volatile uint32_t rsvd583;
    volatile uint32_t rsvd584;
    volatile uint32_t rsvd585;
    volatile uint32_t rsvd586;
    volatile uint32_t rsvd587;
    volatile uint32_t rsvd588;
    volatile uint32_t rsvd589;
    volatile uint32_t rsvd590;
    volatile uint32_t rsvd591;
    volatile uint32_t rsvd592;
    volatile uint32_t rsvd593;
    volatile uint32_t rsvd594;
    volatile uint32_t rsvd595;
    volatile uint32_t rsvd596;
    volatile uint32_t rsvd597;
    volatile uint32_t rsvd598;
    volatile uint32_t rsvd599;
    volatile uint32_t rsvd600;
    volatile uint32_t rsvd601;
    volatile uint32_t rsvd602;
    volatile uint32_t rsvd603;
    volatile uint32_t rsvd604;
    volatile uint32_t rsvd605;
    volatile uint32_t rsvd606;
    volatile uint32_t rsvd607;
    volatile uint32_t rsvd608;
    volatile uint32_t rsvd609;
    volatile uint32_t rsvd610;
    volatile uint32_t rsvd611;
    volatile uint32_t rsvd612;
    volatile uint32_t rsvd613;
    volatile uint32_t rsvd614;
    volatile uint32_t rsvd615;
    volatile uint32_t rsvd616;
    volatile uint32_t rsvd617;
    volatile uint32_t rsvd618;
    volatile uint32_t rsvd619;
    volatile uint32_t rsvd620;
    volatile uint32_t rsvd621;
    volatile uint32_t rsvd622;
    volatile uint32_t rsvd623;
    volatile uint32_t rsvd624;
    volatile uint32_t rsvd625;
    volatile uint32_t rsvd626;
    volatile uint32_t rsvd627;
    volatile uint32_t rsvd628;
    volatile uint32_t rsvd629;
    volatile uint32_t rsvd630;
    volatile uint32_t rsvd631;
    volatile uint32_t rsvd632;
    volatile uint32_t rsvd633;
    volatile uint32_t rsvd634;
    volatile uint32_t rsvd635;
    volatile uint32_t rsvd636;
    volatile uint32_t rsvd637;
    volatile uint32_t rsvd638;
    volatile uint32_t rsvd639;
    volatile uint32_t rsvd640;
    volatile uint32_t rsvd641;
    volatile uint32_t rsvd642;
    volatile uint32_t rsvd643;
    volatile uint32_t rsvd644;
    volatile uint32_t rsvd645;
    volatile uint32_t rsvd646;
    volatile uint32_t rsvd647;
    volatile uint32_t rsvd648;
    volatile uint32_t rsvd649;
    volatile uint32_t rsvd650;
    volatile uint32_t rsvd651;
    volatile uint32_t rsvd652;
    volatile uint32_t rsvd653;
    volatile uint32_t rsvd654;
    volatile uint32_t rsvd655;
    volatile uint32_t rsvd656;
    volatile uint32_t rsvd657;
    volatile uint32_t rsvd658;
    volatile uint32_t rsvd659;
    volatile uint32_t rsvd660;
    volatile uint32_t rsvd661;
    volatile uint32_t rsvd662;
    volatile uint32_t rsvd663;
    volatile uint32_t rsvd664;
    volatile uint32_t rsvd665;
    volatile uint32_t rsvd666;
    volatile uint32_t rsvd667;
    volatile uint32_t rsvd668;
    volatile uint32_t rsvd669;
    volatile uint32_t rsvd670;
    volatile uint32_t rsvd671;
    volatile uint32_t rsvd672;
    volatile uint32_t rsvd673;
    volatile uint32_t rsvd674;
    volatile uint32_t rsvd675;
    volatile uint32_t rsvd676;
    volatile uint32_t rsvd677;
    volatile uint32_t rsvd678;
    volatile uint32_t rsvd679;
    volatile uint32_t rsvd680;
    volatile uint32_t rsvd681;
    volatile uint32_t rsvd682;
    volatile uint32_t rsvd683;
    volatile uint32_t rsvd684;
    volatile uint32_t rsvd685;
    volatile uint32_t rsvd686;
    volatile uint32_t rsvd687;
    volatile uint32_t rsvd688;
    volatile uint32_t rsvd689;
    volatile uint32_t rsvd690;
    volatile uint32_t rsvd691;
    volatile uint32_t rsvd692;
    volatile uint32_t rsvd693;
    volatile uint32_t rsvd694;
    volatile uint32_t rsvd695;
    volatile uint32_t rsvd696;
    volatile uint32_t rsvd697;
    volatile uint32_t rsvd698;
    volatile uint32_t rsvd699;
    volatile uint32_t rsvd700;
    volatile uint32_t rsvd701;
    volatile uint32_t rsvd702;
    volatile uint32_t rsvd703;
    volatile uint32_t rsvd704;
    volatile uint32_t rsvd705;
    volatile uint32_t rsvd706;
    volatile uint32_t rsvd707;
    volatile uint32_t rsvd708;
    volatile uint32_t rsvd709;
    volatile uint32_t rsvd710;
    volatile uint32_t rsvd711;
    volatile uint32_t rsvd712;
    volatile uint32_t rsvd713;
    volatile uint32_t rsvd714;
    volatile uint32_t rsvd715;
    volatile uint32_t rsvd716;
    volatile uint32_t rsvd717;
    volatile uint32_t rsvd718;
    volatile uint32_t rsvd719;
    volatile uint32_t rsvd720;
    volatile uint32_t rsvd721;
    volatile uint32_t rsvd722;
    volatile uint32_t rsvd723;
    volatile uint32_t rsvd724;
    volatile uint32_t rsvd725;
    volatile uint32_t rsvd726;
    volatile uint32_t rsvd727;
    volatile uint32_t rsvd728;
    volatile uint32_t rsvd729;
    volatile uint32_t rsvd730;
    volatile uint32_t rsvd731;
    volatile uint32_t rsvd732;
    volatile uint32_t rsvd733;
    volatile uint32_t rsvd734;
    volatile uint32_t rsvd735;
    volatile uint32_t rsvd736;
    volatile uint32_t rsvd737;
    volatile uint32_t rsvd738;
    volatile uint32_t rsvd739;
    volatile uint32_t rsvd740;
    volatile uint32_t rsvd741;
    volatile uint32_t rsvd742;
    volatile uint32_t rsvd743;
    volatile uint32_t rsvd744;
    volatile uint32_t rsvd745;
    volatile uint32_t rsvd746;
    volatile uint32_t rsvd747;
    volatile uint32_t rsvd748;
    volatile uint32_t rsvd749;
    volatile uint32_t rsvd750;
    volatile uint32_t rsvd751;
    volatile uint32_t rsvd752;
    volatile uint32_t rsvd753;
    volatile uint32_t rsvd754;
    volatile uint32_t rsvd755;
    volatile uint32_t rsvd756;
    volatile uint32_t rsvd757;
    volatile uint32_t rsvd758;
    volatile uint32_t rsvd759;
    volatile uint32_t rsvd760;
    volatile uint32_t rsvd761;
    volatile uint32_t rsvd762;
    volatile uint32_t rsvd763;
    volatile uint32_t rsvd764;
    volatile uint32_t rsvd765;
    volatile uint32_t rsvd766;
    volatile uint32_t rsvd767;
    volatile uint32_t rsvd768;
    volatile uint32_t rsvd769;
    volatile uint32_t rsvd770;
    volatile uint32_t rsvd771;
    volatile uint32_t rsvd772;
    volatile uint32_t rsvd773;
    volatile uint32_t rsvd774;
    volatile uint32_t rsvd775;
    volatile uint32_t rsvd776;
    volatile uint32_t rsvd777;
    volatile uint32_t rsvd778;
    volatile uint32_t rsvd779;
    volatile uint32_t rsvd780;
    volatile uint32_t rsvd781;
    volatile uint32_t rsvd782;
    volatile uint32_t rsvd783;
    volatile uint32_t rsvd784;
    volatile uint32_t rsvd785;
    volatile uint32_t rsvd786;
    volatile uint32_t rsvd787;
    volatile uint32_t rsvd788;
    volatile uint32_t rsvd789;
    volatile uint32_t rsvd790;
    volatile uint32_t rsvd791;
    volatile uint32_t rsvd792;
    volatile uint32_t rsvd793;
    volatile uint32_t rsvd794;
    volatile uint32_t rsvd795;
    volatile uint32_t rsvd796;
    volatile uint32_t rsvd797;
    volatile uint32_t rsvd798;
    volatile uint32_t rsvd799;
    volatile uint32_t rsvd800;
    volatile uint32_t rsvd801;
    volatile uint32_t rsvd802;
    volatile uint32_t rsvd803;
    volatile uint32_t rsvd804;
    volatile uint32_t rsvd805;
    volatile uint32_t rsvd806;
    volatile uint32_t rsvd807;
    volatile uint32_t rsvd808;
    volatile uint32_t rsvd809;
    volatile uint32_t rsvd810;
    volatile uint32_t rsvd811;
    volatile uint32_t rsvd812;
    volatile uint32_t rsvd813;
    volatile uint32_t rsvd814;
    volatile uint32_t rsvd815;
    volatile uint32_t rsvd816;
    volatile uint32_t rsvd817;
    volatile uint32_t rsvd818;
    volatile uint32_t rsvd819;
    volatile uint32_t rsvd820;
    volatile uint32_t rsvd821;
    volatile uint32_t rsvd822;
    volatile uint32_t rsvd823;
    volatile uint32_t rsvd824;
    volatile uint32_t rsvd825;
    volatile uint32_t rsvd826;
    volatile uint32_t rsvd827;
    volatile uint32_t rsvd828;
    volatile uint32_t rsvd829;
    volatile uint32_t rsvd830;
    volatile uint32_t rsvd831;
    volatile uint32_t rsvd832;
    volatile uint32_t rsvd833;
    volatile uint32_t rsvd834;
    volatile uint32_t rsvd835;
    volatile uint32_t rsvd836;
    volatile uint32_t rsvd837;
    volatile uint32_t rsvd838;
    volatile uint32_t rsvd839;
    volatile uint32_t rsvd840;
    volatile uint32_t rsvd841;
    volatile uint32_t rsvd842;
    volatile uint32_t rsvd843;
    volatile uint32_t rsvd844;
    volatile uint32_t rsvd845;
    volatile uint32_t rsvd846;
    volatile uint32_t rsvd847;
    volatile uint32_t rsvd848;
    volatile uint32_t rsvd849;
    volatile uint32_t rsvd850;
    volatile uint32_t rsvd851;
    volatile uint32_t rsvd852;
    volatile uint32_t rsvd853;
    volatile uint32_t rsvd854;
    volatile uint32_t rsvd855;
    volatile uint32_t rsvd856;
    volatile uint32_t rsvd857;
    volatile uint32_t rsvd858;
    volatile uint32_t rsvd859;
    volatile uint32_t rsvd860;
    volatile uint32_t rsvd861;
    volatile uint32_t rsvd862;
    volatile uint32_t rsvd863;
    volatile uint32_t rsvd864;
    volatile uint32_t rsvd865;
    volatile uint32_t rsvd866;
    volatile uint32_t rsvd867;
    volatile uint32_t rsvd868;
    volatile uint32_t rsvd869;
    volatile uint32_t rsvd870;
    volatile uint32_t rsvd871;
    volatile uint32_t rsvd872;
    volatile uint32_t rsvd873;
    volatile uint32_t rsvd874;
    volatile uint32_t rsvd875;
    volatile uint32_t rsvd876;
    volatile uint32_t rsvd877;
    volatile uint32_t rsvd878;
    volatile uint32_t rsvd879;
    volatile uint32_t rsvd880;
    volatile uint32_t rsvd881;
    volatile uint32_t rsvd882;
    volatile uint32_t rsvd883;
    volatile uint32_t rsvd884;
    volatile uint32_t rsvd885;
    volatile uint32_t rsvd886;
    volatile uint32_t rsvd887;
    volatile uint32_t rsvd888;
    volatile uint32_t rsvd889;
    volatile uint32_t rsvd890;
    volatile uint32_t rsvd891;
    volatile uint32_t rsvd892;
    volatile uint32_t rsvd893;
    volatile uint32_t rsvd894;
    volatile uint32_t rsvd895;
    volatile uint32_t rsvd896;
    volatile uint32_t rsvd897;
    volatile uint32_t rsvd898;
    volatile uint32_t rsvd899;
    volatile uint32_t rsvd900;
    volatile uint32_t rsvd901;
    volatile uint32_t rsvd902;
    volatile uint32_t rsvd903;
    volatile uint32_t rsvd904;
    volatile uint32_t rsvd905;
    volatile uint32_t rsvd906;
    volatile uint32_t rsvd907;
    volatile uint32_t rsvd908;
    volatile uint32_t rsvd909;
    volatile uint32_t rsvd910;
    volatile uint32_t rsvd911;
    volatile uint32_t rsvd912;
    volatile uint32_t rsvd913;
    volatile uint32_t rsvd914;
    volatile uint32_t rsvd915;
    volatile uint32_t rsvd916;
    volatile uint32_t rsvd917;
    volatile uint32_t rsvd918;
    volatile uint32_t rsvd919;
    volatile uint32_t rsvd920;
    volatile uint32_t rsvd921;
    volatile uint32_t rsvd922;
    volatile uint32_t rsvd923;
    volatile uint32_t rsvd924;
    volatile uint32_t rsvd925;
    volatile uint32_t rsvd926;
    volatile uint32_t rsvd927;
    volatile uint32_t rsvd928;
    volatile uint32_t rsvd929;
    volatile uint32_t rsvd930;
    volatile uint32_t rsvd931;
    volatile uint32_t rsvd932;
    volatile uint32_t rsvd933;
    volatile uint32_t rsvd934;
    volatile uint32_t rsvd935;
    volatile uint32_t rsvd936;
    volatile uint32_t rsvd937;
    volatile uint32_t rsvd938;
    volatile uint32_t rsvd939;
    volatile uint32_t rsvd940;
    volatile uint32_t rsvd941;
    volatile uint32_t rsvd942;
    volatile uint32_t rsvd943;
    volatile uint32_t rsvd944;
    volatile uint32_t rsvd945;
    volatile uint32_t rsvd946;
    volatile uint32_t rsvd947;
    volatile uint32_t rsvd948;
    volatile uint32_t rsvd949;
    volatile uint32_t rsvd950;
    volatile uint32_t rsvd951;
    volatile uint32_t rsvd952;
    volatile uint32_t rsvd953;
    volatile uint32_t rsvd954;
    volatile uint32_t rsvd955;
    volatile uint32_t rsvd956;
    volatile uint32_t rsvd957;
    volatile uint32_t rsvd958;
    volatile uint32_t rsvd959;
    volatile uint32_t rsvd960;
    volatile uint32_t rsvd961;
    volatile uint32_t rsvd962;
    volatile uint32_t rsvd963;
    volatile uint32_t rsvd964;
    volatile uint32_t rsvd965;
    volatile uint32_t rsvd966;
    volatile uint32_t rsvd967;
    volatile uint32_t rsvd968;
    volatile uint32_t rsvd969;
    volatile uint32_t rsvd970;
    volatile uint32_t rsvd971;
    volatile uint32_t rsvd972;
    volatile uint32_t rsvd973;
    volatile uint32_t rsvd974;
    volatile uint32_t rsvd975;
    volatile uint32_t rsvd976;
    volatile uint32_t rsvd977;
    volatile uint32_t rsvd978;
    volatile uint32_t rsvd979;
    volatile uint32_t rsvd980;
    volatile uint32_t rsvd981;
    volatile uint32_t rsvd982;
    volatile uint32_t rsvd983;
    volatile uint32_t rsvd984;
    volatile uint32_t rsvd985;
    volatile uint32_t rsvd986;
    volatile uint32_t rsvd987;
    volatile uint32_t rsvd988;
    volatile uint32_t rsvd989;
    volatile uint32_t rsvd990;
    volatile uint32_t rsvd991;
    volatile uint32_t rsvd992;
    volatile uint32_t rsvd993;
    volatile uint32_t rsvd994;
    volatile uint32_t rsvd995;
    volatile uint32_t rsvd996;
    volatile uint32_t rsvd997;
    volatile uint32_t rsvd998;
    volatile uint32_t rsvd999;
    volatile uint32_t rsvd1000;
    volatile uint32_t rsvd1001;
    volatile uint32_t rsvd1002;
    volatile uint32_t rsvd1003;
    volatile uint32_t rsvd1004;
    volatile uint32_t rsvd1005;
    volatile uint32_t rsvd1006;
    volatile uint32_t rsvd1007;
    volatile uint32_t rsvd1008;
    volatile uint32_t rsvd1009;
    volatile uint32_t rsvd1010;
    volatile uint32_t rsvd1011;
    volatile uint32_t rsvd1012;
    volatile uint32_t rsvd1013;
    volatile uint32_t rsvd1014;
    volatile uint32_t rsvd1015;
    volatile uint32_t rsvd1016;
    volatile uint32_t rsvd1017;
    volatile uint32_t rsvd1018;
    volatile uint32_t rsvd1019;
    volatile uint32_t rsvd1020;
    volatile uint32_t rsvd1021;
    volatile uint32_t rsvd1022;
    volatile uint32_t rsvd1023;
    volatile uint32_t rsvd1024;
    volatile uint32_t rsvd1025;
    volatile uint32_t rsvd1026;
    volatile uint32_t rsvd1027;
    volatile uint32_t rsvd1028;
    volatile uint32_t rsvd1029;
    volatile uint32_t rsvd1030;
    volatile uint32_t rsvd1031;
    volatile uint32_t rsvd1032;
    volatile uint32_t rsvd1033;
    volatile uint32_t rsvd1034;
    volatile uint32_t rsvd1035;
    volatile uint32_t rsvd1036;
    volatile uint32_t rsvd1037;
    volatile uint32_t rsvd1038;
    volatile uint32_t rsvd1039;
    volatile uint32_t rsvd1040;
    volatile uint32_t rsvd1041;
    volatile uint32_t rsvd1042;
    volatile uint32_t rsvd1043;
    volatile uint32_t rsvd1044;
    volatile uint32_t rsvd1045;
    volatile uint32_t rsvd1046;
    volatile uint32_t rsvd1047;
    volatile uint32_t rsvd1048;
    volatile uint32_t rsvd1049;
    volatile uint32_t rsvd1050;
    volatile uint32_t rsvd1051;
    volatile uint32_t rsvd1052;
    volatile uint32_t rsvd1053;
    volatile uint32_t rsvd1054;
    volatile uint32_t rsvd1055;
    volatile uint32_t rsvd1056;
    volatile uint32_t rsvd1057;
    volatile uint32_t rsvd1058;
    volatile uint32_t rsvd1059;
    volatile uint32_t rsvd1060;
    volatile uint32_t rsvd1061;
    volatile uint32_t rsvd1062;
    volatile uint32_t rsvd1063;
    volatile uint32_t rsvd1064;
    volatile uint32_t rsvd1065;
    volatile uint32_t rsvd1066;
    volatile uint32_t rsvd1067;
    volatile uint32_t rsvd1068;
    volatile uint32_t rsvd1069;
    volatile uint32_t rsvd1070;
    volatile uint32_t rsvd1071;
    volatile uint32_t rsvd1072;
    volatile uint32_t rsvd1073;
    volatile uint32_t rsvd1074;
    volatile uint32_t rsvd1075;
    volatile uint32_t rsvd1076;
    volatile uint32_t rsvd1077;
    volatile uint32_t rsvd1078;
    volatile uint32_t rsvd1079;
    volatile uint32_t rsvd1080;
    volatile uint32_t rsvd1081;
    volatile uint32_t rsvd1082;
    volatile uint32_t rsvd1083;
    volatile uint32_t rsvd1084;
    volatile uint32_t rsvd1085;
    volatile uint32_t rsvd1086;
    volatile uint32_t rsvd1087;
    volatile uint32_t rsvd1088;
    volatile uint32_t rsvd1089;
    volatile uint32_t rsvd1090;
    volatile uint32_t rsvd1091;
    volatile uint32_t rsvd1092;
    volatile uint32_t rsvd1093;
    volatile uint32_t rsvd1094;
    volatile uint32_t rsvd1095;
    volatile uint32_t rsvd1096;
    volatile uint32_t rsvd1097;
    volatile uint32_t rsvd1098;
    volatile uint32_t rsvd1099;
    union
    {
        struct
        {
            volatile uint32_t padding_reg : 16;
            volatile uint32_t padding_rsvd : 16;
        };
        volatile uint32_t padding;
    };
    union
    {
        struct
        {
            volatile uint32_t itcm_used : 4;
            volatile uint32_t itcm_rsvd : 27;
            volatile uint32_t itcm_vld : 1;
        };
        volatile uint32_t itcm;
    };
    union
    {
        struct
        {
            volatile uint32_t dtcm_used : 4;
            volatile uint32_t dtcm_rsvd : 27;
            volatile uint32_t dtcm_vld : 1;
        };
        volatile uint32_t dtcm;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_clk_force_on_used : 32;
        };
        volatile uint32_t l2_clk_force_on;
    };
    union
    {
        struct
        {
            volatile uint32_t buf0_pipo_mode : 2;
            volatile uint32_t buf00_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf00_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf1_pipo_mode : 2;
            volatile uint32_t buf01_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf01_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf2_pipo_mode : 2;
            volatile uint32_t buf02_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf02_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf3_pipo_mode : 2;
            volatile uint32_t buf03_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf03_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf4_pipo_mode : 2;
            volatile uint32_t buf04_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf04_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf5_pipo_mode : 2;
            volatile uint32_t buf05_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf05_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf6_pipo_mode : 2;
            volatile uint32_t buf06_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf06_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf7_pipo_mode : 2;
            volatile uint32_t buf07_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf07_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t buf16_pipo_mode_used : 2;
            volatile uint32_t buf16_pipo_mode_rsvd_2 : 30;
        };
        volatile uint32_t buf16_pipo_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t slot_line_rst_used : 32;
        };
        volatile uint32_t slot_line_rst;
    };
    union
    {
        struct
        {
            volatile uint32_t slot_line_lock_used : 32;
        };
        volatile uint32_t slot_line_lock;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_thread_switch_used : 2;
            volatile uint32_t dma_thread_switch_rsvd_2 : 30;
        };
        volatile uint32_t dma_thread_switch;
    };
    union
    {
        struct
        {
            volatile uint32_t buf00_vp_rd_fake_en_used : 1;
            volatile uint32_t buf00_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf00_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf01_vp_rd_fake_en_used : 1;
            volatile uint32_t buf01_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf01_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf02_vp_rd_fake_en_used : 1;
            volatile uint32_t buf02_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf02_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf03_vp_rd_fake_en_used : 1;
            volatile uint32_t buf03_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf03_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf04_vp_rd_fake_en_used : 1;
            volatile uint32_t buf04_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf04_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf05_vp_rd_fake_en_used : 1;
            volatile uint32_t buf05_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf05_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf06_vp_rd_fake_en_used : 1;
            volatile uint32_t buf06_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf06_vp_rd_fake_en;
    };
    union
    {
        struct
        {
            volatile uint32_t buf07_vp_rd_fake_en_used : 1;
            volatile uint32_t buf07_vp_rd_fake_en_rsvd_2 : 31;
        };
        volatile uint32_t buf07_vp_rd_fake_en;
    };
    volatile uint32_t rsvd1100;
    volatile uint32_t rsvd1101;
    volatile uint32_t rsvd1102;
    volatile uint32_t rsvd1103;
    volatile uint32_t rsvd1104;
    volatile uint32_t rsvd1105;
    volatile uint32_t rsvd1106;
    volatile uint32_t rsvd1107;
    volatile uint32_t rsvd1108;
    volatile uint32_t rsvd1109;
    volatile uint32_t rsvd1110;
    volatile uint32_t rsvd1111;
    volatile uint32_t rsvd1112;
    volatile uint32_t rsvd1113;
    volatile uint32_t rsvd1114;
    volatile uint32_t rsvd1115;
    volatile uint32_t rsvd1116;
    volatile uint32_t rsvd1117;
    volatile uint32_t rsvd1118;
    volatile uint32_t rsvd1119;
    volatile uint32_t rsvd1120;
    volatile uint32_t rsvd1121;
    volatile uint32_t rsvd1122;
    volatile uint32_t rsvd1123;
    volatile uint32_t rsvd1124;
    volatile uint32_t rsvd1125;
    volatile uint32_t rsvd1126;
    volatile uint32_t rsvd1127;
    volatile uint32_t rsvd1128;
    volatile uint32_t rsvd1129;
    volatile uint32_t rsvd1130;
    volatile uint32_t rsvd1131;
    volatile uint32_t rsvd1132;
    volatile uint32_t rsvd1133;
    volatile uint32_t rsvd1134;
    volatile uint32_t rsvd1135;
    volatile uint32_t rsvd1136;
    volatile uint32_t rsvd1137;
    volatile uint32_t rsvd1138;
    volatile uint32_t rsvd1139;
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts0_used : 32;
        };
        volatile uint32_t l2_int_sts0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts1_used : 32;
        };
        volatile uint32_t l2_int_sts1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts2_used : 32;
        };
        volatile uint32_t l2_int_sts2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts3_used : 32;
        };
        volatile uint32_t l2_int_sts3;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts4_used : 32;
        };
        volatile uint32_t l2_int_sts4;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts5_used : 32;
        };
        volatile uint32_t l2_int_sts5;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts6_used : 32;
        };
        volatile uint32_t l2_int_sts6;
    };
    union
    {
        struct
        {
            volatile uint32_t l1_int_sts_used : 32;
        };
        volatile uint32_t l1_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_sts_used : 32;
        };
        volatile uint32_t conv_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask0_used : 32;
        };
        volatile uint32_t l2_int_mask0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask1_used : 32;
        };
        volatile uint32_t l2_int_mask1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask2_used : 32;
        };
        volatile uint32_t l2_int_mask2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask3_used : 32;
        };
        volatile uint32_t l2_int_mask3;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask4_used : 32;
        };
        volatile uint32_t l2_int_mask4;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask5_used : 32;
        };
        volatile uint32_t l2_int_mask5;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask6_used : 32;
        };
        volatile uint32_t l2_int_mask6;
    };
    union
    {
        struct
        {
            volatile uint32_t l1_int_mask_used : 32;
        };
        volatile uint32_t l1_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_mask_used : 32;
        };
        volatile uint32_t conv_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr0_used : 32;
        };
        volatile uint32_t l2_int_clr0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr1_used : 32;
        };
        volatile uint32_t l2_int_clr1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr2_used : 32;
        };
        volatile uint32_t l2_int_clr2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr3_used : 32;
        };
        volatile uint32_t l2_int_clr3;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr4_used : 32;
        };
        volatile uint32_t l2_int_clr4;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr5_used : 32;
        };
        volatile uint32_t l2_int_clr5;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr6_used : 32;
        };
        volatile uint32_t l2_int_clr6;
    };
    union
    {
        struct
        {
            volatile uint32_t l1_int_clr_used : 32;
        };
        volatile uint32_t l1_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_clr_used : 32;
        };
        volatile uint32_t conv_int_clr;
    };
};

typedef struct _reg_ipu_l2mem_ctrl0_ reg_ipu_l2mem_ctrl;

#endif
