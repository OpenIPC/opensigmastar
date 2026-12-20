#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_DISP_PQ_BIN_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_DISP_PQ_BIN_H_

#include "drv_scl_pq_define.h"

#define PQ_BIN_MAX_IP 256
#define PQ_BIN_MAX_PNL 30

#define PQ_BIN_IP_ALL 0xFFFF
#define PQ_BIN_IP_NULL 0xFFFF
#define PQ_BIN_IP_COMM 0xFFFE
#define PQ_BIN_ADDR_NULL 0xFFFFFFFF

#define PQ_BIN_BANK_SIZE 1
#define PQ_BIN_ADDR_SIZE 1
#define PQ_BIN_MASK_SIZE 1

#define PQ_BIN_HEADER_LEN 16
#define PQ_BIN_VERSION_LEN 16
#define PQ_BIN_DUMMY 7

#define PQ_BIN_HEADER_LEN_1 17
#define PQ_BIN_VERSION_LEN_1 17
#define PQ_BIN_DUMMY_1 9

#define PQ_TEXT_BIN_HEADER_LEN 16
#define PQ_TEXT_BIN_VERSION_LEN 16
#define PQ_TEXT_BIN_DUMMY 8

#define PQ_BIN_GRULE_INFO_SIZE 14
#define PQ_BIN_GRULE_LEVEL_INFO_SIZE 6
#define PQ_BIN_XRULE_INFO_SIZE 12
#define PQ_BIN_SKIPRULE_INFO_SIZE 6
#define PQ_BIN_IP_COMM_INFO_SIZE 16
#define PQ_BIN_SOURCELUT_INFO_SIZE 8

#define PQ_BIN_GRULE_HEADER_LEN (16)
#define PQ_BIN_GRULE_RULE_NUM_LEN (2)
#define PQ_BIN_GRULE_PANEL_NUM_LEN (2)

#define PQ_BIN_GRULE_IP_NUM_OFFSET (0)
#define PQ_BIN_GRULE_SOURCE_NUM_OFFSET (PQ_BIN_GRULE_IP_NUM_OFFSET+2)
#define PQ_BIN_GRULE_GROUP_NUM_OFFSET (PQ_BIN_GRULE_SOURCE_NUM_OFFSET+2)
#define PQ_BIN_GRULE_IPOFFSET_OFFSET (PQ_BIN_GRULE_GROUP_NUM_OFFSET+2)
#define PQ_BIN_GRULE_RULEOFFSET_OFFSET (PQ_BIN_GRULE_IPOFFSET_OFFSET+4)

#define PQ_BIN_GRULE_LEVEL_LVL_NUM_OFFSET (0)
#define PQ_BIN_GRULE_LEVEL_OFFSET_OFFSET (PQ_BIN_GRULE_LEVEL_LVL_NUM_OFFSET+2)

#define PQ_BIN_XRULE_HEADER_LEN (16)
#define PQ_BIN_XRULE_RULE_NUM_LEN (2)

#define PQ_BIN_XRULE_IP_NUM_OFFSET (0)
#define PQ_BIN_XRULE_GROUP_NUM_OFFSET (PQ_BIN_XRULE_IP_NUM_OFFSET+2)
#define PQ_BIN_XRULE_IPOFFSET_OFFSET (PQ_BIN_XRULE_GROUP_NUM_OFFSET+2)
#define PQ_BIN_XRULE_GROUPOFFSET_OFFSET (PQ_BIN_XRULE_IPOFFSET_OFFSET+4)

#define PQ_BIN_SKIPRULE_HEADER_LEN (16)
#define PQ_BIN_SKIPRULE_IP_NUM_OFFSET (0)
#define PQ_BIN_SKIPRULE_OFFSET_OFFSET (PQ_BIN_SKIPRULE_IP_NUM_OFFSET+2)

#define PQ_BIN_IP_COMM_HEADER_LEN (16)
#define PQ_BIN_IP_COMM_IP_NUM_LEN (2)
#define PQ_BIN_IP_COMM_TABLE_TYPE_OFFSET (0)
#define PQ_BIN_IP_COMM_COMM_REG_NUM_OFFSET (PQ_BIN_IP_COMM_TABLE_TYPE_OFFSET+2)
#define PQ_BIN_IP_COMM_IP_REG_NUM_OFFSET (PQ_BIN_IP_COMM_COMM_REG_NUM_OFFSET+2)
#define PQ_BIN_IP_COMM_IP_GROUP_NUM_OFFSET (PQ_BIN_IP_COMM_IP_REG_NUM_OFFSET+2)
#define PQ_BIN_IP_COMM_COMMOFFSET_OFFSET (PQ_BIN_IP_COMM_IP_GROUP_NUM_OFFSET+2)
#define PQ_BIN_IP_COMM_IPOFFSET_OFFSET (PQ_BIN_IP_COMM_COMMOFFSET_OFFSET+4)

#define PQ_BIN_SOURCELUT_HEADER_LEN (16)
#define PQ_BIN_SOURCELUT_PANEL_NUM_LEN (2)

#define PQ_BIN_SOURCELUT_SOURCE_NUM_OFFSET (0)
#define PQ_BIN_SOURCELUT_IP_NUM_OFFSET (PQ_BIN_SOURCELUT_SOURCE_NUM_OFFSET+2)
#define PQ_BIN_SOURCELUT_OFFSET_OFFSET (PQ_BIN_SOURCELUT_IP_NUM_OFFSET+2)

