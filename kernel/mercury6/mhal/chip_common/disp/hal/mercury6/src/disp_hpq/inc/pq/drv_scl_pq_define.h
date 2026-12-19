#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_SCL_PQ_DEFINE_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_SCL_PQ_DEFINE_H_


extern long int _PQ_Mutex;

typedef enum
{
    PQ_CHECK_OFF = 0,
    PQ_CHECK_REG = 1,
    PQ_CHECK_SIZE = 2,
    PQ_CHECK_NUM = 3,
} PQ_CHECK_TYPE;

typedef struct
{
    unsigned char *pIPCommTable;
    unsigned char *pIPTable;
    unsigned char u8TabNums;
    unsigned char u8TabType;
} EN_IPTAB_INFO;

typedef enum
{
    PQ_MAIN_WINDOW = 0,
    PQ_DSPY_WINDOW = 1,
    PQ_MAX_WINDOW = 2,
} PQ_WIN;

typedef struct
{
    PQ_WIN eWin;
    unsigned char u8PQ_InputType_Num;
    unsigned char u8PQ_IP_Num;
    unsigned char *pQuality_Map_Aray;
    EN_IPTAB_INFO *pIPTAB_Info;
    unsigned char *pSkipRuleIP;
    unsigned char u8PQ_XRule_IP_Num[5];
    unsigned char *pXRule_IP_Index[5];
    unsigned char *pXRule_Array[5];
    unsigned char u8PQ_GRule_Num[1];
    unsigned char u8PQ_GRule_IPNum[1];
    unsigned char u8PQ_GRule_LevelNum[1];
    unsigned char *pGRule_IP_Index[1];
    unsigned char *pGRule_Array[1];
    unsigned char *pGRule_Level[1];
} PQTABLE_INFO;

typedef enum
{
    PQ_INPUT_SOURCE_VGA = 0,
    PQ_INPUT_SOURCE_TV = 1,
    PQ_INPUT_SOURCE_CVBS = 2,
    PQ_INPUT_SOURCE_SVIDEO = 3,
    PQ_INPUT_SOURCE_YPBPR = 4,
    PQ_INPUT_SOURCE_SCART = 5,
    PQ_INPUT_SOURCE_HDMI = 6,
    PQ_INPUT_SOURCE_DTV = 7,
    PQ_INPUT_SOURCE_DVI = 8,
    PQ_INPUT_SOURCE_STORAGE = 9,
    PQ_INPUT_SOURCE_KTV = 10,
    PQ_INPUT_SOURCE_JPEG = 11,
    PQ_INPUT_SOURCE_BT656 = 12,
    PQ_INPUT_SOURCE_ISP = 13,
    PQ_INPUT_SOURCE_DRAM = 14,
    PQ_INPUT_SOURCE_NUM = 15,
    PQ_INPUT_SOURCE_NONE = 15,
} PQ_INPUT_SOURCE_TYPE;

#endif
