/*
 * Singular value decomposition a = u w v' of a rows x cols matrix; u replaces a.
 * After the routine svd of EISPACK (public domain, Argonne National Laboratory),
 * a translation of the Algol procedure svd by Golub and Reinsch,
 * Num. Math. 14, 403-420 (1970), with the shift as that paper computes it.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "gdl_svd.h"

#define SVD_MAX_ITERATIONS 30

static double svd_pythag(double a, double b)
{
    double x = fabs(a), y = fabs(b), t;

    if (x > y) {
        t = y / x;
        return x * sqrt(1.0 + t * t);
    }
    if (y > 0.0) {
        t = x / y;
        return y * sqrt(1.0 + t * t);
    }
    return 0.0;
}

static double svd_sign(double a, double b)
{
    return b < 0.0 ? -fabs(a) : fabs(a);
}

static void svd_rotate(double **a, int rows, int p, int q, double c, double s)
{
    for (int j = 0; j < rows; j++) {
        double y = a[j][p];
        double z = a[j][q];
        a[j][p] = y * c + z * s;
        a[j][q] = z * c - y * s;
    }
}

int gdl_svd(double **a, int rows, int cols, double *w, double **v)
{
    int i, j, k, l = 0, m, its;
    double c, f, g = 0.0, h, s, x, y, z, scale = 0.0, norm = 0.0;
    double *rv1;

    if (rows < cols) {
        printf("Error! rows %d must be > cols %d\n", rows, cols);
        return -1;
    }
    rv1 = (double *)malloc(cols * sizeof(double));
    if (!rv1) {
        printf("Error! malloc rv1 fail.\n");
        return -1;
    }

    /* Householder reduction to bidiagonal form */
    for (i = 0; i < cols; i++) {
        l = i + 1;
        rv1[i] = scale * g;
        g = s = scale = 0.0;
        if (i < rows) {
            for (k = i; k < rows; k++)
                scale += fabs(a[k][i]);
            if (scale != 0.0) {
                for (k = i; k < rows; k++) {
                    a[k][i] = a[k][i] / scale;
                    s += a[k][i] * a[k][i];
                }
                f = a[i][i];
                g = -svd_sign(sqrt(s), f);
                h = f * g - s;
                a[i][i] = f - g;
                if (i != cols - 1) {
                    for (j = l; j < cols; j++) {
                        s = 0.0;
                        for (k = i; k < rows; k++)
                            s += a[k][i] * a[k][j];
                        f = s / h;
                        for (k = i; k < rows; k++)
                            a[k][j] += f * a[k][i];
                    }
                }
                for (k = i; k < rows; k++)
                    a[k][i] = a[k][i] * scale;
            }
        }
        w[i] = scale * g;

        g = s = scale = 0.0;
        if (i < rows && i != cols - 1) {
            for (k = l; k < cols; k++)
                scale += fabs(a[i][k]);
            if (scale != 0.0) {
                for (k = l; k < cols; k++) {
                    a[i][k] = a[i][k] / scale;
                    s += a[i][k] * a[i][k];
                }
                f = a[i][l];
                g = -svd_sign(sqrt(s), f);
                h = f * g - s;
                a[i][l] = f - g;
                for (k = l; k < cols; k++)
                    rv1[k] = a[i][k] / h;
                if (i != rows - 1) {
                    for (j = l; j < rows; j++) {
                        s = 0.0;
                        for (k = l; k < cols; k++)
                            s += a[j][k] * a[i][k];
                        for (k = l; k < cols; k++)
                            a[j][k] += s * rv1[k];
                    }
                }
                for (k = l; k < cols; k++)
                    a[i][k] = a[i][k] * scale;
            }
        }
        x = fabs(w[i]) + fabs(rv1[i]);
        if (norm < x)
            norm = x;
    }

    /* Right-hand transformations */
    for (i = cols - 1; i >= 0; i--) {
        if (i < cols - 1) {
            if (g != 0.0) {
                for (j = l; j < cols; j++)
                    v[j][i] = (a[i][j] / a[i][l]) / g;
                for (j = l; j < cols; j++) {
                    s = 0.0;
                    for (k = l; k < cols; k++)
                        s += a[i][k] * v[k][j];
                    for (k = l; k < cols; k++)
                        v[k][j] += s * v[k][i];
                }
            }
            for (j = l; j < cols; j++)
                v[i][j] = v[j][i] = 0.0;
        }
        v[i][i] = 1.0;
        g = rv1[i];
        l = i;
    }

    /* Left-hand transformations */
    for (i = cols - 1; i >= 0; i--) {
        l = i + 1;
        g = w[i];
        for (j = l; j < cols; j++)
            a[i][j] = 0.0;
        if (g != 0.0) {
            g = 1.0 / g;
            for (j = l; j < cols; j++) {
                s = 0.0;
                for (k = l; k < rows; k++)
                    s += a[k][i] * a[k][j];
                f = (s / a[i][i]) * g;
                for (k = i; k < rows; k++)
                    a[k][j] += f * a[k][i];
            }
            for (j = i; j < rows; j++)
                a[j][i] = a[j][i] * g;
        } else {
            for (j = i; j < rows; j++)
                a[j][i] = 0.0;
        }
        a[i][i] += 1.0;
    }

    /* Diagonalization of the bidiagonal form */
    for (k = cols - 1; k >= 0; k--) {
        for (its = 0; its < SVD_MAX_ITERATIONS; its++) {
            /* rv1[0] is always zero, so the search ends at 0 */
            for (l = k; l > 0; l--)
                if (fabs(rv1[l]) + norm == norm || fabs(w[l - 1]) + norm == norm)
                    break;
            if (fabs(rv1[l]) + norm != norm) {
                c = 0.0;
                s = 1.0;
                for (i = l; i <= k; i++) {
                    f = s * rv1[i];
                    if (fabs(f) + norm == norm)
                        continue;
                    g = w[i];
                    h = svd_pythag(f, g);
                    w[i] = h;
                    h = 1.0 / h;
                    c = g * h;
                    s = -f * h;
                    svd_rotate(a, rows, l - 1, i, c, s);
                }
            }
            z = w[k];
            if (l == k) {
                if (z < 0.0) {
                    w[k] = -z;
                    for (j = 0; j < cols; j++)
                        v[j][k] = -v[j][k];
                }
                break;
            }

            /* Shift from the bottom 2 x 2 minor */
            x = w[l];
            m = k - 1;
            y = w[m];
            g = rv1[m];
            h = rv1[k];
            f = ((y - z) * (y + z) + (g - h) * (g + h)) / (2.0 * h * y);
            g = svd_pythag(f, 1.0);
            f = ((x - z) * (x + z) + h * (y / (f + svd_sign(g, f)) - h)) / x;

            /* Next QR transformation */
            c = s = 1.0;
            for (j = l; j <= m; j++) {
                i = j + 1;
                g = rv1[i];
                y = w[i];
                h = s * g;
                g = c * g;
                z = svd_pythag(f, h);
                rv1[j] = z;
                c = f / z;
                s = h / z;
                f = x * c + g * s;
                g = g * c - x * s;
                h = y * s;
                y = y * c;
                svd_rotate(v, cols, j, i, c, s);
                z = svd_pythag(f, h);
                w[j] = z;
                if (z != 0.0) {
                    z = 1.0 / z;
                    c = f * z;
                    s = h * z;
                }
                f = c * g + s * y;
                x = c * y - s * g;
                svd_rotate(a, rows, j, i, c, s);
            }
            rv1[l] = 0.0;
            rv1[k] = f;
            w[k] = x;
        }
    }
    free(rv1);
    return 0;
}
