#include "hal_rgn_geometry.h"
#include "cam_os_wrapper.h"

#define HAL_RGN_GEOMETRY_LUT_NUM 361
#define HAL_RGN_GEOMETRY_LUT_LAST (HAL_RGN_GEOMETRY_LUT_NUM - 1)
#define Q25_SHIFT 25
#define Q25_HALF (1 << (Q25_SHIFT - 1))
#define Q25_PI 105414360
#define Q25_HALF_PI 52707180
#define Q25_ONE_OVER_PI 10680707

#define GEOMETRY_MAX(a, b) ((a) > (b) ? (a) : (b))
#define GEOMETRY_MIN(a, b) ((a) < (b) ? (a) : (b))
#define GEOMETRY_TO_Q15(val) (((val) + (1 << 9)) >> 10)

typedef struct ALG_GE_AtanCtx_s
{
    MS_S32 *ps32Lut;
    MI_S64 s64Pi;
    MI_S64 s64HalfPi;
    MI_S64 s64One;
} ALG_GE_AtanCtx_t;

typedef struct ALG_GE_SineCtx_s
{
    MS_S32 *ps32Lut;
    MI_S64 s64Pi;
    MI_S64 s64OneOverPi;
    MI_S64 s64Deg90;
    MI_S64 s64Deg180;
    MI_S64 s64Deg270;
    MI_S64 s64Deg360;
} ALG_GE_SineCtx_t;

typedef struct ALG_GE_TriangleLut_s
{
    ALG_GE_AtanCtx_t *pstAtanCtx;
    ALG_GE_SineCtx_t *pstSineCtx;
    MS_S32 *ps32AtanLut;
    MS_S32 *ps32SineLut;
} ALG_GE_TriangleLut_t;

