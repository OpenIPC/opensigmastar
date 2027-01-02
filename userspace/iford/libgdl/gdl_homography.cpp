/* Homography between two point sets, by random samples of four pairs */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <random>

#include "gdl_homography.h"
#include "gdl_svd.h"

#define HOMOGRAPHY_ROUNDS 600
#define HOMOGRAPHY_SEED 1234567890
#define HOMOGRAPHY_DISTANCE 2.0
#define UNKNOWNS 8

/* c = a * b, or a' * b; c may be b */
static int multiply(double **a, double *b, int rows, int cols, double *c, int transposed)
{
    double *tmp;

    if (!a || !b || !c) {
        printf("[%s][%d] error, A/b/c is null pointer\n", "computeAxb", 16);
        return -1;
    }
    if (rows != cols) {
        printf("[%s][%d] error, rows and cols is same\n", "computeAxb", 22);
        return -1;
    }
    tmp = (double *)malloc(cols * sizeof(double));
    for (int i = 0; i < cols; i++) {
        tmp[i] = 0.0;
        for (int j = 0; j < cols; j++)
            tmp[i] += transposed > 0 ? a[j][i] * b[j] : a[i][j] * b[j];
    }
    memcpy(c, tmp, cols * sizeof(double));
    free(tmp);
    return 1;
}

/* points: four times x1, y1, x2, y2 */
static void fit_homography4(const double *points, double *h)
{
    double **a = (double **)malloc(UNKNOWNS * sizeof(double *));
    double **v = (double **)malloc(UNKNOWNS * sizeof(double *));
    double *b, *w;

    for (int i = 0; i < UNKNOWNS; i++) {
        a[i] = (double *)malloc(UNKNOWNS * sizeof(double));
        v[i] = (double *)malloc(UNKNOWNS * sizeof(double));
    }
    b = (double *)malloc(UNKNOWNS * sizeof(double));
    w = (double *)malloc(UNKNOWNS * sizeof(double));

    for (int i = 0; i < 4; i++) {
        const double *p = points + 4 * i;
        double *r = a[2 * i];

        r[0] = p[0];
        r[1] = p[1];
        r[2] = 1.0;
        r[3] = r[4] = r[5] = 0.0;
        r[6] = -p[2] * p[0];
        r[7] = -p[2] * p[1];
        b[2 * i] = p[2];

        r = a[2 * i + 1];
        r[0] = r[1] = r[2] = 0.0;
        r[3] = p[0];
        r[4] = p[1];
        r[5] = 1.0;
        r[6] = -p[3] * p[0];
        r[7] = -p[3] * p[1];
        b[2 * i + 1] = p[3];
    }

    gdl_svd(a, UNKNOWNS, UNKNOWNS, w, v);
    multiply(a, b, UNKNOWNS, UNKNOWNS, h, 1);
    for (int i = 0; i < UNKNOWNS; i++)
        h[i] = h[i] / w[i];
    h[UNKNOWNS] = 1.0;
    multiply(v, h, UNKNOWNS, UNKNOWNS, h, 0);

    for (int i = 0; i < UNKNOWNS; i++) {
        free(a[i]);
        free(v[i]);
    }
    free(a);
    free(v);
    free(b);
    free(w);
}

int gdl_find_homography(const std::vector<ezsift::MatchPair> &pairs, double *h)
{
    std::mt19937 generator(HOMOGRAPHY_SEED);
    std::uniform_int_distribution<int> pick(0, pairs.size() - 1);
    int best = 0;

    for (int round = 0; round < HOMOGRAPHY_ROUNDS; round++) {
        double points[16], t[9];
        int fits = 0;

        for (int i = 0; i < 4; i++) {
            const ezsift::MatchPair &p = pairs[pick(generator)];
            points[4 * i] = (float)p.c1;
            points[4 * i + 1] = (float)p.r1;
            points[4 * i + 2] = (float)p.c2;
            points[4 * i + 3] = (float)p.r2;
        }
        fit_homography4(points, t);

        for (const ezsift::MatchPair &p : pairs) {
            double x = (float)p.c1;
            double y = (float)p.r1;
            double z = t[6] * x + t[7] * y + t[8];

            if (fabs((float)p.c2 - (t[0] * x + t[1] * y + t[2]) / z) < HOMOGRAPHY_DISTANCE &&
                fabs((float)p.r2 - (t[3] * x + t[4] * y + t[5]) / z) < HOMOGRAPHY_DISTANCE)
                fits++;
        }
        if (fits > best) {
            best = fits;
            memcpy(h, t, sizeof(t));
        }
    }
    return best;
}
