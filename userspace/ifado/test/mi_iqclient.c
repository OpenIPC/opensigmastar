#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "mi_isp_api_id.h"
#include "mi_isp_iq.h"

#define PORT 9876

enum { GET_MODE = 3, GET_PIC, SET_API, GET_API };
enum { PIC_SCL, PIC_RAW_STREAM, PIC_RAW, PIC_ISP, PIC_JPEG = 5 };

static uint8_t *reply;
static int fails;

static int transfer(int fd, void *buf, uint32_t size, int out)
{
    uint8_t *p = buf;
    ssize_t n;

    while (size) {
        n = out ? send(fd, p, size, MSG_NOSIGNAL) : recv(fd, p, size, 0);
        if (n <= 0)
            return -1;
        p += n;
        size -= n;
    }

    return 0;
}

static int ask(int fd, const char *what, uint32_t type, const void *data, uint32_t size)
{
    uint32_t head[2] = { type, size }, answer[2];

    if (transfer(fd, head, sizeof(head), 1) || transfer(fd, (void *)data, size, 1) || transfer(fd, answer, sizeof(answer), 0)) {
        printf("FAIL %s: no answer\n", what);
        fails++;
        return -1;
    }
    if (answer[0] || answer[1] > 32 << 20) {
        printf("FAIL %s: answer %u, %u bytes\n", what, answer[0], answer[1]);
        fails++;
        return -1;
    }
    reply = realloc(reply, answer[1] + 1);
    if (answer[1] && transfer(fd, reply, answer[1], 0)) {
        printf("FAIL %s: %u bytes promised\n", what, answer[1]);
        fails++;
        return -1;
    }
    printf("%s: %u bytes\n", what, answer[1]);

    return answer[1];
}

static int get_api(int fd, const char *what, uint16_t id)
{
    return ask(fd, what, GET_API, &id, sizeof(id));
}

static int set_api(int fd, const char *what, uint16_t id, const void *data, uint32_t size)
{
    uint32_t *buf = calloc(1, 8 + size);
    int ret;

    buf[0] = id | 1 << 16;
    memcpy(buf + 2, data, size);
    ret = ask(fd, what, SET_API, buf, 8 + size);
    free(buf);

    return ret;
}

static void expect(const char *what, int good)
{
    printf("%s: %s\n", what, good ? "right" : "wrong");
    fails += !good;
}

int main(int argc, char **argv)
{
    static const char *const pic_name[] = { "scaler picture", NULL, "raw picture", "ISP picture", NULL, "JPEG picture" };
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_port = htons(PORT) };
    struct timeval limit = { .tv_sec = 20 };
    MI_ISP_IQ_BrightnessType_t bright;
    uint32_t chip, pic[2] = { 0 };
    int fd, i, n;

    inet_aton(argc > 1 ? argv[1] : "127.0.0.1", &addr.sin_addr);
    fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
    for (i = 0; i < 300 && connect(fd, (struct sockaddr *)&addr, sizeof(addr)); i++)
        usleep(100000);
    if (i == 300) {
        printf("FAIL no server\n");
        return 1;
    }

    if (get_api(fd, "chip number", ID_API_COMMON_FileID) >= 12) {
        memcpy(&chip, reply + 8, sizeof(chip));
        printf("chip 0x%08x\n", chip);
        expect("chip", chip == ID_CHIP_IFADO);
    }

    n = get_api(fd, "brightness", ID_API_ISP_IQ_BRIGHTNESS);
    if (n > 8) {
        memset(&bright, 0, sizeof(bright));
        memcpy(&bright, reply + 8, n - 8 < (int)sizeof(bright) ? n - 8 : (int)sizeof(bright));
        bright.bEnable = 1;
        bright.enOpType = 1;
        bright.stManual.stParaAPI.u32Lev = bright.stManual.stParaAPI.u32Lev == 33 ? 44 : 33;
        set_api(fd, "set brightness", ID_API_ISP_IQ_BRIGHTNESS, &bright, sizeof(bright));
        if (get_api(fd, "brightness again", ID_API_ISP_IQ_BRIGHTNESS) == n)
            expect("brightness", !memcmp(reply + 8, &bright, n - 8));
    }

    for (i = PIC_SCL; i <= PIC_JPEG; i++) {
        if (!pic_name[i] || (argc > 2 && !strchr(argv[2], '0' + i)))
            continue;
        pic[0] = i;
        n = ask(fd, pic_name[i], GET_PIC, pic, sizeof(pic));
        if (n < 1000)
            expect(pic_name[i], 0);
    }

    close(fd);
    printf("%s\n", fails ? "FAILED" : "PASSED");

    return fails != 0;
}