static const MS_S32 G_AS32_ATAN_LUT[HAL_RGN_GEOMETRY_LUT_NUM] = {
    0, 93207, 186412, 279614, 372812, 466004, 559189, 652365, 745531, 838686,
    931828, 1024955, 1118067, 1211162, 1304237, 1397293, 1490327, 1583339, 1676326, 1769287,
    1862221, 1955126, 2048002, 2140846, 2233657, 2326434, 2419176, 2511880, 2604546, 2697172,
    2789757, 2882299, 2974798, 3067251, 3159658, 3252016, 3344325, 3436584, 3528790, 3620942,
    3713040, 3805082, 3897066, 3988992, 4080857, 4172661, 4264403, 4356080, 4447692, 4539237,
    4630714, 4722122, 4813460, 4904725, 4995918, 5087036, 5178079, 5269045, 5359933, 5450742,
    5541470, 5632117, 5722681, 5813160, 5903555, 5993862, 6084082, 6174213, 6264255, 6354205,
    6444062, 6533826, 6623496, 6713070, 6802547, 6891926, 6981206, 7070385, 7159464, 7248440,
    7337313, 7426080, 7514743, 7603299, 7691748, 7780087, 7868317, 7956436, 8044444, 8132339,
    8220120, 8307787, 8395338, 8482771, 8570088, 8657287, 8744366, 8831323, 8918161, 9004876,
    9091468, 9177935, 9264279, 9350496, 9436587, 9522550, 9608385, 9694091, 9779668, 9865112,
    9950426, 10035608, 10120656, 10205570, 10290350, 10374994, 10459502, 10543873, 10628106, 10712201,
    10796157, 10879973, 10963649, 11047183, 11130576, 11213825, 11296932, 11379895, 11462714, 11545387,
    11627915, 11710296, 11792531, 11874617, 11956556, 12038346, 12119987, 12201478, 12282818, 12364008,
    12445047, 12525933, 12606667, 12687248, 12767676, 12847949, 12928068, 13008032, 13087842, 13167495,
    13246991, 13326332, 13405516, 13484542, 13563409, 13642119, 13720670, 13799062, 13877294, 13955367,
    14033280, 14111032, 14188623, 14266053, 14343322, 14420429, 14497374, 14574156, 14650776, 14727234,
    14803527, 14879657, 14955624, 15031426, 15107064, 15182538, 15257847, 15332991, 15407970, 15482784,
    15557432, 15631914, 15706232, 15780382, 15854367, 15928184, 16001835, 16075321, 16148638, 16221789,
    16294774, 16367590, 16440241, 16512722, 16585036, 16657184, 16729163, 16800974, 16872618, 16944094,
    17015402, 17086542, 17157514, 17228318, 17298954, 17369422, 17439722, 17509852, 17579816, 17649612,
    17719238, 17788698, 17857988, 17927110, 17996064, 18064850, 18133470, 18201920, 18270202, 18338318,
    18406264, 18474042, 18541654, 18609098, 18676374, 18743482, 18810424, 18877198, 18943806, 19010246,
    19076518, 19142624, 19208564, 19274336, 19339942, 19405384, 19470656, 19535766, 19600708, 19665482,
    19730094, 19794538, 19858818, 19922934, 19986882, 20050668, 20114288, 20177744, 20241036, 20304162,
    20367126, 20429926, 20492562, 20555036, 20617346, 20679492, 20741478, 20803300, 20864960, 20926460,
    20987796, 21048972, 21109984, 21170836, 21231528, 21292060, 21352428, 21412640, 21472690, 21532582,
    21592314, 21651886, 21711302, 21770556, 21829654, 21888592, 21947374, 22006000, 22064464, 22122774,
    22180928, 22238924, 22296766, 22354450, 22411980, 22469356, 22526574, 22583638, 22640550, 22697306,
    22753908, 22810358, 22866654, 22922798, 22978788, 23034626, 23090314, 23145848, 23201234, 23256466,
    23311548, 23366480, 23421262, 23475894, 23530378, 23584712, 23638898, 23692936, 23746824, 23800566,
    23854160, 23907606, 23960908, 24014062, 24067070, 24119932, 24172648, 24225222, 24277648, 24329932,
    24382072, 24434066, 24485920, 24537628, 24589194, 24640620, 24691902, 24743042, 24794042, 24844900,
    24895620, 24946198, 24996636, 25046934, 25097094, 25147116, 25196998, 25246742, 25296350, 25345820,
    25395152, 25444348, 25493408, 25542332, 25591120, 25639772, 25688292, 25736674, 25784924, 25833040,
    25881022, 25928872, 25976590, 26024174, 26071626, 26118946, 26166136, 26213196, 26260122, 26306922,
    26353590,
};

