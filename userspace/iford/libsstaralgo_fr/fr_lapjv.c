/*
 * Copyright (c) 2012-2017, Tomas Kazmar
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/* After lap/lapjv.cpp of https://github.com/gatagat/lap: assignment of the least cost, dense matrix */

#include <stdlib.h>
#include <string.h>

#include "fr_internal.h"

#define LARGE  1000000.0

struct lap {
	unsigned int n;
	const double *cost;
	double *v;
	int *x;
	int *y;
	int *free_rows;
	double *d;
	int *cols;
	int *pred;
	char *unique;
};

/* Column reduction and reduction transfer */
static int columns_reduce(struct lap *l)
{
	unsigned int n = l->n;
	unsigned int i, j;
	int free_rows = 0;

	for (i = 0; i < n; i++) {
		l->x[i] = -1;
		l->v[i] = LARGE;
		l->y[i] = 0;
	}
	for (i = 0; i < n; i++) {
		for (j = 0; j < n; j++) {
			double c = l->cost[i * n + j];

			if (c < l->v[j]) {
				l->v[j] = c;
				l->y[j] = i;
			}
		}
	}
	memset(l->unique, 1, n);
	for (j = n; j-- > 0;) {
		int row = l->y[j];

		if (l->x[row] < 0) {
			l->x[row] = j;
		} else {
			l->unique[row] = 0;
			l->y[j] = -1;
		}
	}
	for (i = 0; i < n; i++) {
		if (l->x[i] < 0) {
			l->free_rows[free_rows++] = i;
		} else if (l->unique[i]) {
			unsigned int own = l->x[i];
			double min = LARGE;

			for (j = 0; j < n; j++) {
				double c = l->cost[i * n + j] - l->v[j];

				if (j != own && c < min)
					min = c;
			}
			l->v[own] -= min;
		}
	}
	return free_rows;
}

/* Augmenting row reduction */
static int rows_reduce(struct lap *l, unsigned int free_rows)
{
	unsigned int n = l->n;
	unsigned int current = 0;
	unsigned int rounds = 0;
	int left = 0;

	while (current < free_rows) {
		const int row = l->free_rows[current++];
		const double *cost = &l->cost[row * n];
		double v1 = cost[0] - l->v[0];
		double v2 = LARGE;
		double lowered;
		int j1 = 0;
		int j2 = -1;
		unsigned int j;
		int other;
		int lowers;

		rounds++;
		for (j = 1; j < n; j++) {
			double c = cost[j] - l->v[j];

			if (c < v2) {
				if (c >= v1) {
					v2 = c;
					j2 = j;
				} else {
					v2 = v1;
					v1 = c;
					j2 = j1;
					j1 = j;
				}
			}
		}
		other = l->y[j1];
		lowered = l->v[j1] - (v2 - v1);
		lowers = lowered < l->v[j1];
		if (rounds < current * n) {
			if (lowers) {
				l->v[j1] = lowered;
			} else if (other >= 0 && j2 >= 0) {
				j1 = j2;
				other = l->y[j2];
			}
			if (other >= 0) {
				if (lowers)
					l->free_rows[--current] = other;
				else
					l->free_rows[left++] = other;
			}
		} else if (other >= 0) {
			l->free_rows[left++] = other;
		}
		l->x[row] = j1;
		l->y[j1] = row;
	}
	return left;
}

/* The columns with the least d go to the front of the list */
static unsigned int columns_find(struct lap *l, unsigned int lo)
{
	unsigned int hi = lo + 1;
	double min = l->d[l->cols[lo]];
	unsigned int k;

	for (k = hi; k < l->n; k++) {
		int j = l->cols[k];

		if (l->d[j] <= min) {
			if (l->d[j] < min) {
				hi = lo;
				min = l->d[j];
			}
			l->cols[k] = l->cols[hi];
			l->cols[hi++] = j;
		}
	}
	return hi;
}

static int columns_scan(struct lap *l, unsigned int *plo, unsigned int *phi)
{
	unsigned int lo = *plo;
	unsigned int hi = *phi;

	while (lo != hi) {
		int j = l->cols[lo++];
		const int i = l->y[j];
		const double *cost = &l->cost[i * l->n];
		const double min = l->d[j];
		const double h = cost[j] - l->v[j] - min;
		unsigned int k;

		for (k = hi; k < l->n; k++) {
			double reduced;

			j = l->cols[k];
			reduced = cost[j] - l->v[j] - h;
			if (reduced < l->d[j]) {
				l->d[j] = reduced;
				l->pred[j] = i;
				if (reduced == min) {
					if (l->y[j] < 0)
						return j;
					l->cols[k] = l->cols[hi];
					l->cols[hi++] = j;
				}
			}
		}
	}
	*plo = lo;
	*phi = hi;
	return -1;
}

/* One step of the modified Dijkstra: a shortest path to a free column */
static int path_find(struct lap *l, int start)
{
	const double *cost = &l->cost[start * l->n];
	unsigned int lo = 0, hi = 0, ready = 0;
	int last = -1;
	unsigned int k;
	double min;

	for (k = 0; k < l->n; k++) {
		l->cols[k] = k;
		l->pred[k] = start;
		l->d[k] = cost[k] - l->v[k];
	}
	while (last == -1) {
		if (lo == hi) {
			ready = lo;
			hi = columns_find(l, lo);
			for (k = lo; k < hi; k++) {
				if (l->y[l->cols[k]] < 0)
					last = l->cols[k];
			}
		}
		if (last == -1)
			last = columns_scan(l, &lo, &hi);
	}
	min = l->d[l->cols[lo]];
	for (k = 0; k < ready; k++) {
		int j = l->cols[k];

		l->v[j] += l->d[j] - min;
	}
	return last;
}

static void rows_augment(struct lap *l, int free_rows)
{
	int k;

	for (k = 0; k < free_rows; k++) {
		int j = path_find(l, l->free_rows[k]);
		int i;

		do {
			int next;

			i = l->pred[j];
			l->y[j] = i;
			next = l->x[i];
			l->x[i] = j;
			j = next;
		} while (i != l->free_rows[k]);
	}
}

/* x: the column of each row, y: the row of each column */
int fr_lapjv(unsigned int n, const double *cost, int *x, int *y)
{
	struct lap l = {.n = n, .cost = cost, .x = x, .y = y};
	int free_rows;
	int i;

	l.v = malloc(n * (2 * sizeof(double) + 3 * sizeof(int) + 1));
	if (!l.v)
		return -1;
	l.d = l.v + n;
	l.free_rows = (int *)(l.d + n);
	l.cols = l.free_rows + n;
	l.pred = l.cols + n;
	l.unique = (char *)(l.pred + n);

	free_rows = columns_reduce(&l);
	for (i = 0; free_rows > 0 && i < 2; i++)
		free_rows = rows_reduce(&l, free_rows);
	rows_augment(&l, free_rows);
	free(l.v);
	return 0;
}
