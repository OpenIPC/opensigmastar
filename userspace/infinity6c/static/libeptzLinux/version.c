typedef struct
{
    unsigned char tagPrefix[3];
    unsigned char headerVersion[1];
    unsigned char libType[2];
    unsigned char chip[8];
    unsigned char changelist[8];
    unsigned char component[12];
    unsigned char branch[12];
    unsigned char reserved[1];
    unsigned char tagSuffix[3];
} MS_VERSION;

static volatile MS_VERSION __attribute__((used)) ms_version = {
    {'M', 'V', 'X'},
    {'1'},
    {'#', '#'},
    {'M', '6', '#', '#', '#', '#', '#', '#'},
    {'g', '1', 'f', 'b', '7', '2', '#', '#'},
    {'l', 'i', 'b', 'e', 'p', 't', 'z', '.', 'a', '#', '#', '#'},
    {0},
    {'#'},
    {'X', 'V', 'M'},
};