static const MS_S32 G_AS32_SINE_LUT[HAL_RGN_GEOMETRY_LUT_NUM] = {
    0, 146408, 292814, 439214, 585606, 731986, 878353, 1024702, 1171033, 1317341,
    1463624, 1609879, 1756103, 1902294, 2048449, 2194565, 2340639, 2486668, 2632650, 2778582,
    2924461, 3070285, 3216050, 3361754, 3507393, 3652966, 3798470, 3943901, 4089257, 4234535,
    4379732, 4524846, 4669874, 4814813, 4959661, 5104414, 5249070, 5393625, 5538079, 5682426,
    5826666, 5970795, 6114810, 6258708, 6402487, 6546145, 6689678, 6833083, 6976359, 7119501,
    7262508, 7405377, 7548105, 7690689, 7833127, 7975415, 8117552, 8259534, 8401359, 8543024,
    8684526, 8825863, 8967032, 9108030, 9248855, 9389504, 9529974, 9670262, 9810366, 9950284,
    10090012, 10229548, 10368890, 10508034, 10646978, 10785719, 10924255, 11062582, 11200700, 11338604,
    11476292, 11613761, 11751010, 11888035, 12024833, 12161403, 12297740, 12433844, 12569711, 12705339,
    12840725, 12975867, 13110761, 13245406, 13379799, 13513936, 13647817, 13781438, 13914796, 14047890,
    14180716, 14313272, 14445555, 14577564, 14709295, 14840746, 14971914, 15102798, 15233393, 15363699,
    15493712, 15623431, 15752852, 15881973, 16010791, 16139305, 16267511, 16395408, 16522993, 16650263,
    16777216, 16903850, 17030161, 17156149, 17281810, 17407142, 17532143, 17656809, 17781140, 17905132,
    18028783, 18152091, 18275053, 18397668, 18519932, 18641844, 18763400, 18884600, 19005440, 19125918,
    19246032, 19365779, 19485158, 19604166, 19722800, 19841059, 19958941, 20076442, 20193561, 20310296,
    20426644, 20542603, 20658171, 20773346, 20888125, 21002507, 21116488, 21230068, 21343243, 21456013,
    21568373, 21680323, 21791860, 21902983, 22013688, 22123974, 22233839, 22343281, 22452297, 22560886,
    22669046, 22776773, 22884068, 22990926, 23097347, 23203328, 23308867, 23413963, 23518612, 23622814,
    23726566, 23829867, 23932714, 24035105, 24137038, 24238512, 24339525, 24440074, 24540158, 24639775,
    24738922, 24837599, 24935803, 25033531, 25130784, 25227558, 25323851, 25419663, 25514990, 25609832,
    25704186, 25798051, 25891425, 25984305, 26076691, 26168581, 26259972, 26350864, 26441253, 26531140,
    26620521, 26709395, 26797761, 26885617, 26972960, 27059791, 27146106, 27231904, 27317184, 27401944,
    27486182, 27569896, 27653086, 27735750, 27817885, 27899491, 27980565, 28061107, 28141115, 28220586,
    28299521, 28377917, 28455772, 28533086, 28609856, 28686082, 28761762, 28836894, 28911477, 28985510,
    29058991, 29131918, 29204291, 29276108, 29347367, 29418068, 29488209, 29557788, 29626805, 29695258,
    29763145, 29830465, 29897218, 29963401, 30029014, 30094055, 30158524, 30222418, 30285737, 30348479,
    30410643, 30472228, 30533234, 30593657, 30653499, 30712757, 30771430, 30829517, 30887018, 30943930,
    31000253, 31055986, 31111128, 31165677, 31219633, 31272995, 31325761, 31377931, 31429503, 31480477,
    31530852, 31580627, 31629800, 31678371, 31726339, 31773703, 31820462, 31866615, 31912161, 31957100,
    32001431, 32045152, 32088263, 32130763, 32172652, 32213928, 32254590, 32294639, 32334073, 32372891,
    32411092, 32448677, 32485644, 32521993, 32557722, 32592831, 32627320, 32661188, 32694434, 32727058,
    32759058, 32790435, 32821187, 32851315, 32880817, 32909693, 32937943, 32965565, 32992560, 33018927,
    33044665, 33069774, 33094253, 33118102, 33141321, 33163909, 33185866, 33207190, 33227883, 33247942,
    33267369, 33286163, 33304322, 33321848, 33338739, 33354996, 33370617, 33385603, 33399954, 33413669,
    33426747, 33439189, 33450995, 33462164, 33472695, 33482589, 33491846, 33500465, 33508447, 33515790,
    33522496, 33528563, 33533992, 33538782, 33542934, 33546447, 33549321, 33551557, 33553154, 33554113,
    33554432,
};

MI_S64 IntoQ15(MS_S32 s32Val)
{
    return (MI_S64)s32Val << Q25_SHIFT;
}

MS_S32 Q15toInt(MI_S64 s64Val)
{
    return s64Val >> Q25_SHIFT;
}

MI_S64 Q15_add(MI_S64 s64A, MI_S64 s64B)
{
    return s64A + s64B;
}

MI_S64 Q15_sub(MI_S64 s64A, MI_S64 s64B)
{
    return s64A - s64B;
}

