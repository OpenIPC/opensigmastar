#ifndef _G726_H_
#define _G726_H_

struct stG726State_s;


struct stBitStreamState_s
{
    unsigned int u32BitStream;
    int s32Residue;
};

typedef struct stBitStreamState_s stBitStreamState_t;

typedef struct stG726State_s stG726State_t;

typedef short int (*G726DecoderFunc_t)(stG726State_t *, unsigned char);

typedef unsigned char (*G726EncoderFunc_t)(stG726State_t *, short int);

struct stG726State_s
{
    int s32Rate;
    int s32BitsPerSample;
    int s32YLocked;
    short int s16YUnlocked;
    short int s16DMShort;
    short int s16DMLong;
    short int s16AP;
    short int s16PolePortion[2];
    short int s16ZeroPortion[6];
    short int s16PreviousSigns[2];
    short int s16DifferenceQuantized[6];
    short int s16SignalRepresented[2];
    int s32ToneDetect;
    stBitStreamState_t stBitStream;
    G726EncoderFunc_t encodeFunc;
    G726DecoderFunc_t decodeFunc;
};

#endif
