#include "isp_cus3a_if_private.h"

int CUS3A_AeAvgDownSample(const ISP_AE_SAMPLE *pInBuf, ISP_AE_SAMPLE *pOutBuf, unsigned int nInBlkX,
                          unsigned int nInBlkY, unsigned int nOutBlkX, unsigned int nOutBlkY)
{
    u8 NumX_User = nOutBlkX;
    u8 NumY_User = nOutBlkY;
    u8 NumX_Max = nInBlkX;
    u8 NumY_Max = nInBlkY;
    const ISP_AE_SAMPLE *In_Buf = pInBuf;
    ISP_AE_SAMPLE *Out_Buf = pOutBuf;

    u8 i, j, m, n;
    u8 Start_X, End_X, Start_Y, End_Y;
    u16 Sum;

    if (nOutBlkX > nInBlkX || nOutBlkY > nInBlkY)
        return -1;

    NumX_User = (NumX_User < NumX_Max) ? NumX_User : NumX_Max;
    NumY_User = (NumY_User < NumY_Max) ? NumY_User : NumY_Max;

    for (i = 0; i < NumX_User; i++)
    {
        for (j = 0; j < NumY_User; j++)
        {
            Start_X = (NumX_Max * i) / NumX_User;
            End_X = (NumX_Max * (i + 1)) / NumX_User;
            Start_Y = (NumY_Max * j) / NumY_User;
            End_Y = (NumY_Max * (j + 1)) / NumY_User;

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].r;
                }
            }
            Out_Buf[i + j * NumX_User].r = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].g;
                }
            }
            Out_Buf[i + j * NumX_User].g = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].b;
                }
            }
            Out_Buf[i + j * NumX_User].b = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].y;
                }
            }
            Out_Buf[i + j * NumX_User].y = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));
        }
    }

    return 0;
}