MI_S64 Q15_mul(MI_S64 s64A, MI_S64 s64B)
{
    MI_S64 s64Val = s64A * s64B;

    if (s64Val >= 0)
    {
        s64Val += Q25_HALF;
    }
    else
    {
        s64Val -= Q25_HALF;
    }
    return s64Val >> Q25_SHIFT;
}

MI_S64 Q15_div(MI_S64 s64A, MI_S64 s64B)
{
    MI_S64 s64Val = s64A << Q25_SHIFT;

    if ((s64Val >= 0 && s64B >= 0) || (s64Val < 0 && s64B < 0))
    {
        s64Val += s64B / 2;
    }
    else
    {
        s64Val -= s64B / 2;
    }
    return s64Val / s64B;
}

void atan2_init(ALG_GE_AtanCtx_t *pstCtx, MS_S32 *ps32Lut)
{
    pstCtx->ps32Lut = ps32Lut;
    pstCtx->s64Pi = Q25_PI;
    pstCtx->s64HalfPi = Q25_HALF_PI;
    pstCtx->s64One = IntoQ15(1);
}

MI_S64 atan_linear_interpolation(ALG_GE_AtanCtx_t *pstCtx, MI_S64 s64Val)
{
    MS_S32 *ps32Lut = pstCtx->ps32Lut;
    MI_S64 s64Pos = s64Val * HAL_RGN_GEOMETRY_LUT_LAST;
    MS_S32 s32Idx = Q15toInt(s64Pos);
    MI_S64 s64Frac = Q15_sub(s64Pos, IntoQ15(s32Idx));
    MS_S32 s32Next = s32Idx + 1 >= HAL_RGN_GEOMETRY_LUT_LAST ? HAL_RGN_GEOMETRY_LUT_LAST : s32Idx + 1;
    MI_S64 s64Start = ps32Lut[s32Idx];
    MI_S64 s64End = ps32Lut[s32Next];

    return s64Start + Q15_mul(s64Frac, s64End - s64Start);
}

MI_S64 atan_cal(ALG_GE_AtanCtx_t *pstCtx, MI_S64 s64Val, MI_S64 s64Inverse)
{
    MI_S64 s64Abs = s64Val < 0 ? -s64Val : s64Val;

    if (s64Abs > pstCtx->s64One)
    {
        if (s64Val > 0)
        {
            return Q15_sub(pstCtx->s64HalfPi, atan_linear_interpolation(pstCtx, s64Inverse));
        }
        return Q15_sub(atan_linear_interpolation(pstCtx, -s64Inverse), pstCtx->s64HalfPi);
    }
    if (s64Val > 0)
    {
        return atan_linear_interpolation(pstCtx, s64Val);
    }
    return -atan_linear_interpolation(pstCtx, -s64Val);
}

MI_S64 arctangent2_cal(ALG_GE_AtanCtx_t *pstCtx, MI_S64 s64Y, MI_S64 s64X, MI_S64 s64Atan)
{
    MI_S64 s64Pi = pstCtx->s64Pi;
    MI_S64 s64HalfPi = pstCtx->s64HalfPi;

    if (s64X > 0)
    {
        return s64Atan;
    }
    if (s64Y >= 0)
    {
        if (s64X)
        {
            return Q15_add(s64Pi, s64Atan);
        }
        return s64Y ? s64HalfPi : s64Y;
    }
    if (s64X)
    {
        return Q15_sub(s64Atan, s64Pi);
    }
    return -s64HalfPi;
}

MI_S64 atan2_LUT(ALG_GE_AtanCtx_t *pstCtx, MI_S64 s64Y, MI_S64 s64X)
{
    MI_S64 s64Atan;
    MI_S64 s64Val;
    MI_S64 s64Inverse;

    if (s64X)
    {
        s64Val = Q15_div(s64Y, s64X);
        s64Inverse = s64Y ? Q15_div(s64X, s64Y) : s64Y;
        s64Atan = atan_cal(pstCtx, s64Val, s64Inverse);
    }
    else
    {
        s64Atan = s64X;
    }
    return arctangent2_cal(pstCtx, s64Y, s64X, s64Atan);
}

