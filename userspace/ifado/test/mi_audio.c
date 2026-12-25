#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "mi_ai.h"
#include "mi_ao.h"
#include "mi_common.h"
#include "mi_sys.h"

#define DEV MI_AI_DEV_1

static int fails;

static int check(const char *what, MI_S32 ret)
{
    if (ret != MI_SUCCESS) {
        printf("FAIL %s = 0x%x\n", what, ret);
        fails++;
    }

    return ret;
}

#define CALL(f, ...) check(#f, f(__VA_ARGS__))

static double now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static void record(const char *file, int rate, int channels, int frames, int gain)
{
    MI_AI_If_e ifs[] = { E_MI_AI_IF_ADC_AB };
    MI_S16 gains[2] = { gain, gain }, left, right;
    MI_AI_Attr_t attr = { E_MI_AUDIO_FORMAT_PCM_S16_LE, channels, rate, rate / 50, TRUE };
    MI_AI_Data_t data;
    MI_U64 bytes = 0, last = 0;
    FILE *out = file ? fopen(file, "wb") : NULL;
    int got = 0, back = 0, i;
    double t0;

    if (CALL(MI_AI_Open, DEV, &attr))
        goto out;
    if (CALL(MI_AI_AttachIf, DEV, ifs, 1))
        goto close;
    CALL(MI_AI_SetIfGain, ifs[0], 14, 14);
    if (!CALL(MI_AI_GetIfGain, ifs[0], &left, &right) && (left != 14 || right != 14))
        check("interface gain read back", E_MI_ERR_FAILED);
    CALL(MI_AI_SetGain, DEV, 0, gains, channels);
    CALL(MI_SYS_SetChnOutputPortDepth, 0, (&(MI_SYS_ChnPort_t){ E_MI_MODULE_ID_AI, 0, 0, 0 }), 4, 8);
    if (CALL(MI_AI_EnableChnGroup, DEV, 0))
        goto close;

    t0 = now();
    for (i = 0; i < frames; i++) {
        memset(&data, 0, sizeof(data));
        if (CALL(MI_AI_Read, DEV, 0, &data, NULL, 1000))
            break;
        if (i && data.u64Pts <= last)
            back++;
        last = data.u64Pts;
        bytes += data.u32Byte[0];
        got++;
        if (out)
            fwrite(data.apvBuffer[0], 1, data.u32Byte[0], out);
        CALL(MI_AI_ReleaseData, DEV, 0, &data, NULL);
    }
    printf("@@COUNT record=%d/%d,%lluB,%.0fms\n", got, frames, bytes, now() - t0);
    if (back)
        printf("%d time stamps not later than the one before\n", back);
    CALL(MI_AI_DisableChnGroup, DEV, 0);
close:
    CALL(MI_AI_Close, DEV);
out:
    if (out)
        fclose(out);
}

static void play(const char *file, int rate, int channels, int frames, int volume)
{
    MI_AO_Attr_t attr = { E_MI_AUDIO_FORMAT_PCM_S16_LE, channels, rate, rate / 50, channels == 1 ? E_MI_AO_CHANNEL_MODE_DOUBLE_MONO : E_MI_AO_CHANNEL_MODE_STEREO, rate };
    int samples = rate / 50, size = samples * channels * 2, done = 0, i, n;
    MI_S16 *buf = calloc(1, size), left, right;
    FILE *in = file ? fopen(file, "rb") : NULL;
    MI_U64 pts = 0;
    MI_U32 rest = 0;
    double t0;

    if (CALL(MI_AO_Open, MI_AO_DEV_1, &attr))
        goto out;
    if (CALL(MI_AO_AttachIf, MI_AO_DEV_1, E_MI_AO_IF_DAC_AB, 0))
        goto close;
    CALL(MI_AO_SetVolume, MI_AO_DEV_1, volume, volume, E_MI_AO_GAIN_FADING_OFF);
    if (!CALL(MI_AO_GetVolume, MI_AO_DEV_1, &left, &right) && (left != volume || right != volume))
        check("volume read back", E_MI_ERR_FAILED);

    t0 = now();
    for (i = 0; i < frames; i++) {
        if (in) {
            if (fread(buf, 1, size, in) != (size_t)size)
                break;
        } else {
            for (n = 0; n < samples * channels; n++)
                buf[n] = 8000 * sin(2 * M_PI * 1000 * (i * samples + n / channels) / rate);
        }
        if (CALL(MI_AO_Write, MI_AO_DEV_1, buf, size, 0, 1000))
            break;
        done++;
    }
    CALL(MI_AO_GetTimestamp, MI_AO_DEV_1, &rest, &pts);
    for (i = 0; i < 100 && rest; i++) {
        usleep(20000);
        if (MI_AO_GetTimestamp(MI_AO_DEV_1, &rest, &pts))
            break;
    }
    printf("@@COUNT play=%d/%d,%dB,%.0fms\n", done, frames, done * size, now() - t0);
    if (rest)
        check("playback ends", E_MI_ERR_FAILED);
    CALL(MI_AO_DetachIf, MI_AO_DEV_1, E_MI_AO_IF_DAC_AB);
close:
    CALL(MI_AO_Close, MI_AO_DEV_1);
out:
    free(buf);
    if (in)
        fclose(in);
}

int main(int argc, char **argv)
{
    const char *rec = NULL, *out = NULL;
    int rate = 16000, channels = 1, frames = 50, level = 0, mode = 0, cycles = 1, c, i;

    while ((c = getopt(argc, argv, "r:p:RPs:c:n:g:C:")) != -1) {
        switch (c) {
        case 'r': rec = optarg;
        case 'R': mode |= 1; break;
        case 'p': out = optarg;
        case 'P': mode |= 2; break;
        case 's': rate = atoi(optarg); break;
        case 'c': channels = atoi(optarg); break;
        case 'n': frames = atoi(optarg); break;
        case 'g': level = atoi(optarg); break;
        case 'C': cycles = atoi(optarg); break;
        default:
            printf("usage: %s [-r file|-R] [-p file|-P] [-s rate] [-c channels] [-n periods of 20 ms] [-g dB] [-C cycles]\n", argv[0]);
            return 2;
        }
    }

    if (CALL(MI_SYS_Init, 0))
        return 1;
    for (i = 1; i <= cycles; i++) {
        c = fails;
        if (!mode || mode & 1)
            record(rec, rate, channels, frames, level);
        if (!mode || mode & 2)
            play(out, rate, channels, frames, level);
        printf("cycle %d %s\n", i, fails == c ? "PASS" : "FAIL");
    }
    CALL(MI_SYS_Exit, 0);
    printf("%s\n", fails ? "FAILED" : "PASSED");

    return fails != 0;
}