#define PQ_BIN_SOURCELUT_DATA_LEN 2
#define PQ_BIN_IP_COMM_DATA_LEN 1

#define PQ_TEXT_BIN_SRCTYPE_INFO_SIZE 6
#define PQ_TEXT_BIN_IPNAME_INFO_SIZE 6
#define PQ_TEXT_BIN_GROUPNAME_INFO_SIZE 6

#define PQ_TEXT_BIN_SRCTYPE_HEADER_LEN (16)
#define PQ_TEXT_BIN_SRCTYPE_SRCNUM_LEN (2)
#define PQ_TEXT_BIN_SRCTYPE_SRC_NUM_OFFSET (0)
#define PQ_TEXT_BIN_SRCTYPE_OFFSET_OFFSET (PQ_TEXT_BIN_SRCTYPE_SRC_NUM_OFFSET+2)

#define PQ_TEXT_BIN_IPNAME_HEADER_LEN (16)
#define PQ_TEXT_BIN_IPNAME_IPNUM_LEN (2)
#define PQ_TEXT_BIN_IPNAME_IPNUM_OFFSET (0)
#define PQ_TEXT_BIN_IPNAME_OFFSET_OFFSET (PQ_TEXT_BIN_IPNAME_IPNUM_OFFSET+2)

#define PQ_TEXT_BIN_GROUPNAME_HEADER_LEN (16)
#define PQ_TEXT_BIN_GROUPNAME_IPNUM_LEN (2)
#define PQ_TEXT_BIN_GROUPNAME_IPGROUP_GROUPNUM_OFFSET (0)
#define PQ_TEXT_BIN_GROUPNAME_IPGROUP_OFFSET_OFFSET (PQ_TEXT_BIN_GROUPNAME_IPGROUP_GROUPNUM_OFFSET+2)

#define PQ_TEXT_BIN_GROUPNAME_GROUPOFFSET_LEN (4)
#define PQ_TEXT_BIN_GROUPNAME_GROUPLENGTH_LEN (2)
#define PQ_TEXT_BIN_GROUPNAME_GROUPOFFSET_OFFSET (0)

typedef enum
{
    PQ_BIN_DISPLAY_ONE = 0,
    PQ_BIN_DISPLAY_PIP = 1,
    PQ_BIN_DISPLAY_POP = 2,
    PQ_BIN_DISPLAY_NUM = 3,
} PQ_BIN_DISPLAY_TYPE;

typedef struct
{
    short unsigned int u16SourceNum;
    short unsigned int u16IPNum;
    long unsigned int u32Offset;
} MS_PQBin_SourceLUT_Info;

typedef struct
{
    unsigned char u8BinID;
    long unsigned int u32BinStartAddress;
    char u8Header[17];
    char u8Version[17];
    long unsigned int u32StartOffset;
    long unsigned int u32EndOffset;
    unsigned char u8Dummy[9];
    unsigned char u8PQID;
    char u8GRuleHader[17];
    short unsigned int u16GRule_RuleNum;
    short unsigned int u16GRule_PnlNum;
    long unsigned int u32GRule_Offset;
    long unsigned int u32GRule_Pitch;
    long unsigned int u32GRule_Lvl_Offset;
    long unsigned int u32GRule_Lvl_Pitch;
    char u8XRuleHader[17];
    short unsigned int u16XRuleNum;
    long unsigned int u32XRule_Offset;
    long unsigned int u32XRUle_Pitch;
    char u8SkipRuleHader[17];
    short unsigned int u16SkipRule_IPNum;
    long unsigned int u32SkipRule_Offset;
    char u8IP_Comm_Header[17];
    short unsigned int u16IP_Comm_Num;
    long unsigned int u32IP_Comm_Offset;
    long unsigned int u32IP_Comm_Pitch;
    unsigned char u8SourceLUT_Header[17];
    short unsigned int u16SourceLUT_PnlNum;
    long unsigned int u32SourceLUT_Offset;
    long unsigned int u32SourceLUT_Pitch;
} MS_PQBin_Header_Info;

typedef struct
{
    unsigned char u8BinID;
    long unsigned int u32BinStartAddress;
    char u8Header[16];
    char u8Version[16];
    long unsigned int u32StartOffset;
    long unsigned int u32EndOffset;
    unsigned char u8Dummy[16];
    char u8SrcTypeHeader[16];
    short unsigned int u16SrcNum;
    long unsigned int u32SrcType_Offset;
    long unsigned int u32SrcType_Pitch;
    char u8IPNameHeader[16];
    short unsigned int u16IPNum;
    long unsigned int u32IPName_Offset;
    long unsigned int u32IPName_Pitch;
    char u8GroupNameHeader[16];
    short unsigned int u16GroupIPNum;
    long unsigned int u32IP_Group_Offset;
    long unsigned int u32IP_Group_pitch;
} MS_PQTextBin_Header_Info;

typedef struct
{
    long unsigned int u32TabOffset;
    short unsigned int u16RegNum;
    short unsigned int u16TableType;
    short unsigned int u16GroupNum;
    short unsigned int u16GroupIdx;
    PQ_WIN ePQWin;
} MS_PQBin_IP_Table_Info;

#endif