void sine_init(ALG_GE_SineCtx_t *pstCtx, MS_S32 *ps32Lut)
{
    pstCtx->ps32Lut = ps32Lut;
    pstCtx->s64Pi = Q25_PI;
    pstCtx->s64OneOverPi = Q25_ONE_OVER_PI;
    pstCtx->s64Deg90 = IntoQ15(90);
    pstCtx->s64Deg180 = IntoQ15(180);
    pstCtx->s64Deg270 = IntoQ15(270);
    pstCtx->s64Deg360 = IntoQ15(360);
}

MI_S64 sine_linear_interpolation(ALG_GE_SineCtx_t *pstCtx, MI_S64 s64Deg)
{
    MS_S32 s32Deg = Q15toInt(s64Deg);
    MI_S64 s64Frac = Q15_sub(s64Deg, IntoQ15(s32Deg));
    MS_S32 s32Idx = s32Deg * HAL_RGN_GEOMETRY_LUT_LAST / 90;
    MS_S32 s32Next = (s32Deg * HAL_RGN_GEOMETRY_LUT_LAST + HAL_RGN_GEOMETRY_LUT_LAST) / 90 > HAL_RGN_GEOMETRY_LUT_LAST
                         ? HAL_RGN_GEOMETRY_LUT_LAST
                         : (s32Deg * HAL_RGN_GEOMETRY_LUT_LAST + HAL_RGN_GEOMETRY_LUT_LAST) / 90;
    MI_S64 s64End = pstCtx->ps32Lut[s32Next];
    MI_S64 s64Start = pstCtx->ps32Lut[s32Idx];

    return Q15_mul(s64Frac, s64End - s64Start) + s64Start;
}

MI_S64 sine_cal(ALG_GE_SineCtx_t *pstCtx, MI_S64 s64Deg)
{
    static MI_S64 s64Result;
    MI_S64 s64Deg90 = pstCtx->s64Deg90;
    MI_S64 s64Abs = s64Deg < 0 ? -s64Deg : s64Deg;
    MI_S64 s64Rem = s64Abs % pstCtx->s64Deg360;
    MI_S64 s64Rem90 = s64Abs % s64Deg90;

    if (s64Rem < s64Deg90)
    {
        s64Result = sine_linear_interpolation(pstCtx, s64Rem90);
    }
    else if (s64Rem < pstCtx->s64Deg180)
    {
        s64Result = sine_linear_interpolation(pstCtx, Q15_sub(s64Deg90, s64Rem90));
    }
    else if (s64Rem < pstCtx->s64Deg270)
    {
        s64Result = -sine_linear_interpolation(pstCtx, s64Rem90);
    }
    else
    {
        s64Result = -sine_linear_interpolation(pstCtx, Q15_sub(s64Deg90, s64Rem90));
    }
    if (s64Deg < 0)
    {
        s64Result = -s64Result;
    }
    return s64Result;
}

MI_S64 sine_LUT(ALG_GE_SineCtx_t *pstCtx, MI_S64 s64Rad)
{
    return sine_cal(pstCtx, Q15_mul(s64Rad, pstCtx->s64OneOverPi * 180));
}

MI_S64 cosine_LUT(ALG_GE_SineCtx_t *pstCtx, MI_S64 s64Rad)
{
    return sine_cal(pstCtx, Q15_add(Q15_mul(s64Rad, pstCtx->s64OneOverPi * 180), pstCtx->s64Deg90));
}

void *mem_malloc(MS_U32 u32Size)
{
    return CamOsMemAlloc(u32Size);
}

void mem_free(void *pAddr)
{
    if (pAddr)
    {
        CamOsMemRelease(pAddr);
    }
}

