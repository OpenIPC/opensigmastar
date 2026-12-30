#include "cam_os_wrapper.h"
#include "drv_ms_rwcfg.h"
#include "iq_utility.h"

MS_S32 MinMaxNormalizationS32(MS_S32 inValue, MS_S32 inXMin, MS_S32 inXMax, MS_S32 outYMin, MS_S32 outYMax);

MS_U64 MinMaxNormalizationU64(MS_U64 inValue, MS_U64 inXMin, MS_U64 inXMax, MS_U64 outYMin, MS_U64 outYMax)
{
    MS_U64 nRemainder = 0;

    return CamOsMathDivU64((inValue - inXMin) * (outYMax - outYMin), inXMax - inXMin, &nRemainder) + outYMin;
}

/* Number of the highest set bit at or below bit mbit */
MS_U32 Leading_Detect(MS_U32 input, MS_U8 mbit)
{
    MS_U32 index = mbit;

    if (input == 0)
        return 0;

    while (!(input & (1u << mbit)))
    {
        input <<= 1;
        index--;
    }
    return index;
}

void FindCurveMinMax(MS_S16 *Input, MS_S16 *IndexMin, MS_S16 *IndexMax)
{
    MS_S32 slope[32];
    MS_S32 sum = 0;
    MS_S32 count = 0;
    MS_S32 average;
    MS_S32 diff;
    MS_S32 i;

    memset(slope, 0, sizeof(slope));

    for (i = 1; i < 32; i++)
    {
        slope[i] = Input[i] - Input[i - 1];
        if (slope[i] > 0)
        {
            sum += slope[i];
            count++;
        }
    }

    count = (count > 32) ? 32 : count;
    count = (count < 1) ? 1 : count;
    average = (sum + (count >> 1)) / count;

    for (i = 31; i > 1; i--)
    {
        diff = (slope[i - 1] < slope[i]) ? slope[i] - slope[i - 1] : slope[i - 1] - slope[i];
        if (diff > 3 && slope[i] > average)
        {
            *IndexMin = i;
            *IndexMax = 31;
            break;
        }
    }

    if (*IndexMin == -1)
        *IndexMin = 0;
    if (*IndexMax == -1)
        *IndexMax = 31;
}

void WDRCurve16To12(MS_S32 *Input, MS_S16 *f_curve_y, MS_U8 *f_curve_x_node)
{
    MS_U8 fc_in_x_node[32] = {11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
                              11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11};
    MS_S32 *in_x = CamOsMemCalloc(33, sizeof(MS_S32));
    MS_S32 *curve_x = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 *in_y = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 slope;
    MS_S32 base;
    MS_S32 index;
    MS_S32 i;
    MS_S32 j;

    in_x[0] = 0;
    for (i = 1; i < 33; i++)
        in_x[i] = in_x[i - 1] + (1 << fc_in_x_node[i - 1]);

    curve_x[0] = 0;
    for (i = 1; i < 32; i++)
        curve_x[i] = curve_x[i - 1] + (1 << f_curve_x_node[i - 1]);

    index = 1;
    for (i = 0; i < 32; i++)
    {
        for (j = index; j < 32; j++)
        {
            if (curve_x[j] > 0xFFFF || curve_x[j] >= in_x[i])
            {
                index = j;
                break;
            }
        }
        in_y[i] = MinMaxNormalizationS32(in_x[i], curve_x[index - 1], curve_x[index], f_curve_y[index - 1], f_curve_y[index]);
    }

    for (i = 0; i < 33; i++)
    {
        index = (i == 0) ? Input[0] : (Input[i] >> fc_in_x_node[i - 1]);

        if (index < 0)
        {
            base = in_y[0];
            slope = in_y[1] - in_y[0];
        }
        else if (index >= 31)
        {
            base = in_y[31];
            slope = in_y[31] - in_y[30];
        }
        else
        {
            base = in_y[index];
            slope = in_y[index + 1] - in_y[index];
        }

        if (i == 0)
            Input[i] = slope * (Input[i] - in_x[i]) + base;
        else
            Input[i] = ((slope * (Input[i] - in_x[i]) + (1 << (fc_in_x_node[i - 1] - 1))) >> fc_in_x_node[i - 1]) + base;
    }

    CamOsMemRelease(in_x);
    CamOsMemRelease(curve_x);
    CamOsMemRelease(in_y);
}

void WDRInverseDeGammaTo12(MS_S32 *Input, MS_U16 *LinearCurve)
{
    MS_S32 index = 1;
    MS_S32 range;
    MS_S32 half;
    MS_S32 i;
    MS_S32 j;

    for (i = 0; i < 33; i++)
    {
        for (j = index; j < 33; j++)
        {
            if (Input[i] <= LinearCurve[j])
            {
                index = j;
                break;
            }
        }

        range = LinearCurve[index] - LinearCurve[index - 1];
        half = range >> 1;
        range = (range < 1) ? 1 : range;

        if (i == 0)
            Input[i] = (Input[i] - LinearCurve[index - 1] + half) / range + (index - 1);
        else
            Input[i] = ((Input[i] - LinearCurve[index - 1]) * 128 + half) / range + (index - 1) * 128;
    }
}

void GenerateWDRCurve(MS_S32 *Input, MS_S32 *Output, MS_S16 *f_curve_y, MS_U8 *f_curve_node)
{
    MS_U8 fc_x_node[32] = {11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11,
                           11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11};
    MS_S32 *out = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 *fc_x = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 *in = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 *curve_x = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 *fc_y = CamOsMemCalloc(32, sizeof(MS_S32));
    MS_S32 range;
    MS_S32 half;
    MS_S32 index;
    MS_S32 i;
    MS_S32 j;

    fc_x[0] = 0;
    for (i = 1; i < 32; i++)
        fc_x[i] = fc_x[i - 1] + (1 << fc_x_node[i - 1]);

    curve_x[0] = 0;
    for (i = 1; i < 32; i++)
        curve_x[i] = curve_x[i - 1] + (1 << f_curve_node[i - 1]);

    for (i = 0; i < 32; i++)
        in[i] = (Input[i] + (1 << (fc_x_node[i] - 1))) >> fc_x_node[i];

    for (i = 0; i < 32; i++)
        out[i] = Output[i];

    index = 1;
    for (i = 1; i < 32; i++)
    {
        for (j = index; j < 32; j++)
        {
            if (in[j - 1] <= i && i <= in[j] && fc_y[i] == 0)
            {
                range = in[j] - in[j - 1];
                half = range >> 1;
                range = (range < 1) ? 1 : range;
                fc_y[i] = ((i - in[j - 1]) * (out[j] - out[j - 1]) + half) / range + out[j - 1];
                index = j;
                break;
            }
        }
    }

    index = 1;
    for (i = 0; i < 32; i++)
    {
        for (j = index; j < 32; j++)
        {
            if (curve_x[i] <= fc_x[j])
            {
                index = j;
                break;
            }
        }
        f_curve_y[i] = MinMaxNormalizationS32(curve_x[i], fc_x[index - 1], fc_x[index], fc_y[index - 1], fc_y[index]);
    }

    CamOsMemRelease(out);
    CamOsMemRelease(fc_x);
    CamOsMemRelease(in);
    CamOsMemRelease(curve_x);
    CamOsMemRelease(fc_y);
}