MS_S32 ALG_GE_InitTriangleLut(ALG_GE_TriangleLut_t *pstLut)
{
    int i;

    if (!pstLut->pstAtanCtx)
    {
        pstLut->pstAtanCtx = mem_malloc(sizeof(ALG_GE_AtanCtx_t));
        CamOsMemset(pstLut->pstAtanCtx, 0, sizeof(ALG_GE_AtanCtx_t));
    }
    if (!pstLut->ps32AtanLut)
    {
        pstLut->ps32AtanLut = mem_malloc(sizeof(G_AS32_ATAN_LUT));
        CamOsMemset(pstLut->ps32AtanLut, 0, sizeof(G_AS32_ATAN_LUT));
    }
    for (i = 0; i < HAL_RGN_GEOMETRY_LUT_NUM; i++)
    {
        pstLut->ps32AtanLut[i] = G_AS32_ATAN_LUT[i];
    }
    atan2_init(pstLut->pstAtanCtx, pstLut->ps32AtanLut);
    if (!pstLut->pstSineCtx)
    {
        pstLut->pstSineCtx = mem_malloc(sizeof(ALG_GE_SineCtx_t));
        CamOsMemset(pstLut->pstSineCtx, 0, sizeof(ALG_GE_SineCtx_t));
    }
    if (!pstLut->ps32SineLut)
    {
        pstLut->ps32SineLut = mem_malloc(sizeof(G_AS32_SINE_LUT));
        CamOsMemset(pstLut->ps32SineLut, 0, sizeof(G_AS32_SINE_LUT));
    }
    for (i = 0; i < HAL_RGN_GEOMETRY_LUT_NUM; i++)
    {
        pstLut->ps32SineLut[i] = G_AS32_SINE_LUT[i];
    }
    sine_init(pstLut->pstSineCtx, pstLut->ps32SineLut);
    return 0;
}

MS_S32 ALG_GE_DeInitTriangleLut(ALG_GE_TriangleLut_t *pstLut)
{
    if (pstLut->pstAtanCtx)
    {
        mem_free(pstLut->pstAtanCtx);
    }
    if (pstLut->ps32AtanLut)
    {
        mem_free(pstLut->ps32AtanLut);
    }
    if (pstLut->pstSineCtx)
    {
        mem_free(pstLut->pstSineCtx);
    }
    if (pstLut->ps32SineLut)
    {
        mem_free(pstLut->ps32SineLut);
    }
    return 0;
}

static inline MS_S32 _ALG_GE_RoundQ15(MI_S64 s64Val)
{
    s64Val >>= 15;
    if (s64Val <= -0x8000)
    {
        return -0x8000;
    }
    return s64Val > 0x7fff ? 0x7fff : s64Val;
}

MS_S32 HAL_RGN_CFF_ConvertCoordAlg(const MHAL_RGN_PointS16_t *pastCoord, HAL_RGN_CFF_Coord_t *pstOut)
{
    ALG_GE_TriangleLut_t stLut = {0};
    MS_S32 s32Dx1, s32Dy1, s32Dx2, s32Dy2;
    MS_S32 s32Len1, s32Len2;
    MI_S64 s64Slope1, s64Slope2;
    MI_S64 s64Angle, s64Cos, s64Sin, s64NegSin;
    MS_S32 s32X0, s32Y0, s32X2, s32Y2;

    pstOut->u8Rotate = 1;
    s32Dx1 = pastCoord[1].s16X - pastCoord[0].s16X;
    s32Dy1 = pastCoord[1].s16Y - pastCoord[0].s16Y;
    s32Dx2 = pastCoord[3].s16X - pastCoord[0].s16X;
    s32Dy2 = pastCoord[3].s16Y - pastCoord[0].s16Y;
    if (!s32Dy1 && pastCoord[2].s16Y == pastCoord[3].s16Y && pastCoord[2].s16X == pastCoord[1].s16X && !s32Dx2)
    {
        pstOut->u8Rotate = 0;
        pstOut->s16CosVal = 0;
        pstOut->s16SinVal = 0;
        pstOut->u16XStart = GEOMETRY_MIN(pastCoord[2].s16X, pastCoord[0].s16X);
        pstOut->u16YStart = GEOMETRY_MIN(pastCoord[2].s16Y, pastCoord[0].s16Y);
        pstOut->u16XEnd = GEOMETRY_MAX(pastCoord[2].s16X, pastCoord[0].s16X);
        pstOut->u16YEnd = GEOMETRY_MAX(pastCoord[2].s16Y, pastCoord[0].s16Y);
        return 0;
    }
    s32Len1 = abs(s32Dx1) + abs(s32Dy1);
    s32Len2 = abs(s32Dx2) + abs(s32Dy2);
    s64Slope1 = (s32Dx1 && s32Dy1) ? ((MI_S64)s32Dy1 << Q25_SHIFT) / s32Dx1 : 0;
    s64Slope2 = (s32Dx2 && s32Dy2) ? ((MI_S64)s32Dy2 << Q25_SHIFT) / s32Dx2 : 0;
    ALG_GE_InitTriangleLut(&stLut);
    if (s32Len1 < s32Len2)
    {
        s64Angle = atan2_LUT(stLut.pstAtanCtx, s64Slope2, stLut.pstAtanCtx->s64One);
    }
    else
    {
        s64Angle = atan2_LUT(stLut.pstAtanCtx, s64Slope1, stLut.pstAtanCtx->s64One);
    }
    s64Cos = GEOMETRY_MAX(GEOMETRY_MIN(GEOMETRY_TO_Q15(cosine_LUT(stLut.pstSineCtx, s64Angle)), 0x7fff), -0x7fff);
    s64Sin = GEOMETRY_MAX(GEOMETRY_MIN(GEOMETRY_TO_Q15(sine_LUT(stLut.pstSineCtx, s64Angle)), 0x7fff), -0x7fff);
    pstOut->s16CosVal = s64Cos;
    pstOut->s16SinVal = s64Sin;
    s64NegSin = -s64Sin;
    s32X0 = _ALG_GE_RoundQ15(pastCoord[0].s16X * s64Cos + pastCoord[0].s16Y * s64Sin + 0x4000);
    s32Y0 = _ALG_GE_RoundQ15(pastCoord[0].s16X * s64NegSin + pastCoord[0].s16Y * s64Cos + 0x4000);
    s32X2 = _ALG_GE_RoundQ15(pastCoord[2].s16X * s64Cos + pastCoord[2].s16Y * s64Sin + 0x4000);
    s32Y2 = _ALG_GE_RoundQ15(pastCoord[2].s16X * s64NegSin + pastCoord[2].s16Y * s64Cos + 0x4000);
    pstOut->u16XStart = GEOMETRY_MIN(s32X0, s32X2);
    pstOut->u16YStart = GEOMETRY_MIN(s32Y0, s32Y2);
    pstOut->u16XEnd = GEOMETRY_MAX(s32X2, s32X0);
    pstOut->u16YEnd = GEOMETRY_MAX(s32Y2, s32Y0);
    ALG_GE_DeInitTriangleLut(&stLut);
    return 0;
}

MS_U32 ALG_GE_BinarySqrt(MS_U32 u32Val)
{
    MS_U32 u32Rem = 0;
    MS_U32 u32Root = 0;
    int i;

    for (i = 0; i < 16; i++)
    {
        u32Root <<= 1;
        u32Rem = (u32Rem << 2) + (u32Val >> 30);
        u32Val <<= 2;
        if (u32Root < u32Rem)
        {
            u32Rem -= u32Root + 1;
            u32Root += 2;
        }
    }
    return (MS_S32)u32Root >> 1;
}

void ALG_GE_GetRectCoords(const MHAL_RGN_WindowLineConfig_t *pstLine, MHAL_RGN_PointS16_t *pastCoord)
{
    MS_S32 s32XStart, s32YStart, s32XEnd, s32YEnd;
    MS_U32 u32Half = pstLine->u32Width / 2;
    MS_U32 u32Len, u32OffsetX, u32OffsetY;
    MS_S32 s32Dx, s32Dy, s32RoundX, s32RoundY, s32Low;

    if (pstLine->stPointFrom.s16Y > pstLine->stPointTo.s16Y)
    {
        s32XStart = pstLine->stPointTo.s16X;
        s32YStart = pstLine->stPointTo.s16Y;
        s32XEnd = pstLine->stPointFrom.s16X;
        s32YEnd = pstLine->stPointFrom.s16Y;
    }
    else
    {
        s32XStart = pstLine->stPointFrom.s16X;
        s32YStart = pstLine->stPointFrom.s16Y;
        s32XEnd = pstLine->stPointTo.s16X;
        s32YEnd = pstLine->stPointTo.s16Y;
    }
    s32Low = (pstLine->u32Width % 2) ? -u32Half : 1 - u32Half;
    if (s32XStart == s32XEnd)
    {
        pastCoord[0].s16X = s32XStart + s32Low;
        pastCoord[0].s16Y = s32YStart;
        pastCoord[1].s16X = s32XStart + u32Half;
        pastCoord[1].s16Y = s32YStart;
        pastCoord[2].s16X = s32XStart + u32Half;
        pastCoord[2].s16Y = s32YEnd;
        pastCoord[3].s16X = s32XStart + s32Low;
        pastCoord[3].s16Y = s32YEnd;
        return;
    }
    if (s32YStart == s32YEnd)
    {
        pastCoord[0].s16X = GEOMETRY_MIN(s32XStart, s32XEnd);
        pastCoord[0].s16Y = s32YStart + s32Low;
        pastCoord[1].s16X = GEOMETRY_MAX(s32XStart, s32XEnd);
        pastCoord[1].s16Y = s32YStart + s32Low;
        pastCoord[2].s16X = GEOMETRY_MAX(s32XStart, s32XEnd);
        pastCoord[2].s16Y = s32YStart + u32Half;
        pastCoord[3].s16X = GEOMETRY_MIN(s32XStart, s32XEnd);
        pastCoord[3].s16Y = s32YStart + u32Half;
        return;
    }
    s32Dy = s32YEnd - s32YStart;
    s32Dx = s32XEnd - s32XStart;
    u32Len = ALG_GE_BinarySqrt(s32Dx * s32Dx + s32Dy * s32Dy);
    u32OffsetX = u32Half * abs(s32Dy) / u32Len;
    s32RoundX = (u32Half * abs(s32Dy) % u32Len) ? 1 : 0;
    u32OffsetY = u32Half * abs(s32Dx) / u32Len;
    s32RoundY = (u32Half * abs(s32Dx) % u32Len) ? 1 : 0;
    if (s32XStart < s32XEnd)
    {
        pastCoord[0].s16X = s32XStart + s32RoundX + u32OffsetX;
        pastCoord[0].s16Y = s32YStart - s32RoundY - u32OffsetY;
        pastCoord[1].s16X = s32XEnd + s32RoundX + u32OffsetX;
        pastCoord[1].s16Y = s32YEnd - s32RoundY - u32OffsetY;
        pastCoord[2].s16X = s32XEnd - u32OffsetX;
        pastCoord[2].s16Y = s32YEnd + u32OffsetY;
        pastCoord[3].s16X = s32XStart - u32OffsetX;
        pastCoord[3].s16Y = s32YStart + u32OffsetY;
    }
    else
    {
        pastCoord[0].s16X = s32XStart - u32OffsetX;
        pastCoord[0].s16Y = s32YStart - u32OffsetY;
        pastCoord[1].s16X = s32XStart + s32RoundX + u32OffsetX;
        pastCoord[1].s16Y = s32YStart + s32RoundY + u32OffsetY;
        pastCoord[2].s16X = s32XEnd + s32RoundX + u32OffsetX;
        pastCoord[2].s16Y = s32YEnd + s32RoundY + u32OffsetY;
        pastCoord[3].s16X = s32XEnd - u32OffsetX;
        pastCoord[3].s16Y = s32YEnd - u32OffsetY;
    }
}
